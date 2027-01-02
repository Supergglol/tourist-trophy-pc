#pragma once
#include <map>
#include <fstream>
#include <array>
#include <vector>
#include <string>
#include <filesystem>
#include <utility>

// Host storage for the existing MCSERV bridge. Guest names never become host paths.
// The private container is not a raw console card image.
class PalCard {
    struct Entry {
        std::array<unsigned char,64> info{};
        std::vector<unsigned char> data;
        bool dir()const{return info[20]&0x20;}
    };
    using Entries=std::map<std::string,Entry>;
    Entries entries;
    std::vector<std::string> listing;
    std::string cwd; // MCMAN +0x164/+0x168, mounted port 0 slot 0 only.
    size_t cursor=0;
    // MCMAN 0x9344 snapshots the size at descriptor +0x10. Seek (0x114c)
    // and read (0x7dd4) use this field even when a different writer extends the file.
    struct Handle {std::string key;unsigned pos,mode,length;bool dirty=false;};
    std::map<int,Handle> handles;
    std::filesystem::path file;
    bool mounted=false;
    static void ensure(bool ok){if(!ok)throw std::runtime_error("PAL card data error");}
    // A previous interrupted session may have left the only recoverable
    // copy in a side file. Fail closed even for a dangling reparse point.
    static bool absent(const std::filesystem::path& path){
        const auto attr=GetFileAttributesW(path.c_str());
        if(attr!=INVALID_FILE_ATTRIBUTES)return false;
        ensure(GetLastError()==ERROR_FILE_NOT_FOUND);
        return true;
    }
    static void checkStage(const std::filesystem::path& path){
        if(absent(path))return;
        // Opening an aliased .new for truncation could destroy the live
        // card or its backup before MoveFileExW ever gets a chance to fail.
        const auto attr=GetFileAttributesW(path.c_str());
        ensure(!(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) &&
               std::filesystem::hard_link_count(path)==1);
    }
    static unsigned clusters(size_t n){return unsigned((n+1023)/1024);}
    static std::string parent(const std::string& path){
        auto p=path.rfind('/');
        return p==path.npos?"":path.substr(0,p);
    }
    static std::string leaf(const std::string& path){return path.substr(path.rfind('/')+1);}
    // MCMAN starts a directory with '.' and '..'. Erasing a child clears
    // its live bit without shrinking the directory. Keep that high-water mark
    // in the private directory size field (zero on older virtual cards).
    static unsigned liveSlots(const Entries& tree,const std::string& key){
        unsigned live=2;
        auto prefix=key+"/";
        for(auto it=tree.lower_bound(prefix);it!=tree.end() && it->first.starts_with(prefix);++it)
            if(parent(it->first)==key)++live;
        return live;
    }
    static unsigned retainedSlots(const Entry& directory){
        unsigned retained=0;
        memcpy(&retained,directory.info.data()+16,4);
        ensure(retained<=8194);
        return retained;
    }
    static unsigned directorySlots(const Entries& tree,const std::string& key){
        return std::max(retainedSlots(tree.at(key)),liveSlots(tree,key));
    }
    static unsigned usedClusters(const Entries& tree){
        unsigned used=0;
        // MCMAN 0x9344: two 512-byte directory slots per 1 KiB cluster.
        for(const auto& [k,e]:tree)used+=e.dir()?(directorySlots(tree,k)+1)/2:clusters(e.data.size());
        return used;
    }
    // MCMAN 0x4d0 rejects control characters and wildcards outside GetDir.
    static bool validPath(const std::string& key){
        for(unsigned char c:key)if(c<' ' || c=='?' || c=='*')return false;
        return true;
    }
    // 0x8b00 starts at the current record unless the path is absolute.
    // Check access before each component, including those cancelled by '..'.
    int resolve(std::string& key)const{
        const bool absolute=key.starts_with('/');
        std::string resolved=absolute?"":cwd;
        size_t start=absolute?1:0;
        while(start<key.size()){
            if(!resolved.empty()){
                auto dir=entries.find(resolved);
                if(dir==entries.end() || !dir->second.dir())return -4;
                if((dir->second.info[20]&5)!=5)return -5;
            }
            auto end=key.find('/',start);
            auto component=key.substr(start,end-start);
            if(component.empty())return -4;
            if(component==".."){
                if(resolved.empty())return -4;
                resolved=parent(resolved);
            }else if(component!="."){
                if(!resolved.empty())resolved+='/';
                resolved+=component;
            }
            if(end==key.npos)break;
            start=end+1;
        }
        key.swap(resolved);
        return 0;
    }
    // MCMAN 0x5b0. Evaluate suffix matches backwards to bound repeated '*' searches.
    static bool matches(const std::string& name,const std::string& pattern){
        if(pattern.find_first_of("*?")==pattern.npos)return name==pattern;
        const auto n=name.size();
        std::vector<unsigned char> suffix(n+1);
        suffix[n]=1;
        std::string tokens;
        for(char c:pattern){
            // A star absorbs all immediately following stars and question marks.
            if((c=='?' || c=='*') && tokens.ends_with('*'))continue;
            tokens+=c;
        }
        for(size_t p=tokens.size();p;){
            char c=tokens[--p];
            if(c=='*'){
                for(size_t i=n;i>0;--i)suffix[i-1]|=suffix[i];
                continue;
            }
            for(size_t i=0;i<n;++i)suffix[i]=(c=='?' || c==name[i]) && suffix[i+1];
            // MCMAN succeeds immediately if '?' encounters the name terminator.
            suffix[n]=c=='?';
        }
        return suffix[0];
    }
    static void stamp(unsigned char* dst){
        SYSTEMTIME t;GetLocalTime(&t);
        const unsigned char date[]={0,(BYTE)t.wSecond,(BYTE)t.wMinute,(BYTE)t.wHour,(BYTE)t.wDay,(BYTE)t.wMonth,(BYTE)t.wYear,(BYTE)(t.wYear>>8)};
        memcpy(dst,date,8);
    }
    // Early TMC1 cards stored size at +8 and a duplicate creation date
    // at +12. Only a complete, valid directory signature identifies them.
    static bool oldDirectory(const Entry& e){
        const auto* d=e.info.data();
        if(!e.dir() || d[0] || d[8] || d[9] || d[10] || d[11] || memcmp(d,d+12,8))return false;
        SYSTEMTIME t{WORD(d[6]|(d[7]<<8)),d[5],0,d[4],d[3],d[2],d[1],0};
        FILETIME check{};
        return t.wYear>=2000 && t.wYear<=2099 && SystemTimeToFileTime(&t,&check);
    }
    // Keep host I/O failures visible without letting a later save commit a failed edit.
    void commit(const std::string& key,Entry next,bool updateParent=false){
        auto dir=updateParent?entries.find(parent(key)):entries.end();
        std::array<unsigned char,8> previous{};
        auto [it,created]=entries.try_emplace(key);
        if(dir!=entries.end()){
            memcpy(previous.data(),dir->second.info.data()+8,8);
            memcpy(dir->second.info.data()+8,next.info.data()+8,8);
        }
        std::swap(it->second,next);
        try{persist();}
        catch(...){
            if(dir!=entries.end())memcpy(dir->second.info.data()+8,previous.data(),8);
            if(created)entries.erase(it);
            else std::swap(it->second,next);
            throw;
        }
    }
    void persist(){
        if(mounted && absent(file))throw std::runtime_error("PAL card removed after mount");
        const auto tmp=std::filesystem::path(file).concat(L".new");
        checkStage(tmp);
        std::ofstream out(std::filesystem::path(tmp),std::ios::binary|std::ios::trunc);
        auto put=[&](auto v){out.write(reinterpret_cast<const char*>(&v),sizeof v);};
        put(uint32_t(0x31434d54));put(uint32_t(entries.size()));
        for(auto& [key,e]:entries){
            put(uint32_t(key.size()));out.write(key.data(),key.size());
            put(e.info);put(uint32_t(e.data.size()));
            if(!e.data.empty())out.write(reinterpret_cast<const char*>(e.data.data()),e.data.size());
        }
        out.close();
        ensure(bool(out) && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH));
    }
public:
    // MCSERV 0x1390 is shared across RPCs. ChangeDir returns its first
    // 1024 bytes even when MCMAN did not update the pathname.
    std::array<unsigned char,8192> rpcScratch{};
    // Export 15, 0x1f00 -> 0x9d88. The virtual tree has no raw cluster
    // chain with which to validate an attempted change to a regular file.
    int changeDirectory(std::string key){
        if(key.empty() || !validPath(key))return -4;
        if(int rc=resolve(key))return rc;
        if(!key.empty()){
            auto it=entries.find(key);
            if(it==entries.end())return -4;
            if(!it->second.dir())throw std::runtime_error("MCMAN ChangeDir on file requires raw records");
        }
        if(key.size()+2>1024)throw std::runtime_error("MCMAN ChangeDir path exceeds DMA buffer");
        // 0xa040 pads the last component to 32 bytes before prepending
        // parents. Root writes only the slash and terminator (0xa0cc).
        if(!key.empty())std::fill_n(rpcScratch.data(),33,0);
        rpcScratch[0]='/';
        memcpy(rpcScratch.data()+1,key.c_str(),key.size()+1);
        cwd.swap(key);
        return 0;
    }
    unsigned available()const{
        const unsigned used=usedClusters(entries);
        return used>=8000?0:8000-used;
    }
    bool mount(){
        if(mounted)return true;
        if(!std::getenv("TT_CARD"))return false;
        // Rebuild from the basename on retry, even with relative save paths.
        file=L"PAL-slot1.ttmc";
        if(auto profile=std::getenv("TT_CARD_PROFILE")){
            for(auto code:{"en","fr","de","it","es"}){
                if(!strcmp(profile,code))file=std::string("PAL-slot1-")+code+".ttmc";
            }
        }
#ifdef TT_DESKTOP
        if(strcmp(std::getenv("TT_CARD"),"test"))
            file=std::filesystem::path(L"../PAL-Saves")/file;
#else
        if(auto dir=_wgetenv(L"TT_TEST_CARD_DIR");dir && *dir)
            file=std::filesystem::path(dir)/file;
#endif
        file=std::filesystem::absolute(file);
        if(absent(file)){
            for(const auto* suffix:{L".bak",L".new",L".bak.new"})
                if(!absent(std::filesystem::path(file).concat(suffix)))
                    throw std::runtime_error("PAL card missing with recovery files present");
            persist();
        }
        std::ifstream in(std::filesystem::path(file),std::ios::binary);
        auto get=[&](){uint32_t x;ensure(bool(in.read(reinterpret_cast<char*>(&x),4)));return x;};
        ensure(get()==0x31434d54);
        unsigned count=get(),budget=8000*1024;
        bool legacy=false;
        ensure(count<=8192);
        // A truncated image or failed backup must leave this instance
        // reusable. Publish parsed entries only after the entire mount succeeds.
        decltype(entries) loaded;
        while(count--){
            auto n=get();ensure(n && n<=1024);
            std::string key(n,0);ensure(bool(in.read(key.data(),n)) && !loaded.contains(key));
            auto& e=loaded[key];
            ensure(bool(in.read(reinterpret_cast<char*>(e.info.data()),64)));
            // Open creates exactly one type bit and SetInfo preserves it.
            // GetDir exposes both bits, whereas dir() only consults 0x20.
            // Reject ambiguous records even for empty files and directories.
            const auto type=e.info[20]&0x30;
            ensure(type==0x10 || type==0x20);
            // GetDir returns the inline name but Open looks up the path key.
            // Reject a disagreement before an unreadable save replaces .bak.
            // Bytes following the terminator may be padding from SetInfo.
            const auto name=leaf(key);
            ensure(validPath(key) && name.size()<=31 &&
                   !memcmp(e.info.data()+32,name.data(),name.size()) &&
                   !e.info[32+name.size()]);
            auto bytes=get();ensure(bytes<=budget);budget-=bytes;
            // MCMAN GetDir returns two timestamps followed by the byte count.
            // Validate the same bound as available() before replacing a
            // healthy backup. Legacy directories with zero retained slots work.
            if(e.dir()){
                // A directory stores its high-water mark in info, never in
                // a payload. A flipped type bit would hide file contents.
                ensure(!bytes);
                if(oldDirectory(e)){
                    legacy=true;
                    memcpy(e.info.data()+8,e.info.data(),8);
                    memset(e.info.data()+16,0,4);
                }
                retainedSlots(e);
            }
            else memcpy(e.info.data()+16,&bytes,4);
            e.data.resize(bytes);
            if(bytes)ensure(bool(in.read(reinterpret_cast<char*>(e.data.data()),bytes)));
        }
        ensure(in.peek()==EOF && in.eof() && !in.bad());
        in.close();
        // Check the whole tree before replacing the backup. Validation
        // cannot rely on entry order or the current user's access flags.
        for(const auto& [key,entry]:loaded){
            const auto slash=key.rfind('/');
            if(slash==key.npos)continue;
            const auto it=loaded.find(key.substr(0,slash));
            ensure(it!=loaded.end() && it->second.dir());
        }
        // The parsing budget only bounds allocated bytes. Partial data
        // clusters, live children and retained directory slots also count.
        ensure(usedClusters(loaded)<=8000);
        // A later writer may already have fixed +16. Recover only the
        // old file signatures. Never rewrite the source during mount.
        if(legacy)for(auto& [key,e]:loaded){
            if(e.dir())continue;
            auto* d=e.info.data();
            if(!memcmp(d+8,d+16,4) && !memcmp(d,d+12,4))memcpy(d+8,d,8);
        }
        if(!loaded.empty()){
            // Never copy directly over the last good backup. A short copy
            // or a failed replacement must leave the previous session intact.
            auto backup=std::filesystem::path(file).concat(L".bak");
            auto staged=std::filesystem::path(backup).concat(L".new");
            checkStage(staged);
            ensure(std::filesystem::copy_file(file,staged,std::filesystem::copy_options::overwrite_existing));
            ensure(MoveFileExW(staged.c_str(),backup.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH));
        }
        entries.swap(loaded);
        return mounted=true;
    }
    int open(std::string key,unsigned flags){
        // MCMAN 0x9360..0x9388 enables writing on creation before testing conflicts.
        if(flags&0x240)flags|=2;
        // 0x8ea4 compares only the component before '/'. On a match,
        // 0x8b00 returns that record if the slash ends the path. On a
        // miss it returns 2 (Open maps this to -4), never a create slot.
        const bool trailing=key.ends_with('/');
        if(trailing)key.pop_back();
        if(key.empty() || leaf(key).size()>31 || key.size()>1024 || !validPath(key))return -4;
        // MCMAN 0x9344 checks descriptor capacity before modifying the directory.
        int fd=0;
        while(fd<3 && handles.contains(fd))++fd;
        if(fd==3)return -7;
        if(int rc=resolve(key))return rc;
        if(key.empty() || key.size()>1024)return -4;
        const bool exists=entries.contains(key);
        if(trailing && !exists)return -4;
        if(exists){
            if(flags&0x40)return -4;
            const auto& entry=entries.at(key);
            if((entry.info[20]&flags&3)!=(flags&3))return -5;
            if(entry.dir()){
                // 0x96d4..0x9734: directory handles have a seekable slot
                // count but both byte-transfer permission flags are cleared.
                if((entry.info[20]&5)!=5)return -5;
                handles[fd]={key,0,0,directorySlots(entries,key)};
                return fd;
            }
            for(const auto& [id,h]:handles)
                if((flags&h.mode&2) && h.key==key)return -5;
            // MCMAN 0x9810 calls 0xa5b0 before replacing an existing file.
            // An active reader prevents removal and 0x982c maps that error to -43.
            if(flags&0x200){
                for(const auto& [id,h]:handles)if(h.key==key)return -43;
            }
        }
        if(!exists || (flags&0x200)){
            if(!(flags&0x240))return -4;
            if(!exists){
                const auto dir=parent(key);
                // Root has no persisted length in the current container.
                unsigned needed=(flags&0x40)?1u:0u;
                if(dir.empty())needed=1;
                else {
                    const unsigned slots=directorySlots(entries,dir);
                    if(!(slots&1) && liveSlots(entries,dir)==slots)++needed;
                }
                if(available()<needed || entries.size()>=8192)return -3;
            }
            Entry e;
            // MCMAN 0x9bcc and 0x9c98 retain bits 11 and 12 on creation.
            e.info[20]=(flags&0x40)?0x27:0x17;
            e.info[21]=static_cast<unsigned char>(0x84|((flags>>8)&0x18));
            auto name=leaf(key);memcpy(e.info.data()+32,name.data(),name.size());
            stamp(e.info.data());
            memcpy(e.info.data()+8,e.info.data(),8);
            commit(key,std::move(e));
            if(flags&0x40)return 0;
        }
        handles[fd]={key,0,flags,unsigned(entries.at(key).data.size())};
        return fd;
    }
    // MCMAN 0xdbc / 0xf7c / 0x114c / 0x1224 / 0x156c distinguish
    // invalid descriptors (-4) from access denied on live handles (-5).
    int close(int fd){
        if(int rc=flush(fd))return rc;
        handles.erase(fd);
        return 0;
    }
    // MCMAN 0xee0 / 0x10a8 -> 0x88a4. Only a pending writer
    // publishes bit 7 and refreshes the file and parent timestamps.
    int flush(int fd){
        if(!handles.contains(fd))return -4;
        auto& h=handles.at(fd);
        if(h.dirty){
            auto next=entries.at(h.key);
            next.info[20]|=0x80;
            stamp(next.info.data()+8);
            commit(h.key,std::move(next),true);
            h.dirty=false;
        }
        return 0;
    }
    int seek(int fd,int offset,unsigned how){
        if(!handles.contains(fd))return -4;
        auto& h=handles.at(fd);
        // The IOP adds modulo 2^32 before clamping a negative result to zero.
        auto base=how==0?0u:how==2?h.length:h.pos;
        auto pos=base+unsigned(offset);
        h.pos=(pos&0x80000000u)?0u:pos;
        return int(h.pos);
    }
    int transfer(int fd,unsigned char* data,unsigned n,bool write){
        if(!handles.contains(fd))return -4;
        auto& h=handles.at(fd);
        if(!(h.mode&(write?2:1)))return -5;
        // A zero-size transfer never grows the file. MCSERV skips
        // dispatch for an empty RPC, but a direct write reaches 0x8194.
        if(!n && !write)return 0;
        auto& e=entries.at(h.key);
        if(write){
            if(n && (n>8000*1024 || clusters(h.pos+n)>available()+clusters(e.data.size()))){
                // MCMAN 0x170c clears the descriptor on a failed device write.
                handles.erase(fd);
                return -3;
            }
            auto next=e;
            if(n && h.pos+n>next.data.size())next.data.resize(h.pos+n);
            if(n)memcpy(next.data.data()+h.pos,data,n);
            uint32_t size=uint32_t(next.data.size());memcpy(next.info.data()+16,&size,4);
            const bool dirty=h.dirty || n!=0;
            if(dirty)next.info[20]&=0x7f;
            else next.info[20]|=0x80;
            stamp(next.info.data()+8);
            commit(h.key,std::move(next),true);
            h.dirty=dirty;
            // MCMAN 0x7f7c advances only the writing descriptor's length.
            if(n)h.length=std::max(h.length,h.pos+n);
        }else{
            n=h.pos>=h.length?0:std::min(n,h.length-h.pos);
            if(n)memcpy(data,e.data.data()+h.pos,n);
        }
        h.pos+=n;return n;
    }
    // MCMAN 0x1d9c -> 0x7a18, normal (unprivileged) card mode.
    int setInfo(std::string key,const unsigned char* info,unsigned flags){
        if(key.ends_with('/'))key.pop_back();
        if(key.empty())return -4;
        if(leaf(key)=="." || leaf(key)=="..")return -5;
        if(int rc=resolve(key))return rc;
        auto it=entries.find(key);
        if(it==entries.end())return -4;
        auto next=it->second;
        if(flags&1)memcpy(next.info.data(),info,8);
        if(flags&2)memcpy(next.info.data()+8,info+8,8);
        if(flags&8)memcpy(next.info.data()+24,info+24,4);
        if((flags&0x204) && next.dir()){
            for(unsigned i:{20u,21u}){
                unsigned mask=i==20?0x0f:0x18;
                next.info[i]=(next.info[i]&~mask)|(info[i]&mask);
            }
        }
        if(!(flags&16)){
            commit(key,std::move(next));
            return 0;
        }
        auto raw=reinterpret_cast<const char*>(info+32);
        const auto end=static_cast<const char*>(memchr(raw,0,32));
        if(!end || end==raw)return -4;
        const std::string name(raw,end);
        if(name=="." || name=="..")return -4;
        if(name.find('/')!=name.npos || !validPath(name))return -4;
        const auto target=key.substr(0,key.rfind('/')+1)+name;
        if(entries.contains(target))return -4;
        memcpy(next.info.data()+32,raw,32);
        next.info[63]=0;
        // A directory rename changes all virtual descendant paths atomically.
        const auto prefix=key+"/";
        auto renameKey=[&](const std::string& path){
            return path==key || path.starts_with(prefix)?target+path.substr(key.size()):path;
        };
        decltype(entries) updated;
        for(const auto& [path,e]:entries){
            auto renamed=renameKey(path);
            if(renamed.size()>1024 || !updated.emplace(renamed,path==key?next:e).second)return -4;
        }
        auto active=handles;
        for(auto& [fd,h]:active)h.key=renameKey(h.key);
        auto listed=listing;
        for(auto& path:listed)path=renameKey(path);
        auto renamedCwd=renameKey(cwd);
        entries.swap(updated);
        try{persist();}
        catch(...){entries.swap(updated);throw;}
        handles.swap(active);
        listing.swap(listed);
        cwd.swap(renamedCwd);
        return 0;
    }
    // MCMAN 0x1ffc -> 0xad40 -> 0xa5b0. Only virtual entries can be erased.
    int erase(std::string key,unsigned flags){
        if(key.ends_with('/'))key.pop_back();
        if(key.empty())return -4;
        const auto name=leaf(key);
        if(name=="." || name=="..")return -5;
        if(!validPath(key))return -4;
        if(int rc=resolve(key))return rc;
        auto it=entries.find(key);
        if(flags){
            if(it!=entries.end())return -4;
            throw std::runtime_error("MCMAN undelete requires deleted directory records");
        }
        if(it==entries.end())return -4;
        if(!(it->second.info[20]&2))return -5;
        if(it->second.dir()){
            auto child=entries.lower_bound(key+"/");
            if(child!=entries.end() && child->first.starts_with(key+"/"))return -6;
            if(key==cwd)throw std::runtime_error("MCMAN removal of current directory requires raw records");
        }
        if(name.starts_with(".."))return -4;
        for(const auto& [id,h]:handles)if(h.key==key)return -5;
        auto dir=parent(key);
        unsigned prior=0;
        unsigned char* length=nullptr;
        if(!dir.empty()){
            const auto slots=directorySlots(entries,dir);
            length=entries.at(dir).info.data()+16;
            memcpy(&prior,length,4);
            memcpy(length,&slots,4);
        }
        auto node=entries.extract(it);
        try{persist();}
        catch(...){
            entries.insert(std::move(node));
            if(length)memcpy(length,&prior,4);
            throw;
        }
        for(auto pos=listing.begin()+cursor;pos!=listing.end();++pos){
            if(*pos==key){listing.erase(pos);break;}
        }
        return 0;
    }
    // MCMAN export 23 (0x1a04 -> 0x89e8). Count the odd final slot
    // (0x8a80) plus inactive records (0x8ab8..0x8ac4). No allocation.
    int entrySpace(std::string key)const{
        if(key.empty())return -4;
        if(int rc=resolve(key))return rc;
        if(key.empty())throw std::runtime_error("MCMAN root length unavailable");
        auto it=entries.find(key);
        if(it==entries.end())return -4;
        if(!it->second.dir())throw std::runtime_error("MCMAN entry space on file requires raw records");
        const unsigned live=liveSlots(entries,key);
        const unsigned slots=std::max(live,retainedSlots(it->second));
        return int((slots&1u)+(slots-live));
    }
    int list(std::string path,unsigned mode,int count,unsigned char* dst){
        if(!mode){
            listing.clear();cursor=0;
            if(int rc=resolve(path))return rc;
            auto dir=parent(path);
            if(!dir.empty() && (!entries.contains(dir) || !entries.at(dir).dir()))return -4;
            auto pattern=leaf(path);
            for(auto& [key,e]:entries){
                if(parent(key)!=dir)continue;
                if(matches(leaf(key),pattern))listing.push_back(key);
            }
        }
        if(count<0){
            auto remaining=listing.size()-cursor;
            cursor=listing.size();
            return int(remaining);
        }
        int copied=0;
        while(copied<count && cursor<listing.size()){
            const auto& e=entries.at(listing[cursor++]);
            auto record=dst+64*copied++;
            memcpy(record,e.info.data(),64);
            if(e.dir())memset(record+16,0,4); // 0xa87c omits directory size in GetDir.
        }
        return copied;
    }
};

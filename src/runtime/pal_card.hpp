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
    std::map<std::string,Entry> entries;
    std::vector<std::string> listing;
    size_t cursor=0;
    // MCMAN 0x9344 snapshots the size at descriptor +0x10. Seek (0x114c)
    // and read (0x7dd4) use this field even when a different writer extends the file.
    struct Handle {std::string key;unsigned pos,mode,length;};
    std::map<int,Handle> handles;
    std::filesystem::path file=L"PAL-slot1.ttmc";
    bool mounted=false;
    static void ensure(bool ok){if(!ok)throw std::runtime_error("PAL card data error");}
    static unsigned clusters(size_t n){return unsigned((n+1023)/1024);}
    static std::string parent(const std::string& path){
        auto p=path.rfind('/');
        return p==path.npos?"":path.substr(0,p);
    }
    static std::string leaf(const std::string& path){return path.substr(path.rfind('/')+1);}
    // MCMAN 0x4d0 rejects control characters and wildcards outside GetDir.
    static bool validPath(const std::string& key){
        for(unsigned char c:key)if(c<' ' || c=='?' || c=='*')return false;
        return true;
    }
    // MCMAN 0x8b00 checks read and execute rights before each path lookup.
    int checkParents(const std::string& key)const{
        for(auto p=key.find('/');p!=key.npos;p=key.find('/',p+1)){
            auto dir=entries.find(key.substr(0,p));
            if(dir==entries.end() || !dir->second.dir())return -4;
            if((dir->second.info[20]&5)!=5)return -5;
        }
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
    // Keep host I/O failures visible without letting a later save commit a failed edit.
    void commit(const std::string& key,Entry next){
        auto [it,created]=entries.try_emplace(key);
        std::swap(it->second,next);
        try{persist();}
        catch(...){
            if(created)entries.erase(it);
            else std::swap(it->second,next);
            throw;
        }
    }
    void persist(){
        const auto tmp=std::filesystem::path(file).concat(L".new");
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
    unsigned available()const{
        unsigned used=0;
        for(auto& [k,e]:entries)used+=e.dir()?1:clusters(e.data.size());
        return used>=8000?0:8000-used;
    }
    bool mount(){
        if(mounted)return true;
        if(!std::getenv("TT_CARD"))return false;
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
        if(!std::filesystem::exists(file))persist();
        std::ifstream in(std::filesystem::path(file),std::ios::binary);
        auto get=[&](){uint32_t x;ensure(bool(in.read(reinterpret_cast<char*>(&x),4)));return x;};
        ensure(get()==0x31434d54);
        unsigned count=get(),budget=8000*1024;
        ensure(count<=8192);
        while(count--){
            auto n=get();ensure(n && n<=1024);
            std::string key(n,0);ensure(bool(in.read(key.data(),n)) && !entries.contains(key));
            auto& e=entries[key];
            ensure(bool(in.read(reinterpret_cast<char*>(e.info.data()),64)));
            auto bytes=get();ensure(bytes<=budget);budget-=bytes;
            // MCMAN GetDir returns two timestamps followed by the byte count.
            if(!e.dir())memcpy(e.info.data()+16,&bytes,4);
            e.data.resize(bytes);
            if(bytes)ensure(bool(in.read(reinterpret_cast<char*>(e.data.data()),bytes)));
        }
        ensure(in.peek()==EOF);
        in.close();
        if(!entries.empty()){
            // Preserve the last successfully opened session before writing anything.
            auto backup=std::filesystem::path(file).concat(L".bak");
            std::filesystem::copy_file(file,backup,std::filesystem::copy_options::overwrite_existing);
        }
        return mounted=true;
    }
    int open(std::string key,unsigned flags){
        // MCMAN 0x9360..0x9388 enables writing on creation before testing conflicts.
        if(flags&0x240)flags|=2;
        if(key.empty() || leaf(key).size()>31 || key.size()>1024 || !validPath(key))return -4;
        // MCMAN 0x9344 checks descriptor capacity before modifying the directory.
        int fd=0;
        while(fd<3 && handles.contains(fd))++fd;
        if(fd==3)return -7;
        if(int rc=checkParents(key))return rc;
        const bool exists=entries.contains(key);
        if(exists){
            if(flags&0x40)return -4;
            if(entries.at(key).dir())return -5;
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
            if(!exists && (!available() || entries.size()>=8192))return -3;
            Entry e;
            // MCMAN 0x9bcc and 0x9c98 retain bits 11 and 12 on creation.
            e.info[20]=(flags&0x40)?0x27:0x17;
            e.info[21]=static_cast<unsigned char>(0x84|((flags>>8)&0x18));
            auto name=leaf(key);memcpy(e.info.data()+32,name.data(),name.size());
            SYSTEMTIME t;GetLocalTime(&t);
            unsigned char date[]={0,(BYTE)t.wSecond,(BYTE)t.wMinute,(BYTE)t.wHour,(BYTE)t.wDay,(BYTE)t.wMonth,(BYTE)t.wYear,(BYTE)(t.wYear>>8)};
            for(int offset:{0,8})memcpy(e.info.data()+offset,date,8);
            commit(key,std::move(e));
            if(flags&0x40)return 0;
        }
        handles[fd]={key,0,flags,unsigned(entries.at(key).data.size())};
        return fd;
    }
    // MCMAN 0xdbc / 0xf7c / 0x114c / 0x1224 / 0x156c distinguish
    // invalid descriptors (-4) from access denied on live handles (-5).
    int close(int fd){return handles.erase(fd)?0:-4;}
    int flush(int fd){return handles.contains(fd)?0:-4;}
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
        // MCMAN 0x7f7c skips cluster allocation on a zero-length write.
        // Metadata is already committed by open and every nonempty write.
        if(!n)return 0;
        auto& e=entries.at(h.key);
        if(write){
            if(n>8000*1024 || clusters(h.pos+n)>available()+clusters(e.data.size())){
                // MCMAN 0x170c clears the descriptor on a failed device write.
                handles.erase(fd);
                return -3;
            }
            auto next=e;
            if(h.pos+n>next.data.size())next.data.resize(h.pos+n);
            if(n)memcpy(next.data.data()+h.pos,data,n);
            uint32_t size=uint32_t(next.data.size());memcpy(next.info.data()+16,&size,4);
            commit(h.key,std::move(next));
            // MCMAN 0x7f7c advances only the writing descriptor's length.
            h.length=std::max(h.length,h.pos+n);
        }else{
            n=h.pos>=h.length?0:std::min(n,h.length-h.pos);
            if(n)memcpy(data,e.data.data()+h.pos,n);
        }
        h.pos+=n;return n;
    }
    // MCMAN 0x1d9c -> 0x7a18, normal (unprivileged) card mode.
    int setInfo(const std::string& key,const unsigned char* info,unsigned flags){
        if(leaf(key)=="." || leaf(key)=="..")return -5;
        if(int rc=checkParents(key))return rc;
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
        entries.swap(updated);
        try{persist();}
        catch(...){entries.swap(updated);throw;}
        handles.swap(active);
        listing.swap(listed);
        return 0;
    }
    // MCMAN 0x1ffc -> 0xad40 -> 0xa5b0. Only virtual entries can be erased.
    int erase(const std::string& key,unsigned flags){
        if(key.empty())return -4;
        const auto name=leaf(key);
        if(name=="." || name=="..")return -5;
        if(!validPath(key))return -4;
        if(int rc=checkParents(key))return rc;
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
        }
        if(name.starts_with(".."))return -4;
        for(const auto& [id,h]:handles)if(h.key==key)return -5;
        auto node=entries.extract(it);
        try{persist();}
        catch(...){entries.insert(std::move(node));throw;}
        for(auto pos=listing.begin()+cursor;pos!=listing.end();++pos){
            if(*pos==key){listing.erase(pos);break;}
        }
        return 0;
    }
    int list(const std::string& path,unsigned mode,int count,unsigned char* dst){
        if(!mode){
            listing.clear();cursor=0;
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
            memcpy(dst+64*copied++,e.info.data(),64);
        }
        return copied;
    }
};

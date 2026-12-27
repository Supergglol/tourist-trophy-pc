#pragma once
#include <map>
#include <fstream>
#include <array>
#include <vector>
#include <string>
#include <filesystem>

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
    struct Handle {std::string key;unsigned pos,mode;};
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
        if(key.empty() || leaf(key).size()>31 || key.size()>1024)return -4;
        auto dir=parent(key);
        if(!dir.empty() && (!entries.contains(dir) || !entries.at(dir).dir()))return -4;
        if(!entries.contains(key)){
            if(!(flags&0x240))return -4;
            if(!available() || entries.size()>=8192)return -3;
            auto& e=entries[key];
            e.info[20]=(flags&0x40)?0x27:0x17;e.info[21]=0x84;
            auto name=leaf(key);memcpy(e.info.data()+32,name.data(),name.size());
            SYSTEMTIME t;GetLocalTime(&t);
            unsigned char date[]={0,(BYTE)t.wSecond,(BYTE)t.wMinute,(BYTE)t.wHour,(BYTE)t.wDay,(BYTE)t.wMonth,(BYTE)t.wYear,(BYTE)(t.wYear>>8)};
            for(int offset:{0,8})memcpy(e.info.data()+offset,date,8);
            persist();
            if(flags&0x40)return 0;
        }
        // MCMAN 0x9344, existing name with the mkdir flag.
        if(flags&0x40)return -4;
        if(entries.at(key).dir())return -5;
        for(int fd=0;fd<3;++fd)if(!handles.contains(fd)){
            handles[fd]={key,0,flags};return fd;
        }
        return -7;
    }
    int close(int fd){return handles.erase(fd)?0:-5;}
    int flush(int fd){return handles.contains(fd)?0:-5;}
    int seek(int fd,int offset,unsigned how){
        if(!handles.contains(fd) || how>2)return -5;
        auto& h=handles.at(fd);
        auto pos=int64_t(offset)+(how==0?0:how==1?h.pos:unsigned(entries.at(h.key).data.size()));
        if(pos<0 || pos>8000*1024)return -5;
        return h.pos=unsigned(pos);
    }
    int transfer(int fd,unsigned char* data,unsigned n,bool write){
        if(!handles.contains(fd))return -5;
        auto& h=handles.at(fd);
        if(!(h.mode&(write?2:1)))return -5;
        auto& e=entries.at(h.key);
        if(write){
            if(n>8000*1024 || clusters(h.pos+n)>available()+clusters(e.data.size()))return -3;
            if(h.pos+n>e.data.size())e.data.resize(h.pos+n);
            if(n)memcpy(e.data.data()+h.pos,data,n);
            uint32_t size=uint32_t(e.data.size());memcpy(e.info.data()+16,&size,4);
            persist();
        }else{
            n=h.pos>=e.data.size()?0:std::min(n,unsigned(e.data.size())-h.pos);
            if(n)memcpy(data,e.data.data()+h.pos,n);
        }
        h.pos+=n;return n;
    }
    int list(const std::string& path,unsigned mode,int count,unsigned char* dst){
        if(!mode){
            listing.clear();cursor=0;
            auto dir=parent(path);
            if(!dir.empty() && (!entries.contains(dir) || !entries.at(dir).dir()))return -4;
            auto pattern=leaf(path);
            auto star=pattern.find('*');
            for(auto& [key,e]:entries){
                if(parent(key)!=dir)continue;
                auto name=leaf(key);
                if(name==pattern || (star!=pattern.npos && name.starts_with(pattern.substr(0,star))
                   && name.ends_with(pattern.substr(star+1))))listing.push_back(key);
            }
        }
        if(count<0)return int(listing.size());
        int copied=0;
        while(copied<count && cursor<listing.size()){
            const auto& e=entries.at(listing[cursor++]);
            memcpy(dst+64*copied++,e.info.data(),64);
        }
        return copied;
    }
};

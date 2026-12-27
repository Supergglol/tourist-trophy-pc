#pragma once
#include <array>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <vector>

#ifndef TT_DESKTOP
using PalFile=std::ifstream;
#else
namespace paldisc {
inline void check(bool valid){
    if(!valid)throw std::runtime_error("Invalid PAL disc data");
}
// RFC 1951 streams inside the verified disc. Enforce the expected output size.
struct Bits {
    std::span<const unsigned char> data;
    size_t pos=0;
    unsigned take(unsigned n){
        check(pos+n<=data.size()*8);
        unsigned value=0;
        for(unsigned i=0;i<n;++i,++pos)value|=((data[pos/8]>>(pos%8))&1u)<<i;
        return value;
    }
};
struct Codes {
    unsigned counts[16]{},symbols[320]{};
    explicit Codes(std::span<const unsigned> lengths){
        unsigned offsets[16]{};
        for(auto len:lengths)if(len)++counts[len];
        for(int i=1;i<15;++i)offsets[i+1]=offsets[i]+counts[i];
        for(unsigned i=0;i<lengths.size();++i)if(lengths[i])symbols[offsets[lengths[i]]++]=i;
    }
    unsigned decode(Bits& bits)const{
        unsigned code=0,base=0,index=0;
        for(int i=1;i<=15;++i){
            code=code*2+bits.take(1);
            if(code-base<counts[i])return symbols[index+code-base];
            index+=counts[i];
            base=(base+counts[i])*2;
        }
        throw std::runtime_error("Invalid DEFLATE code");
    }
};
inline void unpack(Bits bits,std::span<unsigned char> out){
    size_t used=0;
    bool last;
    do{
        last=bits.take(1);
        unsigned kind=bits.take(2);
        check(kind!=3);
        if(!kind){
            bits.pos=(bits.pos+7)&~size_t(7);
            auto size=bits.take(16);
            check((size^bits.take(16))==65535 && used+size<=out.size());
            while(size--)out[used++]=bits.take(8);
            continue;
        }
        unsigned literals=288,distances=32;
        unsigned lengths[320]{};
        if(kind==1){
            for(int i=0;i<320;++i)lengths[i]=i<144?8:i<256?9:i<280?7:i<288?8:5;
        }else{
            literals=257+bits.take(5);
            distances=1+bits.take(5);
            unsigned n=4+bits.take(4),alphabet[19]{};
            constexpr int order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
            for(unsigned i=0;i<n;++i)alphabet[order[i]]=bits.take(3);
            Codes tree(alphabet);
            for(unsigned i=0;i<literals+distances;){
                auto sym=tree.decode(bits);
                check(sym!=16 || i);
                auto value=sym<16?sym:sym==16?lengths[i-1]:0;
                auto repeat=sym<16?1:sym==16?3+bits.take(2):sym==17?3+bits.take(3):11+bits.take(7);
                check(i+repeat<=literals+distances);
                while(repeat--)lengths[i++]=value;
            }
        }
        Codes lit({lengths,literals}),dist({lengths+literals,distances});
        for(;;){
            unsigned sym=lit.decode(bits);
            if(sym==256)break;
            check(used<out.size() && sym<=285);
            if(sym<256){out[used++]=sym;continue;}
            constexpr unsigned sizes[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
            auto len=sizes[sym-257]+bits.take(sym<265 || sym==285?0:(sym-261)/4);
            auto d=dist.decode(bits);
            check(d<30);
            unsigned extra=d<4?0:d/2-1;
            auto back=d<4?d+1:1+((2+(d&1))<<extra)+bits.take(extra);
            check(back<=used && used+len<=out.size());
            while(len--){out[used]=out[used-back];++used;}
        }
    }while(!last);
    check(used==out.size());
}

inline std::string read(const char* name){
    std::ifstream iso(std::filesystem::path(_wgetenv(L"TT_DISC")),std::ios::binary);
    auto extent=[&](uint64_t sector,unsigned bytes){
        check(bytes && bytes<=16*1024*1024);
        std::string data(bytes,0);
        iso.seekg(sector*2048);
        check(bool(iso.read(data.data(),bytes)));
        return data;
    };
    auto record=[&](const char* entry){
        uint32_t lba,size;
        memcpy(&lba,entry+2,4);
        memcpy(&size,entry+10,4);
        return extent(lba,size);
    };
    auto find=[&](const std::string& dir,std::string target){
        for(size_t p=0;p<dir.size();){
            auto length=(unsigned char)dir[p];
            if(!length){p+=2048-p%2048;continue;}
            check(length>=34 && p+length<=dir.size());
            auto n=(unsigned char)dir[p+32];
            check(33+n<=length);
            if(dir.compare(p+33,n,target)==0)return record(dir.data()+p);
            p+=length;
        }
        throw std::runtime_error("Missing PAL file: "+target);
    };
    auto root=record(extent(16,2048).data()+156);
    std::string file(name);
    if(file=="notice.tex"){
        auto elf=find(root,"SCES_533.72;1");
        auto bytes=reinterpret_cast<const unsigned char*>(elf.data());
        size_t pos=0x39880;
        check(elf.size()>pos+10 && bytes[pos]==31 && bytes[pos+1]==139 && bytes[pos+2]==8);
        unsigned flags=bytes[pos+3];
        pos+=10;
        if(flags&4){check(pos+2<=elf.size());pos+=2+bytes[pos]+256*bytes[pos+1];}
        for(int flag:{8,16})if(flags&flag){while(pos<elf.size() && bytes[pos])++pos;++pos;}
        if(flags&2)pos+=2;
        check(pos<elf.size());
        std::string tex(118160,0);
        unpack({{bytes+pos,elf.size()-pos}},{reinterpret_cast<unsigned char*>(tex.data()),tex.size()});
        return tex;
    }
    if(file.ends_with(".IRX"))root=find(root,"IRX");
    return find(root,file+";1");
}
}
struct PalFile:std::istringstream{
    PalFile(const char* name,std::ios::openmode):std::istringstream(paldisc::read(name)){}
};
#endif

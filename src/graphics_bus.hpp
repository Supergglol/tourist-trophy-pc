#pragma once
#include <array>
#include <span>
#include <vector>
#include <cstring>
#include <stdexcept>
#include <cstdint>
struct GraphicsBus {
    using Bytes=std::span<const uint8_t>;
    std::array<uint8_t,4096> vu0{};
    std::array<uint8_t,16384> vu1{};
    unsigned uploaded[2]{},packets=0;
    uint64_t gs[128]{};
    static void check(bool ok){if(!ok)throw std::runtime_error("unsupported or malformed graphics packet");}
    template<class T> static T take(Bytes& b){
        check(b.size()>=sizeof(T));
        T v;std::memcpy(&v,b.data(),sizeof v);b=b.subspan(sizeof v);return v;
    }
    void gif(Bytes b){
        while(!b.empty()){
            auto tag=take<uint64_t>(b),regs=take<uint64_t>(b);
            unsigned n=tag>>60;
            if(!n)n=16;
            check(((tag>>58)&3)==0 && !(tag&(1ull<<46))); // PACKED without PRE
            for(unsigned i=0;i<(tag&32767)*n;i++){
                unsigned reg=(regs>>(4*(i%n)))&15;
                auto data=take<uint64_t>(b),addr=take<uint64_t>(b)&255;
                if(reg==15)continue;
                check(reg==14 && addr<128);
                gs[addr]=data;
            }
            if(tag&32768)++packets;
        }
    }
    void vif(unsigned ch,Bytes b){
        check(ch<2);
        std::span<uint8_t> mem=ch?std::span<uint8_t>(vu1):std::span<uint8_t>(vu0);
        while(!b.empty()){
            auto cmd=take<uint32_t>(b);
            unsigned op=cmd>>24,imm=cmd&65535,num=(cmd>>16)&255;
            if(op==0 || op==0x10)continue; // NOP or FLUSHE with idle VU
            if(op==0x4a){
                size_t len=(num?num:256)*8,off=imm*8;
                check(off+len<=mem.size() && len<=b.size());
                std::memcpy(mem.data()+off,b.data(),len);
                uploaded[ch]+=len;b=b.subspan(len);
            }else if(op==0x50 && ch==1){
                size_t len=(imm?imm:65536)*16;
                check(len<=b.size());gif(b.first(len));b=b.subspan(len);
            }else check(false);
        }
    }
    void transfer(unsigned ch,uint32_t* r,Bytes ram,Bytes scratch){
        check(ch<3 && (r[0]&1) && !(r[0]&0x30));
        auto get=[&](uint32_t a,size_t n){
            auto mem=(a>>31)?scratch:ram;
            size_t p=a&0x7fffffff;
            check(!(p&15) && p<=mem.size() && n<=mem.size()-p);
            return mem.subspan(p,n);
        };
        std::vector<uint8_t> stream;
        auto append=[&](Bytes b){
            check(stream.size()+b.size()<=32*1024*1024);
            stream.insert(stream.end(),b.begin(),b.end());
        };
        unsigned mode=(r[0]>>2)&3;
        if(!mode){
            auto data=get(r[1],(r[2]&65535)*16);append(data);r[1]+=data.size();
        }else{
            check(mode==1 && !r[2]);
            for(unsigned i=0;;i++){
                check(i<4096);
                auto tag=get(r[3],16);r[3]+=16;
                auto head=take<uint32_t>(tag),addr=take<uint32_t>(tag);
                unsigned id=head>>28&7,len=(head&65535)*16;
                check(id==0 || id==1 || id==3 || id==7);
                if(r[0]&64)append(tag);
                bool local=id==1 || id==7;
                r[1]=local?r[3]:addr;
                append(get(r[1],len));r[1]+=len;
                if(local)r[3]+=len;
                r[0]=(r[0]&65535)|(head&0xffff0000);
                if(!id || id==7 || ((r[0]&128)&&(head>>31)))break;
            }
        }
        if(ch==2)gif(stream);else vif(ch,stream);
        r[2]=0;r[0]&=~256u;
    }
};

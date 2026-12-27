#include "machine.hpp"
#include <sstream>
#include <fstream>
#include "mpeg_coeff.hpp"

void Machine::pumpIpu(){
    auto& d=ipuDma[1];
    auto fill=[&]{
        if(!(d[0]&256) || (dmaEnable&0x10000))return;
        bool chain=(d[0]&12)==4;
        require((chain || !(d[0]&12)) && !(d[1]&15));
        unsigned tags=0;
        while(ipuBytes<=112){
            if(!d[2]){
                if(!chain)break;
                require(++tags<=64 && !(d[3]&15));
                unsigned t=d[3]&0x1fffffff;
                unsigned word=read(t,4),addr=read(t+4,4)&0x7ffffff0;
                unsigned id=(word>>28)&7;
                d[0]=(d[0]&65535)|(word&0xffff0000);
                d[2]=word&65535;
                if(id==0 || id==3){d[1]=addr;d[3]+=16;}
                else if(id==2){d[1]=d[3]+16;d[3]=addr;}
                else throw std::runtime_error("IPU input DMA tag "+std::to_string(id));
                if(!d[2] && !id)break;
                if(!d[2])continue;
            }
            auto addr=d[1]&0x1fffffff;
            require(addr<=ram.size()-16);
            memcpy(ipuInput.data()+ipuBytes,ram.data()+addr,16);
            ipuBytes+=16;d[1]+=16;--d[2];
            if(!d[2] && chain && !(d[0]&0x70000000))break;
        }
        if(!d[2] && (!chain || !(d[0]&0x70000000))){d[0]&=~256u;dmaStat|=16;}
    };
    fill();
    if(pendingBdec && ipuBytes*8>ipuBit){
        const auto cmd=pendingBdec;
        pendingBdec=0;
        movieRegister(0x10002000,4,true,cmd);
        return;
    }
    // VDEC already has its decoded result. Wait for the next TOP word
    // before exposing it, without replacing the result as FDEC would.
    const unsigned skip=ipuSkip&127;
    if(!ipuWaiting || ipuBit+skip+32>ipuBytes*8)return;
    ipuBit+=skip;
    if(ipuBit>=128){
        ipuBit-=128;ipuBytes-=16;
        memmove(ipuInput.data(),ipuInput.data()+16,ipuBytes);
        fill();
    }
    if(ipuSkip&128){ipuWaiting=false;return;}
    ipuWord=0;
    for(unsigned i=ipuBit;i<ipuBit+32;++i)
        ipuWord=(ipuWord<<1)|((ipuInput[i/8]>>(7-i%8))&1);
    ipuWaiting=false;
}

uint64_t Machine::movieRegister(uint32_t a,unsigned n,bool write,uint64_t v){
    auto drain=[&]{
        auto& d=ipuDma[0];
        size_t bytes=std::min(size_t(d[2])*16,ipuOutput.size()-ipuSent);
        require(bytes<=ram.size() && d[1]<=ram.size()-bytes);
        if(bytes)memcpy(ram.data()+d[1],ipuOutput.data()+ipuSent,bytes);
        ipuSent+=bytes;d[1]+=uint32_t(bytes);d[2]-=uint32_t(bytes/16);
        if(!d[2]){d[0]&=~256u;dmaStat|=8;}
    };
    if(n==8 && write && (a==0x10007010 || a==0x10007018)){
        require(ipuBytes<=120 && (ipuBytes&8)==(a&8));
        memcpy(ipuInput.data()+ipuBytes,&v,8);
        ipuBytes+=8;if(ipuWaiting && !(ipuBytes&15))pumpIpu();return 0;
    }
    if(a==0x10002000 && n==4 && write){
        v=uint32_t(v);
        auto convert=[&](const uint8_t* block,uint8_t* dst){
                static const bool compare=std::getenv("TT_COMPARE_IPU")!=nullptr;
                if(compare && bus.flips>=930 && bus.flips<=1200){
                    static std::ofstream dump("ipu-check.bin",std::ios::binary);
                    dump.write((const char*)&bus.flips,4);
                    dump.write((const char*)block,256);
                }
                
                for(unsigned i=0;i<256;++i){
                    unsigned uv=(i/32)*8+(i%16)/2;
                    int y=std::max(0,int(block[i])-16)*149;
                    int cb=block[256+uv]-128,cr=block[320+uv]-128;
                    auto sat=[](int x){return uint8_t(std::clamp((x+64)>>7,0,255));};
                    dst[4*i]=sat(y+204*cr);dst[4*i+1]=sat(y-50*cb-104*cr);
                    dst[4*i+2]=sat(y+258*cb);dst[4*i+3]=128;
                }
                
        };
        // SETTH(0,0) leaves the reset alpha thresholds at zero.
        if(v==0x90000000)return 0;
        if((v&0xfffff800)==0x70000000){
            // CSC: one planar 4:2:0 macroblock in, 256 RGBA32 pixels out.
            unsigned count=v&2047;
            auto& out=ipuDma[0];auto& in=ipuDma[1];
            require(count && !ipuBit && out[2]==count*64 && (out[0]&256) &&
                    out[1]<=ram.size()-count*1024 && in[2]*16+ipuBytes==count*384);
            uint8_t block[384];
            for(unsigned k=0;k<count;++k){
                for(unsigned j=0;j<384;j+=128){
                    pumpIpu();require(ipuBytes==128);
                    memcpy(block+j,ipuInput.data(),128);ipuBytes=0;
                }
                convert(block,ram.data()+out[1]);out[1]+=1024;out[2]-=64;
            }
            out[0]&=~256u;dmaStat|=8;
            return 0;
        }
        const bool idec=v==0x10010000;
        if(idec || (v&0xf300ffff)==0x20000000){
            const bool intra=idec || v&0x08000000;
            // Frame DCT, intra or predicted. Decode each of the
            // four luma and two chroma blocks.
            auto& out=ipuDma[0];
            unsigned dst=out[1]&0x0fffffff,precision=(ipuCtrl>>16)&3;
            if(idec){
                require((out[0]&256) && precision<3 && ipuSent==ipuOutput.size());
                ipuOutput.clear();ipuSent=0;ipuCtrl&=~0x8000u;
            }
            else require((out[0]&256) && out[2]==48 && (out[1]&0x80000000) &&
                    dst<=sizeof(scratch)-768 && precision<3);
            if(idec || (v&0x04000000))for(auto& x:ipuDC)x=128<<precision;
            // Restart only the interrupted macroblock, replaying bits already
            // consumed. DMA addresses and the FIFO keep advancing normally.
            struct NeedInput {};
            const std::array<int,3> savedDC{ipuDC[0],ipuDC[1],ipuDC[2]};
            size_t cursor=0;
            auto bits=[&](unsigned count){
                unsigned x=0;
                for(unsigned j=0;j<count;++j){
                    if(!idec && cursor<bdecBits.size()){
                        x=(x<<1)|bdecBits[cursor++];
                        continue;
                    }
                    if(!idec && ipuBytes*8<=ipuBit)throw NeedInput{};
                    require(ipuBytes*8>ipuBit);
                    x=(x<<1)|((ipuInput[ipuBit/8]>>(7-ipuBit%8))&1);
                    if(!idec){bdecBits.push_back(x&1);++cursor;}
                    if(++ipuBit==128){
                        ipuBit=0;ipuBytes-=16;
                        memmove(ipuInput.data(),ipuInput.data()+16,ipuBytes);
                        pumpIpu();
                    }
                }
                return x;
            };
            static constexpr unsigned codes[2][12]={
                {4,0,1,5,6,14,30,62,126,254,510,511},
                {0,1,2,6,14,30,62,126,254,510,1022,1023}};
            static constexpr unsigned lengths[2][12]={
                {3,2,2,3,3,4,5,6,7,8,9,9},
                {2,2,2,3,4,5,6,7,8,9,10,10}};
            unsigned quant=(v>>16)&31;
            try {
            for(;;){
            if(idec){
                // I picture macroblock_type, frame prediction enabled.
                if(!bits(1)){require(bits(1));quant=bits(5);}
            }
            unsigned pattern=63;
            if(!intra){
                // Coded block pattern, indexed by the six Y/Cb/Cr flags.
                static constexpr uint8_t cbp[][2]={
                    {1,9},{11,5},{9,5},{13,6},{13,4},{23,7},{19,7},{31,8},
                    {12,4},{22,7},{18,7},{30,8},{19,5},{27,8},{23,8},{19,8},
                    {11,4},{21,7},{17,7},{29,8},{17,5},{25,8},{21,8},{17,8},
                    {15,6},{15,8},{13,8},{3,9},{15,5},{11,8},{7,8},{7,9},
                    {10,4},{20,7},{16,7},{28,8},{14,6},{14,8},{12,8},{2,9},
                    {16,5},{24,8},{20,8},{16,8},{14,5},{10,8},{6,8},{6,9},
                    {18,5},{26,8},{22,8},{18,8},{13,5},{9,8},{5,8},{5,9},
                    {12,5},{8,8},{4,8},{4,9},{7,3},{10,5},{8,5},{12,6}};
                unsigned code=0;pattern=64;
                for(unsigned length=1;length<=9 && pattern==64;++length){
                    code=code*2+bits(1);
                    for(unsigned i=0;i<64;i++)if(cbp[i][0]==code && cbp[i][1]==length){pattern=i;break;}
                }
                require(pattern<64);
            }
            int16_t block[384]{};
            for(unsigned k=0;k<6;++k){
                if(!(pattern&(32>>k)))continue;
                unsigned c=k>=4,size=12,code=0;
                int dcCoefficient=0;
                if(intra){
                for(unsigned len=1;len<=10 && size==12;++len){
                    code=code*2+bits(1);
                    for(unsigned i=0;i<12;++i)
                        if(lengths[c][i]==len && codes[c][i]==code){size=i;break;}
                }
                require(size<12);
                int diff=bits(size);
                if(size && diff<(1<<(size-1)))diff-=(1<<size)-1;
                auto& dc=ipuDC[c?k-3:0];dc+=diff;
                    dcCoefficient=dc*(8>>precision);
                }
                unsigned base=c?256+(k-4)*64:(k&1)*8+(k/2)*128;
                mpeg::decode(bits,block+base,c?8:16,dcCoefficient,intra,ipuCtrl,quant,
                             ipuTables.data()+(intra?0:64));
            }
            if(idec){
                require(ipuOutput.size()<ram.size());
                uint8_t pixels[384];
                for(unsigned i=0;i<384;++i)pixels[i]=uint8_t(std::clamp(int(block[i]),0,255));
                ipuOutput.resize(ipuOutput.size()+1024);
                convert(pixels,ipuOutput.data()+ipuOutput.size()-1024);++ipuBlocks;
                
                if(!(movieRegister(0x10002030,4,false)>>16)){
                    bits((8-ipuBit%8)%8);ipuCtrl|=0x8000;drain();return 0;
                }
                require(bits(1)); // consecutive macroblocks
                continue;
            }
            memcpy(scratch+dst,block,sizeof block);
            out[1]+=768;out[2]=0;out[0]&=~256u;dmaStat|=8;
            ++ipuBlocks;
            ipuCtrl=(ipuCtrl&~0x3f00u)|(pattern<<8);
            bdecBits.clear();
            break;
            }
            }catch(NeedInput&){
                std::copy(savedDC.begin(),savedDC.end(),ipuDC);
                pendingBdec=uint32_t(v);
            }
            return 0;
        }
        if(v<128){pendingBdec=0;bdecBits.clear();ipuBytes=0;ipuBit=unsigned(v);ipuWaiting=false;return 0;}
        if((v&~127ull)==0x40000000){
            require(!ipuWaiting);ipuWaiting=true;ipuSkip=unsigned(v&127);pumpIpu();return 0;
        }
        auto finishVdec=[&](unsigned length,unsigned data){
            ipuWord=(length<<16)|data;
            ipuSkip=128|length;ipuWaiting=true;pumpIpu();
            return 0;
        };
        if(v==0x30000000){
            // MPEG macroblock_address_increment. CORE handles escapes before VDEC.
            constexpr unsigned code[]={1,3,2,3,2,3,2,7,6,11,10,9,8,7,6,23,22,21,20,19,18,
                                       35,34,33,32,31,30,29,28,27,26,25,24};
            auto top=movieRegister(0x10002030,4,false);
            for(unsigned i=1;i<=33;++i){
                unsigned length=i==1?1:i<=3?3:i<=5?4:i<=7?5:i<=9?7:i<=15?8:i<=21?10:11;
                if(top>>(32-length)!=code[i-1])continue;
                return finishVdec(length,i);
            }
            throw std::runtime_error("invalid IPU macroblock increment");
        }
        if(v==0x38000000){
            // MPEG motion_code, absolute value followed by sign for nonzero vectors.
            constexpr unsigned code[]={1,1,1,1,3,5,4,3,11,10,9,17,16,15,14,13,12};
            constexpr unsigned len[]={1,2,3,4,6,7,7,7,9,9,9,10,10,10,10,10,10};
            auto top=movieRegister(0x10002030,4,false);
            for(unsigned i=0;i<17;++i)if(top>>(32-len[i])==code[i]){
                ipuSkip=len[i]+(i!=0);
                bool negative=i && (top>>(32-ipuSkip)&1);
                return finishVdec(ipuSkip,uint16_t(negative?-int(i):int(i)));
            }
            throw std::runtime_error("invalid IPU motion code");
        }
        if(v==0x34000000){
            // MPEG-2 tables B-2..4. Flags: quant, forward, backward, pattern, intra.
            struct Type { unsigned code,len,flags; };
            static constexpr Type intra[]={{1,1,1},{1,2,17}};
            static constexpr Type pred[]={{1,1,10},{1,2,2},{1,3,8},{3,5,1},{2,5,26},{1,5,18},{1,6,17}};
            static constexpr Type bi[]={{2,2,12},{3,2,14},{2,3,4},{3,3,6},{2,4,8},{3,4,10},
                                         {3,5,1},{2,5,30},{3,6,26},{2,6,22},{1,6,17}};
            unsigned type=(ipuCtrl>>24)&7;
            require(type>=1 && type<=3 && !ipuWaiting && ipuBit+6<=ipuBytes*8);
            std::span<const Type> codes=intra;
            if(type==2)codes=pred;
            if(type==3)codes=bi;
            unsigned prefix=0,len=0,flags=0;
            for(unsigned i=ipuBit;i<ipuBit+6 && !flags;++i){
                prefix=prefix*2+((ipuInput[i/8]>>(7-i%8))&1);++len;
                for(auto t:codes)if(t.len==len && t.code==prefix){flags=t.flags;break;}
            }
            require(flags);
            return finishVdec(len,flags);
        }
        if(v==0x50000000 || v==0x58000000 || v==0x60000000){
            unsigned bytes=v==0x60000000?32:64;
            unsigned offset=v==0x60000000?128:v==0x58000000?64:0;
            require(ipuBytes*8>=ipuBit+bytes*8);
            // SETIQ consumes 512 bits at the current bit pointer, including
            // matrices embedded in an MPEG sequence header.
            unsigned shift=ipuBit&7;
            auto src=ipuInput.data()+ipuBit/8;
            for(unsigned i=0;i<bytes;++i)
                ipuTables[offset+i]=uint8_t((src[i]<<shift)|(shift?src[i+1]>>(8-shift):0));
            if(bytes==64 && std::getenv("TT_TRACE_IQ")){
                static unsigned seen=0;
                if(seen++<10 || (bus.flips>=950 && bus.flips<=962)){
                    std::cerr<<"IPU SETIQ flip "<<bus.flips<<" bit "<<ipuBit<<" offset "<<offset;
                    for(unsigned i=0;i<16;++i)std::cerr<<" "<<unsigned(ipuTables[offset+i]);
                    std::cerr<<"\n";
                }
            }
            ipuBytes-=bytes;memmove(ipuInput.data(),ipuInput.data()+bytes,ipuBytes);
            return 0;
        }
    }
    if(n==4 && (a==0x1000f520 || a==0x1000f590)){
        if(write){
            require(a==0x1000f590);dmaEnable=uint32_t(v);
            if(!(dmaEnable&0x10000) && (ipuDma[1][0]&256))pumpIpu();
        }
        return dmaEnable;
    }
    if(n==4 && (a&~0x430u)==0x1000b000){
        auto& reg=ipuDma[(a>>10)&1][(a>>4)&3];
        if(!write)return reg;
        if((a&0x30) || !(v&256) || (dmaEnable&0x10000))return reg=uint32_t(v);
        if(a==0x1000b000 && ipuSent<ipuOutput.size()){
            reg=uint32_t(v);drain();return 0;
        }
        if(a==0x1000b400 && ((v&13)==1 || (v&12)==4)){
            reg=uint32_t(v);pumpIpu();return 0;
        }
    }
    if(a==0x10002030 && !write && (n==4 || n==8)){
        require(ipuBit+32<=ipuBytes*8);
        unsigned top=0;
        for(unsigned i=ipuBit;i<ipuBit+32;++i)top=(top<<1)|((ipuInput[i/8]>>(7-i%8))&1);
        return top;
    }
    if(a==0x10002000 && !write && (n==4 || n==8))
        return ipuWord|((n==8 && (ipuWaiting || pendingBdec))?1ull<<63:0);
    if(a==0x10002020 && n==4 && !write){
        // An incomplete FDEC has already fetched the last quadword into
        // the bitstream shifter. Expose FP, not IFC, so CORE refills DMA.
        if(ipuWaiting && ipuBytes<=32)return ipuBit|((ipuBytes/16)<<16);
        return ipuBit|((ipuBytes/16)<<8);
    }
    if(a==0x10002010 && n==4){
        if(write){
            if(v&0x40000000){pendingBdec=0;bdecBits.clear();ipuOutput.clear();ipuSent=0;ipuBytes=ipuBit=ipuWord=0;ipuWaiting=false;}
            ipuCtrl=(v&0x40000000)?0:uint32_t(v&0x3f730000);
        }
        return ipuCtrl|((ipuWaiting || pendingBdec)?0x80000000u:ipuBytes/16);
    }
    std::ostringstream error;
    error<<"IPU "<<(write?"write ":"read ")<<std::hex<<a<<" width "<<n<<" value "<<v<<" blocks "<<std::dec<<ipuBlocks<<std::hex<<" ctrl "<<ipuCtrl<<" out "<<ipuDma[0][0]<<" "<<ipuDma[0][1]<<" "<<ipuDma[0][2]<<" in "<<ipuBytes<<" "<<ipuBit<<" "<<ipuDma[1][2];
    throw std::runtime_error(error.str());
}

#pragma once
#include <cmath>
#include <bit>
#include <cstdint>
#include <optional>
#include "ee_product.hpp"
#include "ee_division.hpp"
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <unordered_set>
#ifndef _M_X64
#error x64 required
#endif
inline uint64_t sx(uint32_t v){ return uint64_t(int64_t(int32_t(v))); }
// EE comparisons order exponent 255 as finite, including 0x7fffffff
// (the initial closest-hit distance). Exponent zero compares as zero.
constexpr int32_t eeOrder(uint32_t bits){
    const auto magnitude=int32_t(bits&0x7fffffffu);
    if(magnitude<0x00800000)return 0;
    return bits>>31 ? -magnitude : magnitude;
}
// ADD.S and SUB.S: a finite EE result may carry into exponent 255.
// Keep the existing host path below that boundary. In the high range,
// align the two significands as integers so no IEEE infinity/NaN is formed.
inline uint32_t eeAdd(uint32_t x,uint32_t y){
    constexpr uint32_t magnitude=0x7fffffffu, sign=0x80000000u;
    if((x&magnitude)<0x7f000000u && (y&magnitude)<0x7f000000u)
        return std::bit_cast<uint32_t>(std::bit_cast<float>(x)+std::bit_cast<float>(y));
    if((x&magnitude)<(y&magnitude))std::swap(x,y);
    int exp=(x>>23)&255;
    const unsigned gap=exp-((y>>23)&255);
    if(gap>24)return x;
    const uint64_t a=uint64_t(0x800000u|(x&0x7fffffu))<<gap;
    const uint64_t b=0x800000u|(y&0x7fffffu);
    const uint64_t sum=((x^y)&sign)?a-b:a+b;
    if(!sum)return 0;
    const int shift=int(std::bit_width(sum))-24;
    exp+=shift-int(gap);
    if(exp>255)return (x&sign)|magnitude;
    const auto sig=shift<0?sum<<(-shift):sum>>shift;
    return (x&sign)|(uint32_t(exp)<<23)|(uint32_t(sig)&0x7fffffu);
}
// EE scalar arithmetic truncates significands toward zero. Keep the host
// rounding mode untouched so rasterization and timing code are unaffected.
inline uint32_t eeMultiply(uint32_t x,uint32_t y){
    uint32_t sign=(x^y)&0x80000000u;
    int ex=(x>>23)&255,ey=(y>>23)&255;
    if(!ex || !ey)return sign;
    const unsigned a=0x800000u|(x&0x7fffff),b=0x800000u|(y&0x7fffff);
    uint64_t product=uint64_t(a)*b;
    // A missing carry cannot change the retained significand outside this range.
    if((product&0x7fffff)<32768 && eeLostProductCarry(a,b,uint32_t(product)))product-=32768;
    int high=int(product>>47);
    int exp=ex+ey-127+high;
    if(exp<=0)return sign;
    if(exp>255)return sign|0x7fffffffu;
    return sign|(unsigned(exp)<<23)|(uint32_t(product>>(23+high))&0x7fffffu);
}
// EE DIV.S has signed zero, no subnormals and a finite exponent 255.
// Divide normalized significands to keep host NaNs out of extended values.
inline uint32_t eeDivide(uint32_t x,uint32_t y,uint32_t& control){
    const unsigned sign=(x^y)&0x80000000u;
    const int ex=(x>>23)&255,ey=(y>>23)&255;
    control&=~0x30000u;
    if(!ey){
        control|=ex?0x10020u:0x20040u;
        return sign|0x7fffffffu;
    }
    if(!ex)return sign;
    unsigned a=0x800000u|(x&0x7fffff),b=0x800000u|(y&0x7fffff);
    auto q=eeQuotient(a,b);
    int exp=126+ex-ey;
    if(q>=0x1000000u){q>>=1;++exp;}
    if(exp<=0)return sign;
    if(exp>255)return sign|0x7fffffffu;
    return sign|(unsigned(exp)<<23)|(q&0x7fffffu);
}
struct State {
    uint32_t fp[32]{},sa{},acc{},control{};
    uint64_t special[4]{};
    bool cond=false;
    uint64_t lo[32]{},hi[32]{};
    // PMULTH / PMADDH. Each LO/HI pair retains two signed halfword
    // products. Only even lanes are copied to the destination register.
    void multiplyHalf(unsigned dst,unsigned left,unsigned right,bool accumulate){
        const uint64_t a[]={lo[left],hi[left]},b[]={lo[right],hi[right]};
        uint64_t result[2]{};
        for(unsigned pair=0;pair<4;++pair){
            auto& acc=special[pair^1];
            uint64_t packed=0;
            for(unsigned lane=0;lane<2;++lane){
                unsigned shift=32*(pair&1)+16*lane;
                int32_t x=int16_t(a[pair/2]>>shift),y=int16_t(b[pair/2]>>shift);
                uint32_t v=uint32_t(x*y);
                if(accumulate)v+=uint32_t(acc>>(32*lane));
                packed|=uint64_t(v)<<(32*lane);
            }
            acc=packed;
            result[pair/2]|=uint64_t(uint32_t(packed))<<(32*(pair&1));
        }
        if(dst){lo[dst]=result[0];hi[dst]=result[1];}
    }
    uint32_t pc{},value{};
    uint32_t load(uint32_t addr) const {
        if(addr!=0x1043980) throw std::out_of_range("unexpected LW address");
        return value;
    }
};
inline void (*presentFrame)(const uint32_t*,unsigned)=nullptr;
inline uint64_t palScanoutField=0;
#include <vector>
#include "../graphics_bus.hpp"
#include "gs_download.hpp"
#include "../video.hpp"
#include <atomic>
#include <bit>
inline uint64_t leadingSignBits(uint64_t x){
    auto lane=[](uint32_t y){return std::countl_zero(y>>31?~y:y)-1;};
    return uint64_t(lane(x)) | (uint64_t(lane(x>>32))<<32);
}
#include <fstream>
#include <cstring>
#include <algorithm>
#include <source_location>
inline void require(bool ok, std::source_location loc=std::source_location::current()){
    if(!ok)throw std::runtime_error(std::string("PAL mismatch at ")+loc.file_name()+" line "+std::to_string(loc.line()));
}
struct Machine : State {
    inline static const bool traceTransfers=std::getenv("TT_TRACE_TRANSFERS")!=nullptr;
    static void traceIndirect(uint32_t source,uint32_t target){
        if(!traceTransfers)return;
        static thread_local std::unordered_set<uint64_t> seen;
        if(seen.insert((uint64_t(source)<<32)|target).second)
            std::fprintf(stderr,"PAL edge %08x %08x\n",source,target);
    }


    std::vector<uint8_t> ram = std::vector<uint8_t>(0x2000000,0xa5);
    unsigned wired=0,tlb[48][4]{};
    uint32_t palCp0[11]{};
    // One observed CP0.Random value at the next TLBWR. No instruction or
    // cycle clock is available here, so never synthesize or reuse a sample.
    std::optional<unsigned> palTlbRandomSample;
    void palTlbOperation(unsigned fn){
        if(fn==8){ // TLBP, match VPN2 and either a global entry or the ASID.
            palCp0[0]=0x80000000u;
            for(unsigned i=0;i<48;++i){
                const auto& t=tlb[i];
                const unsigned vpnMask=0xffffe000u & ~t[0];
                if(((t[1]^palCp0[10])&vpnMask)!=0)continue;
                if(!(t[2]&t[3]&1u) && ((t[1]^palCp0[10])&255))continue;
                palCp0[0]=i;break;
            }
            return;
        }
        unsigned i=palCp0[0]&63;
        if(fn==6){
            if(!palTlbRandomSample)throw std::runtime_error("PAL TLBWR missing CP0.Random sample");
            i=*palTlbRandomSample;
            palTlbRandomSample.reset();
            if(i<wired || i>=48)throw std::runtime_error("PAL TLBWR invalid CP0.Random sample");
        }else if(i>=48 || (fn!=1 && fn!=2))throw std::runtime_error("PAL TLB index or operation");
        constexpr unsigned fields[]={5,10,2,3};
        for(unsigned j=0;j<4;++j){
            if(fn==1)palCp0[fields[j]]=tlb[i][j];
            else tlb[i][j]=palCp0[fields[j]];
        }
    }
    unsigned timerReads=0,status=0x10001,errorPC=0;
    uint32_t epc{},cause{},badVAddr{},badPAddr{};
    // Guest-visible indexed D-cache metadata. The native RAM mapping has
    // no private dirty data lines: CPU and DMA share the same bytes.
    uint32_t tagLo{},indexedTags[64][2]{};
    void indexedCache(uint32_t address,unsigned op){
        auto& tag=indexedTags[(address>>6)&63][address&1];
        if(op==16){tagLo=tag;return;} // DXLTG
        require(op==20 || op==22); // DXWBIN / DXIN
        if(op==20)std::atomic_thread_fence(std::memory_order_seq_cst);
        tag=0;
    }
    // Only Session can route a trap to a registered guest vector. Direct
    // block tests and unregistered traps retain the generated diagnostic.
    struct BreakDelivery {};
    bool routeBreak=false;
    void breakFault(uint32_t at,bool delay){
        pc=at;
        if(!(status&2)){
            epc=delay?at-4:at;
            cause=(cause&0x7fffffffu)|(delay?0x80000000u:0);
        }
        cause=(cause&~0x7cu)|(9u<<2);
        status|=2;
        if(routeBreak && !(status&0x400004u))throw BreakDelivery{};
    }
    uint32_t count=0,mode=0,compare=0;
    bool sifArmed=false;
    uint32_t commandBuffer=0;
    PalVideo video;
    GraphicsBus bus;
    std::array<uint32_t,4> vf[32]{};
    std::array<float,4> vuAcc{};
    // VU0 macro mode broadcast. Snapshot Ft before writing an overlapping Fd.
    void vuProduct(unsigned fs,unsigned ft,unsigned component,unsigned dest,
                   unsigned mask,bool add,bool toAcc){
        auto value=[&](unsigned reg,unsigned lane){
            return reg?std::bit_cast<float>(vf[reg][lane]):float(lane==3);
        };
        float factor=value(ft,component);
        for(unsigned lane=0;lane<4;++lane){
            if(!(mask&(8u>>lane)))continue;
            float product=value(fs,lane)*factor;
            float result=add?vuAcc[lane]+product:product;
            if(toAcc)vuAcc[lane]=result;
            else if(dest)vf[dest][lane]=std::bit_cast<uint32_t>(result);
        }
    }
    uint32_t vi[32]{},perf[4]{};

    float real(unsigned i){return std::bit_cast<float>(fp[i]);}
    void putVector(uint32_t addr,const std::array<uint32_t,4>& v){
        require(!(addr&15));
        for(unsigned i=0;i<4;i++)store(addr+4*i,4,v[i]);
    }
    uint32_t vuReset=0,gifMode=0,dmaCtrl=0,dmaStat=0,dmaPriority=0;
    uint32_t busDir=0,vifDirection=0;
    uint32_t channel[3][9]{},vifError[2]{};
    uint32_t dmaEnable=0x1201,ipuDma[2][4]{},ipuCtrl=0;
    std::array<uint8_t,128> ipuInput{};
    std::array<uint8_t,160> ipuTables{};
    unsigned ipuBytes=0;
    unsigned ipuBit=0,ipuSkip=0,ipuWord=0;
    bool ipuWaiting=false;
    uint32_t pendingBdec=0;
    std::vector<uint8_t> bdecBits;
    int ipuDC[3]{};
    unsigned ipuBlocks=0;
    std::vector<uint8_t> ipuOutput;
    size_t ipuSent=0;
    void pumpIpu();
    static bool moviePort(uint32_t a){
        return (a>=0x10002000 && a<=0x10002030) || (a&~0x430u)==0x1000b000 ||
               a==0x10007010 || a==0x10007018 ||
               a==0x1000f520 || a==0x1000f590;
    }
    uint64_t movieRegister(uint32_t a,unsigned n,bool write,uint64_t v=0);
    unsigned csrWrites=0,csrReads=0;
    uint8_t scratch[0x4000]{};
    // Installed PAL kernel images. The destination ranges are disjoint and
    // short of a full page, so never alias an entire KSEG0 page into RAM.
    static constexpr bool palKernelWindow(uint32_t a,unsigned n){
        if(!(n==1 || n==2 || n==4 || n==8) || (a&(n-1)))return false;
        return (a>=0x80074000u && a<=0x800747a8u-n) ||
               (a>=0x80075000u && a<=0x80075330u-n) ||
               (a>=0x80076000u && a<=0x80076740u-n);
    }
    uint64_t read(uint32_t a,unsigned n){
        if(a>=0x11004000 && a<0x11005000){
            require(n && n<=8 && !(a%n) && a<=0x11005000-n);
            uint64_t value=0;
            std::memcpy(&value,bus.vu0Data.data()+(a&4095),n);
            return value;
        }
        if(a>=0x10002000 && moviePort(a))return movieRegister(a,n,false);
        if(a>=0x20000000 && a<0x22000000)a-=0x20000000;
        if(a>=0x80074000u && palKernelWindow(a,n))a-=0x80000000u;
        if(a==0x12001000 && n==8){

            ++csrReads;return video.csr()|(bus.finishPending?2ull:0ull);
        }
        if(n==4 && a>=0x10008000 && a<=0x1000a080 && (a&4095)<=128 && !(a&15))return channel[(a-0x10008000)>>12][(a&4095)>>4];
        // Synchronous VIF1 and GIF have no queued work between DMA calls.
        if(n==4 && a==0x10003800)return bus.vif0IRQ?0xc00:0;
        if(n==4 && a==0x10003c00)return vifDirection|(bus.vif1IRQ?0xc00:0);
        if(a==0x12001040 && n==8)return busDir;
        if(n==4 && a==0x10003c80)return bus.vif1IRQ;
        if(n==4 && a==0x10003020)return 0;
        if(a==0x1000c000 && n==4)return sifArmed?256:0; // SIF0 receive channel
        if(a==0x1000e010 && n==4)return dmaStat;
        if(a==0x1000e020 && n==4)return dmaPriority;
        if((a==0x10001000 || a==0xb0001000) && n==4)return count;
        if((a==0x10001010 || a==0xb0001010) && n==4)return mode;
        if((a==0x10001020 || a==0xb0001020) && n==4)return compare;
        if(a==0x10001810 && n==4){++timerReads;return 0;} // Test: timer 3 inactive
        if(a>=0x70000000 && a<0x70004000){
            require(n<=8 && a%n==0);
            uint64_t tmp=0;std::memcpy(&tmp,scratch+(a-0x70000000),n);return tmp;
        }
        require(n && n<=8 && a%n==0 && a<=ram.size()-n);
        uint64_t v=0;
        std::memcpy(&v,&ram[a],n);
        return v;
    }
    void merge(uint32_t a,uint64_t& r,unsigned op){
        const bool left=op==26 || op==44 || op==34 || op==42;
        const unsigned width=(op==26 || op==27 || op==44 || op==45)?8:4;
        const unsigned offset=a&(width-1);
        const unsigned n=left?offset+1:width-offset;
        auto* bytes=reinterpret_cast<uint8_t*>(&r)+(left?width-n:0);
        unsigned start=left?a-offset:a;
        if(start>=0x20000000 && start<0x22000000)start-=0x20000000;
        // Check the whole aligned word, even when only three or five
        // bytes are transferred. Keep gaps between installed images unmapped.
        if(start>=0x80074000u && palKernelWindow(a-offset,width))start-=0x80000000u;
        uint8_t* mem=nullptr;
        if(start<=ram.size()-n)mem=ram.data()+start;
        else if(start>=0x70000000 && start<=0x70004000-n)mem=scratch+(start-0x70000000);
        else if(start>=0x11004000 && start<=0x11005000-n)mem=bus.vu0Data.data()+(start-0x11004000);
        require(mem!=nullptr);
        if(op<40){
            std::memcpy(bytes,mem,n);
            if(width==4)r=sx(uint32_t(r));
        }else std::memcpy(mem,bytes,n);
    }
    void store(uint32_t a,unsigned n,uint64_t v){
        if(a>=0x11004000 && a<0x11005000){
            require(n && n<=16 && !(a%n) && a<=0x11005000-n);
            auto* dst=bus.vu0Data.data()+(a&4095);
            if(n==16){require(!v);std::memset(dst,0,n);}
            else std::memcpy(dst,&v,n);
            return;
        }
        if(a>=0x10002000 && moviePort(a)){movieRegister(a,n,true,v);return;}
        if(a>=0x20000000 && a<0x22000000)a-=0x20000000;
        if(a==0x12001000 && n==8){
            if(v&0x202)bus.finishPending=false;
            ++csrWrites;video.write(v);return;
        }
        if(n==8 && a>=0x12000000 && a<=0x120000e0 && !(a&15)){
            bus.display[(a>>4)&15]=v;
            if(a==0x12000090){
                unsigned page=v&511;
                require(page==0 || page==160);
                if(bus.flips<125)require(page==160*(bus.flips%2));
                if(bus.flips==125)require(page==0);
                auto first=bus.rgb.begin()+page/160*640*512;
                if(bus.flips<=13){
                    uint64_t sum=0;
                    for(auto it=first;it!=first+640*512;++it)sum+=*it&255;
                    if(bus.flips<13)require(bus.flips?sum>bus.light:sum==0);
                    else require(sum==bus.light);
                    bus.light=sum;
                }
                if(bus.flips>=126 && bus.flips<136){
                    auto visible=std::count_if(first,first+640*512,[](uint32_t p){return (p&0xffffff)!=0;});
                    std::cerr<<"CORE scanout "<<bus.flips+1<<" page "<<page<<" nonblack "<<visible<<"\n";
                }
                bus.recordFrame(3);
                ++bus.flips;
                if(presentFrame){
                    palScanoutField=video.fields;
                    // PAL interlaced frame mode scans the same 256 source lines
                    // in both fields. Keep GS memory intact for subsequent draws.
                    if(video.interlaced && video.frameMode && (bus.display[2]&3)==3 &&
                       ((bus.display[10]>>44)&2047)==511 && (bus.gs[0x40]>>48&2047)==255){
                        static std::vector<uint32_t> frame(640*512);
                        for(unsigned row=0;row<512;++row)
                            std::copy_n(first+640*(row/2),640,frame.begin()+640*row);
                        presentFrame(frame.data(),bus.flips);
                    }else{
                        static std::vector<uint32_t> scanout16;
                        presentFrame(bus.scanoutPixels(scanout16),bus.flips);
                    }
                }
            }
            return;
        }
        if(a==0x12001010 && n==8){video.mask=v;return;}
        if(a==0x12001040 && n==8){busDir=v&1;return;}
        if(a==0x10003c00 && n==4){vifDirection=v&0x800000;return;}
        if(n==4 && a>=0x10008000 && a<=0x1000a080 && (a&4095)<=128 && !(a&15)){
            unsigned ch=(a-0x10008000)>>12,reg=(a&4095)>>4;
            channel[ch][reg]=v;
            if(!reg && (v&256)){
                require(dmaCtrl&1);
                if(ch==1 && !(v&1)){
                    require(busDir && vifDirection);
                    if(std::getenv("TT_TRACE_DOWNLOAD"))
                        std::cerr<<"GS readback "<<std::hex<<bus.gs[0x50]<<" "<<bus.gs[0x51]<<" "
                            <<bus.gs[0x52]<<" "<<bus.gs[0x53]<<" MADR "<<channel[ch][1]<<" QWC "<<channel[ch][2]<<std::dec<<"\n";
                    downloadGs32(bus,channel[ch],ram,scratch);
                }else bus.transfer(ch,channel[ch],ram,scratch);
                if((ch==1 && bus.vif1IRQ) || (!ch && bus.vif0IRQ))return;
                dmaStat|=1u<<ch;
                // Synchronous completion of the known upload helper.
                if(ch<3 && scratch[0x206d+12*ch]==1)scratch[0x206d+12*ch]=0;
            }
            return;
        }
        if(n==4)switch(a){
            case 0x10003c10:
                if(v==8){
                    bus.resumeVif1();
                    if(!bus.vif1IRQ){
                        channel[1][2]=0;channel[1][0]&=~256u;
                        dmaStat|=2;
                        if(scratch[0x2079]==1)scratch[0x2079]=0;
                    }
                    return;
                }
                require(v==1);bus.vif1IRQ=0;bus.vif1Tail.clear();vifError[1]=0;return;
            case 0x10003810:
                if(v==8){
                    require(bus.vif0IRQ!=0);
                    auto tail=std::move(bus.vif0Tail);
                    bus.vif0IRQ=0;bus.vif(0,tail);
                    if(!bus.vif0IRQ){
                        channel[0][2]=0;channel[0][0]&=~256u;dmaStat|=1;
                    }
                    return;
                }
                require(v==1);bus.vif0IRQ=0;bus.vif0Tail.clear();vifError[0]=0;return;
            case 0x10003820:case 0x10003c20: vifError[(a>>10)&1]=v;return;
            case 0x10003000:require(v==1);gifMode=0;return;
            case 0x10003010:gifMode=v;return;
            case 0x1000e000:dmaCtrl=v;return;
            case 0x1000e010:dmaStat=(dmaStat&~(v&65535))^(v&0xffff0000);return;
            case 0x1000e020:dmaPriority=v;return;
        }
        if((a==0x10001000 || a==0xb0001000) && n==4){count=v&65535;return;}
        if((a==0x10001010 || a==0xb0001010) && n==4){mode=(mode&0xc00&~v)|(v&0x3ff);return;}
        if((a==0x10001020 || a==0xb0001020) && n==4){compare=v&65535;return;}
        if(a>=0x80074000u && palKernelWindow(a,n))a-=0x80000000u;
        if(a>=0x70000000 && a<0x70004000){
            require(n<=8 && a%n==0);
            std::memcpy(scratch+(a-0x70000000),&v,n);return;
        }
        require(n && (n<=8 || n==16) && a%n==0 && a<=ram.size()-n);
        if(n==16) std::memset(&ram[a],0,16);
        else std::memcpy(&ram[a],&v,n);
    }
};
#include "vu_skin.hpp"

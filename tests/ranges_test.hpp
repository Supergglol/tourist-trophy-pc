#include <vector>
#include "../src/graphics_bus.hpp"
#include "../src/video.hpp"
#include <atomic>
#include <bit>
uint64_t leadingSignBits(uint64_t x){
    auto lane=[](uint32_t y){return std::countl_zero(y>>31?~y:y)-1;};
    return uint64_t(lane(x)) | (uint64_t(lane(x>>32))<<32);
}
#include <fstream>
#include <cstring>
#include <algorithm>
void require(bool ok){if(!ok) throw std::runtime_error("PAL range mismatch");}
struct Machine : State {
    uint32_t fp[32]{},sa{},acc{},control{};
    uint64_t special[4]{};
    std::vector<uint8_t> ram = std::vector<uint8_t>(0x2000000,0xa5);
    unsigned timerReads=0,status=0x10001,errorPC=0;
    uint32_t count=0,mode=0,compare=0;
    PalVideo video;
    GraphicsBus bus;
    std::array<uint32_t,4> vf[32]{};
    uint32_t vi[32]{},perf[4]{};
    bool cond=false;
    float real(unsigned i){return std::bit_cast<float>(fp[i]);}
    void putVector(uint32_t addr,const std::array<uint32_t,4>& v){
        require(!(addr&15));
        for(unsigned i=0;i<4;i++)store(addr+4*i,4,v[i]);
    }
    uint32_t vuReset=0,gifMode=0,dmaCtrl=0,dmaStat=0,dmaPriority=0;
    uint32_t channel[3][9]{},vifError[2]{};
    unsigned csrWrites=0,csrReads=0;
    uint8_t scratch[0x4000]{};
    uint64_t read(uint32_t a,unsigned n){
        if(a>=0x80075000 && a<0x80075330 && n==4)a-=0x80000000;
        if(a>=0x80076000 && a<0x80076740 && n==4)a-=0x80000000;
        if(a==0x12001000 && n==8){

            ++csrReads;return video.csr();
        }
        if(n==4 && a>=0x10008000 && a<=0x1000a080 && (a&4095)<=128 && !(a&15))return channel[(a-0x10008000)>>12][(a&4095)>>4];
        if(a==0x1000e010 && n==4)return dmaStat;
        if(a==0x1000e020 && n==4)return dmaPriority;
        if(a==0x10001010 && n==4)return mode;
        if(a==0x10001810 && n==4){++timerReads;return 0;} // Test: timer 3 inactive
        if(a>=0x70000000 && a<0x70004000){
            require(n<=8 && a%n==0);
            uint64_t tmp=0;std::memcpy(&tmp,scratch+(a-0x70000000),n);return tmp;
        }
        require(n<=8 && a%n==0 && a<=ram.size()-n);
        uint64_t v=0;
        std::memcpy(&v,&ram[a],n);
        return v;
    }
    void merge(uint32_t a,uint64_t& r,unsigned op){
        bool left=op==26 || op==44;
        unsigned n=left?(a&7)+1:8-(a&7);
        auto* bytes=reinterpret_cast<unsigned char*>(&r)+(left?8-n:0);
        auto start=left?a&~7u:a;
        require(start<=ram.size()-n);
        if(op<44)std::memcpy(bytes,&ram[start],n);
        else std::memcpy(&ram[start],bytes,n);
    }
    void store(uint32_t a,unsigned n,uint64_t v){
        if(a==0x12001000 && n==8){
            ++csrWrites;video.write(v);return;
        }
        if(a==0x12001010 && n==8){video.mask=v;return;}
        if(n==4 && a>=0x10008000 && a<=0x1000a080 && (a&4095)<=128 && !(a&15)){
            unsigned ch=(a-0x10008000)>>12,reg=(a&4095)>>4;
            channel[ch][reg]=v;
            if(!reg && (v&256)){
                require(dmaCtrl&1);
                bus.transfer(ch,channel[ch],ram,scratch);
                dmaStat|=1u<<ch;
                // Synchronous completion of the known upload helper.
                if(ch<2 && scratch[0x206d+12*ch]==1)scratch[0x206d+12*ch]=0;
            }
            return;
        }
        if(n==4)switch(a){
            case 0x10003810:case 0x10003c10: require(v==1);vifError[(a>>10)&1]=0;return;
            case 0x10003820:case 0x10003c20: vifError[(a>>10)&1]=v;return;
            case 0x10003000:require(v==1);gifMode=0;return;
            case 0x10003010:gifMode=v;return;
            case 0x1000e000:dmaCtrl=v;return;
            case 0x1000e010:dmaStat=(dmaStat&~(v&65535))^(v&0xffff0000);return;
            case 0x1000e020:dmaPriority=v;return;
        }
        if(a==0xb0001000 && n==4){count=v&65535;return;}
        if(a==0xb0001010 && n==4){mode=v&0x3ff;return;}
        if(a==0xb0001020 && n==4){compare=v&65535;return;}
        if(a>=0x80075000 && a<0x80075330 && n==4)a-=0x80000000;
        if(a>=0x80076000 && a<0x80076740 && n==4)a-=0x80000000;
        if(a>=0x70000000 && a<0x70004000){
            require(n<=8 && a%n==0);
            std::memcpy(scratch+(a-0x70000000),&v,n);return;
        }
        require(a%n==0 && a<=ram.size()-n);
        if(n==16) std::memset(&ram[a],0,16);
        else std::memcpy(&ram[a],&v,n);
    }
};
#include "blocks.inc"
#ifdef CORE_PASS
#include "core.inc"
#endif
#include "flow.hpp"
void testRanges(){
    testFlow();
    Machine s;
    std::ifstream elf("SCES_533.72",std::ios::binary);
    elf.seekg(0x30680);
    require(bool(elf.read(reinterpret_cast<char*>(&s.ram[0x102f680]),0x14224)));
    auto left=s.ram[0x10438ff];
    run_100011c(s);
    require(s.pc==0x10001c8 && s.lo[3]==60 && s.lo[4]==0x104b8f0 &&
        s.lo[5]==0x1ff8000 && s.lo[6]==0x8000 && s.lo[7]==0x1043980 &&
        s.lo[8]==0x1000228 && s.lo[28]==s.lo[4]);
    require(s.ram[0x10438ff]==left && s.ram[0x10563ec]==0xa5 &&
        std::all_of(s.ram.begin()+0x1043900,s.ram.begin()+0x10563ec,[](auto b){return !b;}));
    // Inject a test stack address instead of implementing kernel syscall 60.
    s.lo[2]=0x1ff7000;
    run_10001cc(s);
    require(s.pc==0x10001e4 && s.lo[3]==61 && s.lo[29]==0x1ff7000 &&
        s.lo[4]==0x10563ec && s.lo[5]==UINT64_MAX);
    run_100032c(s);
    require(s.pc==0x1016410 && s.lo[31]==0x1000360);
    for(auto offset:{4,16,28,40}) require(s.read(s.lo[29]+offset,4)==0x103ef78);
    std::ifstream core("CORE.TT",std::ios::binary);
    uint64_t expected=0;
    require(bool(core.read(reinterpret_cast<char*>(&expected),8)));
    core.seekg(0);
    require(bool(core.read(reinterpret_cast<char*>(&s.ram[0x1049c40]),64)));
    s.lo[4]=0x1049c40;
    run_1005848(s);
    require(s.lo[16]==expected && s.pc==0x1005668 && s.lo[31]==0x10058c0);
    auto dst=s.lo[4];
    require(dst==0x1ff6f80);
    run_1005668(s);
    require(s.pc==0x10058c0 && s.lo[5]==16);
    for(unsigned i=0;i<16;i++) require(s.ram[dst+i]==(s.ram[0x103f7d0+i]^0x55));
    require(s.ram[dst+16]==0xa5);
    std::cout<<"Five PAL ranges passed: startup, syscall boundaries, name table and CORE prefix\n";
}

#include <cstdint>
#include <iostream>
#ifndef _M_X64
#error x64 required
#endif
uint64_t sx(uint32_t v){ return uint64_t(int64_t(int32_t(v))); }
struct State {
    uint64_t lo[32]{},hi[32]{};
    uint32_t pc{},value{};
    uint32_t load(uint32_t addr) const {
        if(addr!=0x1043980) throw std::out_of_range("unexpected LW address");
        return value;
    }
};
#include "ranges_test.hpp"
int main(int argc,char** argv){
    if(argc==2 && !std::strcmp(argv[1],"--stream")){
        testFlow(true);
        return 0;
    }
    testRanges();
    for(uint32_t x:{0u,1u,0x7fffffffu,0x80000000u,0xffffffffu}){
        State s;
        s.value=x;
        s.hi[2]=123;
        s.lo[31]=0x12345678;
        block_1000230(s);
        uint64_t expected=x;
        if(x>=0x80000000u) expected|=0xffffffff00000000ull;
        if(s.lo[2]!=expected || s.pc!=0x12345678 || s.hi[2]!=123) return 1;
        s.lo[31]=0x4000;
        block_1000240(s);
        if(s.lo[2]!=0x1043984 || s.pc!=0x4000 || s.hi[2]!=123) return 2;
    }
    std::cout<<"Two blocks passed, five input pairs\n";
}

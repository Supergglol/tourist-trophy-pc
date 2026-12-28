#include "../src/runtime/machine.hpp"
extern "C" void block_1000230(State&);
extern "C" void block_1000240(State&);
void run_100011c(Machine&);
void run_10001cc(Machine&);
void run_100032c(Machine&);
void run_1005848(Machine&);
void run_1005668(Machine&);
bool executeBlock(Machine&);
#ifdef CORE_PASS
bool executeCore(Machine&);
bool executePaths(Machine&);
#endif
#include "flow.hpp"
void testRanges(){
    {
        State v;
        v.lo[1]=0x0004fffd0002ffffull;v.hi[1]=0x0008000700060005ull;
        v.lo[2]=v.hi[2]=0x0002000200020002ull;
        v.multiplyHalf(1,1,2,false);
        require(v.lo[1]==0xfffffffafffffffeull && v.hi[1]==0x0000000e0000000aull);
        require(v.special[1]==0x00000004fffffffeull && v.special[2]==0x000000100000000eull);
        v.multiplyHalf(0,2,2,true);
        require(!v.lo[0] && !v.hi[0] && v.special[1]==0x0000000800000002ull);
        v.multiplyHalf(3,2,2,true);
        require(v.lo[3]==0x0000000200000006ull && v.hi[3]==0x0000001600000012ull);
    }
    {
        uint32_t flags=0;
        require(eeDivide(0x3f800000,0x40000000,flags)==0x3f000000);
        require(eeDivide(0x3f800000,0x40400000,flags)==0x3eaaaaab);
        require(eeDivide(0x3f800000,0x3fffffff,flags)==0x3f000001);
        require(eeMultiply(0x3fc00000,0x3f800001)==0x3fc00001);
        require(eeMultiply(0xbfc00000,0x3f800001)==0xbfc00001);
        require(eeMultiply(0x7fffffff,0x40000000)==0x7fffffff);
        require(eeMultiply(0x80800000,0x3f000000)==0x80000000);
        require(eeDivide(0x80800000,0x40000000,flags)==0x80000000);
        require(eeDivide(0x7f800000,0x40000000,flags)==0x7f000000);
        require(eeDivide(0xff800000,0x3f000000,flags)==0xffffffff);
        require(eeDivide(0x3f800000,0x80000001,flags)==0xffffffff && flags==0x10020);
        require(eeDivide(0,0,flags)==0x7fffffff && flags==0x20060);
    }
    testFlow();
    Machine s;
    // Multiply by an identity matrix with Ft and Fd aliased.
    for(unsigned i=0;i<4;i++){
        s.vf[i+28][i]=0x3f800000;
        s.vf[1][i]=std::bit_cast<uint32_t>(float(i+2));
    }
    const auto source=s.vf[1];
    for(unsigned i=0;i<4;i++)s.vuProduct(i+28,1,i,1,15,i!=0,i!=3);
    require(s.vf[1]==source);
    s.vuProduct(1,0,3,2,8,false,false);
    require(s.vf[2][0]==source[0] && !s.vf[2][1]);
    for(auto& reg:s.vf)reg={};
    s.vuAcc={};
    PalFile elf("SCES_533.72",std::ios::binary);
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
    PalFile core("CORE.TT",std::ios::binary);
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

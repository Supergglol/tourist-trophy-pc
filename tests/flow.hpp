#pragma once
#include <fcntl.h>
#include <io.h>
#include <cstdio>
// Narrow PAL compatibility services. Unrecognized PCs stop the trace.
struct Session {
    uint32_t heapStart=0,heapEnd=0;
    unsigned semas=0,steps=0;
    bool advance(Machine& s){
        require(++steps<200000);
        #ifdef CORE_PASS
        if(executeCore(s))return true;
#endif
        if(executeBlock(s))return true;
        auto& r=s.lo;
        switch(s.pc){
        case 0x1001c8: case 0x10001c8: // Initial thread, no command-line arguments.
            require(r[3]==60 && r[5]+r[6]==s.ram.size());
            s.store(r[7],4,0);
            s.store(r[7]+4,4,0);
            r[2]=r[5]+r[6]-0x100;
            break;
        case 0x1001e4: case 0x10001e4:
            require(r[3]==61 && r[5]==UINT64_MAX);
            heapStart=r[4]; heapEnd=0x1ff8000;
            break;
        case 0x4fdf64: case 0x1020da4:
            require(r[3]==64 && s.read(r[4]+4,4)==1 && s.read(r[4]+8,4)==1);
            r[2]=++semas;
            break;
        case 0x10204b0: case 0x10202fc: {
            auto dst=r[4],src=r[5],n=r[6];
            require(n<=s.ram.size() && dst<=s.ram.size()-n);
            if(s.pc==0x10204b0)std::memset(&s.ram.at(dst),int(src&255),n);
            else {
                require(src<=s.ram.size()-n);
                std::memmove(&s.ram.at(dst),&s.ram.at(src),n);
            }
            r[2]=dst;s.pc=r[31];return true;
        }
        default:return false;
        }
        s.pc+=4;
        return true;
    }
    void run(Machine& s){
        while(advance(s)){}
        std::cerr<<"stopped at "<<std::hex<<s.pc<<std::dec<<" after "<<steps-1<<" transitions\n";
    }
};
void loadSegments(Machine& s){
    std::ifstream elf("SCES_533.72",std::ios::binary);
    for(unsigned p:{0x54u,0x74u}){
        uint32_t h[8];
        elf.seekg(p);
        require(bool(elf.read(reinterpret_cast<char*>(h),sizeof h)));
        require(h[0]==1 && h[4]<=h[5] && uint64_t(h[2])+h[5]<=s.ram.size());
        elf.seekg(h[1]);
        require(bool(elf.read(reinterpret_cast<char*>(&s.ram[h[2]]),h[4])));
        std::fill_n(s.ram.begin()+h[2]+h[4],h[5]-h[4],0);
    }
}
void testFlow(bool stream=false){
    Machine boot;
    loadSegments(boot);
    boot.pc=0x1000008;
    Session startup;
    startup.run(boot);
    require(boot.pc==0x102a104 && boot.lo[3]==116 && startup.semas==2);
    require(boot.read(0x1036e60,4)==1 && boot.read(0x1036e64,4)==2);
    require(startup.heapStart==0x10563ec && startup.heapEnd>startup.heapStart);

    Machine core;
    loadSegments(core);
    std::ifstream input("CORE.TT",std::ios::binary);
    require(bool(input.read(reinterpret_cast<char*>(&core.ram[0x1049c40]),64)));
    core.lo[4]=0x1049c40;
    core.lo[5]=64;
    core.lo[29]=0x1ff7000;
    core.lo[31]=0x1005580;
    core.pc=0x1005848;
    Session prefix;
    prefix.run(core);
    require(core.pc==0x1005580 && core.lo[29]==0x1ff7000);
    require(core.lo[2]==core.read(0x1ff6fd0,2));
    std::cerr<<"Header return (u16): "<<core.lo[2]<<"\n";

    constexpr unsigned size=1855359,source=0x200000,dest=0x500000,desc=0x180000;
    input.seekg(0);
    require(bool(input.read(reinterpret_cast<char*>(&core.ram[source]),size)));
    core.store(desc,4,source);
    core.store(desc+4,4,size);
    core.lo[4]=desc;
    core.lo[31]=0x1004384;
    core.pc=0x10056a0;
    Session checksum;
    checksum.run(core);
    require(core.pc==0x1004384 && core.lo[2]==1);
    core.lo[4]=desc;
    core.lo[5]=dest;
    core.lo[6]=size;
    core.lo[31]=0x10043b4;
    core.pc=0x1005728;
    Session payload;
    payload.run(core);
    require(core.pc==0x10043b4 && core.lo[29]==0x1ff7000);
    require(core.read(dest,2)==257 && core.ram[dest+size-12]==0xa5);
    if(stream){
        _setmode(_fileno(stdout),_O_BINARY);
        require(std::fwrite(&core.ram[dest],1,size-12,stdout)==size-12);
    }
}

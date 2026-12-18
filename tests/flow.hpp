#pragma once
#include <fcntl.h>
#include <io.h>
#include <cstdio>
// Narrow PAL compatibility services. Unrecognized PCs stop the trace.
struct Session {
    uint32_t heapStart=0,heapEnd=0;
    // Test KSEG0 table backed by local RAM, not a console BIOS address.
    static constexpr uint32_t table=0x80010000;
    static constexpr unsigned temp=0x500000,output=0x800000;
    uint32_t compressed=0,bytes=0;
    uint32_t handler=0;
    bool enabled=false;
    unsigned copies=0,flushes=0;
    unsigned installed=0;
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
        case 0x4fdc54: case 0x1020a94:
            require(r[3]==16 && r[4]==11 && r[5] && !r[6] && !handler);
            handler=r[5];r[2]=1;break;
        case 0x4fdca4: case 0x1020ae4:
            require(r[3]==20 && handler && r[4]==11 && !enabled);
            enabled=true;r[2]=1;break;
        case 0x5077a4: case 0x102a5e4:
            require(r[3]==91 && s.read((table&0x1fffffff)+4*91,4)==0x80076000);
            require(!std::memcmp(&s.ram[0x76000],&s.ram[0x1037630],0x68));
            s.pc=0x80076000;return true;
        case 0x50774c: case 0x102a58c:
            require(r[3]==116 && r[4]<=300);
            s.store((table&0x1fffffff)+4*r[4],4,r[5]);
            ++installed;break;
        case 0x50775c: case 0x102a59c:
            require(r[3]==90 && installed==3);
            require((r[4]==sx(0x80076000) && r[6]==0x740) || (r[4]==0x82000 && r[6]==40));
            ++copies;
            s.pc=s.read((table&0x1fffffff)+4*90,4);
            return true;
        case 0x4fe1e4: case 0x1021024:
            require(r[3]==100 && r[4]==flushes*2 && flushes<2);
            std::atomic_thread_fence(std::memory_order_seq_cst);
            ++flushes;break;
        case 0x5072c4: case 0x102a104: {
            require(r[3]==116 && (r[4]==131 || r[4]==90));
            require((r[5]&3)==0 && r[5]<s.ram.size());
            s.store((table&0x1fffffff)+4*r[4],4,r[5]);
            ++installed;
            break;
        }
        case 0x50717c: case 0x1029fbc: {
            require(r[3]==131 && installed==2);
            uint32_t begin=r[4],end=r[5];
            require(begin==0x80000000 && end==0x80080000);
            r[2]=0;
            for(unsigned n:{90u,131u}){
                uint32_t ptr=table+4*n;
                if(ptr>=begin && ptr<end && s.read(ptr&0x1fffffff,4)==r[6]){
                    r[2]=sx(ptr);
                    break;
                }
            }
            break;
        }
        // Scoped allocator and stream adapters for the one PAL loader invocation.
        case 0x100a5a0:
            require(r[4]==1855347);
            r[2]=temp;s.pc=r[31];return true;
        case 0x1001000:
            require(r[5]==5370984 && !s.read(r[4],4));
            s.store(r[4],4,output);
            s.store(r[4]+4,4,r[5]);
            s.pc=r[31];return true;
        case 0x100bf60:
            compressed=bytes=0;s.pc=r[31];return true;
        case 0x100be90:
            require(r[5]==temp+6 && r[6]==1855341);
            compressed=r[5];bytes=r[6];s.pc=r[31];return true;
        case 0x100c020:
            require(r[5]==2 && bytes);
            compressed=bytes=0;s.pc=r[31];return true;
        case 0x1000e58:
            require(s.read(r[4],4)==temp && r[5]==2);
            s.store(r[4],4,0);s.pc=r[31];return true;
        case 0x4f9da0: case 0x10204b0: case 0x10202fc: {
            auto dst=r[4],src=r[5],n=r[6];
            require(n<=s.ram.size() && dst<=s.ram.size()-n);
            if(s.pc!=0x10202fc)std::memset(&s.ram.at(dst),int(src&255),n);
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
    require(boot.pc==0x1021b78 && startup.enabled && boot.mode==0x382 && boot.compare==65535 && startup.installed==10 && startup.semas==2);
    require(boot.timerReads==1 && startup.flushes==2 && startup.copies==2);
    require(!std::memcmp(&boot.ram[0x76000],&boot.ram[0x1037630],0x740));
    require(boot.read(0x1036e48,4)==Session::table);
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
    constexpr unsigned obj=desc+0x100;
    core.store(obj,4,desc);
    core.store(obj+4,4,0);
    core.store(obj+8,4,0);
    core.lo[4]=obj;
    core.lo[31]=0;
    core.pc=0x1004338;
    Session payload;
    payload.run(core);
    require(core.pc==0x100cc88 && payload.compressed==dest+6);
    require(core.read(dest,2)==257 && core.ram[dest+size-12]==0xa5);
    require(core.read(obj+4,4)==Session::output && core.read(obj+8,4)==5370984);
    if(!stream){
        core.ram[source+64]^=1;
        core.lo[4]=desc;
        core.lo[31]=0;
        core.pc=0x10056a0;
        Session damaged;
        damaged.run(core);
        require(core.pc==0 && core.lo[2]==0);
        return;
    }
    _setmode(_fileno(stdout),_O_BINARY);
    require(std::fwrite(&core.ram[dest],1,size-12,stdout)==size-12);
    require(std::fflush(stdout)==0);
#ifdef CORE_PASS
    _setmode(_fileno(stdin),_O_BINARY);
    constexpr unsigned out=Session::output;
    require(bool(std::cin.read((char*)&core.ram[out],5370984)));
    // Host DeflateStream has completed the pending decompression call.
    core.pc=core.lo[31];
    payload.run(core);
    require(core.pc==0 && core.lo[29]==0x1ff7000);
    require(core.read(obj+16,4)==128 && core.read(obj+24,4)==128);
    auto image=core.read(obj+28,4);
    require(image==out+260 && core.read(obj+32,4)==5370984-260);
    // Explicit host segment loader. The original transfer is not yet translated.
    auto entry=core.read(image+4,4);
    require(entry==0x100008);
    auto segment=image+40;
    for(auto base:{0x100000u,0x57c600u}){
        auto len=core.read(segment+4,4);
        require(core.read(segment,4)==base && len==(base==0x100000?0x47c5b0:0xa2d7c));
        std::memcpy(&core.ram[base],&core.ram[segment+8],len);
        segment+=8+len;
    }
    require(segment==out+5370984);
    core.pc=entry;
    Session game;
    game.run(core);
    require(core.pc==0x4fed38 && game.enabled && core.mode==0x382 && core.compare==65535 && game.installed==10 && game.semas==2);
    require(core.timerReads==1 && game.flushes==2 && game.copies==2);
    require(!std::memcmp(&core.ram[0x76000],&core.ram[0x5a72d8],0x740));
    require(core.read(0x5a6af0,4)==Session::table);
    require(core.read(0x5a6b08,4)==1 && core.read(0x5a6b0c,4)==2);
    require(game.heapStart==0x7aa7fc && core.lo[28]==0x627370);
#endif
}

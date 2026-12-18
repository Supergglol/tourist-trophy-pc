#pragma once
#include <chrono>
#include <fcntl.h>
#include <io.h>
#include <cstdio>
// Narrow PAL compatibility services. Unrecognized PCs stop the trace.
struct Session {
    uint32_t arena=0x1100000;
    uint32_t heapStart=0,heapEnd=0;
    // Test KSEG0 table backed by local RAM, not a console BIOS address.
    static constexpr uint32_t table=0x80010000;
    static constexpr unsigned temp=0x500000,output=0x800000;
    uint32_t compressed=0,bytes=0;
    uint32_t threadEntry=0,stack=0,gp=0,arg=0;
    bool held=false;
    bool started=false,waiting=false;
    unsigned intcMask=0;
    bool dmaLock[3]{};
    uint32_t handler=0;
    bool enabled=false;
    unsigned copies=0,flushes=0;
    unsigned dates=0;
    uint32_t osd=0;
    uint32_t dmaHandlers[3]{};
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
            require(r[3]==64 && semas<7);
            require(s.read(r[4]+4,4)==(semas==2?255:1) && s.read(r[4]+8,4)==(semas==2?0:1));
            r[2]=++semas;
            break;
        case 0x4fe014: case 0x1020e54:
            require(r[3]==75);s.store(r[4],4,osd);break;
        case 0x4fe004: case 0x1020e44:
            require(r[3]==74);osd=s.read(r[4],4);break;
        case 0x4fdd64: case 0x1020ba4:
            require(r[3]==32 && !threadEntry && s.read(r[4]+12,4)==1024);
            threadEntry=s.read(r[4]+4,4);
            stack=s.read(r[4]+8,4);
            gp=s.read(r[4]+16,4);
            require(gp==r[28] && stack%16==0 && stack+1024<=s.ram.size());
            r[2]=2;break;
        case 0x4fde64: case 0x1020ca4:
            require(r[3]==48 && r[4]==2 && !started);
            s.store(r[5],4,16);
            s.store(r[5]+8,4,stack);
            s.store(r[5]+12,4,1024);
            r[2]=2;break;
        case 0x4fdd84: case 0x1020bc4:
            require(r[3]==34 && r[4]==2 && !started && threadEntry);
            arg=r[5];started=true;r[2]=0;break;
        case 0x4fde54: case 0x1020c94:
            require(r[3]==47);r[2]=1;break;
        case 0x4fddf4: case 0x1020c34:
            require(r[3]==41 && r[4]==1 && r[5]==1);r[2]=0;break;
        case 0x1020dc4:
            if(r[4]>=5 && r[4]<=7){require(dmaLock[r[4]-5]);dmaLock[r[4]-5]=false;r[2]=r[4];break;}
            require(r[3]==66 && r[4]==2 && held);
            held=false;r[2]=2;break;
        case 0x4fdfa4: case 0x1020de4:
            if(r[4]>=5 && r[4]<=7){require(!dmaLock[r[4]-5]);dmaLock[r[4]-5]=true;r[2]=r[4];break;}
            if(r[4]==2){
                require(r[3]==68 && !held);
                held=true;r[2]=2;break;
            }
            require(r[3]==68 && r[4]==3 && started && semas>=3);
            waiting=true;return false;
        case 0x1020a84: case 0x4fdc54: case 0x1020a94:
            if(r[4]<6){require(r[3]==16 && r[5] && !r[6]);intcMask|=1<<r[4];r[2]=2+r[4];break;}
            require(r[3]==16 && r[4]==11 && r[5] && !r[6] && !handler);
            handler=r[5];r[2]=1;break;
        case 0x4fdca4: case 0x1020ae4:
            if(r[4]<6){require(r[3]==20 && (intcMask&(1<<r[4])));r[2]=1;break;}
            require(r[3]==20 && handler && r[4]==11 && !enabled);
            enabled=true;r[2]=1;break;
        case 0x509bcc: case 0x102c3f4:
            require(r[3]==91 && s.read((table&0x1fffffff)+4*91,4)==0x80075000);
            require(!std::memcmp(&s.ram[0x75000],&s.ram[0x1037e00],0x38));
            s.pc=0x80075000;return true;
        case 0x509b84: case 0x102c3ac:
            require(r[3]==90 && r[4]==sx(0x80075000) && r[6]==0x330);
            ++copies;s.pc=s.read((table&0x1fffffff)+4*90,4);return true;
        case 0x5077a4: case 0x102a5e4:
            require(r[3]==91 && s.read((table&0x1fffffff)+4*91,4)==0x80076000);
            require(!std::memcmp(&s.ram[0x76000],&s.ram[0x1037630],0x68));
            s.pc=0x80076000;return true;
        case 0x509bdc: case 0x102c404:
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
            require(r[3]==100 && r[4]==(flushes<5?(flushes%2)*2:0));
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
        case 0x100e1d0: case 0x483a48: {
            // The caller subtracts two timestamps, so the common epoch cancels.
            using namespace std::chrono;
            auto a=r[4];
            year_month_day date{year(int(s.read(a,2))),month(unsigned(s.read(a+2,1))),day(unsigned(s.read(a+3,1)))};
            require(date.ok() && int(date.year())==2001);
            auto value=sys_days(date)+hours(s.read(a+4,1))+minutes(s.read(a+5,1))+seconds(s.read(a+6,1));
            r[2]=value.time_since_epoch().count();
            ++dates;s.pc=r[31];return true;
        }
        case 0x101a718: case 0x4df2b8:
            // No adjustment for the default OSD fallback (UTC+9, no DST).
            require(osd==0 && dates==1);
            s.pc=r[31];return true;
        case 0x1020ab4:
            require(r[3]==18 && r[4]<3 && r[5] && !r[6]);
            dmaHandlers[r[4]]=r[5];r[2]=r[4]+1;break;
        case 0x1020b04:
            require(r[3]==22 && r[4]<3 && dmaHandlers[r[4]]);
            s.dmaStat|=1u<<(16+r[4]);r[2]=1;break;
        case 0x10210e4:
            require(r[3]==113);r[2]=s.video.mask;s.video.mask=r[4];break;
        case 0x10209a4:
            require(r[3]==2 && r[4]==1 && r[5]==3 && r[6]==1);
            s.video.configured=true;s.video.interlaced=true;break;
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
        case 0x1009e18:{
            require(r[4]<s.ram.size());
            auto first=s.ram.begin()+s.lo[4];
            auto end=std::find(first,s.ram.end(),0);
            require(end!=s.ram.end());
            r[2]=end-first;s.pc=r[31];return true;
        }
        case 0x101ee70:
            require(r[4]>0 && r[4]<4096 && arena+4096<heapEnd);
            r[2]=arena;arena+=(r[4]+15)&~15u;s.pc=r[31];return true;
        case 0x4f9da0: case 0x10204b0: case 0x10202fc: {
            auto dst=r[4],src=r[5],n=r[6];
            if(dst>=0x70002000 && dst<0x70004000 && s.pc==0x10204b0){
                require(!src && n<=0x70004000-dst);
                std::memset(s.scratch+(dst-0x70000000),0,n);
                r[2]=dst;s.pc=r[31];return true;
            }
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
    // Cooperative test: run the newly started worker to its first blocking wait.
    void checkWorker(Machine& s){
        require(started && !waiting);
        State parent=s;
        static_cast<State&>(s)=State{};
        s.pc=threadEntry;s.lo[4]=arg;s.lo[28]=gp;s.lo[29]=stack+1024-0x2a0;
        run(s);
        require(waiting);
        static_cast<State&>(s)=parent;
    }
    void run(Machine& s){
        try{while(advance(s)){}}
        catch(const std::exception& e){std::cerr<<"fault "<<std::hex<<s.pc<<" "<<e.what()<<std::endl;throw;}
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
    require(boot.pc==0x1000968 && boot.dmaStat==0x70003 && boot.dmaCtrl==1 && boot.gifMode==4 && boot.vuReset==0x202 && boot.read(0x700020e4,2)==640 && boot.read(0x700020e6,2)==448 && boot.video.configured && boot.video.fields==1 && boot.csrReads==4 && boot.read(0x700020b0,8)==3 && boot.read(0x70002110,4)==4 && !startup.held && boot.read(0x104e368,4)==0x104e1d0 && startup.dates==2 && !boot.read(0x102f738,8) && startup.enabled && boot.mode==0x382 && boot.compare==65535 && startup.installed==18 && startup.semas==7);
    require(boot.lo[31]==0x10005ac && startup.intcMask==37);
    startup.checkWorker(boot);
    // Independent ROM version probe, entered explicitly after the startup test.
    boot.pc=0x101a070;
    boot.lo[31]=0;
    auto savedStack=boot.lo[29];
    startup.run(boot);
    require(boot.pc==0x1025ef0 && boot.lo[5]==1);
    require(!std::memcmp(&boot.ram.at(boot.lo[4]),"rom0:ROMVER",12));
    boot.lo[2]=UINT64_MAX; // File unavailable
    boot.pc=boot.lo[31];
    startup.run(boot);
    require(!boot.pc && boot.lo[29]==savedStack && boot.lo[2]==0x10369a8 && !boot.read(boot.lo[2],1));
    require(boot.read(0x1049c80,4)==0x10563f0 && boot.read(0x1049c84,4)==startup.heapEnd);
    require(boot.timerReads==1 && startup.flushes==7 && startup.copies==3);
    require(!std::memcmp(&boot.ram[0x76000],&boot.ram[0x1037630],0x740));
    require(boot.read(0x1036e48,4)==Session::table);
    require(boot.read(0x1036e60,4)==1 && boot.read(0x1036e64,4)==2);
    require(startup.heapStart==0x10563ec && startup.heapEnd>startup.heapStart);

    for(unsigned ch:{0u,1u}){
        unsigned size=ch?0x3ff0:0x920,src=ch?0x102f980:0x1042480;
        require(boot.bus.uploaded[ch]==size && !startup.dmaLock[ch]);
        require(!std::memcmp(ch?boot.bus.vu1.data():boot.bus.vu0.data(),&boot.ram[src],size));
        std::cerr<<"VIF"<<ch<<" verified "<<size<<" bytes\n";
    }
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
    require(core.pc==0x1046f8 && game.dates==2 && !core.read(0x596520,8) && game.enabled && core.mode==0x382 && core.compare==65535 && game.installed==18 && game.semas==3);
    game.checkWorker(core);
    require(core.read(0x779cc0,4)==0x7aa800 && core.read(0x779cc4,4)==game.heapEnd);
    require(core.timerReads==1 && game.flushes==5 && game.copies==3);
    require(!std::memcmp(&core.ram[0x76000],&core.ram[0x5a72d8],0x740));
    require(core.read(0x5a6af0,4)==Session::table);
    require(core.read(0x5a6b08,4)==1 && core.read(0x5a6b0c,4)==2);
    require(game.heapStart==0x7aa7fc && core.lo[28]==0x627370);
#endif
}

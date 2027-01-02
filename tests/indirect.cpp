#include "../src/runtime/machine.hpp"
#include <cstring>
#include <string>

// Only the emitted tail is run. No target routine is entered.
using Tail=void(*)(Machine&);
static Machine m;
static unsigned sites, replays;
static void exercise(unsigned pc,unsigned w,unsigned slot,Tail run,unsigned seed){
        unsigned op=slot>>26,rs=slot>>21&31,rt=slot>>16&31,rd=slot>>11&31;
        static_cast<State&>(m)=State{};
        m.pc=pc;
        uint32_t mix=seed;
        for(unsigned i=1;i<32;++i){
            mix=mix*1664525u+1013904223u;
            m.lo[i]=(uint64_t(0x80000000u+seed)<<32)|mix;
            if(i==rs && (op==31 || op==32 || op==35 || op==49))
                m.lo[i]=0x100000+(mix&0xfff0);
            if(i==((w>>21)&31))m.lo[i]&=~3ull;
            m.hi[i]=~m.lo[i];
            m.fp[i]=mix;
        }
        State expected=m;
        const unsigned dst=uint32_t(m.lo[(w>>21)&31]);
        if((w&63)==9)expected.lo[(w>>11)&31]=pc+8;
        auto* r=expected.lo;
        unsigned addr=uint32_t(r[rs])+int16_t(slot);
        unsigned value=0x80000001u+seed;
        if(op==35 || op==49 || op==32){
            require(addr<m.ram.size()-4);
            std::memcpy(&m.ram[addr],&value,4);
        }
        if(!slot){}
        else if(op==0 && (slot&63)==33)r[rd]=sx(uint32_t(r[rs]+r[rt]));
        else if(op==0 && (slot&63)==45)r[rd]=r[rs]+r[rt];
        else if(op==9)r[rt]=sx(uint32_t(addr));
        else if(op==35)r[rt]=sx(value);
        else if(op==32)r[rt]=int8_t(value);
        else if(op==49)expected.fp[rt]=value;
        else if(slot==0x46006506)expected.fp[20]=expected.fp[12];
        else if(op==31)std::memset(&m.ram[addr&~15u],0,16);
        else throw std::runtime_error("Unhandled slot in independent test");
        r[0]=0;
        run(m);
        require(m.pc==dst && !std::memcmp(m.lo,r,sizeof m.lo) &&
                !std::memcmp(m.hi,expected.hi,sizeof m.hi) &&
                !std::memcmp(m.fp,expected.fp,sizeof m.fp));
        if(op==31)require(m.read(addr&~15u,8)==r[rt] && m.read((addr&~15u)+8,8)==expected.hi[rt]);
}
#ifdef PAL_FUZZ
struct Example {unsigned pc,w,slot;Tail run;};
static std::vector<Example> examples;
static void check(unsigned pc,unsigned w,unsigned slot,Tail run){
    examples.push_back({pc,w,slot,run});
}
static void replay(const char*,unsigned,unsigned,unsigned,Tail){}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data,size_t n){
    if(n<6)return 0;
    if(examples.empty()){
#include "pal_indirect_test.inc"
    }
    unsigned seed;
    std::memcpy(&seed,data+2,4);
    auto e=examples[(data[0]+256u*data[1])%examples.size()];
    exercise(e.pc,e.w,e.slot,e.run,seed);
    return 0;
}
#else
static void check(unsigned pc,unsigned w,unsigned slot,Tail run){
    for(unsigned seed:{0u,1u,2u,3u})exercise(pc,w,slot,run,seed);
    ++sites;
}

static void resetSnapshot(const char* file){
    static std::string loaded;
    static std::vector<uint8_t> original;
    if(loaded!=file){
        std::ifstream in(file,std::ios::binary);
        original.resize(m.ram.size());
        in.seekg(-std::streamoff(original.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(original.data()),original.size())));
        loaded=file;
    }
    m.ram=original;
    static_cast<State&>(m)=State{};
    m.lo[29]=0x1ff0000;
}
static void replay(const char* file,unsigned start,unsigned pc,unsigned dst,Tail run){
    resetSnapshot(file);
    if(start==0x10c5fc){start-=4;m.lo[2]=1;} // BEQ not taken, LUI in delay slot
    m.pc=start;
    run(m);
    require(m.pc==dst && m.lo[31]==pc+8);
    ++replays;
}

static unsigned chains,streams,factories,formats;
static unsigned objects;
static unsigned paired;
static unsigned arraySites,arrayChains;
static void arrayCheck(const char* file,unsigned pc,unsigned control,
                       std::initializer_list<unsigned> roots,Tail first,Tail second,
                       Tail prologue,Tail size,Tail bounds,Tail success,Tail getter,
                       Tail guard,Tail branch){
    resetSnapshot(file);
    constexpr unsigned sp=0x1d00000, out=0x1d01000;
    require(roots.size()>0);
    for(unsigned root:roots){
        const unsigned begin=unsigned(m.read(root+20,4));
        const unsigned n=(unsigned(m.read(root+24,4))-begin)/4;
        const auto firstIndex=guard?0u:control;
        const auto endIndex=guard?20u:control+1;
        require(endIndex<=n);
        for(unsigned i=firstIndex;i<endIndex;++i){
            static_cast<State&>(m)=State{};
            m.lo[29]=sp;
            m.lo[16]=i;
            const unsigned saved=guard?0x770000:0;
            const unsigned prior=(!guard && i)?unsigned(m.read(unsigned(m.read(begin+(i-1)*4,4))+16,4)):0;
            m.lo[17]=saved;
            m.store(sp+(guard?0:64),4,root);
            if(guard){
                guard(m);
                require(m.pc==0x436d50 && m.lo[4]==root);
                size(m);
                require(m.pc==control+8 && m.lo[2]==n);
                branch(m);
                require(m.pc==pc-20 && m.lo[5]==i);
            }else{
                m.store(sp+0x14c,4,out);
                m.lo[2]=sx(prior);
                if(i)m.store(out+(i==1?0x64:0x74),4,~prior);
            }
            first(m);
            require(m.pc==0x436e98 && m.lo[31]==pc+8 && m.lo[4]==root && m.lo[5]==i);
            if(!guard && i)require(m.read(out+(i==1?0x64:0x74),4)==prior);
            prologue(m);
            require(m.pc==0x436d50 && m.lo[29]==sp-32);
            size(m);
            require(m.pc==0x436eb4 && m.lo[2]==n);
            bounds(m);
            require(m.pc==0x436ed4);
            success(m);
            const unsigned slot=begin+i*4, item=unsigned(m.read(slot,4));
            require(m.pc==pc+8 && m.lo[2]==slot && m.lo[29]==sp &&
                    m.lo[16]==i && m.lo[17]==saved);
            second(m);
            require(m.pc==0x440810 && m.lo[31]==pc+36 && m.lo[4]==item);
            getter(m);
            require(m.pc==pc+36 && m.lo[2]==sx(unsigned(m.read(item+16,4))));
            ++arrayChains;
        }
    }
    arraySites+=2;
}
static unsigned switches,embedded,rootChecks,guardChecks;
static void switchCheck(const char* file,unsigned pc,unsigned reg,unsigned bias,unsigned fallback,
                        std::initializer_list<unsigned> targets,Tail run){
    resetSnapshot(file);
    auto verify=[&](uint64_t input,unsigned expected){
        static_cast<State&>(m)=State{};
        m.lo[reg]=input;
        m.lo[31]=0x100008;
        m.pc=pc;
        run(m);
        require(m.pc==expected && m.lo[31]==0x100008);
    };
    unsigned i=bias;
    for(unsigned target:targets){verify(i++,target);++switches;}
    if(bias){
        for(unsigned v=0;v<256;++v)if(v<bias || v>=i){verify(v,fallback);++guardChecks;}
    }else{
        for(unsigned v:{i,i+1,0xffffffffu}){verify(v,fallback);++guardChecks;}
        verify(1ull<<32,fallback);++guardChecks;
    }
}
static void embeddedCheck(const char* file,unsigned pc,unsigned delta,unsigned dst,
                          std::initializer_list<unsigned> roots,Tail run){
    resetSnapshot(file);
    require(roots.size()>0);
    for(auto root:roots){
        static_cast<State&>(m)=State{};
        m.lo[19]=root;
        m.lo[29]=0x1d00000;
        m.lo[16]=0x1d01000;
        m.lo[3]=0x1d02000;
        run(m);
        require(m.pc==dst && m.lo[31]==pc+8 && m.lo[5]==root+delta);
        ++rootChecks;
    }
    ++embedded;
}
static unsigned receivers;
static void receiverCheck(const char* file,unsigned pc,unsigned field,unsigned table,
                          unsigned target,unsigned consumed,Tail setup,Tail dispatch){
    resetSnapshot(file);
    constexpr unsigned obj=0x1d00000, input=0x1d02000;
    m.lo[29]=m.lo[4]=obj;
    m.store(obj+field,4,0);
    setup(m);
    require(m.lo[18]==obj && m.read(obj+field,4)==table);
    const unsigned sp=unsigned(m.lo[29]);
    if(field==4){
        require(sp==obj-0x3c0 && m.lo[19]==sp+16);
        m.store(sp+16,4,input);
        m.store(input,4,0x00636261);
        m.lo[2]=3;
    }else{
        require(sp==obj-0x340);
        m.lo[17]=12;
        m.lo[20]=m.lo[23]=16;
    }
    const unsigned slot=unsigned(m.read(pc+4,4));
    const unsigned rt=(slot>>16)&31,addr=sp+(slot&65535);
    if((slot>>26)==49)m.store(addr,4,0x3f123456);
    if((slot>>26)==31){
        m.lo[rt]=0x123456789abcdef0ull;
        m.hi[rt]=~m.lo[rt];
    }
    dispatch(m);
    require(m.pc==target && m.lo[31]==pc+8 && m.lo[4]==obj);
    if(field==4)require(m.read(sp+16,4)==input+consumed);
    if((slot>>26)==49)require(m.fp[rt]==0x3f123456);
    if((slot>>26)==31)require(m.read(addr,8)==m.lo[rt] && m.read(addr+8,8)==m.hi[rt]);
    ++receivers;
}
static void pairedCheck(const char* file,unsigned pc,unsigned table,unsigned field,unsigned dst,Tail run){
    resetSnapshot(file);
    m.store(0x1d00000+field,4,0);
    run(m);
    require(m.read(0x1d00000+field,4)==table && m.lo[4]==0x1d00000);
    require(m.pc==dst && m.lo[31]==pc+8);
    ++paired;
}
static unsigned lookups;
struct LookupRecord {unsigned record,target;};
static void lookupCheck(const char* file,unsigned pc,unsigned miss,
                        std::initializer_list<LookupRecord> records,Tail run){
    resetSnapshot(file);
    for(auto [record,target]:records){
        static_cast<State&>(m)=State{};
        for(unsigned r=16;r<=21;++r)m.lo[r]=0x1d00000+r*0x200;
        m.lo[2]=record;
        run(m);
        require(m.pc==target && m.lo[2]==target && m.lo[31]==pc+8);
        ++lookups;
    }
    static_cast<State&>(m)=State{};
    run(m);
    require(m.pc==miss && m.lo[31]==0);
}
static void objectCheck(const char* file,unsigned pc,unsigned table,unsigned offset,
                        unsigned target,Tail install,Tail dispatch){
    resetSnapshot(file);
    constexpr unsigned obj=0x1d00000, base=0x1d01000;
    m.lo[16]=obj;
    m.store(obj,4,0);
    install(m);
    require(m.read(obj,4)==table);
    static_cast<State&>(m)=State{};
    m.lo[16]=base;
    m.store(base+offset,4,obj);
    dispatch(m);
    require(m.pc==target && m.lo[31]==pc+8 && m.lo[4]==obj && m.lo[5]==obj);
    ++objects;
}
static void formatCheck(const char* file,unsigned pc,unsigned dst,unsigned slot,Tail run){
    resetSnapshot(file);
    constexpr unsigned sp=0x1d00000;
    m.lo[29]=sp;
    m.lo[16]=7;
    m.lo[8]=0x123456789abcdef0ull;
    m.hi[8]=~m.lo[8];
    m.store(sp+0x44,4,0);
    m.store(sp+0x5c,4,123);
    run(m);
    require(m.read(sp+0x44,4)==dst && m.lo[3]==dst && m.pc==dst && m.lo[31]==pc+8);
    switch(slot){
    case 0x7fa80070: require(m.read(sp+0x70,8)==m.lo[8] && m.read(sp+0x78,8)==m.hi[8]);break;
    case 0x2610ffff: require(m.lo[16]==6);break;
    case 0x8fa5005c: require(m.lo[5]==123);break;
    case 0: break;
    default: require(false);
    }
    ++formats;
}
static void factoryCheck(const char* file,unsigned pc,unsigned reg,Tail run){
    resetSnapshot(file);
    constexpr unsigned obj=0x1d00000;
    m.lo[reg]=obj;
    m.lo[5]=3;
    m.store(obj+0x974,4,0x5bd880);
    run(m);
    require(m.pc==0x2742e8 && m.lo[4]==obj && m.lo[5]==3 && m.lo[31]==pc+8);
    ++factories;
}
static void chainCheck(const char* file,unsigned pc,unsigned root,Tail first,Tail accessor,Tail next){
    resetSnapshot(file);
    first(m);
    require(m.pc==0x303690 && m.lo[4]==root && m.lo[31]==pc-20);
    accessor(m);
    require(m.pc==pc-20 && m.lo[2]==root+0x2b80);
    next(m);
    require(m.pc==0x304280 && m.lo[4]==root+0x2b80 && m.lo[31]==pc+8);
    ++chains;
}
static void streamCheck(const char* file,unsigned pc,unsigned reg,Tail run){
    resetSnapshot(file);
    constexpr unsigned base=0x584180;
    for(unsigned i=4;i<=12;++i)m.lo[i]=0x1122334400000000ull+0x1234*i;
    m.lo[reg]=base;
    m.pc=pc-44;
    run(m);
    require(m.pc==0x42d250 && m.lo[31]==pc+8 && m.lo[4]==base);
    const unsigned cursor=reg==16?10:7;
    require(m.read(base,8)==0x1122334400000000ull+0x1234*(reg==16?7:4));
    for(unsigned offset:{8,12})require(m.read(base+offset,4)==0x1234*cursor);
    require(m.read(base+24,4)==0x1234*9 && m.read(base+28,4)==0x1234*(reg==16?12:11));
    require(m.read(base+32,2)==uint16_t(0x1234*(reg==16?5:10)) &&
            m.read(base+34,2)==uint16_t(0x1234*(reg==16?11:12)));
    ++streams;
}
struct TableCase {unsigned reg,base,dst;int adjustment;};
static unsigned tableChecks;
static void tableCheck(const char* file,unsigned pc,std::initializer_list<TableCase> cases,Tail run){
    static std::string loaded;
    if(loaded!=file){
        std::ifstream in(file,std::ios::binary);
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        loaded=file;
    }
    // The generator admits only LW, ADDIU, LH, LW, JALR and ADDU.
    // These instructions cannot modify the shared snapshot.
    for(auto c:cases){
        static_cast<State&>(m)=State{};
        m.pc=pc-16;
        m.lo[c.reg]=c.base;
        run(m);
        require(m.pc==c.dst && m.lo[31]==pc+8 && m.lo[4]==sx(c.base+c.adjustment));
        ++tableChecks;
    }
}

int main() try {
#include "pal_indirect_test.inc"
    std::cout<<sites<<" sites, "<<sites*4<<" transfer checks, "<<replays<<" snapshot sequences\n";
    std::cout<<tableChecks<<" conditional table dispatches\n";
    std::cout<<arraySites<<" array sites across snapshots\n"<<arrayChains<<" array chains\n";
    std::cout<<switches<<" bounded entries, "<<embedded<<" embedded calls\n"
             <<rootChecks<<" layout checks, "<<guardChecks<<" guard checks\n";
    std::cout<<chains<<" accessor chains, "<<streams<<" stream callbacks, "<<factories<<" factory calls, "<<formats<<" formatter callbacks, "<<objects<<" object calls, "<<lookups<<" lookup calls, "<<paired<<" paired calls, "<<receivers<<" receiver calls\n";
    return !sites;
} catch(const std::exception& e){
    std::cerr<<"After "<<sites<<" sites and "<<replays<<" replays, PC "<<std::hex<<m.pc<<" "<<e.what()<<"\n";
    return 1;
}
#endif

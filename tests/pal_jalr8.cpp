// Exercise linked PAL blocks in isolation. Only execute callees obtained
// from original tables. These checks do not produce gameplay edges.
#include "../src/runtime/machine.hpp"
#include <fstream>
#include <memory>
#include <cstdio>
#include <stdexcept>
extern void (*palDispatch[])(Machine&);
extern bool executeRace(Machine&),executeCatalog(Machine&);

static void check(bool ok,unsigned pc){
    if(!ok){std::fprintf(stderr,"Mismatch at %08x\n",pc);throw std::runtime_error("PAL JALR");}
}
static void step(Machine& m,unsigned pc){
    check(m.pc==pc && pc>=0x100000 && pc<0x580000 && !(pc&3),pc);
    if(auto fn=palDispatch[(pc-0x100000)/4])fn(m);
    else check(executeRace(m)||executeCatalog(m),pc);
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    if(Machine::traceTransfers){
        std::fputs("Disable TT_TRACE_TRANSFERS for isolated test operands.\n",stderr);
        return 2;
    }
    auto storage=std::make_unique<Machine>();
    auto& m=*storage;
    std::ifstream ram(argv[1],std::ios::binary),core(argv[2],std::ios::binary);
    check(bool(ram.seekg(-0x2000000,std::ios::end).read((char*)m.ram.data(),0x2000000)),0);
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto word=[&](unsigned pc){
        unsigned w;
        check(bool(core.seekg(308+pc-0x100000).read((char*)&w,4)),pc);
        return w;
    };
    auto reset=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.pc=pc;m.lo[29]=0x1d80000;m.lo[28]=0x627370;
    };
    // Validate source register, link and delay slot against the instruction
    // words before executing any callee.
    auto transfer=[&](unsigned pc,unsigned dest,unsigned reg,unsigned arg){
        check(word(pc)==((reg<<21)|0xf809u),pc);
        check(m.pc==dest && m.lo[31]==pc+8 && unsigned(m.lo[reg])==dest,pc);
        check(unsigned(m.lo[4])==arg,pc);
    };
    const auto original=m.ram;
    auto returned=[&](unsigned site){
        for(unsigned n=0;n<8192 && m.pc!=site+8;++n)step(m,m.pc);
        check(m.pc==site+8 && m.lo[29]==0x1d80000,site);
    };
    for(unsigned site:{0x32cac4u,0x337b10u,0x33c390u}){
        bool node=site==0x337b10;
        unsigned start=node?0x337af4:site==0x32cac4?0x32ca98:0x33c364;
        unsigned base=site==0x33c390?17:16;
        unsigned objReg=node?7:6;
        check(word(site+4)==((objReg<<21)|0x842021u),site);
        // Post-publication handles from skin RAM. For the temporary list,
        // start AFTER the iterator comparison, with the published node.
        // For child cleanup use a compatible populated handle, not a claim
        // that this child was present on return from its constructor.
        for(unsigned handle:{0x1a7e490u,0x1a7e780u,0x1a1edd8u,0x92ed78u,0x96a748u}){
            check(rd(handle+4)==rd(handle+8),site);
            unsigned obj=rd(handle),table=rd(obj+0x5c),dest=rd(table+12);
            check((table==0x5c39b8 && dest==0x541e70) ||
                  (table==0x5c3958 && dest==0x540440) ||
                  (table==0x5c38f8 && dest==0x53f5a0),site);
            reset(start);m.lo[base]=handle;
            if(!node)step(m,start);
            step(m,site-28);step(m,site-16);
            transfer(site,dest,3,obj+int16_t(m.read(table+8,2)));
            check(m.lo[5]==3 && m.lo[objReg]==obj,site);
            step(m,dest);
            check(rd(unsigned(m.lo[29])+(dest==0x541e70?32:16))==site+8,dest);
            returned(site);
            m.ram=original;
        }
        constexpr unsigned empty=0x1c30000;
        m.store(empty,4,0);m.store(empty+4,4,empty);m.store(empty+8,4,empty);
        reset(start);m.lo[base]=empty;
        if(!node)step(m,start);
        step(m,site-28);
        check(m.pc==(node?0x337b30u:site==0x32cac4?0x32cae4u:0x33c3acu),site);
        std::printf("%06x 5 conditional table returns + empty OK\n",site);
    }
    // At the actual list comparison an aligned node cannot be the
    // stack sentinel. Execute the list writes, BNE and its delay slot.
    for(unsigned i=0;i<64;i++){
        constexpr unsigned head=0x1c41000, node=0x1c41200;
        reset(0x337ab8);
        unsigned sp=0x1d80000-i*16;
        m.lo[29]=sp;m.lo[5]=node;m.lo[2]=head;
        m.lo[23]=head+16;m.lo[21]=head+20;
        m.store(head,4,head);m.store(head+4,4,head);
        m.store(sp,4,head);m.store(sp+16,4,head);
        m.store(sp+100,4,sp+96);m.store(sp+104,4,node+8);
        step(m,0x337ab8);
        check(m.pc==0x337b20 && rd(head+20)==head && rd(head)==node &&
              rd(head+4)==node && rd(node)==head && rd(node+4)==head,0x337aec);
    }
    // Exception matcher created by the original guest constructor.
    constexpr unsigned ex=0x1c48010;
    reset(0x511aa4);m.lo[2]=ex;step(m,0x511aa4);
    check(rd(ex)==0x511a18 && rd(ex+4)==0x10004,0x511aa4);
    unsigned ranges=0;
    for(unsigned ref:{0x61e3d4u,0x61e674u,0x61ef3cu,0x61ef78u,0x61efacu}){
        for(unsigned p=rd(ref)+8;rd(p)!=~0u;p+=16){
            check(++ranges<=28 && !rd(p+12),p);
            reset(0x50d350);m.lo[16]=p;m.lo[19]=ex;step(m,0x50d350);
            check(m.pc==0x50d388,0x50d350);
        }
    }
    check(ranges==28,0x50d350);
    // Probe the -1 catch-all selector in isolated workspace only.
    constexpr unsigned interval=0x1c48800;
    reset(0x50d350);m.lo[16]=interval;m.lo[19]=ex;m.lo[20]=rd(0x61e3d4);
    m.store(interval+12,4,0xffffffffu);
    step(m,0x50d350);step(m,0x50d35c);step(m,0x50d368);
    transfer(0x50d368,rd(ex),2,ex);
    check(word(0x50d36c)==0x0280302d && m.lo[6]==m.lo[20],0x50d368);
    step(m,0x511a18);
    check(rd(unsigned(m.lo[29])+8)==0x50d370 && m.lo[16]==ex,0x511a18);
    returned(0x50d368);
    check(m.lo[2]==1,0x511a18);
    std::puts("50d368 28 null selectors + conditional catch-all return OK");
    reset(0x48911c);m.lo[16]=0x59b150;
    for(unsigned i=0;i<7;++i){
        step(m,i?0x489128:0x48911c);
        check(m.pc==0x489140 && !m.lo[2],0x489138);
        step(m,0x489140);
    }
    check(m.pc==0x48914c,0x489138);
    reset(0x2cbf54);step(m,0x2cbf54);check(m.pc==0x2cbf68,0x2cbf60);
    reset(0x511788);step(m,0x511788);check(m.pc==0x5117a8,0x5117d8);
    reset(0x53ef08);step(m,0x53ef08);check(m.pc==0x53ef4c,0x53ef68);
    std::puts("489138 seven slots, 2cbf60 argument, 5117d8 and 53ef68 null guards OK");
    // Vary opaque bits in this isolated RAM copy to test operand handling.
    // Never dispatch them or publish these transfers as gameplay edges.
    for(unsigned site:{0x489138u,0x2cbf60u,0x5117d8u,0x53ef68u}){
        unsigned reg=site==0x2cbf60?18:2;
        check(word(site+4)==(site==0x489138?0x0260202du:0u),site);
        for(unsigned n=1;n<=1024;++n){
            uint32_t bits=n*0x9e3779b9u;
            reset(site);m.lo[19]=0x1234;m.lo[4]=0x5678;
            unsigned arg=0x5678;
            if(site==0x489138){
                m.pc=0x48911c;m.lo[16]=0x1c48080;m.store(m.lo[16]+84,4,bits);
                step(m,0x48911c);check(m.pc==0x489134,site);
                arg=0x1234;
            }else if(site==0x2cbf60){
                m.pc=0x2cbf54;m.lo[16]=0x5678;m.lo[18]=bits;
                step(m,0x2cbf54);check(m.pc==site && m.lo[16]==0x5680,site);
            }else{
                // Use the real handler registration routine where one exists.
                // Restore each slot before the next specimen.
                unsigned addr=site==0x5117d8?0x5a81b8:0x57c60c;
                check(!rd(addr),site);
                if(site==0x5117d8){
                    m.pc=0x511740;m.lo[4]=bits;m.lo[31]=0x511788;
                    step(m,0x511740);check(!m.lo[2] && rd(addr)==bits,site);
                    step(m,0x511788);
                }else{
                    m.store(addr,4,bits);
                    m.pc=0x53ef08;step(m,0x53ef08);
                }
                check(m.pc==site && unsigned(m.lo[2])==bits,site);
                m.store(addr,4,0);
                arg=unsigned(m.lo[4]);
            }
            step(m,m.pc);
            transfer(site,bits,reg,arg);
        }
        std::printf("%06x 1024 operand checks OK\n",site);
    }
}

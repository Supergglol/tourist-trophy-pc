// Execute the original EE routines directly, outside Session's service switch.
static int checkPalServices(){
    require(eeMultiply(0x3f800000,0x3fffffff)==0x3ffffffe);
    require(eeMultiply(0x3fffffff,0x3f800000)==0x3fffffff);
    uint32_t divFlags=0;
    require(eeDivide(0x3f800000,0x3fffffff,divFlags)==0x3f000001);
    require(eeDivide(0x3fffffff,0x3f800000,divFlags)==0x3fffffff);
    extern bool executeCatalog(Machine&),executeRace(Machine&),executeMenu(Machine&),
                executeLive(Machine&),executeExtra(Machine&);
    Machine m;
#include "pal_windows.inc"
    auto dispatch=[&]{
        return executeCore(m) || executePaths(m) || executeExtra(m) ||
               executeLive(m) || executeMenu(m) || executeRace(m) || executeCatalog(m);
    };
    auto call=[&](unsigned pc,unsigned a,unsigned b,unsigned n){
        m.pc=pc; m.lo[4]=a; m.lo[5]=b; m.lo[6]=n; m.lo[31]=0xabcdef;
        for(unsigned step=0;step<2048 && m.pc!=0xabcdef;++step){
            if(!dispatch()){
                std::cerr<<"missing "<<std::hex<<m.pc<<std::endl;
                throw std::runtime_error("service successor");
            }
        }
        require(m.pc==0xabcdef && !m.lo[0]);
        return m.lo[2];
    };
    unsigned failures=0,cases=0;
    auto compare=[&](unsigned pc,unsigned offset,unsigned n,bool ok){
        ++cases;
        if(!ok && ++failures<=8)
            std::cerr<<std::hex<<pc<<std::dec<<" offset "<<offset<<" n "<<n<<" result "<<m.lo[2]<<std::endl;
    };
    for(unsigned off=0;off<16;++off)for(unsigned n:{0u,1u,7u,8u,15u,16u,17u,31u,32u,33u,65u}){
        const unsigned src=0x1000+off,dst=0x2000+off;
        auto* p=m.ram.data()+src;
        auto* q=m.ram.data()+dst;
        std::memset(p-16,0,128);
        std::memset(p,65,n);
        if(n)p[n/2]=66;
        compare(0x467d68,off,n,call(0x467d68,src,0,0)==n);
        for(unsigned target:{0u,66u,67u})
            compare(0x467df8,off,n,call(0x467df8,src,target,0)==src+(target==66?n/2:n));
        std::memset(q-16,0xcc,128);
        compare(0x4f9bec,off,n,call(0x4f9bec,dst,src,n)==dst &&
                !std::memcmp(p,q,n) && q[-1]==0xcc && q[n]==0xcc);
        compare(0x4f9da0,off,n,call(0x4f9da0,dst,0xa5,n)==dst &&
                std::all_of(q,q+n,[](auto x){return x==0xa5;}) && q[-1]==0xcc && q[n]==0xcc);
    }
    for(unsigned entry:{0x4fe7b0u,0x4fe8f0u}){
        for(unsigned i=0;i<64;++i){
            m.indexedTags[i][0]=0x1000;
            m.indexedTags[i][1]=0x2000;
        }
        m.store(0x1fc0,4,0x13572468);
        call(entry,0x1fc0,0x2000,0);
        require(m.lo[6]==4096 && !m.lo[2] && m.tagLo==0x2000);
        for(unsigned i=0;i<64;++i){
            require(m.indexedTags[i][0]==(i==63?0:0x1000));
            require(m.indexedTags[i][1]==(i==0?0:0x2000));
        }
        require(m.read(0x1fc0,4)==0x13572468);
    }
    for(unsigned pc:{0x4de090u,0x511fa0u}){
        m.store(pc,4,0x08040002);
        m.store(pc+4,4,pc==0x4de090?0x24000009:0x24000004);
        m.pc=pc; m.lo[31]=0x1234;
        require(dispatch() && m.pc==0x100008 && m.lo[31]==0x1234);
        m.pc=pc; m.status=1; m.store(pc+4,4,0x240000ff);
        try { dispatch();return 1; }
        catch(const std::runtime_error&){require(m.epc==pc && m.status==3);}
        m.pc=pc; m.status=1; m.store(pc,4,0x4d);
        try { dispatch();return 1; }
        catch(const std::runtime_error&){
            require(m.pc==pc && m.epc==pc && (m.cause&0x7c)==36 && m.status==3);
        }
    }
    Session session;
#include "pal_tlb_tests.inc"
#include "pal_deci_tests.inc"
    {
        const State saved=m;
        static_cast<State&>(m)=State{};
        Session kernel;
        kernel.argv=1;
        auto runKernel=[&](uint32_t pc){
            m.pc=pc;m.lo[31]=0x100008;
            for(unsigned i=0;i<512 && m.pc!=0x100008;++i)require(kernel.advance(m));
            require(m.pc==0x100008 && m.lo[0]==0);
        };
        // Register the original handlers through SetSyscall before dispatch.
        for(unsigned id:{110u,111u}){
            m.lo[4]=id;m.lo[5]=sx(id==110?0x80074350u:0x800742a8u);
            runKernel(0x4fe2e0);
        }
        // Check the original setter/getter at both ends of the extended OSD.
        for(unsigned offset:{0u,1u,126u,127u,128u}){
            m.store(0x2400,4,0x44332211);m.store(0x2500,4,0xffffffff);
            for(unsigned id:{110u,111u}){
                m.lo[3]=id;m.lo[4]=id==110?0x2400:0x2500;m.lo[5]=4;m.lo[6]=offset;
                runKernel(id==110?0x4fe260:0x4fe270);
            }
            for(unsigned n=0;n<4;++n)
                require(m.read(0x2500+n,1)==(offset+n<128?0x11*(n+1):255));
        }
        // Exercise the generated CP0 instructions, not just the host wrapper.
        m.lo[4]=17;m.lo[5]=0;m.lo[6]=0x13200007;m.lo[7]=0x81;m.lo[8]=0xc1;
        runKernel(0x800750c8);
        require(m.lo[2]==17 && m.tlb[17][1]==0x13200007);
        m.lo[4]=17;
        for(unsigned j=0;j<4;++j)m.lo[5+j]=0x2600+4*j;
        runKernel(0x80075108);
        for(unsigned j=0;j<4;++j)require(m.read(0x2600+4*j,4)==m.tlb[17][j]);
        m.lo[4]=0x13200009;m.lo[5]=0x2700;m.lo[6]=0x2704;m.lo[7]=0x2708;
        runKernel(0x80075158);
        require(m.lo[2]==17 && m.read(0x2704,4)==0x81);
        m.lo[4]=0x43200009;
        runKernel(0x80075158);
        require(uint32_t(m.lo[2])==0xffffffffu);
        // A non-aligned scratchpad mapping is rejected by the original SDK.
        m.lo[4]=1;m.lo[29]=0x110000;
        runKernel(0x800751a8);
        require(uint32_t(m.lo[2])==0xffffffffu && m.lo[29]==0x110000);
        // Follow JAL through KSEG0, checking that the return PC remains signed.
        m.pc=0x80074000;m.lo[29]=0x110000;
        require(kernel.advance(m) && m.pc==0x800741e8 && m.lo[31]==sx(0x80074020u));
        // Stop at the replacement program's entry, without starting a game.
        m.pc=0x4fdbb0;m.lo[4]=0x100008;m.lo[5]=0;m.lo[6]=2;m.lo[7]=0x80032000;
        m.store(0x32000,4,0x33000);m.store(0x32004,4,0x33100);
        m.wired=31;
        require(kernel.advance(m) && m.pc==0x4fdbb4 && m.lo[3]==7);
        kernel.eeBuffer=0x7700;
        kernel.preparePalExec(m);
        require(kernel.child && kernel.child->argv==0x32000 && kernel.child->eeBuffer==0x7700);
        require(m.pc==0x100008 && !m.lo[31] && m.read(0x32004,4)==0x33100);
        static_cast<State&>(m)=saved;
    }
    for(unsigned install:{0x50732cu,0x5074ecu,0x4fe2e4u}){
        for(unsigned id:{90u,91u}){
            m.pc=install;m.lo[3]=116;m.lo[4]=id;m.lo[5]=id==90?0x507340:0x80076000;
            require(session.advance(m) && m.pc==install+4);
            for(unsigned pc:{0x5070f4u,0x50733cu,0x5074acu,0x507384u,0x4fe114u}){
                if((id==91)!=(pc==0x507384 || pc==0x4fe114))continue;
                m.pc=pc;m.lo[3]=id;m.lo[31]=0x1234;
                require(session.advance(m) && m.pc==m.lo[5] && m.lo[31]==0x1234);
            }
        }
    }
    m.pc=0x4fef50;m.lo[3]=sx(-47);
    require(session.advance(m) && m.pc==0x4fef54 && m.lo[2]==session.current);
    m.pc=0x4fdf24;m.lo[3]=60;m.lo[5]=m.ram.size()-0x400;m.lo[6]=0x400;m.lo[7]=0x3000;
    require(session.advance(m) && m.pc==0x4fdf28 && m.lo[2]==m.ram.size()-0x100 && !m.read(0x3000,4));
    m.pc=0x4fdf34;m.lo[3]=61;m.lo[4]=0x100000;m.lo[5]=UINT64_MAX;
    require(session.advance(m) && m.pc==0x4fdf38 && session.heapStart==0x100000);
    auto service=[&](unsigned pc,int number,unsigned argument,unsigned expected){
        m.pc=pc;m.lo[3]=sx(number);m.lo[4]=argument;m.lo[2]=UINT64_MAX;
        require(session.advance(m) && m.pc==pc+4 && m.lo[2]==expected);
    };
    service(0x4fdf44,62,0,0x1ff8000);
    service(0x4fe3c4,127,0,0x2000000);
    service(0x4fe3b4,126,0,0);
    {
        std::ifstream core("build/core-local.bin",std::ios::binary);
        if(!core)core.open("core-local.bin",std::ios::binary);
        if(core){
            constexpr unsigned base=0x5a7e70;
            core.seekg(4703980+base-0x57c600);
            core.read(reinterpret_cast<char*>(m.ram.data()+base),39*16);
            require(core.gcount()==39*16);
            const auto first=m.tlb[0][1];
            service(0x4fe3d4,130,0,39);
            require(m.wired==31 && m.tlb[0][1]==first && m.palCp0[0]==38);
            for(unsigned i=1;i<39;++i)
                require(!std::memcmp(m.tlb[i],m.ram.data()+base+16*i,16));
            for(unsigned i=39;i<48;++i)
                require(!m.tlb[i][0] && m.tlb[i][1]==0xe0000000+(i-1)*0x2000 &&
                        !m.tlb[i][2] && !m.tlb[i][3]);
            std::cerr<<"_InitTLB slots 1..47 OK\n";
        }else std::cerr<<"_InitTLB test skipped (no CORE cache)\n";
    }
    {
        const auto video=m.video;
        const auto reads=m.csrReads;
        const auto fields=session.fieldsDelivered;
        m.store(0x3100,8,0x1234567800000000ull);
        m.store(0x3108,8,UINT64_MAX);
        m.lo[5]=0x3108;
        m.lo[4]=0x3100;
        m.lo[3]=115;
        m.lo[2]=0xdead;
        m.pc=0x4fe2d4;
        require(session.advance(m) && m.pc==0x4fe2d8 && m.lo[2]==0xdead);
        require(!m.read(0x3100,4) && m.read(0x3108,8)==UINT64_MAX);
        session.deliverField(m);
        const auto csr=m.read(0x3108,8);
        require(m.read(0x3100,8)==0x1234567800000001ull &&
                csr==(m.video.csr()|(m.bus.finishPending?2ull:0ull)));
        m.store(0x3100,4,0);
        session.deliverField(m);
        require(!m.read(0x3100,4) && m.read(0x3108,8)==csr && m.csrReads==reads+1);
        m.video=video;
        m.csrReads=reads;
        session.fieldsDelivered=fields;
    }
    session.idleIRQ=true;
    session.ipuHandler=0x100000;
    session.intcMask=0x25;
    for(unsigned i:{1u,0u})service(0x4fdd04,-26,8,i);
    require(session.intcMask==0x125);
    for(unsigned i:{1u,0u})service(0x4fdd14,-27,8,i);
    require(session.intcMask==0x25);
    for(unsigned ch:{0u,1u,2u,3u,5u}){
        session.dmaHandlers[ch]=0x100000;
        const unsigned mask=1u<<(16+ch);
        const unsigned original=0x3f003f&~mask;
        m.dmaStat=original;
        for(unsigned i:{1u,0u})service(0x4fdd24,-28,ch,i);
        require(m.dmaStat==(original|mask));
        for(unsigned i:{1u,0u})service(0x4fdd34,-29,ch,i);
        require(m.dmaStat==original);
    }
    // Both variants must register the same EE receive buffer and DMA id.
    m.dmaStat=0;
    for(bool irq:{false,true}){
        Session transfer;
        transfer.argv=1;transfer.ready=true;transfer.rpc=true;transfer.idleIRQ=irq;
        m.commandBuffer=Session::mailbox;
        m.store(0x2000,4,0x2100);m.store(0x2004,4,Session::mailbox);
        m.store(0x2008,4,20);m.store(0x200c,4,0x44);
        m.store(0x2100,4,20);m.store(0x2104,4,0);
        m.store(0x2108,4,0x80000000);m.store(0x210c,4,0);m.store(0x2110,4,0x2200);
        unsigned pc=irq?0x4fe334:0x4fe324;
        m.pc=pc;m.lo[3]=sx(irq?-119:119);m.lo[4]=0x2000;m.lo[5]=1;
        require(transfer.advance(m) && m.pc==pc+4 && m.lo[2]==1 &&
                transfer.sent==1 && transfer.eeBuffer==0x2200 &&
                !std::memcmp(transfer.inbox.data(),m.ram.data()+0x2100,20));
    }
    {
        Session transfer;
        m.commandBuffer=Session::mailbox;
        for(unsigned cmd:{0x80000009u,0x8000000au}){
            for(unsigned len:{16u,20u,64u,104u}){
                m.store(0x2000,4,0x20002100);m.store(0x2008,4,len);
                m.store(0x2100,4,len);m.store(0x2108,4,cmd);
                transfer.inbox.fill(0x55);
                auto before=transfer.inbox;
                bool rejected=false;
                try{transfer.receiveCommand(m,0x2000);}
                catch(const std::runtime_error&){rejected=true;}
                require(rejected==(len!=64));
                if(rejected)require(transfer.inbox==before);
                else require(!std::memcmp(transfer.inbox.data(),m.ram.data()+0x2100,64));
            }
        }
        std::cerr<<"SIF DMA RPC packet checks 8/8\n";
    }
#include "thread_services.inc"
    std::cout<<cases<<" service checks, "<<failures<<" differences\n";
    return failures?1:0;
}

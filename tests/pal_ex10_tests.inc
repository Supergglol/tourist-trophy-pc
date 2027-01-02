// Negative witnesses. Do not count the guarded JALRs as resolved.
static void checkPalEx10(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,flag=0x1c48000,ex=flag+16;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc){
        for(unsigned n=0;n<8192 && m.pc!=pc;++n){
            require(m.pc!=0x50d368 && m.pc!=0x5117d8 && m.pc!=0x53ef68);
            if(!session.advance(m))break;
        }
        if(m.pc!=pc)std::cerr<<"Ex10 stop "<<std::hex<<m.pc<<" expected "<<pc<<std::dec<<"\n";
        require(m.pc==pc);
    };
    require(!rd(0x5a81b8) && !rd(0x57c60c));
    start(0x511788);
    until(0x50cd48);
    require(m.lo[4]==4 && !m.lo[2] && m.lo[31]==0x5117b4);
    start(0x53ef08);
    until(0x4e8190);
    require(!m.lo[2] && m.lo[31]==0x53ef54);
    // Resume 511a78 after allocation. Keep the actual matcher non-null
    // so it is the entry's missing selector that prevents the indirect call.
    start(0x511aa4);
    m.lo[2]=ex;
    until(0x50c9a8);
    require(rd(ex)==0x511a18 && rd(ex+4)==0x10004);
    unsigned tests=0,resumes=0;
    for(unsigned ref:{0x61e3d4u,0x61e674u,0x61ef3cu,0x61ef78u,0x61efacu}){
        const unsigned table=rd(ref);
        require(rd(table)==0xfffffffe && rd(table+4)==0x10004);
        const unsigned first=table+8;
        unsigned end=first;
        while(rd(end)!=0xffffffff){
            require(end-first<7*16 && rd(end)<rd(end+4) && !rd(end+12));
            end+=16;
        }
        for(unsigned p=first;p<end;p+=16){
            for(unsigned address:{rd(p),rd(p)+1,rd(p+4),rd(p+4)+1}){
                unsigned landing=0;
                for(unsigned q=first;q<end;q+=16){
                    if(rd(q)<address && address<=rd(q+4)){landing=rd(q+8);break;}
                }
                start(0x50d290);
                m.lo[4]=address;
                m.lo[5]=table;
                m.lo[6]=ex;
                m.lo[8]=flag;
                m.store(flag,4,0);
                until(done);
                require(rd(flag)==1 && m.lo[2]==landing && m.lo[29]==sp);
                ++tests;
            }
            // 50d67c resumes after a previous entry, not at the first
            // range. Its saved position is a table pointer, not a PC.
            unsigned next=0;
            const auto priorEnd=rd(p+4);
            for(unsigned q=p+16;q<end;q+=16){
                if(rd(q)<priorEnd && priorEnd<=rd(q+4)){next=rd(q+8);break;}
            }
            start(0x50d290);
            m.lo[4]=p;
            m.lo[5]=table;
            m.lo[6]=ex;
            m.lo[7]=1;
            m.lo[8]=flag;
            m.store(flag,4,0);
            until(done);
            require(rd(flag)==1 && m.lo[2]==next && m.lo[29]==sp);
            ++resumes;
        }
    }
    require(tests==112 && resumes==28);
    std::cerr<<"PAL exception resume OK\n";
    std::cerr<<"PAL exception guards OK\n";
}

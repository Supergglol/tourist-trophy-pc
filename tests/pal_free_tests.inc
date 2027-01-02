static void checkPalFree(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,obj=0x1c44000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.lo[4]=obj;
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<8192 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Free stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    // Test both valid tags and the empty free list. The pool is private.
    constexpr unsigned node=obj+0x1000;
    for(unsigned kind:{0u,1u}){
        for(bool empty:{false,true}){
            m.store(obj+4,4,0);
            m.store(obj+8,4,empty?0:node);
            m.store(node,4,0);
            m.store(node+4,4,0);
            start(0x1ce018);
            m.lo[3]=kind;
            m.lo[16]=obj;
            m.lo[17]=obj+0x200;
            m.lo[18]=1;
            if(empty){
                until(0x1ce070,kind?0x1ce048:0x1ce038);
                require(!rd(obj+4) && !rd(obj+8) && !rd(node+4));
            }else{
                until(kind?0x28f8c8:0x1cd300,0x1ce070);
                require(m.lo[4]==node && m.lo[5]==obj+0x200 && m.lo[6]==obj);
                require(rd(obj+4)==node && !rd(obj+8) && !rd(node));
                require(rd(node+4)==(kind?0x5bf948:0x5b4848));
            }
        }
    }
    // 1a1890 constructs 2789e0 on the stack, then passes it as a3 to
    // 1d53a8. It reaches 1e54e8 as a2 via 1d5618. Isolate both calls.
    start(0x2789e0);
    until(done,done);
    require(rd(obj+0x134)==0x5bde48 && rd(obj+0x120)==6);
    start(0x1e55c0);
    m.lo[18]=obj;
    m.lo[20]=2;
    until(0x278ab0,0x1e55dc);
    require(m.lo[4]==obj);
    m.pc=0x1e55dc;
    until(0x2711a0,0x1e55f8);
    require(m.lo[4]==obj && m.lo[5]==2);
    until(0x1e55f8,0x1e55f8);
    require(rd(obj+0x120)==2);
    std::cerr<<"PAL free dispatch OK\n";
}

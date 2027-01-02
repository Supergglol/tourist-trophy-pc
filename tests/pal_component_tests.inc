// Isolated caller/constructor fragments. Neither allocation nor the base
// constructors are replayed. Each child is given private storage at entry.
static void checkPalComponents(Machine& m,Session& session){
    constexpr unsigned obj=0x1cc0000,left=obj+0x2000,right=obj+0x2400;
    constexpr unsigned sp=0x1d80000,input=obj+0x3000,arg=obj+0x3200;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto run=[&](unsigned start,unsigned dest,unsigned link){
        m.pc=start;
        for(unsigned n=0;n<16 && m.pc!=dest;++n)
            if(!session.advance(m))break;
        if(m.pc!=dest || m.lo[31]!=link)
            std::cerr<<std::hex<<"Component "<<start<<" stopped "<<m.pc<<" link "<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==dest && m.lo[31]==link);
    };
    auto start=[&](unsigned receiver,unsigned link){
        static_cast<State&>(m)=State{};
        m.lo[29]=sp;
        m.lo[28]=0x627370;
        m.lo[4]=receiver;
        m.lo[31]=link;
    };
    m.store(left,4,0);
    m.store(right,4,0);
    m.store(obj+0xd00,8,0);
    start(left,0x22a880);
    run(0x2376e0,0x2a9b40,0x2376f4);
    require(m.lo[16]==left && m.lo[4]==left);
    run(0x2376f4,0x22a880,0x22a880);
    require(rd(left)==0x5b7e48 && m.lo[29]==sp);
    start(right,0x22a898);
    run(0x237898,0x22b680,0x2378ac);
    require(m.lo[16]==right && m.lo[4]==right);
    run(0x2378ac,0x4f9da0,0x2378cc);
    require(rd(right)==0x5b7fa8 && !rd(right+0x180) &&
            m.lo[4]==right+0x184 && !m.lo[5] && m.lo[6]==12);

    start(obj,0x1d18a8);
    run(0x22a838,0x224bd8,0x22a858);
    require(m.lo[17]==obj && m.lo[18]==obj+0xd00);
    run(0x22a858,0x2223b8,0x22a86c);
    require(rd(obj)==0x5b6750 && m.lo[4]==obj+0xf00);
    run(0x22a86c,0x511758,0x22a874);
    require(m.lo[4]==0x200 && rd(0x22a878)==(0x0c000000u|(0x2376e0u>>2)));
    m.lo[16]=left;
    run(0x22a880,0x511758,0x22a88c);
    require(rd(obj+0xd00)==left && m.lo[4]==0x1c0 &&
            rd(0x22a890)==(0x0c000000u|(0x237898u>>2)));
    m.lo[16]=right;
    run(0x22a898,0x22a980,0x1d18a8);
    require(rd(obj+0xd04)==right && m.lo[4]==obj && !m.lo[5] && m.lo[29]==sp);
    run(0x22a980,0x225320,0x22a9a8);
    run(0x22a9a8,0x2a4210,0x22a9b0);
    require(m.lo[17]==obj && !m.lo[18]);
    run(0x22a9b0,0x2a9be0,0x22a9cc);
    require(m.lo[4]==left);
    run(0x22a9cc,0x237960,0x22a9e8);
    require(m.lo[4]==right);
    run(0x22aa18,0x22aa94,0x22a9e8);
    require(!rd(obj+0x1008) && !rd(obj+0x100c));

    // The constructor passes null. Only a separate non-null invocation
    // of owner slot +0xb0 reaches the two later transfers.
    require(!rd(0x5b6750+0xb0) && rd(0x5b6750+0xb4)==0x22a980);
    start(obj,0x100008);
    m.lo[5]=input;
    m.store(input+0x80,4,arg);
    run(0x22a980,0x225320,0x22a9a8);
    require(m.lo[17]==obj && m.lo[18]==input);
    run(0x22aa18,0x237778,0x22aa48);
    require(m.lo[4]==left && m.lo[5]==arg);
    run(0x22aa48,0x237980,0x22aa68);
    require(m.lo[4]==right && m.lo[5]==arg);
    std::cerr<<"PAL component fragments OK\n";
}

// Recover a live receiver from the RAM copy. The caller suffixes below
// are separate conditional tests, not a reconstruction of a play session.
static void checkPalBacklinks(Machine& m,Session& session){
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    constexpr unsigned sp=0x1d80000;
    const unsigned owner=rd(0x57fd34),obj=rd(owner+0x84),table=rd(obj+0x64);
    require(rd(owner+0x974)==0x5bd880 && rd(obj+0x6c)==owner);
    const bool first=table==0x5b8160;
    require(first || table==0x5bc600);
    auto start=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.lo[29]=sp;
        m.lo[28]=0x627370;
        m.lo[31]=0x100008;
        m.pc=pc;
    };
    auto check=[&](unsigned pc,unsigned slot,unsigned target){
        require(rd(table+slot-4)==0 && rd(table+slot)==target);
        for(unsigned n=0;n<24 && m.pc!=target;++n)
            if(!session.advance(m))break;
        if(m.pc!=target || m.lo[31]!=pc+8)
            std::cerr<<std::hex<<"Backlink "<<pc<<" stopped "<<m.pc<<" link "<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==target && m.lo[31]==pc+8 && m.lo[4]==obj);
        require(rd(owner+0x84)==obj && rd(obj+0x6c)==owner);
    };
    start(0x275184);
    m.lo[18]=owner;
    check(0x27519c,0x244,first?0x278de0:0x284a30);
    require(m.lo[5]==1);
    start(0x275210);
    m.lo[4]=owner;
    check(0x275234,0x21c,first?0x259280:0x284560);
    start(0x275258);
    m.lo[4]=owner;
    check(0x27527c,0x30c,0x52fd48);
    // Both branches following the comparison, with a non-null workspace.
    for(unsigned equal:{0u,1u}){
        start(0x10767c);
        m.lo[2]=1-equal;
        m.lo[17]=obj;
        m.store(sp,4,sp+0x800);
        check(equal?0x1076f8:0x1076b4,equal?0x1cc:0x52c,
              equal?(first?0x278e20:0x284e18):(first?0x33ffd0:0x285520));
        require(m.lo[5]==sp+0x800);
        start(0x106ae4);
        m.lo[2]=1-equal;
        m.lo[17]=obj;
        m.lo[18]=sp+0x800;
        check(equal?0x106b24:0x106afc,equal?0x1cc:0x52c,
              equal?(first?0x278e20:0x284e18):(first?0x33ffd0:0x285520));
        require(m.lo[5]==sp+0x800);
    }
    for(unsigned mode:{2u,3u}){
        start(0x107744);
        m.lo[16]=mode;
        m.lo[17]=obj;
        check(0x107758,0x34c,0x1d6b70);
        require(m.lo[5]==mode);
        start(0x106b68);
        m.lo[16]=mode==3; // MOVZ selects 2 for a zero flag.
        m.lo[17]=obj;
        check(0x106b84,0x34c,0x1d6b70);
        require(m.lo[5]==mode);
    }
    start(0x1067c0);
    m.lo[4]=obj;
    check(0x1067e8,0xd4,0x2592b0);
    for(unsigned release:{0u,1u}){
        start(0x258f38);
        m.lo[4]=obj;
        m.lo[5]=release;
        check(release?0x258f60:0x258f84,12,first?0x258a00:0x271ba8);
        require(m.lo[5]==release+2);
    }
    std::cerr<<"PAL captured backlink OK\n";
}

static void checkPalPairedOwner(Machine& m,Session& session){
    constexpr unsigned obj=0x1ce0000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<200000 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Paired owner stop "<<m.pc<<" link "<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    static_cast<State&>(m)=State{};
    m.lo[29]=0x1d80000;
    m.lo[28]=0x627370;
    // Private storage instead of the active allocator. Verify the original
    // call and the two store fragments separately. No full ctor claim.
    constexpr unsigned storage=obj+0x1000;
    m.lo[2]=storage;
    m.lo[17]=obj+0xa4;
    m.lo[18]=obj;
    m.lo[20]=obj+0xac;
    m.pc=0x1a1ccc;
    until(0x1d1788,0x1a1cd8);
    require(m.lo[4]==storage && m.lo[16]==storage);
    m.pc=0x1d17cc;
    until(0x1f27a8,0x1d17e0);
    require(rd(storage+100)==0x5b4fb8);
    m.pc=0x1a1cd8;
    until(0x1d3068,0x1a1ce8);
    const unsigned child=rd(obj+0xa8);
    require(child==storage && child==rd(obj+0xa4) && rd(child+100)==0x5b4fb8);
    // Independent suffixes with both fields populated by the constructor.
    m.lo[29]=obj;
    m.lo[17]=obj+0x340;
    m.pc=0x1a1564;
    until(0x1d2a28,0x1a1584);
    require(m.lo[4]==child);
    m.lo[16]=obj;
    m.pc=0x1a1e70;
    until(0x1d7290,0x1a1e8c);
    require(m.lo[4]==child);
    m.lo[16]=obj;
    m.pc=0x1a1ec0;
    until(0x1d18f8,0x1a1ee4);
    require(m.lo[4]==child && m.lo[5]==3);
    std::cerr<<"PAL paired owner OK\n";
}

// Isolated pool acquisitions and dispatches in the disposable caller RAM.
// The two large-object suffixes start with the owner's +14 already set.
static void checkPalPools(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,owner=0x62a5b0,smallBase=0x59a750;
    constexpr unsigned large=smallBase+0x540,local=0x1c90000;
    const auto status=m.status;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;m.lo[29]=sp;m.lo[31]=done;m.pc=pc;
    };
    auto until=[&](unsigned pc){
        for(unsigned n=0;n<512 && m.pc!=pc;++n)
            if(!session.advance(m))break;
        if(m.pc!=pc)std::cerr<<"Pool stop "<<std::hex<<m.pc<<" expected "<<pc<<std::dec<<"\n";
        require(m.pc==pc);
    };
    // Select the first free small object with the actual SCES/CORE runtime
    // data, checking the SW in the branch delay slot at 2ce4fc.
    unsigned item=smallBase;
    while(item<large && rd(item+0x60))item+=0x70;
    require(item<large && rd(item+0x64)==0x5ded68);
    m.store(local+4,4,1);
    m.store(local+0x14,4,0);
    start(0x2ce4f0);
    m.lo[17]=local;
    until(0x2ce500);
    require(rd(local+0x14)==item && rd(item+0x60)==1 && m.lo[2]==item);
    start(0x2ce588);
    m.lo[4]=local;m.lo[5]=1;
    until(0x487ac0);
    require(m.lo[31]==0x2ce5e0 && m.lo[4]==item && m.lo[5]==1);

    // 488cf8 selects from two 0x260-byte objects following the small pool.
    // The setup call at 2cd0c8 is outside the isolated publication suffix.
    require(!rd(large+0x60) && !rd(large+0x260+0x60));
    for(unsigned obj:{large,large+0x260u}){
        start(0x2cd09c);
        m.lo[20]=0x630000;
        until(0x2cd0b0);
        require(m.lo[17]==obj && rd(obj+0x60)==1 && rd(obj+0x64)==0x5ded40);
        m.pc=0x2cd0d0;
        m.store(sp+0x38,8,done);
        until(done);
        require(rd(owner+0x14)==obj);
        start(0x2cc900);
        m.lo[17]=owner;
        m.store(sp+0x10,8,done);
        until(done);
        require(!rd(owner+0x14) && rd(owner+0x18)==obj);
        start(0x2cc928);
        until(0x488380);
        require(m.lo[31]==0x2cc9b0 && m.lo[4]==obj && m.lo[5]==1);
    }

    // Independent stop at the callback inside 488768, before release.
    start(0x488768);
    m.lo[4]=large;m.lo[5]=2;
    m.store(large+0x234,4,1);
    until(0x488380);
    require(m.lo[31]==0x4887bc && m.lo[4]==large && m.lo[5]==2 && !rd(large+0x234));
    m.status=status;
    std::cerr<<"PAL pool acquisitions and three dispatches OK\n";
}

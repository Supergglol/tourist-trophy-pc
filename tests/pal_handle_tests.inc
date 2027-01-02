// Isolated dispatches from a captured circular handle and its child list.
// The suffix tests do not establish which caller owned the handle in play.
static void checkPalHandles(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,buf=0x1d40000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc,unsigned a0){
        static_cast<State&>(m)=State{};
        m.lo[4]=a0;
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<8192 && m.pc!=pc;++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<"Handle stop "<<std::hex<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    constexpr unsigned handle=0x1a7e490;
    const unsigned owner=rd(handle),head=rd(owner+0xa8),first=rd(rd(head)+8);
    require(rd(handle+4)==handle && rd(handle+8)==handle && rd(handle+12)==rd(owner));
    require(rd(owner+0x5c)==0x5c39b8 && rd(first+0x5c)==0x5c3958);
    unsigned n=0;
    for(unsigned node=rd(head);node!=head;node=rd(node)){
        require(++n<=7 && rd(rd(node)+4)==node && rd(rd(node+4))==node);
        const auto child=rd(node+8);
        require(rd(child+0x58)==owner && rd(child)==rd(owner));
        require(rd(rd(child+0x54)-16)==0);
    }
    require(n==7);
    // Both lookups execute the original list search with an empty string.
    start(0x338118,buf);
    m.lo[5]=owner;
    m.lo[6]=first+0x54;
    until(0x3351d8,0x338158);
    require(m.lo[4]==buf && m.lo[5]==first);
    start(0x338180,owner);
    m.lo[5]=first+0x54;
    m.lo[6]=buf;
    until(0x3351e8,0x3381b8);
    require(m.lo[4]==first && m.lo[5]==buf);
    // A one-byte key misses every child. Follow the fallback into
    // the real accessor and check the returned embedded object address.
    m.store(buf,4,buf+32);
    m.store(buf+16,4,1);
    m.store(buf+32,2,'X');
    start(0x332e20,0);
    m.lo[16]=handle;
    m.lo[17]=buf;
    until(0x3378a0,0x332e50);
    require(m.lo[4]==owner);
    until(0x332e50,0x332e50);
    require(m.lo[2]==owner+0x8c);
    struct Access {unsigned entry,reg,link;};
    for(auto r:{Access{0x332f90,17,0x332fac},Access{0x3330b0,19,0x3330d4},
                Access{0x333170,0,0x3331a4}}){
        start(r.entry,handle);
        if(r.reg)m.lo[r.reg]=handle;
        until(0x3378a0,r.link);
        require(m.lo[4]==owner);
        until(r.link,r.link);
        require(m.lo[2]==owner+0x8c);
    }
    start(0x32cd58,handle);
    until(0x337508,0x3374d4);
    require(m.lo[4]==owner && m.lo[5]==handle && !m.lo[6]);
    // Separate continuation with the same saved registers, without
    // assuming the previous virtual method ran or returned successfully.
    start(0x3374d4,0);
    m.lo[16]=owner;
    m.lo[17]=handle;
    until(0x3376f0,0x3374f4);
    require(m.lo[4]==owner && m.lo[5]==handle && m.lo[6]==10);
    start(0x32cd90,handle);
    until(0x337808,0x32cdc0);
    require(m.lo[4]==owner && m.lo[5]==handle && !rd(handle+36) && !rd(handle+40));
    // Reproduce the factory return suffix with a captured child of
    // this owner and the descriptor stored by its constructor.
    start(0x337a48,0);
    m.lo[16]=sp+0x60;
    m.lo[19]=rd(first+4);
    m.lo[2]=first;
    until(0x3350c8,0x337a78);
    require(rd(sp+0x60)==first && m.lo[4]==first && m.lo[5]==rd(first+4) && m.lo[6]==1);
    for(unsigned pc:{0x1ce2c8,0x32ca48,0x33c3ec,0x33c494}){
        start(pc-(pc==0x1ce2c8?48:44),0);
        m.lo[16]=handle;
        until(0x541e70,pc+8);
        require(m.lo[4]==owner && m.lo[5]==3 && rd(handle)==owner);
    }
    std::cerr<<"PAL handle lookup, accessor and release suffixes OK\n";
}

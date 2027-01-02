// Isolated caller suffixes. Resolve the receiver through both original
// accessors, then construct the script wrapper on private RAM. Stop before
// the event is delivered; no allocator or event handler is replaced.
static void checkPalMessages(Machine& m,Session& session){
    constexpr unsigned done=0x100008,sp=0x1d80000,wrapper=0x1d60000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned entry,unsigned a0,unsigned a1){
        static_cast<State&>(m)=State{};
        m.lo[29]=sp;
        m.lo[31]=done;
        m.lo[28]=0x627370;
        m.lo[4]=a0;
        m.lo[5]=a1;
        m.pc=entry;
    };
    auto until=[&](unsigned target){
        for(unsigned n=0;n<8192 && m.pc!=target;++n)
            if(!session.advance(m))break;
        if(m.pc!=target)std::cerr<<"Message stop "<<std::hex<<m.pc<<" expected "<<target
                                 <<" link "<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==target);
    };
    start(0x11d290,0,0);
    until(0x11d230);
    const unsigned receiver=unsigned(m.lo[5]);
    require(m.lo[31]==0x11d2f0 && receiver==rd(0x5818d4)+0x2b80+0x1dd08);
    require(rd(receiver)==0x5c2cb8 && !m.read(0x5c2cf8,2) && rd(0x5c2cfc)==0x53bd60);
    require(rd(0x11d260)==(0x0c000000u|(0x11d180u>>2)));
    start(0x11d180,wrapper,receiver);
    until(done);
    require(rd(wrapper+4)==0x5a9748 && rd(wrapper+16)==receiver);
    start(0x1208d8,wrapper,0);
    until(0x53bd60);
    require(m.lo[31]==0x2f8b2c && m.lo[4]==receiver && m.lo[5]==sp-0x30);
    require(m.read(sp-0x30,1)==0);
    struct Route {unsigned entry,link,type;};
    for(auto r:{Route{0x11f628,0x2f8c74,3},Route{0x11f790,0x2f8cf4,4},
                Route{0x11f8f8,0x2f8d74,5},Route{0x11fab0,0x2f8ea8,8}}){
        // Use the first real key in each snapshot's GTID index, with the
        // same record layout as 2f5b80. Exercise the full string lookup.
        const unsigned kind=r.type==8?0x22:0x23;
        const unsigned table=rd(rd(0x581248+0x88+4*kind));
        require(rd(table)==0x44495447 && rd(table+12)==kind && rd(table+4));
        const unsigned key=table+16+8*rd(table+4)+rd(table+16)+2;
        const uint64_t expected=(uint64_t(kind)<<32)|rd(table+20);
        start(r.entry,0,0);
        m.store(sp,4,wrapper);
        m.lo[r.type==8?19:18]=key;
        until(0x53bd60);
        require(m.lo[31]==r.link && m.lo[4]==receiver && m.lo[5]==sp-0x40);
        require(m.read(sp-0x40,1)==r.type && m.read(sp-0x38,8)==expected);
    }
    std::cerr<<"PAL message receiver and 5 dispatches OK\n";
}

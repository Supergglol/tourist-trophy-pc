// Isolated callback tests. Do not enter file backends or exit handlers.
static void checkPalCallbacks(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,buf=0x1d50000,done=0x100008;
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
        for(unsigned n=0;n<8192 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<"Callback stop "<<std::hex<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    for(unsigned i=0;i<0x400;i+=4)m.store(buf+i,4,0);
    // Install the callback in the caller, including subobject initialization.
    start(0x1d803c,0);
    m.lo[16]=buf;
    m.fp[20]=0x3f800000;
    until(0x1d89b8,0x1d81d0);
    require(rd(buf+8)==0x1d89b8 && m.fp[20]==0x3f800000 && m.lo[4]==buf);
    // A cached positive size in a descriptor with flag bit zero clear.
    constexpr unsigned row=buf+0x800,desc=row+0x80,data=desc+0x100;
    m.store(row+4,4,desc);
    m.store(row+8,4,0);
    m.store(desc+0x15,1,0);
    m.store(desc+0x36,2,128);
    start(0x1cbb90,row-0xdf0);
    until(0x1cb520,0x529df0);
    require(m.lo[4]==128);
    m.store(row+8,4,data);
    start(0x1cbc50,row-0xdf0);
    until(0x1cb540,0x529e4c);
    require(m.lo[4]==data && m.lo[5]==128);
    // Capture the callback at the direct call and its saved register.
    // Supply a bounded permutation instead of invoking allocation or RNG.
    start(0x1a0230,data);
    m.lo[7]=4;
    m.lo[5]=2;
    m.lo[8]=1;
    until(0x524d38,0x1a0274);
    require(m.lo[23]==0x1a0170 && m.lo[30]==data && m.lo[19]==2);
    const unsigned frame=unsigned(m.lo[29]);
    m.store(frame+4,4,row);
    m.store(row,2,0);
    m.pc=0x524df8;
    until(0x1a0170,0x524e50);
    require(m.lo[4]==data && m.lo[5]==1 && !m.lo[6] && m.lo[16]==2);
    m.store(data,2,0x1234);
    until(0x524e50,0x524e50);
    require(m.read(data,2)==0x3412);
    // The stdio state differs across snapshots. Run the guest initializer
    // only for the uninitialized capture and verify all three descriptors.
    const auto reent=rd(0x5a6a18);
    if(!rd(reent+0x38)){
        start(0x4f8be0,reent);
        until(done,done);
    }
    require(rd(reent+0x38)==1 && rd(reent+0x1dc)==3);
    const auto in=rd(reent+4),out=rd(reent+8);
    for(unsigned i=0;i<3;++i){
        auto file=rd(reent+4+i*4);
        require(file==rd(reent+0x1e0)+88*i && rd(file+0x54)==reent &&
                rd(file+0x1c)==file && rd(file+32)==0x4faf10 && rd(file+36)==0x4faf78);
    }
    m.store(in+16,4,data);
    m.store(in+20,4,64);
    const auto flags=rd(in+12);
    m.store(in+12,4,flags|1); // Line-buffered input also walks open streams.
    start(0x4fab68,in);
    until(0x4fab30,0x4f98c4);
    require(m.lo[4]==in);
    m.store(in+12,4,flags);
    start(0x4fab68,in);
    until(0x4faf10,0x4fac98);
    require(m.lo[4]==in && m.lo[5]==data && m.lo[6]==64 && rd(in)==data);
    m.store(out+16,4,data);
    m.store(out+20,4,64);
    m.store(out,4,data+8);
    start(0x4f8868,out);
    until(0x4faf78,0x4f894c);
    require(m.lo[4]==out && m.lo[5]==data && m.lo[6]==8 && rd(out)==data);
    const auto stream=rd(rd(0x5a6348));
    require(rd(rd(stream+0x50)+0x34)==0x4f13c8);
    start(0x4e9cb0,stream);
    m.lo[5]=~0ull;
    until(0x4f1368,0x4e9cc8);
    require(m.lo[4]==stream && m.lo[5]==~0ull);
    start(0x4ebad0,stream);
    m.lo[5]=48;
    m.lo[6]=7;
    until(0x4f13c8,0x4ebbac);
    require(m.lo[4]==stream && m.lo[6]==7);
    start(0x4ebad0,stream);
    m.lo[5]=32;
    m.lo[6]=16;
    until(0x4f13c8,0x4ebb74);
    require(m.lo[4]==stream && m.lo[6]==16);
    m.store(data,4,0x636261);
    start(0x4e8190,0x5a6348);
    m.lo[5]=data;
    const auto tied=rd(rd(rd(rd(0x5a6348)+4)));
    until(0x4f1308,0x4e8600);
    require(m.lo[4]==tied && rd(rd(tied+0x50)+0x5c)==0x4f1308);
    require(rd(tied+16)==rd(tied+20));
    until(0x4f13c8,0x4e8274);
    require(m.lo[4]==stream && m.lo[5]==data && m.lo[6]==3);
    // Exercise the first reverse-ordered exit callback only. No cleanup.
    const auto head=rd(reent+0x148);
    require(rd(head+4)==32 && rd(head+8+31*4)==0x3a0ad0);
    start(0x4f86b8,1);
    until(0x3a0ad0,0x4f8714);
    require(m.lo[16]==30 && m.lo[17]==head+8+30*4);
    // Two actual linked objects. Execute both trivial methods on the first
    // object and stop before the second object's resource teardown.
    const auto node=rd(0x584160),next=rd(node+8);
    require(rd(0x584128)==1 && rd(next+4)==node && !rd(next+8));
    start(0x42bdf8,0);
    until(0x430d28,0x42c8a8);
    require(m.lo[4]==rd(node));
    until(0x42c8d0,0x42c8c0);
    require(m.lo[4]==rd(node));
    until(0x42c9c8,0x42c8a8);
    require(m.lo[4]==rd(next));
    // Install both tables via the original constructors. Stop before the
    // later resource setup. Check dispatch only, not rendering or physics.
    constexpr unsigned obj=0x1d60000;
    for(unsigned i=0;i<0x1000;i+=4)m.store(obj+i,4,0);
    start(0x354628,obj);
    until(0x47b990,0x354658);
    require(rd(obj+4)==0x5c51a0 && m.lo[4]==obj+0x16c);
    for(unsigned mode:{1u,2u,3u}){
        start(0x38f138,obj);
        m.lo[5]=mode;
        const unsigned link=mode==1?0x38f1d8:mode==2?0x38f258:0x38f320;
        until(0x3548f8,link);
        require(m.lo[4]==obj && rd(obj+0xf0)==(mode==1?1u:2u));
        if(mode==1)require(m.fp[20]==0x44200000 && m.fp[21]==0x43f00000);
        if(mode==2)require(m.fp[20]==0x43700000 && m.fp[22]==0x44200000);
        if(mode==3)require(m.fp[20]==0x43a00000 && m.fp[22]==0x43f00000);
        if(mode!=1){
            // Separate dispatch for the second instance on a split view.
            // The first allocation and setup are outside this suffix test.
            require(m.lo[16]==obj);
            m.pc=mode==2?0x38f28c:0x38f354;
            until(0x3548f8,mode==2?0x38f2a4:0x38f36c);
            require(m.lo[4]==obj);
        }
    }
    constexpr unsigned parent=obj+0x2000,receiver=parent+0x654;
    for(unsigned i=0;i<0x1000;i+=4)m.store(parent+i,4,0);
    start(0x2dac00,parent);
    until(0x215d40,0x2dac68);
    require(rd(receiver)==0x5c2350 && m.lo[4]==parent+0x6d4);
    start(0x2daff0,0);
    m.lo[19]=parent;
    m.lo[16]=parent+0x60;
    until(0x2dcfb8,0x2dcf14);
    require(m.lo[16]==receiver && m.lo[18]==parent+0x60);
    // Independent suffixes with s0 preserved. Do not execute the
    // getters on an unpopulated descriptor.
    for(unsigned i=0;i<4;++i){
        for(unsigned j=0;j<3;++j){
            start(j?0x2dcf10+32*j:0x2dcf14,0);
            m.lo[16]=receiver;
            m.lo[17]=i;
            until(0x2e8e18+48*j,0x2dcf30+32*j);
            require(m.lo[4]==receiver && m.lo[5]==i);
        }
    }
    std::cerr<<"PAL constructor callback suffixes OK\n";
    std::cerr<<"PAL callback dispatch checks OK\n";
}

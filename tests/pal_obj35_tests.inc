static void checkPalObj35(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,obj=0x1c10000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc,unsigned arg){
        static_cast<State&>(m)=State{};
        m.lo[4]=arg;
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<8192 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Obj35 stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    // The base table ends before +bc. Only call 27e408 for the two
    // derived classes whose constructors also initialize +884.
    for(unsigned ctor:{0x27b5f8u,0x27dc80u,0x27d108u}){
        const bool base=ctor==0x27b5f8,derived=ctor==0x27d108;
        start(ctor,obj);
        until(done,done);
        require(rd(obj+24)==(base?0x5be1f0:derived?0x5be2f8:0x5be470));
        require(!rd(obj+0x364) && m.lo[29]==sp);
        start(0x27c128,obj);
        m.lo[5]=obj+0x1000;
        until(base?0x27c1d0:derived?0x27d368:0x27e4d0,0x27c164);
        require(m.lo[4]==obj && rd(obj+0x360)==obj+0x1000);
        until(base?0x532a50:derived?0x532ba8:0x532cf8,0x27c180);
        require(m.lo[4]==obj);
        until(0x1ec4f8,0x27c190);
        require(m.lo[5]==(base?0x5f0fa8:derived?0x5f10b0:0x5f1210));
        require(m.lo[6]==unsigned(base));
        if(base)continue;
        require(!rd(obj+0x884));
        start(0x27e408,obj);
        until(derived?0x27d358:0x27e4c0,0x27e43c);
        require(m.lo[4]==obj);
        until(0x42d368,0x27e44c);
        require(m.lo[5]==(derived?0x5f1098:0x5f11f8) && m.lo[6]==1);
    }
    // Isolate factory selection from the copy suffix. Reuse an existing
    // instance of the selected type instead of invoking the allocator.
    const unsigned host=rd(rd(0x57fd34)+0x84),table=rd(host+100);
    const bool arcade=table==0x5b8160;
    require(arcade || table==0x5bc600);
    const unsigned rec=rd((arcade?0x57f640:0x57fc08)+4),key=rd(rec);
    constexpr unsigned desc=obj+0x2000,wrapper=obj+0x4000;
    for(unsigned i=0;i<32;++i)m.store(desc+16+i,1,m.read(key+i,1));
    for(unsigned i=0;i<0x810;i+=4)m.store(desc+0x148+i,4,rd(host+0xd200+i));
    m.store(wrapper+0x138,4,desc);
    start(0x27a1a8,wrapper);
    until(arcade?0x258968:0x271a10,0x258ef0);
    require(rd(rec+8)==m.pc);
    start(0x27a1c8,0);
    m.lo[2]=host;
    m.lo[17]=wrapper;
    until(0x1d73d8,0x27a1ec);
    require(m.lo[4]==host && m.lo[5]==desc+0x148);
    until(0x27a1ec,0x27a1ec);
    for(unsigned i=0;i<0x810;i+=4)require(rd(host+0xd200+i)==rd(desc+0x148+i));
    // Stack callback built after 247434. Keep the optional provider
    // null and retain the guest's pointer at +28 through both wrappers.
    start(0x24743c,0);
    m.lo[20]=obj;
    m.lo[22]=sp+0x840;
    m.store(sp+0x834,4,obj);
    until(0x2551e8,0x24e880);
    require(m.lo[5]==sp+0x840 && rd(sp+0x868)==sp+0xc50);
    require(rd(sp+0xc50)==0x5b8118 && !rd(sp+0xc54));
    const unsigned frame=sp-16-0x690;
    m.pc=0x2552b8;
    m.lo[29]=frame;
    m.lo[16]=m.lo[5];
    m.lo[21]=obj;
    m.store(obj+0x10dc,4,2);
    until(0x31c118,0x255378);
    require(rd(frame+0x55c)==sp+0xc50);
    m.pc=0x25550c;
    m.lo[3]=m.lo[4]=rd(frame+0x55c);
    m.lo[16]=frame;
    m.lo[17]=sp+0x840;
    until(0x238bf8,0x255540);
    require(m.lo[4]==sp+0xc50 && m.lo[5]==frame);
    until(0x255540,0x255540);
    require(!m.lo[2] && m.lo[29]==frame);
    std::cerr<<"PAL obj35 OK\n";
}

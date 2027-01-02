// Real STRB records from each RAM image. Stop after the nested constructor
// returns. The parent's frame actions run later and are not credited here.
static void checkPalChildScript(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,parent=0x1c16000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto until=[&](unsigned pc){
        for(unsigned n=0;n<131072 && m.pc!=pc;++n){
            require(m.pc!=0x33c390);
            if(!session.advance(m))break;
        }
        if(m.pc!=pc)
            std::cerr<<std::hex<<"Child script stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<std::dec<<"\n";
        require(m.pc==pc);
    };
    const unsigned source=rd(0x928210+0x5c)==0x5c3958?0x928210:0x928390;
    const unsigned data=rd(source),table=rd(data+0x30),buttons=rd(data+0xa0);
    require(rd(source+0x5c)==0x5c3958 && rd(data)==0x42525453 && rd(data+12)==data);
    require(rd(data+0x34)==51 && rd(data+0xa4)==6 && rd(source+4)==rd(table));
    // Both adjacent STRB resources have button arrays. Check every
    // nonnegative state index, including repeated descriptor references.
    unsigned valid=0;
    for(unsigned resource:{data,data+0xf180}){
        require(rd(resource)==0x42525453 && rd(resource+12)==resource);
        const unsigned n=rd(resource+0xa4);
        require(n==(resource==data?6u:2u));
        for(unsigned i=0;i<n;++i){
            const auto group=rd(resource+0xa0)+i*20;
            for(unsigned k=0;k<8;k+=2){
                const auto idx=unsigned(m.read(group+k,2));
                if(idx==0xffff)continue;
                require(idx<rd(resource+0x34));
                const auto frame=rd(resource+0x30)+36*idx;
                require(rd(frame+4)>0 && rd(frame+12)==0);
                ++valid;
            }
        }
    }
    require(valid==(source==0x928210?26u:32u));
    for(unsigned i=0;i<5;++i){
        const unsigned script=table+36*(7+4*i),record=rd(script),button=buttons+20*i;
        require(rd(script+4)==2 && rd(script+12)==2 && rd(record)==6 && rd(record+4)==1+(i<<16));
        const unsigned index=unsigned(m.read(button+6,2)),desc=table+index*36;
        require(index==31+4*i && rd(desc+4)==1 && !rd(desc+12));
        const unsigned root=parent+0x200*i,handle=root+0xb0;
        m.store(handle,4,0);
        m.store(handle+4,4,handle);
        m.store(handle+8,4,handle);
        m.store(handle+12,4,data);
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.lo[4]=root;
        m.lo[5]=data;
        m.lo[6]=script;
        m.lo[7]=handle;
        m.pc=0x337328;
        until(0x33c2d8);
        const auto owner=unsigned(m.lo[4]);
        const auto link=unsigned(m.lo[31]);
        require(rd(owner)==data && rd(owner+4)==record && rd(owner+0x58)==root);
        require(rd(owner+0x5c)==0x5c3a18 && !rd(owner+0x80));
        until(0x337328);
        const auto child=unsigned(m.lo[4]);
        require(m.lo[31]==0x33c364 && m.lo[5]==data && m.lo[6]==desc);
        require(m.lo[7]==handle && m.lo[9]==root);
        until(0x33c364);
        require(!rd(owner+0x80) && rd(child+0x60)==desc && rd(child+0x5c)==0x5c39b8);
        until(link);
        require(rd(owner+0x80)==child && rd(child+0x58)==root);
    }
    std::cerr<<"PAL captured child scripts OK\n";
}

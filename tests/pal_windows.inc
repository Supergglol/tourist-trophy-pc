// Inside checkPalServices. Exercise physical RAM <-> installed kernel aliases.
{
    // Independent TLBWR fixture. No live Random clock is assumed.
    const State before=m;
    const auto savedWired=m.wired;
    unsigned savedTlb[48][4];
    uint32_t savedCp0[11];
    std::memcpy(savedTlb,m.tlb,sizeof savedTlb);
    std::memcpy(savedCp0,m.palCp0,sizeof savedCp0);
    m.wired=31;
    m.lo[4]=0;m.lo[5]=0x31234007;m.lo[6]=0x81;m.lo[7]=0xc1;
    m.lo[31]=0x12345678;
    m.pc=0x80075038;
    for(unsigned n=0;n<12 && m.pc!=0x800750ac;++n)require(executeBlock(m));
    require(m.pc==0x800750ac && !m.palTlbRandomSample);
    for(unsigned sample:{0u,30u,48u}){
        if(sample)m.palTlbRandomSample=sample;
        bool rejected=false;
        try{executeBlock(m);}
        catch(const std::runtime_error& e){
            rejected=std::string(e.what())==(sample?"PAL TLBWR invalid CP0.Random sample":
                                                    "PAL TLBWR missing CP0.Random sample");
        }
        require(rejected && m.pc==0x800750ac && !m.palTlbRandomSample);
        require(!std::memcmp(m.tlb,savedTlb,sizeof savedTlb));
    }
    for(unsigned slot=31;slot<48;++slot){
        m.pc=0x800750ac;
        m.palCp0[0]=0x80000000u;
        m.palTlbRandomSample=slot;
        require(executeBlock(m) && m.pc==0x800750b0 && !m.palTlbRandomSample);
        require(m.palCp0[0]==0x80000000u);
        for(unsigned j=0;j<4;++j)require(m.tlb[slot][j]==m.lo[4+j]);
        require(executeBlock(m) && m.pc==0x800750c0 && m.lo[2]==slot);
        require(executeBlock(m) && m.pc==0x12345678);
        std::memcpy(m.tlb[slot],savedTlb[slot],sizeof savedTlb[slot]);
        require(!std::memcmp(m.tlb,savedTlb,sizeof savedTlb));
    }
    std::memcpy(m.palCp0,savedCp0,sizeof savedCp0);
    m.wired=savedWired;
    static_cast<State&>(m)=before;
}
{
    // Load through the table pointer. The taken BNEL delay slot increments
    // the index across the private storage boundary without remapping it.
    const auto savedPC=m.pc;
    const auto savedRA=m.lo[31];
    m.lo[31]=0x12345678;
    m.pc=0x8007506cu;
    require(executeBlock(m) && m.pc==0x800750c0u);
    require(executeBlock(m) && m.pc==0x12345678u);
    m.lo[31]=savedRA;
    uint64_t saved[7];
    for(unsigned i=2;i<=7;++i)saved[i-2]=m.lo[i];
    saved[6]=m.lo[16];
    const auto before=m.read(0x74780,4);
    m.store(0x74780,4,0x80000001u);
    m.pc=0x80074020u;
    require(executeBlock(m) && m.pc==0x80074040u && m.lo[3]==0xffffffff80074780ull);
    m.lo[4]=0xffffffff800747a7ull;
    m.lo[16]=0;
    require(executeBlock(m) && m.pc==0x80074064u && m.lo[2]==0xffffffff80000001ull);
    require(m.lo[3]==0xffffffff80074780ull && m.lo[4]==0xffffffff800747a8ull);
    m.store(0x74780,4,before);
    for(unsigned i=2;i<=7;++i)m.lo[i]=saved[i-2];
    m.lo[16]=saved[6];
    m.pc=savedPC;
}
{
    constexpr uint32_t bases[]={0x80074000u,0x80075000u,0x80076000u};
    constexpr uint32_t sizes[]={0x7a8,0x330,0x740};
    for(unsigned i=0;i<3;++i){
        const uint32_t base=bases[i], end=base+sizes[i];
        if(i)require(bases[i-1]+sizes[i-1]<=base);
        require(!Machine::palKernelWindow(base,0) && !Machine::palKernelWindow(base,3));
        for(unsigned n:{1u,2u,4u,8u}){
            require(!Machine::palKernelWindow(base-n,n) && !Machine::palKernelWindow(end,n));
            if(n>1)require(!Machine::palKernelWindow(end-n+1,n));
            for(uint32_t addr:{base,end-n}){
                const auto physical=addr-0x80000000u;
                const auto before=m.read(physical,n);
                const uint64_t marker=0xfedcba9876543210ull>>(64-8*n);
                m.store(addr,n,marker);
                require(m.read(physical,n)==marker);
                m.store(physical,n,before);
                require(m.read(addr,n)==before);
            }
        }
    }
}

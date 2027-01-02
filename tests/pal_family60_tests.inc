// Isolated constructors in a private RAM image. Never call the scheduler
// through the two final lifecycle hooks in this fixture.
static void checkPalFamily60(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,obj=0x1c50000;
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
            std::cerr<<std::hex<<"Family60 stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    // Both aggregate constructors are run through their original returns.
    for(bool four:{false,true}){
        const unsigned count=four?4:2,stride=four?0x70:0x30;
        start(four?0x1c0fd0:0x1b9f08,obj);
        for(unsigned i=0;i<count;++i){
            const unsigned item=obj+32+i*stride;
            if(four){
                until(0x1c61e8,0x1c1064);
                require(m.lo[4]==item && !m.lo[5] && !m.lo[6]);
                until(0x1c61f8,0x1c1084);
                require(m.lo[4]==item && m.lo[5]==128 && m.lo[6]==128 && !rd(item+4));
            }
            const unsigned link=four?0x1c10a8:0x1b9f7c;
            until(0x1c6208,link);
            require(m.lo[4]==item && !m.lo[5] && !m.lo[6]);
            require(rd(item+20)==(four?0x5b3a90:0x5b3e70));
            until(link,link);
            require(!m.read(item+1,1) && !m.read(item+2,1));
            if(four)require(rd(item+8)==0x00800080 && rd(item+0x6c)==i);
        }
        until(done,done);
        require(m.lo[29]==sp);
    }
    // 107720 passes the live receiver to 1a1b10. At 1a1ba0 it becomes
    // the second argument of 1a48e8. Follow its stores without the locks.
    const unsigned owner=rd(0x57fd34),parent=rd(owner+0x84);
    const unsigned table=rd(parent+0x64);
    require((table==0x5b8160 || table==0x5bc600) && rd(parent+0x6c)==owner);
    start(0x1a492c,obj);
    m.lo[21]=obj;
    m.lo[22]=obj+0x70;
    m.lo[23]=obj+0x2f4;
    m.store(sp,4,parent);
    until(0x1d3068,0x1a4948);
    require(rd(obj+0x64)==0x5b1318 && rd(obj+0x6c)==parent);
    m.pc=0x1a4948;
    until(0x1c9390,0x1a4a4c);
    require(rd(obj+0x2f4)==0x5b5cb8 && !rd(obj+0x380));
    constexpr unsigned sub=obj+0xbf80;
    m.pc=0x1a4adc;
    m.lo[16]=sub;
    until(0x1d3470,0x1a4b20);
    require(rd(sub+0xd04)==obj+0x2f4 && rd(sub)==0x5b4dc8);
    start(0x1a4b78,obj);
    m.lo[5]=2;
    until(0x259388,0x1a4bb4);
    require(m.lo[4]==parent && m.lo[5]==2);
    m.pc=0x1a4bb4;
    until(table==0x5b8160?0x2586f0:0x284d10,0x1a4bd0);
    require(m.lo[4]==parent);
    // Isolate both float getters. Their index was zeroed by the constructor.
    start(0x1a524c,sub);
    m.lo[16]=sub;
    m.lo[17]=obj;
    m.lo[19]=obj+0x70;
    until(0x1e60a0,0x1d164c);
    require(m.lo[4]==obj+0x2f4);
    until(0x1e60c0,0x1d167c);
    require(m.lo[4]==obj+0x2f4 && rd(obj+0x294)==rd(obj+0x334));
    until(0x1009d8,0x1a52c0);
    require(m.lo[4]==obj && rd(obj+0x298)==rd(obj+0x338));
    m.pc=0x1a52c0;
    until(0x33ffd0,0x1a52d8);
    require(m.lo[4]==obj);
    // The owner vector retains both the embedded object and its data
    // source. Verify the adjusted pointer through both RTTI callers.
    const unsigned list=rd(owner+0x60),items=rd(list+8),item=rd(items);
    const unsigned dst=rd(item+0x4840),src=rd(dst);
    require(rd(list)>=1 && dst==item+0x12c0 && src==item+0x4850);
    require(rd(src)==0x5bdef0 && rd(dst+8)==0x5b24d0);
    const auto old48=rd(dst+0x3548),old4c=rd(dst+0x354c);
    start(0x26b1d0,item);
    until(0x1acde0,0x26b20c);
    const auto value=unsigned(m.lo[5]);
    require(m.lo[4]==dst && (value&255)==m.read(item+0xff0,1));
    until(done,done);
    require(m.lo[29]==sp && rd(dst+0x3548)==value && !rd(dst+0x354c));
    m.store(dst+0x3548,4,old48);
    m.store(dst+0x354c,4,old4c);
    for(bool first:{true,false}){
        if(first){
            start(0x1a5168,0);
            // 1a513c loads the parent from the constructed receiver.
            m.lo[6]=rd(obj+0x6c);
            m.lo[20]=obj+0x388;
            m.lo[30]=m.lo[22]=0x520000;
        }else start(0x1d0e50,parent);
        const unsigned link=first?0x1a51b4:0x1d0ef0;
        until(0x511288,link);
        require(m.lo[9]==dst && m.lo[4]==0x525f10 && m.lo[5]==0x525f10);
        until(link,link);
        require(m.lo[2]==dst);
        until(0x1acc70,first?0x1a51d8:0x1d0f14);
        require(m.lo[4]==dst && rd(dst)==(first?obj+0x388:parent+0x38bd4));
        m.store(dst,4,src);
    }
    const unsigned saved40=rd(dst+0x3540),saved44=rd(dst+0x3544);
    start(0x26afb8,item);
    until(0x279388,0x1accb4);
    require(m.lo[4]==src && rd(dst)==src && m.lo[18]==dst);
    m.pc=0x1accc0;
    until(0x1adbd8,0x1accd8);
    require(m.lo[4]==dst);
    m.pc=0x1acd2c;
    until(0x1ac2d8,0x1ae184);
    require(m.lo[4]==dst && m.lo[18]==1);
    m.store(dst+0x3540,4,saved40);
    m.store(dst+0x3544,4,saved44);
    // Copy source is not dereferenced before the first method. The
    // second check starts after the copy helpers, with the same receiver.
    start(0x26b220,item);
    m.lo[5]=dst;
    until(0x1abe08,0x1abcb0);
    require(m.lo[4]==dst && m.lo[17]==dst);
    m.pc=0x1abd28;
    until(0x1acc70,0x1abd40);
    require(m.lo[4]==dst);
    // The nonzero-index branch has a second item only in the first RAM.
    if(rd(list)>1){
        const unsigned second=rd(items+4),other=rd(second+0x4840);
        require(other==second+0x12c0 && rd(other+8)==0x5b24d0);
        start(0x1e5638,0);
        m.lo[23]=owner;
        m.lo[6]=4;
        m.lo[19]=123;
        until(0x2effe8,0x1e5654);
        require(m.lo[16]==second);
        m.pc=0x1e5654;
        const auto a=rd(other+0x3548),b=rd(other+0x354c);
        until(0x1acde0,0x1e5674);
        require(m.lo[4]==other && m.lo[5]==123);
        until(0x1e5674,0x1e5674);
        require(rd(other+0x3548)==123 && !rd(other+0x354c));
        m.store(other+0x3548,4,a);
        m.store(other+0x354c,4,b);
    }
    std::cerr<<"PAL family60 OK\n";
}

// Negative witnesses for 2cbf60 and 489138. No synthetic callback is installed.
static void checkPalReg8(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,copy=0x1c60000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc){
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc){
        for(unsigned n=0;n<32768 && m.pc!=pc;++n){
            require(m.pc!=0x2cbf60 && m.pc!=0x489138);
            if(!session.advance(m))break;
        }
        if(m.pc!=pc)std::cerr<<std::hex<<"Reg8 stop "<<m.pc<<" expected "<<pc<<std::dec<<"\n";
        require(m.pc==pc);
    };
    // Both direct callers supply a null function and a zero relocation
    // mode. Rebase the original descriptor arrays, not their payloads.
    unsigned descriptors=0;
    for(bool seq:{false,true}){
        const unsigned src=rd(seq?0x62a5b4:0x580d18),count=seq?10:29;
        const unsigned bytes=seq?0x304:0x63c;
        require(rd(src)==(seq?0x5145534d:0x5344414d) && rd(src+8)==src && rd(src+12)==count);
        for(unsigned i=0;i<bytes;i+=4)m.store(copy+i,4,rd(src+i));
        const unsigned link=seq?0x2cc69c:0x2cb880;
        start(seq?0x2cc67c:0x2cb868);
        m.lo[5]=m.lo[6]=~0ull;
        m.store(sp+(seq?0x110:0x80),4,copy);
        until(0x2cbef8);
        require(m.lo[31]==link && m.lo[4]==copy && !m.lo[5] && !m.lo[6]);
        until(link);
        require(m.lo[29]==sp && rd(copy+8)==copy);
        unsigned off=20+count*8;
        for(unsigned i=0;i<count;++i){
            const auto group=20+8*i,num=rd(src+group+4);
            require(rd(src+group)==src+off && rd(copy+group)==copy+off && rd(copy+group+4)==num);
            for(unsigned j=0;j<num;++j,off+=24){
                require(off+24<=bytes);
                for(unsigned k=0;k<20;k+=4)
                    require(rd(copy+off+k)==rd(src+off+k)-src+copy);
                require(rd(copy+off+20)==rd(src+off+20));
                ++descriptors;
            }
        }
        require(off==bytes);
    }
    require(descriptors==84);
    // Registration writes at +50+12*n belong to 488eec, not the
    // adjacent +54+12*n slots tested by 489138.
    constexpr unsigned manager=0x59b150;
    for(unsigned entry:{0x488b1cu,0x485e7cu,0x486cbcu}){
        start(entry);
        until(0x48fea0);
    }
    constexpr unsigned handlers[]={0,0x488ab8,0x488ab8,0,0x485db0,0x486c68,0};
    for(unsigned i=0;i<7;++i){
        require(rd(manager+80+12*i)==handlers[i] && !rd(manager+84+12*i));
    }
    for(unsigned i=0;i<46;++i){
        const unsigned record=manager+168+232*i,kind=rd(record+48);
        require(rd(record+8)==manager && kind<7 && handlers[kind]);
        start(0x48a0e8);
        m.lo[4]=record;
        until(0x476978);
        require(m.lo[16]==record && m.lo[17]==manager);
        m.pc=0x488ecc; // isolate post-lock dispatch, stop before invoking handler
        until(handlers[kind]);
        require(m.lo[4]==record && m.lo[31]==0x488ef4);
    }
    std::cerr<<"PAL registry guards OK\n";
}

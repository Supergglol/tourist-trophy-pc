// Private RAM only. Stop at the actual indirect transfer, before the
// selected allocator/destructor can touch any live resource.
static void checkPalRegistry(Machine& m,Session& session){
    constexpr unsigned done=0x100008,sp=0x1d80000,object=0x1d00000;
    auto start=[&](unsigned entry,unsigned a0,unsigned a1=0,unsigned a2=0){
        static_cast<State&>(m)=State{};
        m.lo[29]=sp;
        m.lo[31]=done;
        m.lo[28]=0x627370;
        m.lo[4]=a0;
        m.lo[5]=a1;
        m.lo[6]=a2;
        m.pc=entry;
    };
    auto until=[&](unsigned target){
        for(unsigned n=0;n<8192 && m.pc!=target;++n){
            if(!session.advance(m))break;
        }
        if(m.pc!=target)std::cerr<<"Registry stop "<<std::hex<<m.pc<<" expected "<<target<<" link "<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==target);
    };
    auto rd=[&](unsigned a){return unsigned(m.read(a,4));};
    constexpr unsigned keyBuffer=sp-0x20000;
    unsigned count=0;
    std::unordered_set<unsigned> visited;
    for(unsigned node=rd(0x57f674);node;node=rd(node)){
        require(visited.insert(node).second);
        const unsigned rec=rd(node+4),key=rd(rec);
        require(key>=0x580000 && key<0x620000);
        // Use another address for the same key to exercise byte comparisons.
        unsigned len=0;
        do{
            require(len<256);
            m.store(keyBuffer+len,1,m.read(key+len,1));
        }while(m.read(key+len++,1));
        for(unsigned mode:{0u,1u}){
            const auto target=rd(rec+8+4*mode);
            require(target>=0x100000 && target<0x580000 && !(target&3));
            start(0x258e90,keyBuffer,mode?object+0x100:0,object+0x200);
            until(target);
            require(m.lo[31]==(mode?0x258f08:0x258ef0));
            if(mode)require(m.lo[4]==object+0x100 && m.lo[5]==object+0x200);
        }
        ++count;
    }
    require(count==19);
    // Independent destruction paths with a real SCES owner from 274248.
    constexpr unsigned wrapper=sp-0x30000;
    m.store(wrapper+0x6c,4,object);
    start(0x1a196c,0);
    m.lo[17]=wrapper;
    until(0x2742e8);
    require(m.lo[31]==0x1a1994 && m.lo[4]==object && m.lo[5]==3);
    m.store(wrapper+0xa8,4,wrapper);
    start(0x1a1e8c,0);
    m.lo[16]=wrapper;
    until(0x2742e8);
    require(m.lo[31]==0x1a1eb4 && m.lo[4]==object && m.lo[5]==3);
    std::cerr<<"PAL owner release suffixes OK\n";
    m.store(keyBuffer,1,0);
    start(0x258e90,keyBuffer);
    until(done);
    require(!m.lo[2] && m.lo[29]==sp);
    std::cerr<<"PAL registry 19 pairs and miss OK\n";

    // The owner constructed by the caller holds its list at +0x60.
    // Construct it and invoke the original setter on a fresh owner.
    constexpr unsigned list=object+0x2000,child=object+0x4000;
    start(0x1d6778,list);
    until(done);
    require(rd(list+32)==0x5b5c50 && rd(list+4)==6 && rd(list+8)==list+36);
    require(!rd(object+96));
    start(0x2745b8,object,list);
    until(done);
    require(rd(object+96)==list);
    start(0x274368,object,0);
    until(0x26daf8);
    require(m.lo[31]==0x27439c && m.lo[4]==list);
    // Seed the original free-list slot for the non-allocating branch.
    start(0x26ac08,child);
    until(done);
    require(rd(child+0x55b8)==0x5bb430);
    m.store(list+28,4,child);
    start(0x26e978,0);
    m.lo[2]=1;
    m.lo[18]=object;
    m.lo[20]=list;
    until(0x26da60);
    require(m.lo[31]==0x26e99c && m.lo[4]==list);
    until(0x26d9d8);
    require(m.lo[31]==0x26e9c0 && m.lo[4]==list && m.lo[5]==child && !rd(list+28));
    until(0x26e9c0);
    require(rd(list)==1 && rd(list+36)==child && rd(child+20)==0 && !m.lo[2]);
    // A one-element list selects the add path; argument 6 is null.
    constexpr unsigned next=child+0x6000;
    start(0x26ac08,next);
    until(done);
    m.store(list+28,4,next);
    start(0x274fa8,object,0,0);
    until(0x26da60);
    require(m.lo[31]==0x275040 && m.lo[4]==list);
    until(0x26d9d8);
    require(m.lo[31]==0x275060 && m.lo[4]==list && m.lo[5]==next);
    until(0x275060);
    require(rd(list)==2 && rd(list+40)==next && rd(next+20)==1 && m.lo[2]==1);
    // Independent cleanup suffix with a constructed receiver. Do not
    // free it: the preceding insertion has succeeded in this fixture.
    start(0x26e9e8,0);
    m.lo[16]=next;
    until(0x26ae30);
    require(m.lo[31]==0x26ea08 && m.lo[4]==next && m.lo[5]==3);
    struct Owned {unsigned ctor,set,release,offset,field,target,link;};
    for(auto r:{Owned{0x2f2d28,0x274490,0x274448,0x70,0xb4,0x2f2d60,0x27447c},
                Owned{0x2648f8,0x274638,0x2745f0,0x80,0xd4,0x264990,0x274624}}){
        const unsigned ptr=next+0x6000+r.offset*32;
        start(r.ctor,ptr);
        until(done);
        require(rd(rd(ptr+r.field)+12)==r.target && !rd(object+r.offset));
        start(r.set,object,ptr);
        until(done);
        require(rd(object+r.offset)==ptr);
        start(r.release,object);
        until(r.target);
        require(m.lo[31]==r.link && m.lo[4]==ptr && m.lo[5]==3);
    }
    start(0x2744c8,object);
    until(0x1d67b8);
    require(m.lo[31]==0x2744fc && m.lo[4]==list && m.lo[5]==3);
    std::cerr<<"PAL list constructor, insert and release dispatch OK\n";
}

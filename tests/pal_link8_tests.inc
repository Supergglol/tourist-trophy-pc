// Execute both original allocation paths through 337328 and publication,
// with an empty descriptor so no script body re-enters the owner. Heap
// allocations remain in disposable guest RAM. Run last in each snapshot.
static void checkPalLink8(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,owner=0x1c30000;
    constexpr unsigned data=owner+0x2000,desc=data+0x200,index=data+0x300;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<32768 && (m.pc!=pc || m.lo[31]!=link);++n){
            if(!session.advance(m))break;
        }
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Link8 stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    for(bool child:{false,true}){
        const unsigned handle=child?owner+0x80:owner;
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        for(unsigned j=0;j<0x400;j+=4)m.store(data+j,4,0);
        m.store(handle,4,0);
        m.store(handle+4,4,handle);
        m.store(handle+8,4,handle);
        m.store(data+0x30,4,desc);
        if(child){
            m.store(owner+0x74,4,0);
            m.store(owner+0x78,4,owner+0x74);
            m.store(owner+0x7c,4,owner+0x74);
            m.store(owner,4,data);
            m.store(owner+4,4,desc);
            m.store(owner+0x58,4,0);
            m.store(owner+0x60,4,0);
            m.store(data+0xa0,4,index);
            m.lo[4]=owner;
            m.lo[5]=handle;
            m.pc=0x33c2d8;
        }else{
            m.store(owner+12,4,data);
            m.lo[16]=owner;
            m.lo[21]=0;
            m.pc=0x32ca1c;
        }
        const unsigned allocRet=child?0x33c334:0x32ca78;
        until(0x511758,allocRet);
        require(m.lo[4]==0xac && !rd(handle));
        until(allocRet,allocRet);
        const auto object=unsigned(m.lo[2]);
        require(object && !rd(handle));
        const unsigned ctorRet=child?0x33c364:0x32ca98;
        until(0x337328,ctorRet);
        require(m.lo[4]==object && m.lo[5]==data && m.lo[6]==desc && m.lo[7]==handle);
        until(ctorRet,ctorRet);
        require(!rd(handle) && rd(handle+4)==handle && rd(handle+8)==handle);
        require(rd(object+0x5c)==0x5c39b8 && rd(object+0x60)==desc);
        require(rd(object+0x90) && rd(object+0xa8));
        if(child){
            until(done,done);
            require(rd(handle+8)==owner+0x74 && rd(owner+0x74)==object);
        }else until(0x32cd58,0x32caf8);
        require(rd(handle)==object);
        // A type-zero resource with no script actions. Check node
        // insertion through the guest allocator, including the actual
        // non-aliasing condition before the guarded temporary release.
        const unsigned head=rd(object+0xa8);
        require(rd(head)==head && rd(head+4)==head);
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.lo[4]=owner+0x180;
        m.lo[5]=object;
        m.lo[6]=data+0x100;
        m.lo[7]=handle;
        m.pc=0x337968;
        until(0x4766d8,0x337a8c);
        const unsigned local=sp-0xc0+0x60;
        const auto item=rd(local);
        require(rd(item+0x5c)==0x5c3958 && rd(local+4)==local && rd(local+8)==local);
        until(0x337a8c,0x337a8c);
        const auto node=unsigned(m.lo[2]);
        require(node && node+8!=local);
        until(0x337b20,0x337a8c);
        // 337ae0 loads the pre-insertion iterator, stored in the branch
        // delay slot at 337af0. In an empty list that iterator is end().
        require(rd(local-0x60)==head && rd(owner+0x180)==head);
        require(rd(local+4)==local && rd(local+8)==node+8 && rd(node+8)==item);
        until(done,done);
        require(m.lo[29]==sp && rd(head)==node && rd(head+4)==node);
        require(rd(node)==head && rd(node+4)==head && rd(owner+0x180)==head);
    }
    std::cerr<<"PAL link8 allocations OK\n";
}

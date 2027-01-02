// Negative witnesses only. Neither call is resolved by these tests. The
// overwrite guards below require a populated handle after construction,
// although both paths enter allocation with the handle empty. Reentrancy
// and effects of the actual constructor remain separate questions.
static void checkPalH10(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,owner=0x1c30000;
    constexpr unsigned object=owner+0x1000,data=owner+0x2000,desc=data+0x200,index=data+0x300;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<128 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Handle guard stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    for(bool child:{false,true}){
        const unsigned handle=child?owner+0x80:owner;
        static_cast<State&>(m)=State{};
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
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
            m.store(owner+0x60,4,0);
            m.store(desc+6,2,0);
            m.store(data+0xa0,4,index);
            m.store(index,4,0);
            m.store(index+6,2,0);
            m.lo[4]=owner;
            m.lo[5]=handle;
            m.pc=0x33c2d8;
        }else{
            m.store(owner+12,4,data);
            m.lo[16]=owner;
            m.pc=0x32ca1c;
        }
        const unsigned allocRet=child?0x33c334:0x32ca78;
        until(0x511758,allocRet);
        require(m.lo[4]==0xac && !rd(handle) && rd(handle+4)==handle && rd(handle+8)==handle);
        // Check the argument assembly with storage supplied by the test.
        m.pc=allocRet;
        m.lo[2]=object;
        const unsigned ctorRet=child?0x33c364:0x32ca98;
        until(0x337328,ctorRet);
        require(m.lo[4]==object && m.lo[5]==data && m.lo[6]==desc && m.lo[7]==handle);
        // Independent conditional continuation. Do not execute or credit
        // 337328, the allocator, or either of the two indirect destructors.
        require(!rd(handle));
        m.pc=ctorRet;
        if(child){
            until(done,done);
            // 33c410..424 writes the new link's two fields and only
            // the old handle's +8. Its +4 remains the original self-link.
            require(rd(handle)==object && rd(handle+4)==handle && rd(handle+8)==owner+0x74);
            require(rd(owner+0x74)==object && rd(owner+0x78)==handle && rd(owner+0x7c)==handle);
        }else{
            until(0x32cd58,0x32caf8);
            require(rd(handle)==object && rd(handle+4)==handle && rd(handle+8)==handle);
        }
    }
    std::cerr<<"PAL empty handle guards OK\n";
}

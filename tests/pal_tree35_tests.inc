// The live +24 dictionary is empty. The sibling dictionary at +28
// supplies a complete nonempty input of the same type in a private owner.
// This does not claim that a scene file ever populated +24 that way.
static void checkPalTree35(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,obj=0x1c40000;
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
            std::cerr<<std::hex<<"Tree35 stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    const unsigned owner=rd(0x582484),empty=rd(owner+0x24),tree=rd(owner+0x28);
    require(rd(owner+4)==0x5c56c0 && rd(tree+4)==0x5dbd60 && rd(empty+4)==rd(tree+4));
    require(rd(empty+20)==rd(tree+20) && !rd(empty+32) && rd(tree+32));
    const unsigned head=rd(tree+28),node=rd(head+8),entry=rd(node+20),target=rd(entry+12);
    require(rd(rd(empty+28)+8)==rd(empty+28) && node!=head && !rd(node+8));
    require(rd(node+16)==rd(entry+8) && rd(entry+8)==rd(target+16));
    require(rd(entry+4)==0x5dc708 && rd(target+4)==0x5a8b90);
    const auto refs=rd(target);
    m.store(obj+0x20,4,rd(owner+0x20));
    m.store(obj+0x24,4,tree);
    start(0x35b548,obj);
    until(0x36c7d8,0x35b5c0);
    const unsigned frame=sp-0xf0,out=frame+32;
    require(rd(frame)==node && rd(frame+16)==head && m.lo[4]==out);
    // Isolate the assignment with an empty output smart pointer, avoiding
    // allocation and destruction of the previous pointee. 44f820 itself
    // supplies the receiver of the next virtual call through its store.
    m.store(out,4,0);
    m.pc=0x35b5c0;
    until(0x44f820,0x35b5f4);
    require(m.lo[4]==entry && m.lo[5]==out && m.lo[6]==frame+48 && !rd(frame+48));
    until(0x369bb8,0x35b62c);
    require(rd(out)==target && m.lo[4]==target && m.lo[5]==rd(owner+32));
    require(rd(target)==refs+1);
    // Test the post-lookup consumers with this live dictionary value.
    // This does not establish a match for the original script's key.
    // Construct the two output objects in private space, as in the
    // allocation continuations at 4408b4 and 452038.
    constexpr unsigned dest=obj+0x200,slot=obj+0x300,found=obj+0x400,lookupKey=obj+0x420;
    m.store(found,4,0);
    m.store(lookupKey,4,rd(node+16));
    start(0x447cf8,tree);
    m.lo[5]=found;
    m.lo[6]=lookupKey;
    until(0x461be0,0x4461c8);
    require(m.lo[6]==tree && m.lo[7]==lookupKey);
    // Exercise the uncached tree search separately from the lock/cache.
    m.store(m.lo[19],4,0);
    m.lo[16]=tree+24;
    m.pc=0x44621c;
    until(0x461cb8,0x4462b0);
    require(rd(m.lo[7])==entry);
    m.pc=0x4462b0;
    until(0x44f820,0x447d88);
    require(m.lo[4]==entry && m.lo[5]==found);
    until(0x447d88,0x447d88);
    require(rd(found)==target);
    for(bool stringResult:{false,true}){
        start(stringResult?0x451b58:0x4406c0,dest);
        m.lo[5]=stringResult?0x58f860:0;
        until(done,done);
        require(rd(dest+4)==(stringResult?0x5dc778:0x5db238));
        m.store(slot,4,dest);
        start(stringResult?0x431f00:0x431a30,0);
        m.lo[19]=found;
        m.lo[stringResult?17:16]=slot;
        m.lo[22]=1;
        const unsigned link=stringResult?0x431f28:0x431a58;
        until(0x44aa20,link);
        require(m.lo[4]==target && m.lo[5]==slot && m.lo[6]==1);
        until(link,link);
        require(rd(slot)==dest);
        if(stringResult){
            until(0x451fc0,0x431f4c);
            require(m.lo[4]==dest);
            until(0x431f4c,0x431f4c);
            require(m.lo[2]==0x605c10 && !m.read(m.lo[2],1));
        }
    }
    start(0x4493b8,found);
    m.lo[5]=2;
    until(done,done);
    start(0x4493b8,out);
    m.lo[5]=2;
    until(done,done);
    require(rd(target)==refs && m.lo[29]==sp);
    // Positive predicate fixture. Both the relation at +60 and the list
    // topology are test inputs, not evidence of a particular loaded file.
    constexpr unsigned event=obj+0x1000,participant=0x9074a0,key=0x907370;
    constexpr unsigned predicate=obj+0x1200,context=obj+0x1300;
    constexpr unsigned queue=obj+0x1400,sentinel=obj+0x1500,element=obj+0x1600;
    require(rd(participant+4)==0x5c7658 && !rd(participant+0x60) && rd(key)>0);
    start(0x3c66a8,event);
    m.lo[6]=participant;
    until(done,done);
    require(rd(event+4)==0x5ced28 && rd(event+28)==participant);
    start(0x37175c,0);
    m.lo[2]=0x5c0000;
    m.lo[16]=key;
    until(0x3bb5b8,0x371770);
    until(0x371770,0x371770);
    require(rd(sp+32)==0x5c72e0 && rd(sp+36)==key && m.lo[2]==rd(0x582e30));
    for(unsigned i=0;i<8;i+=4)m.store(predicate+i,4,rd(sp+32+i));
    m.store(predicate+8,4,m.lo[2]);
    m.store(predicate+12,4,0);
    m.store(predicate+16,4,0);
    m.store(context,4,queue);
    m.store(context+4,4,predicate);
    m.store(queue+20,4,sentinel);
    constexpr unsigned guard=sentinel+32,other=element+32;
    m.store(queue+28,4,guard);
    m.store(guard,4,other);
    m.store(guard+4,4,other);
    m.store(other,4,guard);
    m.store(other+4,4,guard);
    m.store(other+8,4,key);
    m.store(sentinel,4,element);
    m.store(sentinel+4,4,element);
    m.store(element,4,sentinel);
    m.store(element+4,4,sentinel);
    m.store(element+8,4,event);
    m.store(participant+0x60,4,key);
    start(0x54f840,queue+16);
    m.lo[5]=context;
    until(0x54ad28,0x54f8b4);
    require(m.lo[4]==predicate && m.lo[5]==element+8);
    until(0x54f8b4,0x54f8b4);
    require(m.lo[2]==1);
    until(0x3bb848,0x54f904);
    require(m.lo[4]==event && m.lo[5]==event);
    m.store(participant+0x60,4,0);
    std::cerr<<"PAL tree35 OK\n";
}

// Exercise only the captured child's own updates, without a full scene clock.
static void checkPalActionContext(){
    Machine m;
    Session session;
    session.argv=1;
    std::ifstream in("skin-ram.bin",std::ios::binary);
    require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
    constexpr unsigned obj=0x1a7e9f0,root=0x1a7e930,handle=0x1a7e780,data=0x1a32000;
    constexpr unsigned done=0x100008,sp=0x1d80000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    require(rd(handle)==root && rd(handle+12)==data && rd(root)==data);
    require(rd(obj)==data && rd(obj+88)==root && rd(obj+92)==0x5c39b8);
    // 3375dc loads the parent's frame before the virtual call at 337600.
    const auto sentinel=rd(root+0xa8),node=rd(sentinel+4);
    require(rd(node+4)==sentinel && rd(node+8)==obj);
    require(rd(rd(obj+92)+16)==0 && rd(rd(obj+92)+20)==0x337508);
    const auto desc=rd(obj+96),program=rd(data+168)+16*8,code=rd(program);
    require(desc==rd(data+48)+36 && rd(desc+12)==1 && rd(desc+32)==40);
    require(rd(rd(desc+8))==0x100027 && rd(data+172)>16 && rd(program+4)==34);
    require(code==0x1a3ca54 && rd(obj+100)==1 && rd(obj+104)==0xffffffff);
    const std::vector<uint8_t> bytes(m.ram.begin()+code,m.ram.begin()+code+34);
    unsigned calls=0,returns=0,scriptSp=0;
    for(unsigned frame=2;frame<=39;++frame){
        m.lo[4]=obj;
        m.lo[5]=handle;
        m.lo[6]=rd(root+0x64);
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=0x337508;
        for(unsigned n=0;n<200000 && m.pc!=done;++n){
            if(m.pc==0x339048 && m.lo[6]==code){
                require(frame==39 && rd(obj+100)==39 && m.lo[5]==obj+0x8c);
                require(m.lo[7]==34 && m.lo[10]==handle && m.lo[31]==0x339010);
                scriptSp=unsigned(m.lo[29]);
                ++calls;
            }
            if(m.pc==0x339010 && scriptSp && m.lo[29]==scriptSp){
                scriptSp=0;
                ++returns;
            }
            if(!session.advance(m))break;
        }
        if(m.pc!=done || (frame<39 && rd(obj+100)!=frame))
            std::cerr<<"PAL child update "<<frame<<" got "<<rd(obj+100)<<" PC "
                     <<std::hex<<m.pc<<"/"<<m.lo[31]<<std::dec<<"\n";
        require(m.pc==done && m.lo[29]==sp && (frame==39 || rd(obj+100)==frame));
    }
    require(calls==1 && returns==1 && !scriptSp && std::equal(bytes.begin(),bytes.end(),m.ram.begin()+code));
    std::cerr<<"PAL child action frame 39 program 16 OK\n";
}

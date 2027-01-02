// Recreate the initial publication state in a separate snapshot for each
// root. Keep the original descriptor, context, actions and bytecode.
static void checkPalRootScripts(){
    for(unsigned handle:{0x1a7e490u,0x1a7e780u}){
      for(unsigned index=0;index<(handle==0x1a7e490?17u:16u);++index){
        Machine m;
        Session session;
        session.argv=1;
        std::ifstream in("skin-ram.bin",std::ios::binary);
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
        const unsigned original=rd(handle),data=rd(handle+12),desc=rd(data+48);
        require(rd(handle+4)==handle && rd(handle+8)==handle);
        require(rd(original)==data && rd(original+92)==0x5c39b8 && rd(original+96)==desc);
        // Frame zero is the normal initializer. Exercise later action
        // entries independently, without advancing the simulation.
        const unsigned actions=rd(desc+8)+4*index,frame=unsigned(m.read(actions,2));
        require(rd(desc+12)==(handle==0x1a7e490?17u:16u) && frame<rd(desc+32));
        const unsigned action=unsigned(m.read(actions+2,2)),program=rd(data+168)+action*8;
        require(action<rd(data+172) && rd(program+4)>0);
        const unsigned code=rd(program),size=rd(program+4);
        require(code<m.ram.size() && size<=m.ram.size()-code);
        const std::vector<uint8_t> bytes(m.ram.begin()+code,m.ram.begin()+code+size);
        m.store(handle,4,0);
        m.lo[28]=0x627370;
        m.lo[29]=0x1d80000;
        m.lo[31]=0x100008;
        m.lo[16]=handle;
        m.lo[21]=frame;
        m.pc=0x32ca1c;
        unsigned scripts=0,steps=0,object=0,scriptSp=0,completed=0;
        bool returned=false;
        for(;steps<500000 && m.pc!=0x32cd58;++steps){
            if(m.pc==0x337328 && m.lo[31]==0x32ca98){
                object=unsigned(m.lo[4]);
                require(m.lo[6]==desc && m.lo[7]==handle && !rd(handle));
            }
            if(m.pc==0x339048 && m.lo[6]==code){
                require(m.lo[7]==size && m.lo[10]==handle && m.lo[31]==0x339010);
                scriptSp=unsigned(m.lo[29]);
                ++scripts;
            }
            if(m.pc==0x339010 && scriptSp && m.lo[29]==scriptSp){
                ++completed;
                scriptSp=0;
            }
            if(m.pc==0x32ca98 && object){
                require(!rd(handle) && rd(object+96)==desc);
                returned=true;
            }
            if(!session.advance(m))break;
        }
        std::cerr<<std::hex<<"PAL root "<<handle<<" frame "<<frame<<" action "<<action
                 <<" at "<<m.pc<<" link "<<m.lo[31]<<std::dec<<" scripts "<<scripts<<" steps "<<steps<<"\n";
        require(m.pc==0x32cd58 && m.lo[31]==0x32caf8 && scripts==1 && completed==1 && returned && rd(handle)==object);
        require(std::equal(bytes.begin(),bytes.end(),m.ram.begin()+code));
      }
    }
    std::cerr<<"PAL root scripts OK\n";
}

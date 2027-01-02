// Local audit fixture generated from the user's disc. Run the actual STRB
// relocator, then check every program and button reference against the input.
static void checkPalDiscStrb(){
    auto file=std::getenv("TT_DISC_STRB");
    if(!file)return;
    std::ifstream in(file,std::ios::binary);
    constexpr unsigned base=0x1000000,done=0x100008;
    unsigned programs=0,states=0,active=0;
    for(unsigned i=0;i<67;++i){
        unsigned size=0;
        require(bool(in.read(reinterpret_cast<char*>(&size),4)) && size>=208 && size<=0x200000);
        std::vector<uint8_t> bytes(size);
        require(bool(in.read(reinterpret_cast<char*>(bytes.data()),size)));
        Machine m;
        Session session;
        session.argv=1;
        std::copy(bytes.begin(),bytes.end(),m.ram.begin()+base);
        auto raw=[&](unsigned p){
            require(p<=size-4);
            unsigned x;
            std::memcpy(&x,bytes.data()+p,4);
            return x;
        };
        auto rd=[&](unsigned p){require(p<=size-4);return unsigned(m.read(base+p,4));};
        require(raw(0)==0x42525453 && raw(8)==size && !raw(12));
        m.lo[4]=base;
        m.lo[28]=0x627370;
        m.lo[29]=0x1d80000;
        m.lo[31]=done;
        m.pc=0x32b230;
        for(unsigned j=0;j<1000000 && m.pc!=done;++j)if(!session.advance(m))break;
        require(m.pc==done && m.lo[29]==0x1d80000 && rd(12)==base);
        for(unsigned off:{48u,160u,168u}){
            require(rd(off+4)==raw(off+4));
            if(raw(off+4))require(rd(off)==base+raw(off));
        }
        for(unsigned j=0;j<raw(172);++j){
            unsigned p=raw(168)+8*j,pos=raw(p),n=raw(p+4);
            require(pos<=size && n<=size-pos && rd(p+4)==n && rd(p)==base+pos);
            require(std::equal(bytes.begin()+pos,bytes.begin()+pos+n,m.ram.begin()+base+pos));
            ++programs;
        }
        for(unsigned j=0;j<raw(164);++j)for(unsigned k=0;k<4;++k){
            unsigned p=raw(160)+20*j+2*k;
            require(p<=size-2);
            unsigned index=unsigned(m.read(base+p,2));
            require(index==unsigned(bytes[p]+256*bytes[p+1]));
            if(index==0xffff)continue;
            require(index<raw(52));
            unsigned desc=raw(48)+36*index;
            require(rd(desc+12)==raw(desc+12));
            active+=rd(desc+12)!=0;
            ++states;
        }
    }
    require(in.peek()==std::char_traits<char>::eof() && programs==1459 && states==564 && !active);
    std::cerr<<"PAL disc STRB OK 67 resources "<<programs<<" programs "<<states<<" states\n";
}

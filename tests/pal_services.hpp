// Execute the original EE routines directly, outside Session's service switch.
static int checkPalServices(){
    extern bool executeCatalog(Machine&),executeRace(Machine&),executeMenu(Machine&),
                executeLive(Machine&),executeExtra(Machine&);
    Machine m;
    auto call=[&](unsigned pc,unsigned a,unsigned b,unsigned n){
        m.pc=pc; m.lo[4]=a; m.lo[5]=b; m.lo[6]=n; m.lo[31]=0xabcdef;
        for(unsigned step=0;step<2048 && m.pc!=0xabcdef;++step){
            if(!(executeCatalog(m) || executeCore(m) || executePaths(m) ||
                 executeExtra(m) || executeLive(m) || executeMenu(m) || executeRace(m))){
                std::cerr<<"missing "<<std::hex<<m.pc<<std::endl;
                throw std::runtime_error("service successor");
            }
        }
        require(m.pc==0xabcdef && !m.lo[0]);
        return m.lo[2];
    };
    unsigned failures=0,cases=0;
    auto compare=[&](unsigned pc,unsigned offset,unsigned n,bool ok){
        ++cases;
        if(!ok && ++failures<=8)
            std::cerr<<std::hex<<pc<<std::dec<<" offset "<<offset<<" n "<<n<<" result "<<m.lo[2]<<std::endl;
    };
    for(unsigned off=0;off<16;++off)for(unsigned n:{0u,1u,7u,8u,15u,16u,17u,31u,32u,33u,65u}){
        const unsigned src=0x1000+off,dst=0x2000+off;
        auto* p=m.ram.data()+src;
        auto* q=m.ram.data()+dst;
        std::memset(p-16,0,128);
        std::memset(p,65,n);
        if(n)p[n/2]=66;
        compare(0x467d68,off,n,call(0x467d68,src,0,0)==n);
        for(unsigned target:{0u,66u,67u})
            compare(0x467df8,off,n,call(0x467df8,src,target,0)==src+(target==66?n/2:n));
        std::memset(q-16,0xcc,128);
        compare(0x4f9bec,off,n,call(0x4f9bec,dst,src,n)==dst &&
                !std::memcmp(p,q,n) && q[-1]==0xcc && q[n]==0xcc);
        compare(0x4f9da0,off,n,call(0x4f9da0,dst,0xa5,n)==dst &&
                std::all_of(q,q+n,[](auto x){return x==0xa5;}) && q[-1]==0xcc && q[n]==0xcc);
    }
    std::cout<<cases<<" service checks, "<<failures<<" differences\n";
    return failures?1:0;
}

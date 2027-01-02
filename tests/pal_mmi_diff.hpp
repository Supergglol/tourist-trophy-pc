#pragma once
#include <array>
#include <random>
#include <stdexcept>

// Independent lane-wise oracle for tests/catalog_ops.txt. The translated
// sequence runs once per fixture. No interpreter is linked into the port.
namespace pal_mmi_diff {
using U=uint64_t;
constexpr U signWord(uint32_t w){
    return (w&0x80000000u) ? 0xffffffff00000000ull+w : w;
}
constexpr U pair32(U upper,U lower){
    return (upper<<32)+uint32_t(lower);
}
constexpr U packedHalf(U word){
    // PMFHL.LH selects the low halfword in each 32-bit lane.
    return uint16_t(word)+U(uint16_t(word>>32))*65536;
}
constexpr uint32_t color(uint32_t rgba){
    uint32_t pixel=(rgba>>31)*32768;
    for(unsigned channel=0;channel<3;++channel)
        pixel+=uint32_t(uint8_t(rgba>>(8*channel))/8)<<(channel*5);
    return pixel;
}
inline uint32_t reference(State& e,uint32_t loaded){
    const U a=e.lo[6], b=e.lo[4];
    auto product=[](U x,U y){
        return U(int64_t(int32_t(x))*int64_t(int32_t(y)));
    };
    U acc1=pair32(e.special[2],e.lo[5])+product(a,b);
    e.lo[12]=signWord(uint32_t(acc1));
    const U ua=uint32_t(a), ub=uint32_t(b);
    acc1+=product(a,e.lo[2])+ua*ub;
    U acc0=pair32(e.special[0],e.lo[2])+ua*ub;
    e.special[0]=signWord(uint32_t(acc0>>32));
    e.special[1]=e.lo[14]=signWord(uint32_t(acc0));
    e.special[2]=signWord(uint32_t(acc1>>32));
    e.special[3]=e.lo[13]=signWord(uint32_t(acc1));
    e.lo[15]=pair32(packedHalf(e.special[0]),packedHalf(e.special[1]));
    e.hi[15]=pair32(packedHalf(e.special[2]),packedHalf(e.special[3]));
    for(auto r:{e.lo,e.hi}){
        const auto half=uint16_t(r[7]);
        r[7]=0;
        for(unsigned i=0;i<4;++i)r[7]+=U(half)<<(16*i);
        r[4]=pair32(uint32_t(r[4]>>32)*256u,uint32_t(r[4])*256u);
        r[3]^=r[10];
        r[11]=0;
        for(unsigned i=0;i<8;++i)
            if(uint8_t(r[3]>>(8*i))==0)r[11]+=U(255)<<(8*i);
        r[8]=pair32(color(uint32_t(r[9]>>32)),color(uint32_t(r[9])));
    }
    const auto target=uint32_t(e.lo[3]);
    e.lo[3]=signWord(loaded);
    return target;
}

inline void check(Machine& m){
    constexpr std::array<U,8> edge{0,1,~U(0),0x80000000,0x7fffffff,
        0x8000000000000000ull,0x5555555555555555ull,0xaaaaaaaaaaaaaaaaull};
    constexpr unsigned count=4096;
    for(unsigned id=0;id<count;++id){
        const unsigned seed=0x53372000u+id;
        std::mt19937_64 random(seed);
        for(unsigned i=1;i<32;++i){m.lo[i]=random();m.hi[i]=random();}
        for(auto& v:m.special)v=random();
        if(id<edge.size()*edge.size()){
            m.lo[6]=m.lo[9]=edge[id/edge.size()];
            m.lo[4]=m.hi[9]=edge[id%edge.size()];
        }
        m.pc=0;
        m.lo[2]=0x100+(random()&0x7f8);
        const U target=0x100000+(random()&0x3ffffc);
        m.lo[10]=m.lo[3]^target;
        if(id%2)m.hi[10]=m.hi[3];
        const U bytes=random();
        std::memcpy(&m.ram[m.lo[2]],&bytes,sizeof bytes);
        State expected=static_cast<const State&>(m);
        const auto pc=reference(expected,uint32_t(bytes));
        run_0(m);
        auto compare=[&](const char* field,unsigned index,U got,U want){
            if(got==want)return;
            std::fprintf(stderr,"MMI fixture=%u seed=%u %s[%u] actual=%llx expected=%llx\n",
                id,seed,field,index,(unsigned long long)got,(unsigned long long)want);
            throw std::runtime_error("catalog_ops differential failure");
        };
        compare("pc",0,m.pc,pc);
        for(unsigned i=0;i<32;++i){
            compare("lo",i,m.lo[i],expected.lo[i]);
            compare("hi",i,m.hi[i],expected.hi[i]);
        }
        for(unsigned i=0;i<4;++i)compare("special",i,m.special[i],expected.special[i]);
        U after;
        std::memcpy(&after,&m.ram[expected.lo[2]],sizeof after);
        compare("memory",unsigned(expected.lo[2]),after,bytes);
    }
    std::printf("MMI differential: %u sequences, 0 differences\n",count);
}
}

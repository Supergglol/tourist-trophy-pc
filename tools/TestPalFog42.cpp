#include "../src/triangle.cpp"
#include <random>
// Standalone local differential test. Include the implementation to hold
// the same packet guard used by VIF and force a scalar reference draw.
int main(){
    std::mt19937 rng(0x42415443);
    auto a=std::make_unique<GraphicsBus>(),b=std::make_unique<GraphicsBus>();
    for(auto& x:a->vram)x=uint8_t(rng());
    b->vram=a->vram;
    auto bits=[](float f){return uint64_t(std::bit_cast<uint32_t>(f));};
    unsigned batches=0;
    for(int t=0;t<4096;++t){
        auto& gs=a->gs;
        gs[0]=t%3==0?0x2c:t%3==1?0x3c:0x7c;
        const unsigned fmt=(t/3)%2?20:0;
        gs[6]=uint64_t(420*32)|(2ull<<14)|(uint64_t(fmt)<<20)|(6ull<<26)|(6ull<<30)|
              (uint64_t(rng()%4)<<34)|(uint64_t(450*32)<<37)|(uint64_t(rng()%16)<<56);
        gs[0x16]=t&1?(gs[6]&((0x7ffffull)<<37))|(19ull<<20)|(1ull<<61):0;
        gs[8]=(t&2?2ull|(7ull<<4)|(57ull<<14):0)|(t&4?8ull|(2ull<<24)|(59ull<<34):0);
        gs[0x18]=1024ull|(1024ull<<32);
        gs[0x3d]=rng();
        gs[0x40]=(127ull<<16)|(63ull<<48);
        gs[0x42]=0x44;
        gs[0x47]=t%5?0x5820d:0x5820c;
        gs[0x4c]=(uint64_t(t%4?rng():0)<<32)|0xa00f0;
        gs[0x4e]=(t%7?0ull:1ull<<32)|0x1000050;
        std::memcpy(b->gs,gs,sizeof gs);
        auto vertex=[&](int x,int y){
            float q=(rng()%100+1)*.03125f;
            float u=(int(rng()%500)-240)*.01f*q,v=(int(rng()%500)-240)*.01f*q;
            uint64_t xy=unsigned(x+1024)|(uint64_t(y+1024)<<16)|(uint64_t(rng())<<32);
            return GraphicsBus::Vertex{xy,bits(u)|(bits(v)<<32),(bits(q)<<32)|(t%8?rng():0x80808080u)};
        };
        auto p=vertex(int(rng()%700)-350,int(rng()%300)-150);
        auto q=vertex(1500+rng()%800,int(rng()%900)-100);
        auto r=vertex(int(rng()%2400)-100,650+rng()%650);
        if(!(t%16)){
            // Keep early Z effective without letting the buffer saturate.
            for(unsigned k=80*8192;k<100*8192;++k)a->vram[k]=b->vram[k]=uint8_t(rng());
        }
        a->triangle(p,q,r);
        {
            PacketBands packet(*b,true);
            b->triangle(p,q,r);
            if(finishBands)++batches;
        }
        for(unsigned base:{80,240})if(std::memcmp(&a->vram[base*8192],&b->vram[base*8192],20*8192)){
            std::cerr<<"different case "<<t<<" base "<<base<<"\n";return 1;
        }
    }
    std::cout<<"4096 draws matched, "<<batches<<" grouped\n";
    return batches<4000 || a->vram!=b->vram;
}

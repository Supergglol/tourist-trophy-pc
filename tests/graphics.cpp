#include "../src/graphics_bus.hpp"
#include "../src/runtime/gs_download.hpp"
#include <iostream>
#include <memory>
#include <fstream>
int main() try {
    // PSMT4 pairs across block/page boundaries, with tails and nonzero base.
    {
        auto bus=std::make_unique<GraphicsBus>();
        for(unsigned w:{7u,8u,24u,128u,136u,256u})for(unsigned h:{3u,4u,17u,131u}){
            std::fill(bus->vram.begin(),bus->vram.end(),0xa5);
            auto expected=bus->vram;
            std::vector<uint8_t> data(((w*h+31)/32)*16);
            for(unsigned i=0;i<data.size();++i)data[i]=uint8_t(i*53+i/7);
            for(unsigned i=0;i<w*h;++i){
                unsigned p=GraphicsBus::nibble4(3,4,i%w,i/w),shift=4*(p&1);
                expected[p/2]=uint8_t((expected[p/2]&~(15u<<shift))|
                    (((data[i/2]>>((i&1)*4))&15)<<shift));
            }
            bus->gs[0x50]=0x1404000300000000ull;
            bus->gs[0x52]=(uint64_t(h)<<32)|w;
            bus->upload(data);
            GraphicsBus::check(bus->vram==expected);
        }
    }
    {
        // A zero mask selects the original generic decoder for every lane.
        // Compare odd padded lengths, signed inputs and delta carry, including W.
        auto fast=std::make_unique<GraphicsBus>();
        auto reference=std::make_unique<GraphicsBus>();
        std::array<uint8_t,4096> payload{};
        for(unsigned i=0;i<payload.size();++i)payload[i]=uint8_t(i*193+117);
        for(unsigned op:{0x64,0x65,0x68,0x69,0x6a,0x6c,0x6e})
            for(unsigned mode:{0,2})for(unsigned count:{1,3,17,256}){
                unsigned imm=0x8005|(op==0x6e?0x4000:0);
                fast->vifTop=reference->vifTop=128;
                fast->vifMode=reference->vifMode=mode;
                fast->vifRow=reference->vifRow={0x80000000u,1,0xfffffff0u,37};
                GraphicsBus::Bytes a(payload),b(payload);
                fast->unpack(op,imm,count,a);
                reference->unpack(op|16,imm,count,b);
                GraphicsBus::check(a.size()==b.size() && fast->vifRow==reference->vifRow &&
                                   fast->vuData==reference->vuData);
            }
    }
    {
        // Compare a whole-page clear against two unaligned half-width draws.
        for(unsigned z:{80,240})for(unsigned zfmt:{0,1})for(uint32_t mask:{0u,0x00ffffffu,0xa53c67c9u}){
            auto render=[=](unsigned width){
                auto g=std::make_unique<GraphicsBus>();
                std::memset(g->vram.data(),0x76,g->vram.size());
                g->gs[0]=6;g->gs[1]=0x831274afu;
                g->gs[0x4c]=(uint64_t(mask)<<32)|0x000a00f0;
                g->gs[0x4e]=(zfmt<<24)|z;
                g->gs[0x40]=0x1ff0000027f0000ull;
                g->gs[0x47]=0x30000;
                for(unsigned x=0;x<64;x+=width){
                    g->vertex(x*16,false);
                    g->vertex(0x2244668804000000ull+(x+width)*16,true);
                }
                return g;
            };
            // Aliasing surfaces require identical pixel order, so only
            // compare alternate strip widths when the surfaces are disjoint.
            if(z!=240)GraphicsBus::check(render(64)->vram==render(32)->vram);
            else {
                auto g=render(64);
                uint32_t first;
                std::memcpy(&first,g->vram.data()+240*8192,4);
                GraphicsBus::check((first&0xffffff)==0x446688);
            }
        }
    }
    {
        auto g=std::make_unique<GraphicsBus>();
        std::vector<uint32_t> scan;
        g->display[9]=0x114a0;
        unsigned start=160*8192;
        // First column, next page, next block row, last page.
        auto write=[&](unsigned pos,uint16_t value){
            std::memcpy(g->vram.data()+start+pos,&value,2);
        };
        write(0,0x801f);write(8192,0x03e0);
        write(10*8192,0x7c00);write(80*8192-2,0x7fff);
        auto rgb=g->scanoutPixels(scan);
        if(rgb[0]!=0xffff0000 || rgb[64]!=0xff00ff00 ||
           rgb[64*640]!=0xff0000ff || rgb[640*512-1]!=0xffffffff)return 31;
        g->display[9]=0x11400;
        if(g->scanoutPixels(scan)[0]!=0xff000000)return 32;
        g->display[9]=0x94a0;
        if(g->scanoutPixels(scan)!=g->rgb.data()+640*512)return 33;
    }
    // PSMT4 HUD on PSMCT24. Preserve the road under transparent texels,
    // blend the glyph edge once and retain the high byte in local memory.
    for(bool alphaTest:{false,true}){
        auto hud=std::make_unique<GraphicsBus>();
        auto& r=hud->gs;
        r[0]=alphaTest?0x116:0x156;
        r[1]=0x80808080;
        r[6]=0x2000ull|(2ull<<14)|(20ull<<20)|(7ull<<26)|(7ull<<30)|
             (1ull<<34)|(0x3000ull<<37);
        r[0x40]=0xff0000027f0000ull;
        r[0x42]=0x44;
        r[0x47]=alphaTest?0x3000f:0x30000;
        r[0x4c]=0x10a0000;
        r[0x4e]=0x100000050ull;
        for(unsigned x=0;x<3;++x){
            auto n=hud->nibble4(0x2000,2,x,0);
            hud->vram.at(n/2)|=uint8_t(x<<((n&1)*4));
            auto pal=hud->byte32(0x3000,1,x,0);
            hud->vram.at(pal)=200;
            hud->vram.at(pal+3)=uint8_t(x*64);
            hud->rgb[x]=0x281428;
            auto p=hud->byte32(0,10,x,0);
            hud->vram.at(p)=40;hud->vram.at(p+1)=20;
            hud->vram.at(p+2)=40;hud->vram.at(p+3)=0x93;
        }
        hud->vertex(0,false);
        r[3]=0x100030;
        hud->vertex(0x100030,true);
        GraphicsBus::check(hud->rgb[0]==0x281428 && hud->rgb[2]==0xc80000);
        GraphicsBus::check(hud->rgb[1]==(alphaTest?0xc80000:0x780a14));
        auto p=hud->byte32(0,10,1,0);
        GraphicsBus::check(hud->vram[p]==(alphaTest?200:120) && hud->vram[p+3]==0x93);
    }
    for(unsigned layout:{2u,10u}){
        bool seen[4096]{};
        for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
            auto a=GraphicsBus::depth16(layout<<24,1,x,y);
            GraphicsBus::check(!(a&1) && a<8192 && !seen[a/2]);
            seen[a/2]=true;
        }
        GraphicsBus::check(GraphicsBus::depth16(layout<<24,1,32,0)==(layout==2?16:8)*256);
    }
    {
        auto g=std::make_unique<GraphicsBus>();
        std::vector<uint8_t> ram(5001*16);
        for(unsigned i=0;i<5000;i++)ram[i*16+3]=0x10;
        ram[5000*16+3]=0x70;
        uint32_t regs[]={0x105,0,0,0};
        g->transfer(1,regs,ram,{});
        GraphicsBus::check(regs[3]==ram.size());
        ram[3]=0x20;
        regs[3]=0;
        bool rejected=false;
        try{g->transfer(1,regs,ram,{});}catch(const std::runtime_error&){rejected=true;}
        GraphicsBus::check(rejected);
    }
    // Compare the GS sprite paths against their two original triangles
    // with nonuniform color, Z and alpha. Check masked bytes too.
    {
        auto g=std::make_unique<GraphicsBus>();
        uint32_t seed=17;
        for(auto& value:g->vram){
            seed=seed*1664525u+1013904223u;
            value=uint8_t(seed>>24);
        }
        auto compare=[&](uint32_t start,uint32_t end,uint32_t uv,uint32_t st){
            auto ref=std::make_unique<GraphicsBus>(*g);
            uint64_t z=0x6135ull<<32;
            g->gs[3]=uv;g->vertex(start|z,false);
            g->gs[3]=st;g->vertex(end|z,true);
            auto corner=[&](bool right,bool bottom){
                auto xy=((right?end:start)&65535)|((bottom?end:start)&0xffff0000);
                auto tex=((right?st:uv)&65535)|((bottom?st:uv)&0xffff0000);
                return GraphicsBus::Vertex{xy|z,tex,ref->gs[1]};
            };
            auto a=corner(false,false),b=corner(true,false),c=corner(false,true),d=corner(true,true);
            ref->triangle(a,b,c);ref->triangle(c,b,d);
            GraphicsBus::check(g->rgb==ref->rgb && g->vram==ref->vram &&
                               g->triangles==ref->triangles);
        };
        auto& r=g->gs;
        r[0]=0x116;r[1]=128;r[6]=0xa007dc059d309400ull;r[0x18]=0x800000008000;
        r[0x40]=0xfff00000fff0000;r[0x47]=0x31002;r[0x4c]=0xff000000000a01f6ull;
        r[0x4e]=0x100000000;r[0x42]=0x8000000068;
        compare(0x80008000,0x81008080,0,0x4000080);
        r[0]=0x156;r[1]=0x8000;r[8]=0x3f73;
        compare(0x81008380,0x82008400,0x300740,0x43007c0);
        r[0]=0x11e;r[1]=0x3f80000080808080;r[6]=0x747866b128a00;
        r[0x18]=0x780800006c08;r[0x40]=0xff0000027f0000;r[0x47]=0x3820c;
        r[0x4c]=0x310a01a4;r[0x4e]=0x101000050;r[8]=0x7fc009fc00a;
        compare(0x78006c00,0x88006e00,0,0x20000200);
        r[0x18]=0x780600006c08;r[0x4c]=0x10a00a0;r[6]=0x7478668029e00;
        r[1]=0x3f80000080ffffff;
        compare(0x78006c00,0x88006e00,0,0x20000200);
        r[0]=0x15e;r[0x42]=0x4000000064;
        compare(0x78006c00,0x88006e00,0x100000,0x20100200);
        r[0x18]=0x700400006c08;r[0x40]=0x1ff0000027f0000;
        r[0x4c]=0xffffffff000a00f0ull;r[0x47]=0x3800f;r[0x4e]=0x1000050;
        r[1]=0x3f80000080808080;r[0x42]=0x44;
        compare(0x70006c00,0x90006e00,0,0x20000200);
        r[0x4c]=0xa00f0;r[0x47]=0x3820c;r[0x4e]=0x101000050;
        r[1]=0x3f80000080404040;r[0x42]=0x58;r[6]=0x206cc0598007fa0;r[8]=0xfc000fc00a;
        compare(0x70006e00,0x90007000,0x33,0x4080067);
        r[0]=0x4e;r[1]=0x3f80000080000000;r[0x42]=0x7f000000a9;
        compare(0x70006c00,0x90007000,0,0);
    }
    // Two adjacent triangles in a strip have opposite signed screen areas.
    // The alternate VU1 entries select opposite faces of the same quad.
    for(unsigned entry:{0x3cau,0x3d4u}){
        auto vu=std::make_unique<GraphicsBus>();
        auto& q=vu->vuData;
        const auto one=std::bit_cast<uint32_t>(1.f);
        q[1][1]=q[2][0]=q[3][0]=q[3][1]=one;
        q[64][3]=1;q[65][3]=6;
        q[192]={0x8004,0x30024000,0x412,0};
        for(unsigned j=0;j<4;++j){
            q[193+j][j]=one;
            q[197][j]=std::bit_cast<uint32_t>(4.f);
            q[199][j]=q[200][j]=one;
        }
        vu->gs[0x4c]=0x10a0000;
        vu->gs[0x40]=0xff0000027f0000ull;
        const uint32_t cmd=0x14000000|entry;
        vu->vif(1,GraphicsBus::Bytes(reinterpret_cast<const uint8_t*>(&cmd),4));
        GraphicsBus::check(vu->triangles==(entry==0x3ca?2:0));
    }
    if(std::getenv("TT_REPLAY_7D4")){
        auto vu=std::make_unique<GraphicsBus>();
        auto load=[](const char* path,auto& dst){
            std::ifstream input(path,std::ios::binary);
            GraphicsBus::check(bool(input.read(reinterpret_cast<char*>(&dst),sizeof(dst))));
        };
        load("vu1-7d4-data.bin",vu->vuData);
        load("vu1-7d4-gs.bin",vu->gs);
        vu->vifTop=0x1b3;
        vu->run7d4();
        std::cout<<"7d4 packets "<<vu->packets<<" triangles "<<vu->triangles<<"\n";
        GraphicsBus::check(vu->packets==80 && vu->triangles==11520);
    }
    {
        auto plane=std::make_unique<GraphicsBus>();
        plane->gs[0]=3;
        plane->gs[0x4c]=0x00ffffff40000000ull;
        plane->gs[0x40]=0xff0000027f0000ull;
        plane->vram[0]=0x57;
        auto point=[](unsigned x,unsigned y){
            return GraphicsBus::Vertex{(uint64_t(y*16)<<16)|(x*16),0,0x64010203};
        };
        plane->triangle(point(0,32),point(2,32),point(0,34));
        GraphicsBus::check(plane->vram[0]==0x57 && plane->vram[3]==0x64 && !plane->vram[8195]);
    }
    {
        auto gs=std::make_unique<GraphicsBus>();
        auto draw=[&]{
            gs->stripCount=0;
            gs->vertex(42ull<<32,false);
            gs->vertex((42ull<<32)|32,false);
            gs->vertex((42ull<<32)|(32ull<<16),true);
        };
        gs->gs[0x40]=0xff0000027f0000ull;
        gs->gs[0x4c]=0xffffffff00020000ull;
        gs->gs[0x47]=0x3800f;
        gs->gs[0x4e]=0x1000010;
        gs->gs[0]=0x11c;gs->gs[1]=0x80808080;
        gs->gs[6]=0x1e00|(2u<<14)|(1ull<<34);
        gs->gs[8]=10;
        auto z=GraphicsBus::byte32(16*32,2,0,0)^6144;
        gs->vram[z+3]=0x53;
        gs->vram[0]=17;
        draw();
        GraphicsBus::check(gs->vram[z]==0);
        gs->vram[0x1e00*256+3]=128;
        draw();
        GraphicsBus::check(gs->vram[0]==17 && gs->vram[z]==42 && gs->vram[z+3]==0x53);
        // PSMT8 region repeat, fixed factor additive blend and masked alpha.
        gs->gs[0]=0x154;gs->gs[0x42]=0x4000000068ull;
        gs->gs[0x4c]=0xff00000000020000ull;
        gs->gs[0x47]=0x31002;gs->gs[0x4e]=1ull<<32;
        gs->gs[6]|=(19ull<<20)|(0x1e08ull<<37);
        gs->gs[8]=3|(1<<14);
        gs->vram[GraphicsBus::byte8(0x1e00,2,1,0)]=17;
        gs->vram[GraphicsBus::byte32(0x1e08,1,9,0)]=100;
        gs->vram[3]=0x91;
        draw();
        GraphicsBus::check(gs->vram[0]==67 && gs->vram[3]==0x91);
    }
    {
        auto display=std::make_unique<GraphicsBus>();
        display->display[2]=3;display->display[10]=511ull<<44;
        display->gs[0x4c]=0x10a0000;
        display->gs[0x40]=0xff0000027f0000ull;
        display->gs[0x47]=0x30000;
        display->gs[0]=3;
        display->gs[1]=0x80554433;
        display->vram[3]=0x91;
        std::vector<uint32_t> first;
        for(unsigned offset:{0x7804u,0x780cu}){
            display->gs[0x18]=uint64_t(offset)<<32;
            std::fill(display->rgb.begin(),display->rgb.end(),0);
            display->vertex(0x78080000,false);
            display->vertex(0x78080040,false);
            display->vertex(0x78480000,true);
            GraphicsBus::check(display->rgb[0]==0x334455 && display->vram[0]==0x33 &&
                display->vram[2]==0x55 && display->vram[3]==0x91);
            if(first.empty())first=display->rgb;
            else GraphicsBus::check(first==display->rgb);
        }
    }
    {
        GraphicsBus vu;
        auto& q=vu.vuData;
        q[0]={0,6,14,0};
        q[1]={1,2,0,0};
        q[2]={0x3f800000,0x3f800000,0,0};
        q[3]={0,0,1,1};
        q[4]={0,0,0x3f800000,0x3f800000};
        q[5]={0,0,0x40000000,0x3f800000};
        q[6]={0x8001,0x10000000,14,0};
        q[7][2]=1;
        vu.run7aa();
        GraphicsBus::check(vu.packets==4 && vu.gs[1]==0x40800000);
        GraphicsBus::check(q[9][2]==0x41800000 && q[10][2]==0x42000000);
        GraphicsBus::check(q[245][2]==0x43100000 && q[266][2]==0x43800000);
    }
    {
        GraphicsBus vu;
        vu.vifTop=16;
        auto* q=vu.vuData.data()+vu.vifTop;
        q[0]={6,6,3,1};
        q[1]={1,2,3,4};
        for(unsigned k=0;k<4;++k)q[2+k]={std::bit_cast<uint32_t>(float(k+1)),0x3f800000,2,0};
        q[6]={0x8001,0x10000000,14,0};
        q[7][2]=1;
        vu.run7d4();
        GraphicsBus::check(vu.packets==3 && vu.gs[1]==0x40400000);
        GraphicsBus::check(q[7][0]==0x40000000 && q[246][0]==0x40c00000);
    }
    GraphicsBus bus;
    std::array<uint8_t,96> ram{};
    auto put=[&](unsigned p,uint64_t v){std::memcpy(&ram.at(p),&v,8);};
    put(16,0x1000000000008001ull);put(24,14);
    put(32,0x12345678);put(40,0x4c);
    uint32_t gif[]={0x101,16,2,0};
    bus.transfer(2,gif,ram,{});
    GraphicsBus::check(bus.gs[0x4c]==0x12345678 && bus.packets==1 && gif[0]==1 && gif[1]==48 && !gif[2]);
    {
        GraphicsBus masked;
        uint32_t mask=0x06008000;
        masked.vif(1,{reinterpret_cast<const uint8_t*>(&mask),4});
        uint32_t dma[]={0x101,16,2,0};
        masked.transfer(2,dma,ram,{});
        GraphicsBus::check(!masked.packets);
        mask=0x06000000;
        masked.vif(1,{reinterpret_cast<const uint8_t*>(&mask),4});
        GraphicsBus::check(masked.packets==1 && masked.gs[0x4c]==0x12345678);
    }
    put(0,0x70000002);put(8,0x5000000200000000ull);
    put(32,99);
    uint32_t chain[]={0x145,0,0,0};
    bus.transfer(1,chain,ram,{});
    GraphicsBus::check(bus.gs[0x4c]==99 && bus.packets==2 && chain[3]==48);
    std::array<uint32_t,4> barriers{0x91010000,0x01000404,0x91020000,0x13000000};
    bus.vif(1,{reinterpret_cast<const uint8_t*>(barriers.data()),sizeof(barriers)});
    GraphicsBus::check(bus.vif1IRQ==barriers[0] && bus.vif1Tail.size()==12);
    bus.resumeVif1();
    GraphicsBus::check(bus.vif1IRQ==barriers[2] && bus.vif1Tail.size()==4);
    bus.resumeVif1();
    GraphicsBus::check(!bus.vif1IRQ && bus.vif1Tail.empty());
    barriers[2]=barriers[0];
    bus.vif(1,{reinterpret_cast<const uint8_t*>(barriers.data()),sizeof(barriers)});
    auto serial=bus.vif1Serial;
    bus.resumeVif1();
    GraphicsBus::check(bus.vif1IRQ==barriers[0] && bus.vif1Serial==serial+1);
    bus.resumeVif1();
    GraphicsBus::check(!bus.vif1IRQ);
    uint32_t bad[]={0x101,80,2,0};
    try{bus.transfer(2,bad,ram,{});return 1;}catch(const std::runtime_error&){}
    {
        uint32_t regs[9]={0x105};
        put(0,(32ull<<32)|0x50000000);put(16,0x70000000);
        put(32,(64ull<<32)|0x50000000);put(48,0x60000000);
        put(64,0x60000001);put(80,0x01000404);
        bus.transfer(1,regs,ram,{});
        GraphicsBus::check(regs[3]==32 && regs[4]==16 && regs[5]==48 && !(regs[0]&0x130));
        put(64,0x50000000);regs[0]=0x105;regs[3]=0;
        try{bus.transfer(1,regs,ram,{});return 1;}catch(const std::runtime_error&){}
    }
    GraphicsBus image;
    {
        GraphicsBus readback;
        std::array<uint8_t,2080> destination{};
        uint32_t regs[4]={0x100,16,128,0};
        readback.gs[0x50]=0x13f80;
        readback.gs[0x52]=0x800000040ull;
        readback.gs[0x53]=1;
        for(uint32_t i=0;i<512;++i)
            std::memcpy(&readback.vram[GraphicsBus::byte32(0x3f80,1,i%64,i/64)],&i,4);
        downloadGs32(readback,regs,destination,{});
        GraphicsBus::check(!regs[0] && regs[1]==2064 && !regs[2]);
        for(uint32_t i=0;i<512;++i)
            GraphicsBus::check(!std::memcmp(destination.data()+16+i*4,&i,4));
        regs[0]=0x100;regs[2]=128;
        try{downloadGs32(readback,regs,destination,{});return 1;}catch(const std::runtime_error&){}
        for(unsigned fmt:{1u,2u}){
            const unsigned width=fmt==1?640:96,height=fmt==1?256:64;
            const unsigned base=fmt==1?0x1400:0x1e00,pitch=fmt==1?10:2;
            const unsigned bytes=4-fmt;
            readback.gs[0x50]=base|(pitch<<16)|(fmt<<24);
            readback.gs[0x52]=width|(uint64_t(height)<<32);
            std::vector<uint8_t> out(width*height*bytes);
            for(unsigned i=0;i<width*height;++i){
                auto off=(fmt==1?GraphicsBus::byte32:GraphicsBus::byte16)(base,pitch,i%width,i/width);
                std::memcpy(&readback.vram.at(off),&i,bytes);
            }
            regs[0]=0x900001c0;regs[1]=0;regs[2]=unsigned(out.size()/16);
            downloadGs32(readback,regs,out,{});
            for(unsigned i=0;i<width*height;++i)
                GraphicsBus::check(!std::memcmp(out.data()+i*bytes,&i,bytes));
        }
    }
    image.gs[0x50]=1ull<<48;
    image.gs[0x52]=(2ull<<32)|2;
    put(0,(2ull<<58)|0x8001);put(8,0);
    put(16,0x11223344);put(24,0x55667788);
    auto bytes=GraphicsBus::Bytes(ram);
    image.gif(bytes.first(16));
    GraphicsBus::check(image.pending==16 && !image.images);
    try{image.gif(bytes.subspan(16,8));return 1;}catch(const std::runtime_error&){}
    image.gif(bytes.subspan(16,16));
    GraphicsBus::check(!image.pending && image.images==1 && image.vram[0]==0x44 && image.vram[8]==0x88);
    {
        GraphicsBus movie;
        movie.gs[0x50]=10ull<<48;
        movie.gs[0x51]=(16ull<<32)|(32ull<<48);
        movie.gs[0x52]=(2ull<<32)|2;
        uint32_t directHL=0x51000001;
        std::array<uint8_t,40> stream{};
        for(unsigned j=0;j<2;++j){
            std::memcpy(&stream[j*20],&directHL,4);
            std::memcpy(&stream[j*20+4],&ram[j*16],16);
        }
        movie.vif(1,stream);
        GraphicsBus::check(movie.images==1 && !movie.vram[0] &&
            movie.vram[GraphicsBus::byte32(0,10,16,32)]==0x44 &&
            movie.vram[GraphicsBus::byte32(0,10,16,33)]==0x88);
    }
    std::array<uint8_t,512> indices{};
    indices[0]=0x21;indices[32]=0x43;indices[256]=0x65;
    image.gs[0x50]=0x14021e0000000000ull;
    image.gs[0x52]=0x2000000020ull;
    image.upload(indices);
    unsigned base=0x1e00*256;
    GraphicsBus::check(image.vram[base]==1 && image.vram[base+4]==2 &&
                       image.vram[base+32]==0x30 && image.vram[base+36]==0x40 &&
                       image.vram[base+256]==5 && image.vram[base+260]==6);
    image.gs[0x50]=0x13021e0000000000ull;
    image.gs[0x52]=0x1000000020ull;
    image.upload(indices);
    GraphicsBus::check(image.vram[base]==0x21 && image.vram[base+8]==0x43 &&
                       image.vram[base+128]==0x65);
    // Compare the grouped PSMCT32 upload and its tail with scalar addresses.
    for(unsigned x0:{3u,8u}){
        std::array<uint8_t,4*68*4> data;
        for(unsigned i=0;i<data.size();++i)data[i]=uint8_t(i*37+i/256);
        image.gs[0x50]=2ull<<48;
        image.gs[0x51]=(uint64_t(x0)<<32)|(30ull<<48);
        image.gs[0x52]=(4ull<<32)|68;
        image.upload(data);
        for(unsigned y=0;y<4;y++)for(unsigned x=0;x<68;x++)
            GraphicsBus::check(!std::memcmp(data.data()+4*(y*68+x),
                image.vram.data()+GraphicsBus::byte32(0,2,x0+x,30+y),4));
    }
    {
        std::array<uint8_t,768> rgb;
        for(unsigned i=0;i<rgb.size();++i)rgb[i]=uint8_t(i*37+i/256);
        image.gs[0x50]=0x1013ee000000000ull;
        image.gs[0x51]=0;
        image.gs[0x52]=0x1000000010ull;
        std::memset(image.vram.data(),0xa5,image.vram.size());
        image.upload(rgb);
        for(unsigned i=0;i<256;++i){
            auto p=image.vram.data()+GraphicsBus::byte32(0x3ee0,1,i%16,i/16);
            GraphicsBus::check(!std::memcmp(p,rgb.data()+3*i,3) && p[3]==0xa5);
        }
    }
    GraphicsBus clear;
    clear.gs[0]=6;clear.gs[0x4c]=0x100000;clear.gs[0x47]=0x30000;clear.gs[0x4e]=1;
    clear.gs[0x40]=0x3ff000003ff0000ull;clear.gs[0x18]=0x600800006008ull;
    std::memset(clear.vram.data(),255,clear.vram.size());
    for(unsigned x=0;x<16;x++){
        clear.vertex(0x60006000+x*1024,false);
        clear.vertex(0xa0006400+x*1024,true);
        GraphicsBus::check(!clear.vram[x*8192] && (x==15 || clear.vram[(x+1)*8192]==255));
    }
    for(auto byte:clear.vram)GraphicsBus::check(byte==0);
    GraphicsBus::check(clear.clearStrips==16);
    GraphicsBus race;
    {
        GraphicsBus copy;
        copy.gs[0]=0x156;
        copy.gs[1]=0x80808080;
        copy.gs[6]=0x4000;
        copy.gs[0x4c]=0xff00000000010001ull;
        copy.gs[0x40]=0x1f0000003f0000ull;
        copy.gs[0x42]=0x58;
        copy.vram[0]=100;
        copy.vram[8192]=10;
        copy.vram[8195]=64;
        copy.vertex(0,false);
        copy.vertex(0x00100010,true);
        GraphicsBus::check(copy.vram[8192]==60 && copy.vram[8195]==64);
    }
    race.gs[0]=6;race.gs[0x47]=0x30000;
    // Race target at 0x10a. Colour and depth share the same 32-bit
    // addressing layout but only the low three bytes are writable.
    race.gs[0x4c]=0x104010a;
    race.gs[0x4e]=0x100010b;
    race.gs[0x40]=0x7f000000ff0000ull;
    race.gs[0x18]=0x7c0800007808ull;
    race.gs[1]=0x004321ab;
    auto address=[](unsigned x,unsigned y,bool z){
        return GraphicsBus::byte32((z?0x10b:0x10a)*32,4,x,y)^(z?24*256:0);
    };
    for(bool z:{false,true})race.vram[address(63,127,z)+3]=0x91;
    race.vertex(0x7c007800,false);
    race.vertex(0x1234560084007c00ull,true);
    for(bool z:{false,true}){
        uint32_t word;
        std::memcpy(&word,race.vram.data()+address(63,127,z),4);
        GraphicsBus::check(word==(z?0x91345600u:0x914321abu));
        GraphicsBus::check(!race.vram[address(64,127,z)]);
    }
    // Alpha-only rectangle with TEST disabled must not touch the Z target.
    race.gs[0x4c]=0xffffff000400faull;
    race.gs[0x47]=0;
    race.gs[1]=0x80000000;
    unsigned dst=GraphicsBus::byte32(0xfa*32,4,0,0);
    auto depth=address(0,0,true);
    race.vram[dst]=0x35;race.vram[depth]=0x71;
    race.vertex(0x7c007800,false);race.vertex(0x84007c00,true);
    GraphicsBus::check(race.vram[dst]==0x35 && race.vram[dst+3]==0x80 && race.vram[depth]==0x71);
    race.gs[0]=0xe;race.gs[0x47]=0x3c20c;race.gs[1]=0x40ffffff;
    race.gs[0x4e]=0x10100010bull;
    race.vram[dst+4+3]=0x10;
    race.vertex(0x7c007800,false);race.vertex(0x84007c00,true);
    GraphicsBus::check(race.vram[dst]==0x35 && race.vram[dst+3]==0x40 &&
                       race.vram[dst+7]==0x10 && race.vram[depth]==0x71);
    race.gs[0x4c]=0x020200f0;
    race.gs[0]=6;race.gs[0x47]=0;race.gs[1]=0x80f84008;
    auto packed=GraphicsBus::byte16(0xf0*32,2,0,0);
    auto square=[&](){race.vertex(0x7c007800,false);race.vertex(0x7c107810,true);};
    square();
    GraphicsBus::check(race.vram[packed]==1 && race.vram[packed+1]==0xfd);
    race.gs[0x4c]=0xffffff020200f0ull;
    race.gs[1]=0x7fffffff;
    square();
    GraphicsBus::check(race.vram[packed]==1 && race.vram[packed+1]==0x7d);
    race.gs[0]=0x11e;race.gs[1]=0x80808080;race.gs[3]=0;race.gs[8]=0;
    race.gs[6]=0x6d8066b128a00ull;race.gs[0x4c]=0x310a01a4;
    unsigned srcZ=GraphicsBus::byte32(0xa00,10,0,0)^(24*256);
    unsigned dstZ=GraphicsBus::byte32(0x1a4*32,10,0,0)^(24*256);
    race.vram[srcZ]=0x52;race.vram[srcZ+2]=0x67;race.vram[dstZ+3]=0x49;
    square();
    GraphicsBus::check(race.vram[dstZ]==0x52 && race.vram[dstZ+2]==0x67 && race.vram[dstZ+3]==0x49);
    GraphicsBus strip;
    strip.gs[0]=0x4c;strip.gs[1]=0x400000ff;strip.gs[0x4c]=0xff000000010a0000ull;
    strip.gs[0x47]=0x30000;strip.gs[0x4e]=1ull<<32;strip.gs[0x42]=0x8000000044;
    {
        GraphicsBus wide;
        std::memcpy(wide.gs,strip.gs,sizeof wide.gs);
        wide.gs[0x40]=16ull<<48|16ull<<16;
        wide.vertex(0,false);wide.vertex(256,false);
        wide.vertex(256ull<<16,true);wide.vertex((256ull<<16)|256,true);
        for(unsigned y=0;y<=16;y++)for(unsigned x=0;x<=16;x++)
            GraphicsBus::check(wide.rgb[y*640+x]==(x<16 && y<16?0x7f0000:0));
        // Compare clipped spans with scalar fixed-point edge tests, including
        // off-screen vertices, reversed winding and subpixel coordinates.
        wide.gs[0x18]=(256ull<<32)|256;
        struct P {int x,y;};
        auto edge=[](P a,P b,P c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
        auto inside=[&](P a,P b,P c){
            int d=edge(a,b,c);
            return d>0 || (!d && (b.y<a.y || (b.y==a.y && b.x>a.x)));
        };
        auto vertex=[](P p){
            return GraphicsBus::Vertex{(uint64_t(p.y+256)<<16)|unsigned(p.x+256),0,0x400000ff};
        };
        unsigned seed=51;
        auto coord=[&](){seed=1664525u*seed+1013904223u;return int(seed>>23)-128;};
        for(int i=0;i<384;++i){
            P a{coord(),coord()},b{coord(),coord()},c{coord(),coord()};
            std::fill_n(wide.rgb.data(),17*640,0u);
            wide.triangle(vertex(a),vertex(b),vertex(c));
            if(edge(a,b,c)<0)std::swap(a,b);
            for(int y=0;y<=16;y++)for(int x=0;x<=16;x++){
                P v{x*16,y*16};
                bool hit=inside(a,b,v)&&inside(b,c,v)&&inside(c,a,v);
                GraphicsBus::check(wide.rgb[y*640+x]==(hit?0x7f0000:0));
            }
        }
    }
    strip.gs[0x40]=1ull<<48|1ull<<16;
    strip.vertex(0,false);strip.vertex(32,false);
    strip.vertex(32ull<<16,true);strip.vertex((32ull<<16)|32,true);
    GraphicsBus::check(strip.triangles==2 && !strip.degenerate);
    for(unsigned i:{0u,1u,640u,641u})GraphicsBus::check(strip.rgb[i]==0x7f0000);
    strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.degenerate==1 && !strip.rgb[2]);
    strip.stripCount=0;strip.gs[0]=0x5c;strip.gs[1]=0x3f80000080808080ull;
    strip.gs[6]=0x3c04555409e00ull;strip.gs[8]=0x7c0007c00aull;
    strip.vram[0x1e00*256]=1;
    strip.vram[0x1e02*256+5]=255;strip.vram[0x1e02*256+7]=128;
    strip.vertex(0,false);strip.vertex(32,false);strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.rgb[0]==0xff00 && strip.triangles==3);
    strip.stripCount=0;strip.gs[6]=0x4100510006080ull;
    strip.vram[0x2080*256+2]=255;strip.vram[0x2080*256+3]=128;
    strip.vertex(0,false);strip.vertex(32,false);strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.rgb[0]==0xff && strip.triangles==4);
    strip.stripCount=0;strip.gs[0]=0x15c;strip.gs[3]=16;
    strip.vram[0x2080*256+4]=255;strip.vram[0x2080*256+7]=128;
    strip.vertex(0,false);strip.vertex(32,false);strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.rgb[0]==0xff0000 && strip.triangles==5);
    strip.stripCount=0;strip.gs[0]=0x5c;strip.gs[6]=0x203c10599409e00ull;
    strip.vram[0x1e08*256+128+4]=66;
    strip.vram[0x1e08*256+128+7]=128;
    strip.vertex(0,false);strip.vertex(32,false);strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.rgb[0]==0x420000 && strip.triangles==6);
    {
        auto indexed=std::make_unique<GraphicsBus>(strip);
        indexed->stripCount=0;
        indexed->gs[0x16]=(strip.gs[6]&~(0xffull<<56)&~(63ull<<20))|(19ull<<20)|(1ull<<61);
        auto entry=GraphicsBus::byte32(0x1e08,1,1,2);
        indexed->vram[entry]=99;
        indexed->vram[entry+3]=128;
        indexed->vertex(0,false);indexed->vertex(32,false);indexed->vertex(32ull<<16,true);
        GraphicsBus::check(indexed->rgb[0]==0x630000);
        indexed->stripCount=0;
        indexed->gs[6]=(strip.gs[6]&~(63ull<<20)&~(31ull<<56))|(27ull<<20);
        indexed->gs[3]=0;
        indexed->vram[0x1e00*256+3]=17;
        entry=GraphicsBus::byte32(0x1e08,1,9,0);
        indexed->vram[entry]=73;
        indexed->vram[entry+3]=128;
        indexed->vertex(0,false);indexed->vertex(32,false);indexed->vertex(32ull<<16,true);
        GraphicsBus::check(indexed->rgb[0]==0x490000 && indexed->vram[0x1e00*256]==1);
        indexed->vram[0x1e00*256+3]=0x52;
        for(unsigned fmt:{36u,44u}){
            indexed->stripCount=0;
            indexed->gs[6]=(strip.gs[6]&~(63ull<<20))|(uint64_t(fmt)<<20);
            unsigned index=fmt==36?2:5;
            entry=GraphicsBus::byte32(0x1e08,1,index,2);
            indexed->vram[entry]=index;
            indexed->vram[entry+3]=128;
            indexed->vertex(0,false);indexed->vertex(32,false);indexed->vertex(32ull<<16,true);
            GraphicsBus::check(indexed->rgb[0]==index<<16);
        }
    }
    // CourseRoot fans retain the centre across kicks. Independent
    // triangles consume exactly three vertices, including suppressed kicks.
    strip.stripCount=0;strip.gs[0]=0x4d;strip.gs[1]=0x80808080;
    strip.vertex(0,false);strip.vertex(32,false);
    strip.vertex((32ull<<16)|32,true);strip.vertex(32ull<<16,true);
    GraphicsBus::check(strip.triangles==8 && strip.strip[0].xy==0 && strip.strip[1].xy==(32ull<<16));
    strip.stripCount=0;strip.gs[0]=3;
    strip.vertex(0,false);strip.vertex(32,false);strip.vertex(32ull<<16,false);
    GraphicsBus::check(strip.triangles==8 && !strip.stripCount);
    strip.gs[0]=6;strip.gs[1]=0x80000000;
    strip.gs[0x4c]=0x400f0;strip.gs[0x18]=0x780800007c08;
    strip.gs[0x40]=0xff0000007f0000;
    strip.vertex(0x78007c00,false);strip.vertex(0x88008000,true);
    GraphicsBus::check(strip.vram.at(strip.byte32(0x1e00,4,63,255)+3)==128);
    GraphicsBus::check(strip.vram.at(strip.byte32(0x1e00,4,64,255)+3)==0);
    strip.gs[0]=4;strip.gs[1]=0x80123456;strip.gs[0x18]=0;
    strip.gs[0x47]=0x50000;strip.gs[0x4e]=0x1000010;
    strip.gs[0x4c]=0xff00000000020000ull;
    auto depthTriangle=[&](uint64_t z){
        strip.stripCount=0;
        strip.vertex(z<<32,false);strip.vertex((z<<32)|32,false);
        strip.vertex((z<<32)|(32ull<<16),true);
    };
    depthTriangle(42);
    GraphicsBus::check(strip.vram[0]==0x56 && strip.vram[1]==0x34 && strip.vram[2]==0x12);
    strip.gs[1]=0x80abcdef;
    depthTriangle(41);
    GraphicsBus::check(strip.vram[0]==0x56);
    depthTriangle(43);
    GraphicsBus::check(strip.vram[0]==0xef);
    // The second bike uses RGB_ONLY on alpha failure. Neither destination
    // alpha nor the Z buffer may change when the RGB channels are written.
    strip.gs[0x4c]=0x20000;
    strip.gs[0x47]=0x5b7fd;strip.gs[1]=0x40030201;
    strip.vram[3]=0x61;
    depthTriangle(80);
    GraphicsBus::check(strip.vram[0]==1 && strip.vram[3]==0x61);
    strip.gs[0x47]=0x50000;strip.gs[1]=0x80000007;
    depthTriangle(44);
    GraphicsBus::check(strip.vram[0]==7 && strip.vram[3]==0x80);
    // Double-buffered VIF unpack: scalar counts survive the masked UV upload.
    uint32_t vifData[]={0x03000000,0x020001b3,0x01000404,0x6202c040,0x601,
                       0x20000000,0xc0c0c0c0,0x7402c040,1,2,3,4,
                       0x01000400,0x30000000,10,20,30,40,
                       0x20000000,0x55555555,0x7c04c080,0x01000404};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(vifData),sizeof(vifData)});
    GraphicsBus::check(strip.vuData[64][3]==1 && strip.vuData[65][3]==6 &&
                       strip.vuData[65][0]==3 && strip.vuData[65][1]==4 &&
                       strip.vuData[131]==GraphicsBus::Quad{10,20,30,40});
    // The second bike packet starts at XTOP with no matrix and no state tag.
    for(unsigned base:{0u,0x1b3u}){
        auto* q=strip.vuData.data()+base;
        q[0]={};q[1]={0,0x40000000};q[2]={0x40000000};
        q[64][3]=1;q[65][3]=3;
        q[192]={0x8003,0x30024000,0x412,0};
        q[201].fill(0x3f800000);q[202].fill(0x437f0000);
        for(unsigned j=0;j<3;++j)q[128+j]={42,0,0,128};
    }
    strip.vuData[193][0]=strip.vuData[194][1]=strip.vuData[196][3]=0x3f800000;
    strip.vuData[197].fill(0x3f800000);strip.vuData[199].fill(0x437f0000);
    strip.vuData[217]={0x8000,0x10000000,14,0};
    unsigned before=strip.triangles;
    uint32_t firstPacket[]={0x040002a1,0x140003c5},secondPacket[]={0x140003cb};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(firstPacket),sizeof firstPacket});
    strip.vif(1,{reinterpret_cast<const uint8_t*>(secondPacket),sizeof secondPacket});
    GraphicsBus::check(strip.triangles==before+2 && strip.vifTop==0);
    strip.vuData[196][3]=0;
    strip.vif(1,{reinterpret_cast<const uint8_t*>(firstPacket),sizeof firstPacket});
    GraphicsBus::check(strip.triangles==before+2 && strip.vifTop==0x1b3 &&
        strip.vuData[242][2]==0x7f7fffff && (strip.vuData[250][3]&0x8000));
    auto* material=strip.vuData.data()+0x1b3;
    std::copy_n(strip.vuData.data()+193,8,material+193);
    material[196][3]=0x3f800000;
    material[199][3]=0; // MINI clamps fog, but Q still uses the original W.
    material[217]=strip.vuData[217];
    material[0]={};material[1]={2};material[2]={0,2};
    material[64]={0xfffff800,4096,0,1};
    material[65][3]=3;
    uint32_t racePacket[]={0x04000010,0x140003c5};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(racePacket),sizeof racePacket});
    GraphicsBus::check(material[242][0]==0xbf000000 && material[242][1]==0x3f800000 &&
                       material[243][0]==42 && material[247][0]==32);
    auto& layer=strip.vuData;
    layer[196][3]=0x3f800000;
    layer[201]={0x3f000000,0x3f800000,0x40000000,0};
    layer[202][0]=1;layer[204][0]=128;
    layer[128]={42,50,180,255};
    uint32_t layerPacket[]={0x040002df,0x140003c5};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(layerPacket),sizeof layerPacket});
    GraphicsBus::check(layer[243]==GraphicsBus::Quad{21,50,255,128});
    material[202][0]=0;material[203][0]=0;
    auto drawn=strip.triangles;
    strip.vif(1,{reinterpret_cast<const uint8_t*>(layerPacket),sizeof layerPacket});
    GraphicsBus::check(strip.triangles==drawn && strip.vifTop==0);
    layer[0]={};layer[1]={2};layer[2]={0,2};
    layer[201]={};layer[202]={};layer[203]={0x3f800000};
    layer[204]={0,0,0x3f800000};
    layer[205]={0x42c80000,0x42480000,0x41c80000,0};
    for(unsigned j=0;j<3;++j)layer[128+j]={0,0,127,0};
    uint32_t highlight[]={0x040001cc,0x140003c5};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(highlight),sizeof highlight});
    GraphicsBus::check(layer[243]==GraphicsBus::Quad{100,50,25,128});
    material[0]={1};material[1]={0,0,1};material[2]={0,0,0xffffffff};
    material[201]={0x3f800000,0,0,0xbe000000};
    material[202]={0,0x3f800000,0,0x3f800000};
    material[203]={0,0,0x3f800000,0};
    material[204]={0,0,0,0x3f000000};
    material[205].fill(0x3f800000);
    for(unsigned j=0;j<3;++j)material[64+j]={0,127,0,j==0?1u:3u};
    uint32_t panorama[]={0x0400024f,0x140003c5};
    strip.vif(1,{reinterpret_cast<const uint8_t*>(panorama),sizeof panorama});
    GraphicsBus::check(material[242][0]==0x3f000000 && material[245][0]==0x3e800000 &&
                       material[248][0]==0x3f400000 && material[242][1]==0x3f000000);
    put(0,0x1000000000008002ull);put(8,14);
    put(16,0x60006000);put(24,13);
    put(32,0xa0006400);put(40,5);
    clear.vram[0]=255;
    clear.gif(bytes.first(48));
    GraphicsBus::check(!clear.paired && clear.clearStrips==17 && !clear.vram[0]);
    GraphicsBus clipped;
    clipped.gs[0]=0x116;clipped.gs[1]=0x80808080;
    clipped.gs[6]=(1ull<<37)|(20ull<<20)|(10ull<<14);
    clipped.gs[0x4c]=10ull<<16;
    clipped.gs[0x18]=8;clipped.gs[0x40]=1ull<<16;
    clipped.vram[256]=0xff;
    clipped.vertex(0,false);
    clipped.gs[3]=(16ull<<16)|48;
    clipped.vertex((16ull<<16)|48,true);
    GraphicsBus::check(clipped.rgb[0]==0xffff0000 && clipped.rgb[1]==0xffff0000 && !clipped.rgb[2]);
    clipped.gs[0]=6;clipped.gs[1]=0;clipped.gs[0x4c]=0x10a0000;
    clipped.gs[0x47]=0x30000;clipped.gs[0x40]=0;
    clipped.vertex(0,false);
    clipped.vertex((16ull<<16)|48,true);
    GraphicsBus::check(clipped.rgb[0]==0xff000000 && clipped.rgb[1]==0xffff0000);
    clipped.gs[0]=0x116;clipped.gs[1]=0x80808080;
    clipped.gs[0x40]=1ull<<48;
    clipped.gs[3]=0;clipped.vram[32]=0x20;clipped.vram[272+1]=0xff;
    clipped.vertex(8,false);
    clipped.gs[3]=(64ull<<16)|16;
    clipped.vertex((32ull<<16)|24,true);
    GraphicsBus::check(clipped.rgb[0]==0xffff0000 && clipped.rgb[640]==0xff00ff00);
    // PSMT8 upload from TopRoot ends with eight bytes of GIF padding.
    bus.gs[0x50]=(19ull<<56)|(10ull<<48);
    bus.gs[0x51]=bus.gs[0x53]=0;
    bus.gs[0x52]=(199ull<<32)|552;
    std::vector<uint8_t> pixels(109856,0xfa);
    pixels[109847]=0x42;
    auto next=bus.byte8(0,10,0,199);
    bus.vram.at(next)=0x27;
    bus.upload(pixels);
    GraphicsBus::check(bus.vram.at(bus.byte8(0,10,551,198))==0x42 && bus.vram.at(next)==0x27);
    bus.gs[0x50]=0x3fffull<<32;
    bus.gs[0x52]=(2ull<<32)|8;
    bus.upload(std::span(pixels).first(64));
    GraphicsBus::check(bus.vram.at(bus.byte32(0x3fff,1,7,1))==0xfa);
    bus.gs[0x50]=0x14013fe000000000ull;
    bus.gs[0x52]=(16ull<<32)|16;
    bus.upload(std::span(pixels).first(128));
    GraphicsBus::check((bus.vram.at(bus.nibble4(0x3fe0,1,0,0)/2)&15)==10);
    std::cout<<"GIF, VIF1, GS clear and invalid range passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

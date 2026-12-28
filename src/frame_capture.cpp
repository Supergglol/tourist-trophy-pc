#include "frame_capture.hpp"
#include "field_bmp.hpp"
#include <cstdlib>

#include "selector_hd.hpp"
#include <memory>

namespace palHD {
// Separate GS copies for subpixel samples. Never feed their output back to EE.
static bool sampling=false;
static void captureScene(GraphicsBus& g,unsigned channel,GraphicsBus::Bytes data){
    static std::unique_ptr<GraphicsBus> initial;
    struct Packet {unsigned id;std::vector<uint8_t> bytes;};
    static std::vector<Packet> packets;
    if(channel!=3){
        if(!initial){
            initial=std::make_unique<GraphicsBus>(g);
            sceneDraws=0;
        }
        packets.push_back({channel,{data.begin(),data.end()}});
        return;
    }
    auto base=std::move(initial);
    auto stream=std::move(packets);
    packets.clear();
    sceneFrame=0;
    if(!base || sceneDraws<500 || (g.display[9]&511)>160 ||
       ((g.display[9]>>15)&31)==2 || (g.gs[0x40]>>48&2047)!=255)return;
    const unsigned offset=640*512*((g.display[9]&511)/160);
    struct Guard {
        Guard(){sampling=true;enabled=false;}
        ~Guard(){sampling=false;enabled=true;sampleX=sampleY=0;}
    } guard;
    std::vector<uint32_t> grid(1920*1280);
    for(int pass=0;pass<15;++pass){
        int i=(pass+7)%15;
        sampleX=(i%3-1)*5;
        sampleY=(i/3-2)*3;
        auto bus=std::make_unique<GraphicsBus>(*base);
        for(auto& packet:stream){
            if(packet.id==2)bus->submitPath3(packet.bytes);
            else if(bus->vif1IRQ && bus->vif1Tail.size()==packet.bytes.size() &&
                    (packet.bytes.empty() || !std::memcmp(packet.bytes.data(),bus->vif1Tail.storage.data()+bus->vif1Tail.cursor,packet.bytes.size())))
                bus->resumeVif1();
            else{
                bus->vif1IRQ=0;bus->vif1Tail.clear();
                bus->vif(1,packet.bytes);
            }
        }
        if(!pass && (bus->rgb!=g.rgb || bus->vram!=g.vram)){
            std::fprintf(stderr,"HD scene rejected: center mismatch\n");return;
        }
        for(int y=0;y<256;++y)for(int x=0;x<640;++x)
            grid[(y*5+i/3)*1920+x*3+i%3]=bus->rgb[offset+y*640+x];
    }
    scenePixels.assign(width*height,0);
    scanlines(0,height,[&](int y){
        float sy=(y+.5f)*1280/height-.5f;
        int j=int(sy);
        for(int x=0;x<active;++x){
            float sx=(x+.5f)*1920/active-.5f;
            int k=int(sx);
            auto row=[&](int r){
                auto p=grid.data()+1920*r+k;
                return lerp(unpack(p[0]),unpack(p[1]),sx-k);
            };
            scenePixels[y*width+margin+x]=pack(lerp(row(j),row(j+1),sy-j));
        }
    });
    sceneFrame=g.flips+1;
    std::fprintf(stderr,"HD scene %u 1920x1280 center verified\n",sceneFrame);
}
}
void GraphicsBus::recordFrame(unsigned channel,Bytes data){
    if(channel==3)sceneBarrier();
    if(palHD::sampling)return;
    static bool sceneHD=[]{
        auto value=std::getenv("TT_SCENE_HD");
        return value && !std::strcmp(value,"1");
    }();
    if(sceneHD && palHD::enabled){
        try{palHD::captureScene(*this,channel,data);}
        catch(const std::exception& e){
            sceneHD=false;
            palHD::sceneFrame=0;
            std::fprintf(stderr,"HD scene disabled: %s\n",e.what());
        }
    }
    if(channel==3){
        static const char* prefix=std::getenv("TT_FIELD_PREFIX");
        static const char* list=std::getenv("TT_FIELD_LIST");
        if(prefix && list){
            for(auto p=list;*p;){
                char* next=nullptr;
                auto n=std::strtoul(p,&next,10);
                if(next==p)break;
                if(n==flips+1){
                    auto path=std::string(prefix)+"-"+std::to_string(n)+".bmp";
                    writeFieldBmp(this,path.c_str());
                    if(std::getenv("TT_SCANOUT_TRACE")){
                        std::fprintf(stderr,"Scanout %u PMODE %llx SMODE2 %llx DISPFB %llx DISPLAY %llx FRAME %llx SCISSOR %llx\n",
                            flips+1,(unsigned long long)display[0],(unsigned long long)display[2],
                            (unsigned long long)display[9],(unsigned long long)display[10],
                            (unsigned long long)gs[0x4c],(unsigned long long)gs[0x40]);
                        std::ofstream dump(path+".vram",std::ios::binary);
                        dump.write(reinterpret_cast<const char*>(vram.data()),vram.size());
                    }
                    break;
                }
                if(*next!=',')break;
                p=next+1;
            }
        }
    }
    static const char* target=std::getenv("TT_RECORD_FRAME");
    static const unsigned number=target?unsigned(std::atoi(target)):0;
    if(!number || flips+1!=number)return;
    static std::ofstream out;
    auto write=[](auto& v){
        auto b=frameCapture::bytes(v);
        out.write(reinterpret_cast<const char*>(b.data()),b.size());
    };
    if(!out.is_open()){
        auto path=std::getenv("TT_FRAME_PATH");
        check(path && deferredPath3.empty());
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(path,std::ios::binary);
        auto id=frameCapture::magic;
        write(id);frameCapture::initial(*this,write);
    }
    write(channel);
    if(channel==3){
        write(display);write(rgb);write(vram);out.close();
    }else{
        uint32_t n=uint32_t(data.size());
        write(n);
        if(n)out.write(reinterpret_cast<const char*>(data.data()),n);
    }
}

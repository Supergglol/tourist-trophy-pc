#include "../src/field_bmp.hpp"
#include "../src/frame_capture.hpp"
#include "../src/gs_compute.hpp"
#include "../src/selector_hd.hpp"
#include <chrono>
#include <iostream>
#include <memory>
#include <optional>

static int replay(char** argv,std::optional<GraphicsBus::SceneWindow>& session){
    gsCompute::counters={};
    std::ifstream in(argv[1],std::ios::binary);
    in.exceptions(std::ios::badbit|std::ios::failbit);
    auto read=[&](auto& v){
        auto b=frameCapture::bytes(v);
        in.read(reinterpret_cast<char*>(b.data()),b.size());
    };
    auto g=std::make_unique<GraphicsBus>();
    // The game owns one raster pool for the entire session. A CPU-only
    // SceneWindow owns no bus reference. GPU chaining and asynchronous
    // drawing require a local guard that drains before this bus is freed.
    std::optional<GraphicsBus::SceneWindow> local;
    const bool fifoReplay=std::getenv("TT_FIFO_REPLAY")!=nullptr;
    if(fifoReplay || std::getenv("TT_GPU_CHAIN") || std::getenv("TT_DRAW_THREAD"))local.emplace(*g);
    else if(!session)session.emplace(*g);
    palHD::enabled=std::getenv("TT_REPLAY_HD")!=nullptr;
    palHD::owner=nullptr;
    palHD::videoBase[0]=palHD::videoBase[1]=nullptr;
    if(palHD::enabled)for(auto& page:palHD::pages)page.clear();
    unsigned id;
    read(id);GraphicsBus::check(id==frameCapture::magic);
    frameCapture::initial(*g,read);
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    unsigned count=0;
    Clock::duration packetTime{};
    uint64_t payloadBytes=0;
    const bool profile=std::getenv("TT_REPLAY_TIMINGS")!=nullptr;
    std::ofstream timing;
    if(profile)timing.open(std::string(argv[2])+".times");
    const char* dump=std::getenv("TT_REPLAY_PAGE");
    const unsigned pageIndex=dump?std::strtoul(dump,nullptr,10):0;
    GraphicsBus::check(pageIndex<=512-80); // 640x256 PSMCT32, ten pages per row
    std::vector<uint8_t> data;
    const char* watch=std::getenv("TT_WATCH_BYTE");
    const auto address=watch?std::stoul(watch,nullptr,0):0ul;
    GraphicsBus::check(address<g->vram.size());
    unsigned previous=g->vram[address];
    for(;;){
        unsigned channel,n;
        read(channel);
        if(channel==3)break;
        read(n);GraphicsBus::check(n<=32*1024*1024 && (channel==1 || channel==2));
        data.resize(n);if(n)read(data);
        payloadBytes+=n;
        auto packetStart=Clock::now();
        auto before=fifoReplay?0u:g->triangles;
        if(channel==1){
            // Exercise the runtime IRQ path when the recorded packet is
            // exactly the suffix retained at the preceding interrupt.
            if(g->vif1IRQ && g->vif1Tail.size()==n &&
               (!n || !std::memcmp(data.data(),g->vif1Tail.storage.data()+g->vif1Tail.cursor,n))){
                g->resumeVif1();
            }else{
                g->vif1IRQ=0;g->vif1Tail.clear();
                g->vif(1,data);
            }
        }else if(fifoReplay){
            g->dmaStream.assign(data.begin(),data.end());
            g->recordFrame(2,g->dmaStream);
            g->submitPath3(g->dmaStream);
        }else {if(palHD::enabled)g->recordFrame(2,data);g->submitPath3(data);}
        if(fifoReplay && (profile || dump))GraphicsBus::sceneBarrier();
        packetTime+=Clock::now()-packetStart;
        if(profile){
            auto us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-packetStart).count();
            timing<<count<<" "<<us<<" "<<g->triangles-before<<" "<<n<<" "<<channel
                  <<" "<<std::hex<<g->vif1IRQ<<std::dec<<" "<<g->vif1Tail.size()<<"\n";
        }
        if(watch){
            GraphicsBus::sceneBarrier();
            unsigned current=g->vram[address];
            if(current!=previous)
                std::cerr<<"watch byte "<<address<<" packet "<<count<<" path "<<channel
                         <<" triangles "<<before<<".."<<g->triangles<<" value "<<previous<<"->"<<current
                         <<" final_frame "<<std::hex<<g->gs[0x4c]<<std::dec<<"\n";
            previous=current;
        }
        if(dump && before!=g->triangles){
            GraphicsBus::sceneBarrier();
            std::ofstream ppm(std::string(argv[2])+"."+std::to_string(count)+".ppm",std::ios::binary);
            ppm<<"P6\n640 256\n255\n";
            std::array<char,640*3> row;
            for(unsigned y=0;y<256;++y){
                for(unsigned x=0;x<640;++x)
                    std::memcpy(row.data()+3*x,g->vram.data()+g->byte32(pageIndex*32,10,x,y),3);
                ppm.write(row.data(),row.size());
            }
        }
        if(std::getenv("TT_WATCH_GEOMETRY")){
            GraphicsBus::sceneBarrier();
            static std::ofstream state("build/pixel.log");
            auto pixel=[&](unsigned page,unsigned mask){
                unsigned x;
                std::memcpy(&x,g->vram.data()+(g->byte32(page*32,10,220,180)^mask),4);
                return x;
            };
            state<<count<<" "<<g->triangles<<" "<<g->vifMode<<" "<<std::hex<<pixel(240,0)<<" "<<pixel(80,6144)<<" "<<g->gs[0x4c]<<std::dec<<"\n";
        }
        ++count;
    }
    auto barrierStart=Clock::now();
    GraphicsBus::sceneBarrier();
    packetTime+=Clock::now()-barrierStart;
    read(g->display);
    const auto resolveStart=Clock::now();
    if(palHD::enabled)g->recordFrame(3);
    const auto resolveTime=Clock::now()-resolveStart;
    double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::vector<uint32_t> rgb(g->rgb.size());
    std::vector<uint8_t> vram(g->vram.size());
    read(rgb);read(vram);
    if(vram!=g->vram){
        auto diff=std::mismatch(vram.begin(),vram.end(),g->vram.begin());
        auto at=diff.first-vram.begin();
        std::cerr<<"First VRAM difference at page "<<at/8192<<" byte "<<at%8192
                 <<" expected "<<unsigned(*diff.first)<<" actual "<<unsigned(*diff.second)<<"\n";
    }
    if(std::getenv("TT_REPLAY_RAW")){
        std::ofstream out(std::string(argv[2])+".raw",std::ios::binary);
        out.exceptions(std::ios::badbit|std::ios::failbit);
        auto dumpState=[&](auto& v){
            auto bytes=frameCapture::bytes(v);
            out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        dumpState(g->rgb);dumpState(g->vram);dumpState(g->gs);dumpState(g->vu0);dumpState(g->vu1);
    }
    writeFieldBmp(g.get(),argv[2]);
    if(palHD::enabled){
        ++g->flips;
        std::vector<uint32_t> pixels(palHD::width*palHD::height),finished(pixels.size());
        const auto hdStart=Clock::now();
        auto video=g->flips==palHD::sceneFrame && !palHD::scenePixels.empty()?nullptr:palHD::directVideo(g->flips);
        const bool direct=video || palHD::display(pixels.data(),g->flips);
        --g->flips;
        const bool field=(g->display[2]&3)==3 && ((g->display[10]>>44)&2047)==511 &&
                         (g->gs[0x40]>>48&2047)==255;
        if(!direct){
            std::vector<uint32_t> scanout16;
            const auto src=g->scanoutPixels(scanout16);
            if(field){
                std::vector<uint32_t> progressive(640*512);
                palHD::reconstruct(src,progressive.data(),640);
                palHD::scale(progressive.data(),pixels.data(),512);
            }else palHD::render(src,pixels.data(),false);
        }
        if(!(palHD::sceneFiltered && g->flips+1==palHD::sceneFrame)){
            palHD::finishTo(video?video:pixels.data(),finished.data());
            pixels.swap(finished);
        }
        const auto hdMs=std::chrono::duration<double,std::milli>(Clock::now()-hdStart).count();
        std::cout<<"hd_post_ms "<<hdMs<<" ";
        std::ofstream out(std::string(argv[2])+".1080.bmp",std::ios::binary);
        out.exceptions(std::ios::badbit|std::ios::failbit);
        uint32_t size=uint32_t(pixels.size()*4);
        uint32_t header[]={54+size,0,54,40,palHD::width,uint32_t(-palHD::height),0x200001,0,size,0,0,0,0};
        out.write("BM",2).write(reinterpret_cast<char*>(header),sizeof header)
           .write(reinterpret_cast<char*>(pixels.data()),size);
        std::cout<<"1080p direct "<<direct<<" field "<<field<<" ";
    }
    // replay_ms includes reading the capture and resizing packet buffers.
    // The packet and resolve intervals measure work without that overhead.
    if(std::getenv("TT_GRID_TIMINGS")){
        const auto elapsed=std::chrono::duration<double,std::milli>(packetTime+resolveTime).count();
        std::cerr<<"Stages flip "<<g->flips+1<<" render_ms "<<elapsed
                 <<" resolve_ms "<<std::chrono::duration<double,std::milli>(resolveTime).count()
                 <<" replay_overhead_ms "<<ms-elapsed<<"\n";
    }
    auto gpu=gsCompute::counters;
    std::cout<<"flip "<<g->flips+1<<" packets "<<count<<" triangles "<<g->triangles
             <<" gpu_triangles "<<gpu.triangles<<" gpu_passes "<<gpu.completed<<" gpu_failures "<<gpu.failed
             <<" packet_ms "<<std::chrono::duration<double,std::milli>(packetTime).count()
             <<" packet_bytes "<<payloadBytes
             <<" replay_ms "<<ms<<" rgb_equal "<<(rgb==g->rgb)<<" vram_equal "<<(vram==g->vram)<<"\n";
    if(rgb!=g->rgb || vram!=g->vram)return 2;
    if(std::getenv("TT_REQUIRE_GPU") && (!gpu.completed || gpu.failed))return 3;
    return 0;
}
int main(int argc,char** argv) try {
    if(argc<3 || argc>4)throw std::runtime_error("frame_replay capture output.bmp [iterations]");
    int runs=argc==4?std::stoi(argv[3]):1;
    if(runs<1 || runs>1000)throw std::runtime_error("iterations outside 1..1000");
    std::optional<GraphicsBus::SceneWindow> session;
    for(int i=0;i<runs;++i)if(int result=replay(argv,session))return result;
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

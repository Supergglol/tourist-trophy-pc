#include <cfloat>
#include <immintrin.h>
#include <bitset>
#include <semaphore>
#include <thread>
#include <memory>
#include <iostream>
#include <sstream>
#include <fstream>
#include <map>
#include <execution>
#include <numeric>

#include "graphics_bus.hpp"
#include "gs_compute.hpp"
#include <functional>
#include "selector_hd.hpp"
#include <chrono>
#include "raster_pool.hpp"
namespace {
// PSMT4 page offsets separate into two axes with one shared XOR bit.
constexpr auto nibbleAxes=[]{
    std::array<std::array<unsigned,128>,2> axes{};
    for(unsigned i=0;i<128;++i){
        axes[0][i]=GraphicsBus::nibble4(0,0,i,0);
        axes[1][i]=GraphicsBus::nibble4(0,0,0,i);
    }
    return axes;
}();
inline constexpr unsigned sample4(unsigned base,unsigned stride,unsigned x,unsigned y){
    return base*512+16384*((y>>7)*(stride>>1)+(x>>7))+
           (nibbleAxes[0][x&127]^nibbleAxes[1][y&127]);
}
static_assert([]{
    for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x)
        if(sample4(0,0,x,y)!=GraphicsBus::nibble4(0,0,x,y))return false;
    return true;
}());
// CSM1 rearranges index bits before the 32-bit GS block swizzle.
// Only cache offsets. The game can rewrite palette contents between draws.
const auto clut32=[]{
    std::array<unsigned,256> result{};
    for(unsigned i=0;i<256;++i)
        result[i]=GraphicsBus::byte32(0,1,(i&7)+((i&16)>>1),((i&8)>>3)+((i&224)>>4));
    return result;
}();
const auto slice32=[]{
    std::array<unsigned,256> result{};
    for(unsigned i=0;i<256;++i)result[i]=GraphicsBus::byte32(0,1,i&7,i/8);
    return result;
}();

// For 32-bit surfaces the horizontal and vertical address bits are
// disjoint inside a page. Add the page stride separately on each row.
const auto column32=[]{
    std::array<unsigned,640> result{};
    for(unsigned x=0;x<result.size();++x)result[x]=GraphicsBus::byte32(0,10,x,0);
    return result;
}();
#include "gs_fog_span.inc"

// One VIF packet can contain thousands of tiny strips. Keep submission
// order within each row band. A VIF interrupt can split a single DMA stream.
thread_local GraphicsBus* sceneOwner=nullptr;
thread_local bool sceneBatch=false;
thread_local std::bitset<512> scenePages;
struct RenderTimer {
    using Clock=std::chrono::steady_clock;
    static inline const bool enabled=std::getenv("TT_RENDER_COST")!=nullptr;
    unsigned state;
    Clock::time_point start;
    explicit RenderTimer(unsigned id):state(id){if(enabled)start=Clock::now();}
    ~RenderTimer(){
        if(!enabled)return;
        auto us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
        if(us>=25)std::fprintf(stderr,"render %x %lld\n",state,(long long)us);
    }
};
// One ordered consumer. Only copied draw state and the two GS memory
// surfaces cross this boundary, never the EE state or a live VIF span.
struct DrawWorker {
    std::binary_semaphore ready{0},done{0};
    std::function<void()> task;
    std::exception_ptr error;
    gsCompute::Counters counts{};
    bool pending=false;
    std::thread thread;
    DrawWorker():thread([this]{
        for(;;){
            ready.acquire();
            if(!task)return;
            gsCompute::counters={};
            try{task();}catch(...){error=std::current_exception();}
            counts=gsCompute::counters;
            done.release();
        }
    }){}
    void submit(std::function<void()> fn){
        task=std::move(fn);
        pending=true;
        ready.release();
    }
    void wait(){
        if(!pending)return;
        done.acquire();
        pending=false;
        gsCompute::counters.completed+=counts.completed;
        gsCompute::counters.triangles+=counts.triangles;
        gsCompute::counters.failed+=counts.failed;
        if(error){auto p=error;error=nullptr;std::rethrow_exception(p);}
    }
    ~DrawWorker(){
        if(pending)done.acquire();
        task={};
        ready.release();
        thread.join();
    }
};
thread_local DrawWorker* worker=nullptr;
thread_local void (*finishBands)(bool)=nullptr;
thread_local bool batching=false;
struct PendingStrips {
    gsCompute::Batch batch{};
    bool even=false;
    unsigned end=0;
    std::vector<std::function<void()>> fallback;
    void flush(){
        end=0;even=false;
        for(auto& draw:fallback)draw();
        fallback.clear();
    }
};
thread_local PendingStrips strips;
void drainBands(bool overlap=false,bool retain=false){
    if(worker)worker->wait();
    sceneBatch=false;
    if(auto finish=finishBands){finishBands=nullptr;finish(overlap && worker && !strips.end);}
    if(gsCompute::pending && (!retain || strips.end))gsCompute::resolvePages();
    if(strips.end)strips.flush();
}
struct PacketBands {
    GraphicsBus& bus;
    PacketBands(GraphicsBus& g,bool active):bus(g){
        if((sceneBatch || worker) && (!active || (sceneOwner!=&bus && !gsCompute::sampleGeometry)))drainBands();
        batching=active;
    }
    ~PacketBands() noexcept(false){
        batching=false;
        if(std::uncaught_exceptions()){finishBands=nullptr;sceneBatch=false;strips.end=0;strips.even=false;strips.fallback.clear();return;}
        bool more=sceneOwner==&bus && bus.vif1IRQ && !bus.vif1Tail.empty();
        // A private replay keeps the batch open across GIF boundaries.
        // Sprites, conflicting uploads and sceneBarrier drain it in order.
        if(sceneBatch && (more || gsCompute::sampleGeometry))return;
        drainBands(more,gsCompute::sampleGeometry);
    }
};
}
#include "pal_gs_fifo.inc"
namespace {
struct DrawProfile {
    using Key=std::array<uint64_t,7>;
    using Clock=std::chrono::steady_clock;
    static inline const bool enabled=std::getenv("TT_DRAW_PROFILE")!=nullptr;
    static inline std::map<Key,std::pair<long long,unsigned>> totals;
    static inline unsigned last=0;
    Clock::time_point start;
    std::pair<long long,unsigned>* counter=nullptr;
    static void flush(){
        if(totals.empty())return;
        std::ofstream out("draw-profile.log",std::ios::app);
        for(auto& [key,v]:totals){
            out<<std::dec<<last<<" "<<v.first/1000<<" "<<v.second<<std::hex;
            for(auto k:key)out<<" "<<k;
            out<<"\n";
        }
        totals.clear();
    }
    DrawProfile(unsigned flip,const uint64_t* g){
        if(!enabled)return;
        if(flip!=last){flush();last=flip;}
        static const auto selected=std::getenv("TT_DRAW_FIELD");
        static const unsigned field=selected?unsigned(std::strtoul(selected,nullptr,10)):0;
        if(selected?flip!=field:(flip!=1850 && flip!=2100 && flip!=1650 && flip!=2249))return;
        // Standalone replay ends without advancing to another field.
        static const int onExit=std::atexit(flush);
        (void)onExit;
        counter=&totals[{g[0],g[6]>>20&63,g[8]&15,g[0x42]&255,g[0x47],g[0x4c],g[0x4e]}];
        start=Clock::now();
    }
    ~DrawProfile(){if(counter){
        counter->first+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
        ++counter->second;
    }}
};
struct GsTiming {
    using Clock=std::chrono::steady_clock;
    // The launcher sets TT_TIMINGS after static initialization. Keep the
    // per-triangle clock opt-in for standalone profiling, not normal play.
    static inline const bool detailed=std::getenv("TT_TIMINGS")!=nullptr;
    static inline long long ns[3]{};
    static inline unsigned group=0;
    Clock::time_point start;
    int slot;
    GsTiming(unsigned flip,int s):slot(s){
        if(renderDisplay || (!s && !detailed))return;
        if(palRaster::sampleWorker)return;
        static const bool enabled=std::getenv("TT_TIMINGS")!=nullptr;
        if(!enabled)return;
        if(group!=flip/50){
            if(detailed)std::ofstream("gs-times.log",std::ios::app)<<group*50<<" ms tri/upload/vif(inclusive) "
                <<ns[0]/1000000<<' '<<ns[1]/1000000<<' '<<ns[2]/1000000<<'\n';
            else std::ofstream("pal-vif.log",std::ios::app)<<group*50<<" ms upload/vif(inclusive) "
                <<ns[1]/1000000<<' '<<ns[2]/1000000<<'\n';
            group=flip/50;
            ns[0]=ns[1]=ns[2]=0;
        }
        start=Clock::now();
    }
    ~GsTiming(){
        if(start!=Clock::time_point{})ns[slot]+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
    }
};
}
namespace {
void traceDraw(GraphicsBus& g,uint64_t xy,unsigned op,GraphicsBus::Bytes data={}){
    static const char* target=std::getenv("TT_REPLAY_FLIP");
    static const unsigned number=target?unsigned(std::atoi(target)):0;
    if(!number || g.flips!=number)return;
    static std::ofstream out("gs-replay.bin",std::ios::binary);
    auto write=[&](auto p,size_t n){out.write(reinterpret_cast<const char*>(p),n);};
    static bool initial=true;
    if(initial){
        write(g.vram.data(),g.vram.size());write(g.rgb.data(),g.rgb.size()*4);
        initial=false;
    }
    write(&op,4);write(&xy,8);write(g.gs,sizeof g.gs);
    if(!data.empty())write(data.data(),data.size());
}
}
namespace {thread_local GraphicsBus::SceneWindow* poolOwner=nullptr;}
GraphicsBus::SceneWindow::SceneWindow(GraphicsBus& bus){
    if(!poolOwner && !std::getenv("TT_STD_PAR") && !std::getenv("TT_DRAW_THREAD")){
        palRaster::rasterPool=new palRaster::RasterPool;
        poolOwner=this;
    }
    if(!sceneOwner && !std::getenv("TT_REPLAY_FLIP") &&
       (std::getenv("TT_GPU_CHAIN") || std::getenv("TT_DRAW_THREAD"))){
        if(std::getenv("TT_DRAW_THREAD")){
            worker=new DrawWorker;
        }
        sceneOwner=&bus;
        active=true;
    }
}
GraphicsBus::SceneWindow::~SceneWindow() noexcept(false){
    struct Cleanup{
        bool owned;
        ~Cleanup(){
            if(!owned)return;
            delete palRaster::rasterPool;
            palRaster::rasterPool=nullptr;
            poolOwner=nullptr;
        }
    } cleanup{poolOwner==this};
    if(poolOwner==this && fifo){
        std::unique_ptr<PalGsFifo> queue(fifo);
        fifo=nullptr;
        if(!std::uncaught_exceptions())queue->wait();
    }
    if(!active)return;
    sceneOwner=nullptr;
    // Join before process shutdown, outside Windows' TLS loader lock.
    std::unique_ptr<DrawWorker> activeWorker(worker);
    worker=nullptr;
    if(std::uncaught_exceptions()){
        if(activeWorker)try{activeWorker->wait();}catch(...){}
        finishBands=nullptr;sceneBatch=false;return;
    }
    if(activeWorker)activeWorker->wait();
    drainBands();
}
void GraphicsBus::sceneBarrier(){
    if(fifo)fifo->wait();
    if(sceneBatch || worker || gsCompute::pending)drainBands();
}
void GraphicsBus::replayGif(Bytes stream){
    // Selector samples already run on independent workers. Avoid wrapping
    // thousands of tiny bike triangles in nested deferred row jobs.
    PacketBands batch(*this,!DrawProfile::enabled && !(palHD::selectorSample && palRaster::sampleWorker));
    gif(stream);
}
#include "gif_plan.hpp"
void GifPlan::run(GraphicsBus& g) const{
    static const bool profileOps=std::getenv("TT_ROAD_TIMES")!=nullptr;
    using OpClock=std::chrono::steady_clock;
    auto last=profileOps?OpClock::now():OpClock::time_point{};
    OpClock::duration elapsed[4]{};
    unsigned kind=0;
    auto change=[&](unsigned next){
        if(next==kind)return;
        auto now=OpClock::now();
        elapsed[kind]+=now-last;
        last=now;kind=next;
    };
    auto swap=[&]{
        for(unsigned r:{6,8,0x14,0x16,0x18,0x34,0x36,0x40,0x42,0x47,0x4c,0x4e})
            std::swap(g.gs[r],g.gs[r+1]);
        g.gs[0]^=0x200;
    };
    for(size_t i=0;i<ops.size();){
        PacketBands packet(g,!(palHD::selectorSample && palRaster::sampleWorker));
        for(;;){
            auto& op=ops[i++];
            if(profileOps && op.code>=Triangle)change(op.code-Triangle);
            if(op.code==Boundary)break;
            if(op.code==Triangle){
                auto& t=draws[op.index];
                bool second=g.gs[0]&0x200;
                if(second)swap();
                g.trianglePrepared(t.a,t.b,t.c,&t.setup);
                if(second)swap();
            }else if(op.code==Sprite)g.vertex(op.value,op.index!=0);
            else if(op.code==Transfer)g.upload(images[op.index]);
            else{
                g.gs[op.code]=op.value;
                if(!op.code)g.paired=false;
            }
        }
    }
    if(profileOps){
        change(4);
        auto ms=[&](int i){return std::chrono::duration<double,std::milli>(elapsed[i]).count();};
        std::fprintf(stderr,"Plan gpu %d triangles %.3f sprites %.3f transfer %.3f boundary %.3f\n",
            int(gsCompute::sampleGeometry),ms(0),ms(1),ms(2),ms(3));
    }
    g.pending=pending;g.packets=packets;g.finishPending=finishPending;
    g.stripCount=stripCount;std::copy_n(strip,2,g.strip);
    std::copy_n(gs+1,5,g.gs+1);
}
void GraphicsBus::vertex(uint64_t xy,bool kick){
        if((sceneBatch || worker) && ((sceneOwner!=this && !gsCompute::sampleGeometry) || !batching))drainBands();
        if(gs[0]&0x200){
            // Present the selected GS context to the shared rasterizer.
            auto swapContext=[&]{
                for(unsigned r:{6,8,0x14,0x16,0x18,0x34,0x36,0x40,0x42,0x47,0x4c,0x4e})
                    std::swap(gs[r],gs[r+1]);
                gs[0]^=0x200;
            };
            swapContext();
            try{vertex(xy,kick);}catch(...){swapContext();throw;}
            swapContext();
            return;
        }
        traceDraw(*this,xy,kick);
        unsigned primitive=gs[0]&7;
        if(primitive>=3 && primitive<=5){
            Vertex next{xy,gs[(gs[0]&256)?3:2],gs[1]};
            if(stripCount<2)strip[stripCount++]=next;
            else{
                if(kick)triangle(strip[0],strip[1],next);
                if(primitive==3)stripCount=0;
                else{
                    if(primitive==4)strip[0]=strip[1];
                    strip[1]=next;
                }
            }
            return;
        }
        if(!paired){first=xy;uv0=gs[0]&256?gs[3]:gs[2];paired=true;return;}
        if(worker)worker->wait();
        paired=false;
        if(!kick)return;
        if(gsCompute::sampleGeometry && (finishBands || gsCompute::pending)){
            // Scratch sprites expand to two triangles. Their own access
            // checks determine whether a host read is actually necessary.
            const bool scratch=(gs[0x4c]&511)>=400 && (gs[0]==0x11e || gs[0]==0xe || gs[0]==0x4e);
            const bool alphaStrip=gs[0]==0x15e && gs[0x4c]==0xffffffff000a00f0ull &&
                gs[0x47]==0x3800f && gsCompute::parallelGeometry();
            static const bool localLighting=std::getenv("TT_CPU_LIGHT")==nullptr;
            const bool lightStrip=localLighting && (gs[0]==0x15e || gs[0]==0x4e) &&
                gs[0x4c]==0xa00f0 && gs[0x47]==0x3820c && gsCompute::parallelGeometry();
            // The complete strip checks below validate the GS state.
            // Gaps or incompatible state drain pending work before fallback.
            if(!(alphaStrip || lightStrip) || !strips.end)
                drainBands(false,scratch || alphaStrip || lightStrip || (gs[0]==6 && gsCompute::parallelGeometry()));
        }
        RenderTimer spriteCost(0x20000+unsigned(gs[0]));
        auto frame=gs[0x4c],off=gs[0x18],tex=gs[6];
        unsigned page=frame&511;
        // The first CORE list clears all 512 GS pages as a 1024x1024 PSMCT32 surface.
        if(frame==0x100000 && gs[0]==6 && gs[0x47]==0x30000 && gs[0x4e]==1 &&
           gs[0x40]==0x3ff000003ff0000ull && off==0x600800006008ull && uint32_t(gs[1])==0){
            drainBands();
            check((first>>32)==0 && (xy>>32)==0 && (first>>16)==0x6000 && (xy>>16)==0xa000);
            unsigned x=first&65535;
            check(x>=0x6000 && x<0xa000 && !(x&1023) && (xy&65535)==x+1024);
            for(unsigned row=0;row<32;row++){
                unsigned p=16*row+((x-0x6000)>>10);
                std::memset(vram.data()+p*8192,0,8192);
                if(p<320){
                    unsigned start=(p/10)*32*640+(p%10)*64;
                    for(unsigned y=0;y<32;y++)std::memset(rgb.data()+start+y*640,0,256);
                }
            }
            ++clearStrips;return;
        }
        const unsigned pitch=frame>>16&63;
        const bool display24=(frame>>24&63)==1 && pitch==10 && (page==0 || page==160);
        const bool simpleFill=(frame>>24&63)<=1 && gs[0]==6 && (gs[0x47]==0x30000 || (!display24 && !gs[0x47]));
        // The opaque PSMT4 copy below cannot perform GS alpha tests or
        // blending. Keep the HUD on the full fragment path for those draws.
        const bool composite4=(gs[0]&64) || (gs[0x47]&1);
        if(((gs[0]&0x17)==0x16 && (composite4 || !(gs[0]&256) || (tex>>20&63)!=20 || (tex>>14&1) || pitch!=10 || (page!=0 && page!=160))) ||
           ((gs[0]&0x17)==6 && (!display24 || (frame>>32&0xffffff)!=0xffffff) && !simpleFill)){
            // Textured screen copy: XY and UV vary independently across the rectangle.
            auto corner=[&](bool right,bool bottom){
                auto pos=(right?xy:first)&65535;
                pos|=(bottom?xy:first)&0xffff0000ull;
                auto uv=((right?gs[3]:uv0)&65535)|((bottom?gs[3]:uv0)&0xffff0000ull);
                // Sprites use the second vertex's Q for both endpoints.
                if(!(gs[0]&256))uv=uint32_t(right?gs[2]:uv0)|((bottom?gs[2]:uv0)&0xffffffff00000000ull);
                return Vertex{pos|(xy&0xffffffff00000000ull),uv,gs[1]};
            };
            auto a=corner(false,false),b=corner(true,false),c=corner(false,true),d=corner(true,true);
            // PSMT8 fixed-UV postprocess. Aligned rectangles with power-of-two
            // spans have exact binary barycentrics. Step UV in 12.4 instead
            // of interpolating twice along their common diagonal.
            const auto prim=gs[0],wrap=gs[8];
            // Full-height PAL strips. The fractional offsets place the
            // sample inside the same texel on both sides of the diagonal.
            const unsigned xStart=a.xy&65535,xEnd=d.xy&65535;
            const unsigned yStart=a.xy>>16&65535,yEnd=d.xy>>16&65535;
            // Selector blur and accumulation. An aligned sprite with unit UV
            // slope samples at texel centres, so neither triangle can round
            // to a neighbour. Source and destination occupy disjoint pages.
            static const bool selectorSpans=!std::getenv("TT_GENERIC_SELECTOR");
            // The HUD draws the same indexed square with two CLUT slices.
            // Both axes have unit slope and half-texel centres. The four
            // texture pages end immediately before the destination page.
            if(prim==0x11e && frame==0x300fc && (tex&~(2ull<<56))==0x3e50621411f00ull &&
               wrap==0x28c0028c00aull && off==0x7ae800007ae8ull &&
               gs[0x40]==0xa3000000a30000ull && uint32_t(gs[0x47])==0x3840c &&
               (gs[0x4e]>>32&1) && uint32_t(gs[1])==0x80808080 &&
               xStart==0x7ae0 && yStart==0x7ae0 && xEnd==0x8520 && yEnd==0x8520 &&
               !a.st && d.st==0xa400a40){
                drainBands();
                auto load=gs[0x16];
                bool swap=(load>>20&63)==19 && (load>>61) && !(tex>>61) &&
                          ((load^tex)&(0x7ffffull<<37))==0;
                uint32_t palette[16];
                for(unsigned i=0;i<16;++i){
                    unsigned idx=i+16*(tex>>56&15);
                    auto pos=0x1f28*256+(swap?clut32[idx]:slice32[idx]);
                    std::memcpy(&palette[i],vram.data()+pos,4);
                }
                for(unsigned y=0;y<164;++y){
                    auto dst=vram.data()+byte32(252*32,3,0,y);
                    for(unsigned x=0;x<164;++x){
                        auto pos=sample4(0x1f00,4,x,y);
                        auto color=palette[(vram[pos/2]>>((pos&1)*4))&15];
                        std::memcpy(dst+column32[x],&color,4);
                    }
                }
                triangles+=2;++sprites;return;
            }
            // PAL selector: reduce a display buffer, expand its softened
            // reflection and darken the bike shadow. Half-rate UVs sample
            // at 1/4 and 3/4, safely away from texel boundaries. The
            // reduction uses exact binary barycentrics on a 32x128 block.
            if(selectorSpans && uint32_t(gs[0x47])==0x3820c && (gs[0x4e]>>32&1) &&
               !(a.st>>16) && (prim==0x15e || prim==0x11e) && (tex>>34&7)==1){
                unsigned base=tex&16383;
                if(prim==0x11e && frame==0x50110 && gs[0x40]==0x7f0000013f0000ull &&
                   (base==0 || base==160*32) && (tex>>14&4095)==74 && wrap==0x3fc009fc00aull &&
                   off==0x7c0800007608ull && uint32_t(gs[1])==0x80808080 &&
                   xStart>=0x7600 && !(xStart&511) && xEnd==xStart+512 && xEnd<=0x8a00 &&
                   yStart==0x7c00 && yEnd==0x8400 && a.st==2*(xStart-0x7600) &&
                   d.st==a.st+0x10000400){
                    drainBands();
                    for(unsigned j=0;j<128;j++){
                        auto from=vram.data()+byte32(base,10,0,j*2+1);
                        auto to=vram.data()+byte32(272*32,5,0,j);
                        unsigned start=(xStart-0x7600)/16;
                        for(unsigned i=start;i<start+32;i++){
                            auto t=to+column32[i];
                            std::memcpy(t,from+column32[i*2+1],3);t[3]=gs[0x3b]&255;
                        }
                    }
                    triangles+=2;++sprites;return;
                }
                if(prim==0x15e && !a.st && xStart==0x6c00 && xEnd==0x9400 && yStart==0x7800 &&
                   yEnd==0x8800 && gs[0x40]==0xff0000027f0000ull && (tex>>14&4095)==5){
                    bool shadow=frame==0xff000000000a0160ull && base==0x3600 &&
                        wrap==0x3fc004fc00aull && off==0x780800006c08ull && d.st==0x10001400 &&
                        (gs[0x42]&255)==0x44 && uint32_t(gs[1])==0x5a000000;
                    bool reflection=(frame==0xff000000010a0000ull || frame==0xff000000010a00a0ull) &&
                        base==0x2200 && wrap==0x1f8004f800aull && d.st==0x8001400 &&
                        (off==0x780c00006c08ull || off==0x780400006c08ull) &&
                        ((renderDisplay?renderDisplay:display)[2]&3)==3 && ((renderDisplay?renderDisplay:display)[10]>>44&2047)==511 &&
                        gs[0x42]==0x4c00000064ull && uint32_t(gs[1])==0x80808080;
                    if(shadow || reflection){
                        drainBands();
                        for(unsigned j=0;j<256;j++){
                            auto from=vram.data()+byte32(base,5,0,shadow?j:std::min(j/2,126u));
                            auto to=vram.data()+byte32(page*32,10,0,j);
                            for(unsigned i=0;i<640;i+=2){
                                auto t=reinterpret_cast<__m128i*>(to+column32[i]);
                                auto old=_mm_loadl_epi64(t);
                                auto s=from+column32[std::min(i/2,shadow?319u:318u)];
                                __m128i value;
                                if(shadow){
                                    auto scale=_mm_set1_epi16(short(128-(s[3]*90>>7)));
                                    value=_mm_srli_epi16(_mm_mullo_epi16(_mm_cvtepu8_epi16(old),scale),7);
                                }else{
                                    unsigned color;std::memcpy(&color,s,4);
                                    auto dest=reinterpret_cast<const __m128i*>(rgb.data()+(page/160*512+j)*640+i);
                                    auto prev=_mm_cvtepu8_epi16(_mm_shuffle_epi8(_mm_loadl_epi64(dest),
                                        _mm_setr_epi8(2,1,0,3,6,5,4,7,-1,-1,-1,-1,-1,-1,-1,-1)));
                                    auto delta=_mm_sub_epi16(_mm_cvtepu8_epi16(_mm_set1_epi32(int(color))),prev);
                                    value=_mm_add_epi16(prev,_mm_srai_epi16(_mm_mullo_epi16(delta,_mm_set1_epi16(76)),7));
                                }
                                auto mask=_mm_set1_epi32(0xffffff);
                                auto pair=_mm_and_si128(mask,_mm_packus_epi16(value,value));
                                _mm_storel_epi64(t,_mm_or_si128(pair,_mm_andnot_si128(mask,old)));
                                if(reflection){
                                    auto dest=reinterpret_cast<__m128i*>(rgb.data()+(page/160*512+j)*640+i);
                                    auto swapped=_mm_shuffle_epi8(pair,_mm_setr_epi8(2,1,0,3,6,5,4,7,-1,-1,-1,-1,-1,-1,-1,-1));
                                    _mm_storel_epi64(dest,_mm_or_si128(swapped,_mm_andnot_si128(mask,_mm_loadl_epi64(dest))));
                                }
                            }
                        }
                        triangles+=2;++sprites;return;
                    }
                }
            }
            // Final selector accumulation. These 32x256 sprites have exact
            // half-texel coordinates, a constant blend and disjoint pages.
            if(selectorSpans && prim==0x15e && (frame==0x10a0000 || frame==0x10a00a0) &&
               off==0x780800006c08ull && (tex&0x1fffffffffull)==0x62802a200ull &&
               wrap==0x3fc009fc00aull && uint32_t(gs[1])==0x80808080 &&
               uint32_t(gs[0x47])==0x3820c && (gs[0x4e]>>32&1) &&
               (gs[0x42]&255)==0x64 && (gs[0x42]>>32&255)<=128 &&
               yStart==0x7800 && yEnd==0x8800 && xStart>=0x6c00 && !(xStart&511) &&
               xEnd==xStart+512 && xEnd<=0x9400 && a.st==xStart-0x6c00 &&
               d.st==0x10000000u+xEnd-0x6c00 && gs[0x40]==0xff0000027f0000ull){
                drainBands();
                unsigned x=xStart-0x6c00;
                x>>=4;
                if(palHD::enabled)palHD::selectorResolve[page/160]=flips+1;
                auto factor=_mm_set1_epi16(short(gs[0x42]>>32&255));
                for(unsigned y=0;y<256;y++){
                    auto src=vram.data()+byte32(272*32,10,0,y);
                    auto dst=vram.data()+byte32(page*32,10,0,y);
                    auto screen=rgb.data()+(page/160*512+y)*640;
                    for(unsigned i=x;i<x+32;i+=2){
                        auto from=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(src+column32[i]));
                        auto prior=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(screen+i));
                        auto reverse=[](__m128i v){
                            return _mm_shuffle_epi8(v,_mm_setr_epi8(2,1,0,3,6,5,4,7,-1,-1,-1,-1,-1,-1,-1,-1));
                        };
                        auto before=_mm_cvtepu8_epi16(prior);
                        auto delta=_mm_sub_epi16(_mm_cvtepu8_epi16(reverse(from)),before);
                        auto sum=_mm_add_epi16(before,_mm_srai_epi16(_mm_mullo_epi16(delta,factor),7));
                        auto mask=_mm_set1_epi32(0xffffff);
                        auto result=_mm_and_si128(mask,_mm_packus_epi16(sum,sum));
                        _mm_storel_epi64(reinterpret_cast<__m128i*>(screen+i),
                            _mm_or_si128(result,_mm_andnot_si128(mask,prior)));
                        auto target=reinterpret_cast<__m128i*>(dst+column32[i]);
                        _mm_storel_epi64(target,_mm_or_si128(reverse(result),
                            _mm_andnot_si128(mask,_mm_loadl_epi64(target))));
                    }
                }
                triangles+=2;++sprites;return;
            }
            if(selectorSpans && (prim==0x15e || prim==0x156 || prim==0x11e) &&
               (frame>>24&63)==0 && (prim==0x11e || (gs[0x42]&255)==0x64) &&
               uint32_t(gs[1])==0x80808080 && (tex>>34&7)==1 &&
               xEnd>xStart && yEnd>yStart && !((xStart|yStart|xEnd|yEnd|a.st|d.st)&0xf000full) &&
               (d.st&16383)==(a.st&16383)+xEnd-xStart &&
               (d.st>>16&16383)==(a.st>>16&16383)+yEnd-yStart){
                const int left=(int(xStart)-int(off&65535)+8)/16;
                const int top=(int(yStart)-int(off>>32)+8)/16;
                const int w=(xEnd-xStart)/16,h=(yEnd-yStart)/16;
                const int u=(a.st&16383)/16,v=(a.st>>16&16383)/16;
                const unsigned base=tex&16383,fix=gs[0x42]>>32&255;
                const bool blur=prim==0x15e && fix<=128 && off==0x7c0800007608ull &&
                    (frame==0xff00000000050124ull || frame==0xff00000000050110ull) &&
                    base==(page==292?272:292)*32 && (tex>>14&63)==5 && !(tex>>20&63) &&
                    wrap==0x1fc004fc00aull && gs[0x47]==0x3820c && (gs[0x4e]>>32&1) &&
                    u+w<=320 && v+h<=128 && left+w<=320 && top+h<=128;
                const bool accum=prim==0x156 && frame==0xa0110 && off==0x780800006c08ull &&
                    tex==0x6a802ac00ull && !wrap && !gs[0x47] && (fix==64 || fix==128);
                const bool copy=prim==0x11e && (frame==0xa0160 || frame==0xff000000000a0160ull) &&
                    off==0x780800006c08ull && (base==0 || base==160*32) &&
                    (tex>>14&4095)==74 && wrap==0x3fc009fc00aull &&
                    gs[0x47]==0x3820c && (gs[0x4e]>>32&1);
                auto sc=gs[0x40];
                if(left>=int(sc&2047) && top>=int(sc>>32&2047) &&
                   left+w<=1+int(sc>>16&2047) && top+h<=1+int(sc>>48&2047) &&
                   (blur || ((accum || copy) && left==u && top==v && u+w<=640 && v+h<=256))){
                    drainBands();
                    const auto factor=_mm_set1_epi16(short(fix));
                    const auto keep=_mm_set1_epi32(int(frame>>32));
                    auto mix=[&](__m128i src,__m128i dst){
                        auto delta=_mm_sub_epi16(_mm_unpacklo_epi8(src,_mm_setzero_si128()),
                                                 _mm_unpacklo_epi8(dst,_mm_setzero_si128()));
                        auto sum=_mm_add_epi16(_mm_unpacklo_epi8(dst,_mm_setzero_si128()),
                                               _mm_srai_epi16(_mm_mullo_epi16(delta,factor),7));
                        return _mm_packus_epi16(sum,sum);
                    };
                    auto alpha=_mm_set1_epi32(int((gs[0x3b]&255)<<24));
                    const auto rgbMask=_mm_set1_epi32(0xffffff);
                    for(int j=0;j<h;++j){
                        auto src=vram.data()+byte32(base,pitch,0,v+j);
                        auto dst=vram.data()+byte32(page*32,pitch,0,top+j);
                        for(int i=0;i<w;){
                            auto s=src+column32[u+i],t=dst+column32[left+i];
                            const bool pair=!((left+i)&1) && i+1<w;
                            __m128i a,b;
                            if(pair && !((u+i)&1))a=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(s));
                            else{
                                unsigned lo,hi=0;
                                std::memcpy(&lo,s,4);
                                if(pair)std::memcpy(&hi,src+column32[u+i+1],4);
                                a=_mm_set_epi32(0,0,int(hi),int(lo));
                            }
                            b=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(t));
                            auto value=copy?_mm_or_si128(_mm_and_si128(a,rgbMask),alpha):
                                fix==128?a:mix(a,b);
                            if(accum)value=_mm_or_si128(_mm_and_si128(value,rgbMask),_mm_andnot_si128(rgbMask,a));
                            value=_mm_or_si128(_mm_and_si128(keep,b),_mm_andnot_si128(keep,value));
                            if(pair)_mm_storel_epi64(reinterpret_cast<__m128i*>(t),value);
                            else {unsigned pixel=_mm_cvtsi128_si32(value);std::memcpy(t,&pixel,4);}
                            i+=pair?2:1;
                        }
                    }
                    triangles+=2;++sprites;return;
                }
            }
            if(xStart>=0x6c00 && xEnd>xStart && xEnd<=0x9400 && !(xStart&15) &&
               (xEnd-xStart==512 || xEnd-xStart==1024) && pitch==10 &&
               (off&65535)==0x6c08 && (gs[0x40]&0xffffffffffffull)==0x27f0000){
                unsigned x0=(xStart-0x6c00)/16,x1=(xEnd-0x6c00)/16;
                // CPU-only PAL resolves are also required on the primary
                // GS in Ultra. Private samples must never submit commands
                // to the shared D3D11 immediate context.
                static const bool cpuStrips=!std::getenv("TT_GPU") || std::getenv("TT_SCENE_HD");
                const bool cpuOnly=cpuStrips || palRaster::sampleWorker;
                const bool lateScene=cpuOnly && (off>>32)==0x700c && !(gs[0x4e]&511);
                bool full=yStart==0x7000 && yEnd==0x9000 && ((off>>32)==0x7004 || lateScene) &&
                          (gs[0x40]>>48)==511 && frame==0xa00f0;
                bool field=yStart==0x7800 && yEnd==0x8800 && (off>>32)>=0x7801 &&
                           (off>>32)<=0x7808 && (gs[0x40]>>48)==255;
                bool normal=gs[0x47]==0x3820c && (gs[0x4e]>>32&1);
                bool sceneTex=(tex&0x1fffffffffull)==0x668029e00ull;
                bool mapped=wrap==0x7fc009fc00aull && (a.st&16383)==x0*16 &&
                    (d.st&16383)==x1*16 && (d.st>>16&16383)==(a.st>>16&16383)+8192;
                unsigned v0=a.st>>16&16383;
                // Late PAL samples rows 2y+1 and 2y+2. Save row zero too,
                // before either the generic or the batched path reuses VRAM.
                if(!x0 && display24 && !(frame>>32) && normal && mapped && sceneTex &&
                   uint32_t(gs[1])==0x80ffffff &&
                   prim==0x11e && !v0 && yStart==0x7800 && yEnd==0x8800 &&
                   (off>>32)==0x780a && (gs[0x40]>>48)==255 && palHD::keepRows()){
                    drainBands();
                    palHD::resolvedFrame=flips+1;
                    palHD::resolvedPage=page;
                    palHD::resolvedBus=this;
                    palHD::lateField=true;
                    palHD::toneMask=0;
                    palHD::resolvedBytes.assign(vram.data()+240*8192,vram.data()+400*8192);
                }
                bool alphaZ=prim==0x15e && frame==0xffffffff000a00f0ull &&
                    yStart==0x7000 && yEnd==0x9000 && gs[0x40]>>48==511 &&
                    ((off>>32==0x7004 && gs[0x4e]==0x1000050) || (lateScene && gs[0x4e]==0x1000000)) &&
                    gs[0x47]==0x3800f && sceneTex && mapped && !v0 &&
                    uint32_t(gs[1])==0x80808080;
                bool shadePass=full && normal && prim==0x4e && gs[0x42]==0x7f000000a9ull &&
                    uint32_t(gs[1])==0x80000000;
                bool lightPass=full && normal && prim==0x15e && gs[0x42]==0x58 &&
                    ((tex&0x1fffffffffull)==0x598007fa0ull ||
                     (cpuOnly && (tex&0x1fffffc000ull)==0x598004000ull &&
                      (tex&16383)>=400*32 && (tex&16383)<=16384-64)) && wrap==0xfc000fc00a &&
                    uint32_t(gs[1])==0x80404040 && (d.st&16383)>=(a.st&16383) &&
                    (d.st>>16&16383)>=(a.st>>16&16383);
                bool copyZ=field && normal && mapped && !v0 && prim==0x11e &&
                    ((tex&0x1fffffffffull)==0x66b128a00ull || (cpuOnly && (tex&0x1fffffffffull)==0x66b128000ull)) &&
                    uint32_t(gs[1])==0x80808080 &&
                    (frame&0xfffffe00ull)==0x310a0000 && !(frame>>32) && page>=240 && page<=432;
                const bool lateOutput=(off>>32)==0x780a && yStart==0x7800 && yEnd==0x8800 &&
                                      (gs[0x40]>>48)==255 && cpuOnly;
                bool output=((field && (off>>32)<0x7808 && (off>>32)!=0x7804) || lateOutput) &&
                    normal && mapped && sceneTex && display24 && !(frame>>32) &&
                    uint32_t(gs[1])==0x80ffffff && ((prim==0x11e && !v0) ||
                    (prim==0x15e && v0==16 && gs[0x42]==0x4000000064ull));
                if(alphaZ || shadePass || ((copyZ || output) && !(x0&1)) || lightPass){
                    auto cpu=[=,this]{
                    unsigned height=field || output?256:512;
                    unsigned lightX[64];
                    if(lightPass){
                        // Width and height are powers of two. Retain the
                        // half-pixel X and quarter-pixel Y sample offsets.
                        unsigned u=a.st&16383,du=(d.st&16383)-u;
                        for(unsigned i=0;i<x1-x0;++i){
                            unsigned tx=(u+(2*i+1)*du/(2*(x1-x0)))/16;
                            lightX[i]=column32[std::min(tx,63u)];
                        }
                    }
                    for(unsigned y=0;y<height;++y){
                        unsigned sy=lateOutput?std::min(511u,2*y+v0/16+1):
                            field?2*y+v0/16+((off>>32)==0x7808):y;
                        unsigned src=byte32(copyZ?unsigned(tex&16383):240*32,10,0,sy);
                        unsigned dest=byte32((alphaZ?(lateScene?0:80):page)*32,10,0,y);
                        if(lightPass){
                            unsigned dv=(d.st>>16&16383)-v0;
                            unsigned ty=(v0+(4*y+(lateScene?3:1))*dv/2048)/16;
                            auto row=vram.data()+byte32(tex&16383,1,0,std::min(ty,63u));
                            // Even/odd columns form a contiguous pair in PSMCT32.
                            // The external light texture never aliases scene color.
                            if(!(x0&1)){
                                for(unsigned x=x0;x<x1;x+=2){
                                    auto out=reinterpret_cast<__m128i*>(vram.data()+dest+column32[x]);
                                    auto old=_mm_loadl_epi64(out);
                                    auto a=_mm_loadu_si32(row+lightX[x-x0]);
                                    auto b=_mm_loadu_si32(row+lightX[x-x0+1]);
                                    auto light=_mm_unpacklo_epi32(a,b);
                                    auto alpha=_mm_shuffle_epi8(old,_mm_setr_epi8(
                                        3,-1,3,-1,3,-1,3,-1,7,-1,7,-1,7,-1,7,-1));
                                    auto half=_mm_srli_epi16(_mm_cvtepu8_epi16(light),1);
                                    auto inc=_mm_srli_epi16(_mm_mullo_epi16(half,alpha),7);
                                    auto sum=_mm_adds_epu8(old,_mm_packus_epi16(inc,inc));
                                    _mm_storel_epi64(out,_mm_blendv_epi8(sum,light,_mm_set1_epi32(int(0xff000000u))));
                                }
                                continue;
                            }
                            for(unsigned x=x0;x<x1;++x){
                                auto in=row+lightX[x-x0];
                                auto out=vram.data()+dest+column32[x];
                                for(unsigned k=0;k<3;++k)
                                    out[k]=uint8_t(std::min(255,out[k]+((in[k]/2*out[3])>>7)));
                                out[3]=in[3];
                            }
                            continue;
                        }
                        if(output || copyZ){
                            // Adjacent even/odd pixels are contiguous in
                            // both PSMCT32 and Z24. Keep the high byte.
                            auto mask=_mm_set1_epi32(0xffffff);
                            auto swap=[](__m128i v){
                                return _mm_shuffle_epi8(v,_mm_setr_epi8(2,1,0,3,6,5,4,7,-1,-1,-1,-1,-1,-1,-1,-1));
                            };
                            for(unsigned x=x0;x<x1;x+=2){
                                auto at=reinterpret_cast<const __m128i*>(vram.data()+((src+column32[x])^(copyZ?6144:0)));
                                auto to=reinterpret_cast<__m128i*>(vram.data()+((dest+column32[x])^(copyZ?6144:0)));
                                auto value=_mm_loadl_epi64(at);
                                if(output){
                                    auto screen=reinterpret_cast<__m128i*>(rgb.data()+(page/160*512+y)*640+x);
                                    auto old=_mm_loadl_epi64(screen);
                                    auto channels=_mm_cvtepu8_epi16(value);
                                    value=_mm_srli_epi16(_mm_mullo_epi16(channels,_mm_set1_epi16(255)),7);
                                    if(v0){
                                        value=_mm_min_epu16(value,_mm_set1_epi16(255));
                                        value=_mm_srli_epi16(_mm_add_epi16(value,_mm_cvtepu8_epi16(swap(old))),1);
                                    }
                                    value=_mm_packus_epi16(value,value);
                                    _mm_storel_epi64(screen,_mm_or_si128(_mm_and_si128(swap(value),mask),
                                        _mm_andnot_si128(mask,old)));
                                }
                                _mm_storel_epi64(to,_mm_or_si128(_mm_and_si128(value,mask),
                                    _mm_andnot_si128(mask,_mm_loadl_epi64(to))));
                            }
                            continue;
                        }
                        for(unsigned x=x0;x<x1;++x){
                            auto in=vram.data()+((src+column32[x])^(copyZ?6144:0));
                            auto out=vram.data()+((dest+column32[x])^((alphaZ||copyZ)?6144:0));
                            if(alphaZ){
                                if(in[3]){
                                    unsigned z=unsigned(xy>>32)&0xffffff;
                                    std::memcpy(out,&z,3);
                                }
                            }else if(shadePass){
                                for(int k=0;k<3;++k)out[k]=uint8_t(out[k]*127>>7);
                                out[3]=128;
                            }
                        }
                    }
                    };
                    static const bool gpuRequested=[]{
                        auto value=std::getenv("TT_GPU");
                        return value && std::strcmp(value,"1")==0;
                    }();
                    const bool gpu=gpuRequested && !cpuOnly;
                    static const bool serialStrips=std::getenv("TT_SERIAL_STRIPS")!=nullptr;
                    if((gpu || shadePass || alphaZ || !serialStrips) && batching && (!lightPass || x1-x0==32)){
                        using namespace gsCompute;
                        unsigned op=alphaZ?AlphaZ:shadePass?Shade:copyZ?CopyZ:output?Output:Light;
                        unsigned offset=field?v0/16+((off>>32)==0x7808):0;
                        const bool residentLight=(lightPass || shadePass) && gsCompute::sampleGeometry &&
                            gsCompute::pending && gsCompute::parallelGeometry();
                        unsigned z=alphaZ?unsigned(xy>>32)&0xffffff:
                            (lightPass && residentLight)?unsigned(tex&16383)|(unsigned(lateScene)<<14):0;
                        auto& b=strips.batch;
                        // Fuse only consecutive complete fields within this packet.
                        // A gap or another VRAM access replays pending strips on CPU.
                        if(strips.even && strips.end==640 && !x0 && op==Output &&
                           b.page==page && offset==1){
                            strips.end=0;
                            b.offset=1;
                        }
                        if(finishBands || x0!=strips.end || b.pass!=op || b.page!=page ||
                           b.offset!=offset || b.z!=z)drainBands(false,(alphaZ || residentLight) && !strips.end);
                        if(x0==strips.end){
                            if(!x0)b={op,page,offset,z,{}};
                            if(lightPass)b.strips[x0/32]={unsigned(a.st&16383),unsigned((d.st&16383)-(a.st&16383)),
                                v0,unsigned((d.st>>16&16383)-v0)};
                            strips.fallback.push_back(cpu);
                            strips.end=x1;
                            if(x1==640){
                                if(output && !lateOutput && v0==16 && palHD::keepRows()){
                                    palHD::resolvedFrame=flips+1;
                                    palHD::lateField=false;
                                    palHD::resolvedPage=page;
                                    palHD::resolvedBus=this;
                                    palHD::toneMask=0;
                                    palHD::resolvedBytes.assign(vram.data()+240*8192,vram.data()+400*8192);
                                }
                                if(gpu && op==Output && !offset){
                                    strips.even=true;
                                    triangles+=2;++sprites;return;
                                }
                                if(strips.even)b.pass=BothFields;
                                // A complete 640x512 surface occupies 160 whole GS pages.
                                // Shade in place, avoiding a GPU round trip for this pass.
                                if(residentLight && gsCompute::pending){
                                    gsCompute::shadeScene(b);
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                }else if(shadePass){
                                    auto base=vram.data()+240*8192;
                                    for(unsigned i=0;i<640*512*4;i+=16){
                                        auto p=reinterpret_cast<__m128i*>(base+i);
                                        auto t=_mm_subs_epu8(_mm_loadu_si128(p),_mm_set1_epi8(1));
                                        // floor(127*v/128) = max(v-1,0) - (v>128).
                                        auto c=_mm_add_epi8(t,_mm_cmpgt_epi8(_mm_setzero_si128(),t));
                                        _mm_storeu_si128(p,_mm_or_si128(_mm_and_si128(c,_mm_set1_epi32(0xffffff)),
                                                                        _mm_set1_epi32(INT32_MIN)));
                                    }
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                }else if(alphaZ && gsCompute::pending && gsCompute::parallelGeometry()){
                                    gsCompute::alphaToDepth(lateScene?0:80,z);
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                }else if(alphaZ){
                                    // The depth layout permutes 2 KiB blocks within a GS page.
                                    const auto value=_mm_set1_epi32(int(z));
                                    const auto mask=_mm_set1_epi32(0xffffff);
                                    for(unsigned i=0;i<640*512*4;i+=16){
                                        auto src=reinterpret_cast<const __m128i*>(vram.data()+240*8192+i);
                                        auto dst=reinterpret_cast<__m128i*>(vram.data()+(lateScene?0:80*8192)+(i^6144));
                                        auto skip=_mm_cmpeq_epi32(_mm_srli_epi32(_mm_loadu_si128(src),24),_mm_setzero_si128());
                                        auto write=_mm_andnot_si128(skip,mask);
                                        auto old=_mm_loadu_si128(dst);
                                        _mm_storeu_si128(dst,_mm_or_si128(_mm_and_si128(write,value),_mm_andnot_si128(write,old)));
                                    }
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                }else if(!gpu){
                                    // Complete, disjoint X intervals. CopyZ reads 0..159 or 80..239,
                                    // Output reads 240..399, Light reads above the scene. None
                                    // sample the pages they write. Never combine both fields here.
                                    std::array<std::exception_ptr,20> errors{};
                                    auto firstDraw=strips.fallback.data();
                                    palRaster::rasterFor(strips.fallback.begin(),strips.fallback.end(),
                                        [firstDraw,&errors](auto& draw){
                                            try{draw();}
                                            catch(...){errors[&draw-firstDraw]=std::current_exception();}
                                        });
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                    for(auto& error:errors)if(error)std::rethrow_exception(error);
                                }else if(dispatch(b,vram.data(),rgb.data())){
                                    strips.end=0;strips.even=false;strips.fallback.clear();
                                }else strips.flush();
                            }
                            triangles+=2;++sprites;return;
                        }
                    }
                    drainBands();cpu();
                    triangles+=2;++sprites;return;
                }
            }
            const unsigned tint=gs[1],mode=tex>>35&3;
            const bool add=prim==0x156 && gs[0x42]==0x8000000068ull;
            const bool component=tint==128 || tint==0x8000 || tint==0x800000;
            if((prim==0x116 || add) && (tex>>20&63)==19 && !(tex>>51&31) &&
               (tex>>14&63) && pitch==10 && (frame>>32)==0xff000000 &&
               gs[0x47]==0x31002 && (gs[0x4e]>>32&1) &&
               (!wrap || wrap==0x3f73) && ((!mode && component && !(frame>>24&63)) ||
               (mode==1 && !add && display24)) &&
               !(a.xy&0xf000f) && !(off&0xf0000000full) && !(a.st&0xf000f) &&
               uint32_t(d.xy)-uint32_t(a.xy)==(mode?0x2000080u:0x1000080u) &&
               uint32_t(d.st)-uint32_t(a.st)==(mode?0x2000080u:0x4000080u) &&
               !(d.st&0xc000c000u) && !(a.st&0xc000c000u)){
                int left=(int(a.xy&65535)-int(off&65535))/16;
                int top=(int(a.xy>>16&65535)-int(off>>32&65535))/16;
                int height=mode?32:16;
                auto sc=gs[0x40];
                unsigned palette=(tex>>37&16383)*256,base=tex&16383;
                unsigned stride=tex>>14&63;
                unsigned um=(1u<<(tex>>26&15))-1,vm=(1u<<(tex>>30&15))-1;
                unsigned u=(a.st&16383)/16,v=(a.st>>16&16383)/16;
                unsigned umax=wrap?unsigned(wrap>>4&1023):um;
                unsigned lastPage=(std::min(vm,v+unsigned(height-1)*(mode?1:4))/64)*(stride/2)+std::min(umax,u+7)/128;
                auto outside=[&](unsigned start,unsigned end){
                    unsigned firstPage=page+unsigned(top/32)*10+unsigned(left/64);
                    unsigned last=page+unsigned((top+height-1)/32)*10+unsigned((left+7)/64);
                    return end<=firstPage*8192 || start>=(last+1)*8192;
                };
                if(left>=int(sc&2047) && top>=int(sc>>32&2047) &&
                   left+8<=640 && top+height<=512 && left+7<=int(sc>>16&2047) &&
                   top+height-1<=int(sc>>48&2047) && palette+1024<=vram.size() &&
                   outside(palette,palette+1024) && outside(base*256,(base+32*(lastPage+1))*256) &&
                   base+32*(lastPage+1)<=16384 && (!(stride&1) || vm<64)){
                    unsigned shift=tint==128?0:tint==0x8000?8:16;
                    drainBands();
                    if(!mode && palHD::resolvedBus==this &&
                       !(palHD::toneMask&(1u<<(shift/8)))){
                        unsigned channel=shift/8;
                        for(unsigned i=0;i<256;++i)
                            palHD::tone[channel][i]=vram[palette+clut32[i]+channel];
                        palHD::toneMask|=1u<<channel;
                    }
                    // PSMT8 swizzles horizontal bit 5 with the row.
                    // All remaining column bits are independent of y.
                    std::array<unsigned,8> columns;
                    for(unsigned k=0;k<8;++k)
                        columns[k]=byte8(0,0,(u+k)&umax,0);
                    for(int j=0;j<height;++j){
                        unsigned y=top+j,ty=(v+j*(mode?1:4))&vm;
                        unsigned row=byte32(page*32,10,0,y);
                        unsigned sampleRow=byte8(base,stride,0,ty);
                        auto samples=vram.data()+(sampleRow&~32u);
                        check(row+column32[left+7]+4<=vram.size());
                        for(unsigned k=0;k<8;++k){
                            unsigned x=left+k;
                            unsigned index=samples[columns[k]^(sampleRow&32)];
                            auto src=vram.data()+palette+clut32[index];
                            auto dest=vram.data()+row+column32[x];
                            if(mode){
                                std::memcpy(dest,src,3);
                                auto& target=rgb[(page/160*512+y)*640+x];
                                target=(target&0xff000000)|(src[0]<<16)|(src[1]<<8)|src[2];
                            }else if(add){
                                auto& value=dest[shift/8];
                                value=uint8_t(std::min(255,value+src[shift/8]));
                            }else{
                                std::memset(dest,0,3);
                                dest[shift/8]=src[shift/8];
                            }
                        }
                    }
                    triangles+=2;++sprites;return;
                }
            }
            try{triangle(a,b,c);triangle(c,b,d);}catch(const std::exception& e){
                std::ostringstream msg;msg<<e.what()<<std::hex;
                for(unsigned i:{0,1,3,6,8,0x40,0x42,0x47,0x4c,0x4e})msg<<" "<<i<<"="<<gs[i];
                throw std::runtime_error(msg.str());
            }
            ++sprites;return;
        }
        const bool pageFill=simpleFill && gsCompute::sampleGeometry && gsCompute::pending &&
            gsCompute::parallelGeometry();
        drainBands(false,pageFill);
        const bool local24=(frame>>24&63)==1 && !(pitch==10 && (page==0 || page==160));
        const bool local32=(!(frame>>24&63) || local24) && pitch && !(gs[0]&16);
        if((gs[0]&7)!=6 || !(local32 || ((page==0 || page==160) && pitch==10))){
            std::ostringstream msg;msg<<"GS vertex "<<std::hex<<first<<" "<<xy<<" off "<<off;
            for(unsigned i:{0,1,3,6,8,0x40,0x42,0x47,0x4c,0x4e})msg<<" "<<i<<"="<<gs[i];
            throw std::runtime_error(msg.str());
        }
        int left=int(first&65535)-int(off&65535),top=int(first>>16&65535)-int(off>>32&65535);
        int right=int(xy&65535)-int(off&65535),bottom=int(xy>>16&65535)-int(off>>32&65535);
        check(left<=right && top<=bottom);
        if(left==right || top==bottom)return;
        int u0=uv0&16383,v0=uv0>>16&16383;
        int du=int(gs[3]&16383)-u0,dv=int(gs[3]>>16&16383)-v0;
        // XYOFFSET may place the first vertex half a pixel off-screen.
        // Clip the coverage, preserving the original origin for UV sampling.
        const auto sc=gs[0x40];
        int x0=std::max(int(sc&2047),(left+15)/16);
        int y0=std::max(int(sc>>32&2047),(top+15)/16);
        int x1=std::min({640,1+int(sc>>16&2047),(right+15)/16});
        int y1=std::min({512,1+int(sc>>48&2047),(bottom+15)/16});
        if(local32){
            // Off-screen PSMCT32 surfaces use the GS page layout, so later
            // texture reads must see the clear in local memory.
            check(gs[0]==6 && (gs[0x47]==0x30000 || !gs[0x47]));
            const uint32_t mask=uint32_t(frame>>32)|(local24?0xff000000u:0u),fill=uint32_t(gs[1])&~mask;
            // A full 64x32 GS page covers every word once. The Z layout's
            // XOR permutes those words but cannot change a constant fill.
            const bool writeDepth=gs[0x47]==0x30000 && !(gs[0x4e]>>32&1);
            const unsigned zPage=gs[0x4e]&511,zFormat=gs[0x4e]>>24&15;
            const unsigned distance=page>zPage?page-zPage:zPage-page;
            if(x1-x0==64 && !(x0&63) && !((y0|y1)&31) && y1>y0 &&
               (!writeDepth || (zFormat<=1 &&
                (distance%pitch || distance>=unsigned((y1-y0)/32)*pitch)))){
                auto clearPage=[&](unsigned index,uint32_t keep,uint32_t bits){
                    check(index<512);
                    if(pageFill && gsCompute::maskPage(index,keep,bits))return;
                    auto dst=vram.data()+8192*index;
                    if(!keep && !bits){std::memset(dst,0,8192);return;}
                    auto m=_mm_set1_epi32(int(keep)),v=_mm_set1_epi32(int(bits&~keep));
                    for(unsigned i=0;i<8192;i+=16){
                        auto ptr=reinterpret_cast<__m128i*>(dst+i);
                        _mm_storeu_si128(ptr,_mm_or_si128(v,_mm_and_si128(m,_mm_loadu_si128(ptr))));
                    }
                };
                for(int y=y0;y<y1;y+=32){
                    unsigned index=pitch*(y/32)+x0/64;
                    clearPage(page+index,mask,fill);
                    if(writeDepth)clearPage(zPage+index,zFormat?0xff000000u:0u,uint32_t(xy>>32));
                }
                return;
            }
            if(pageFill)gsCompute::resolvePages();
            for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
                auto* dst=vram.data()+byte32(page*32,pitch,x,y);
                uint32_t pixel;
                std::memcpy(&pixel,dst,4);
                pixel=(pixel&mask)|fill;
                std::memcpy(dst,&pixel,4);
                if(gs[0x47]==0x30000 && !(gs[0x4e]>>32&1)){
                    unsigned zbuf=gs[0x4e];
                    bool half=(zbuf>>24&15)>1;
                    auto depth=vram.data()+(half?depth16(zbuf,pitch,x,y):(byte32((zbuf&511)*32,pitch,x,y)^(24*256)));
                    uint32_t z=xy>>32;
                    std::memcpy(depth,&z,half?2:(zbuf>>24&1)?3:4);
                }
            }
            return;
        }
        if(!(gs[0]&16)){
            if((frame>>32&0xffffff)==0xffffff)return;
            check(gs[0]==6 && gs[0x47]==0x30000 && !(frame>>32) && (frame>>24&63)==1);
            uint32_t color=0xff000000|((gs[1]&255)<<16)|(gs[1]&0xff00)|((gs[1]>>16)&255);
            if(pageFill && x1>x0 && y1>y0 && !((x0|x1)&63) && !((y0|y1)&31)){
                for(int y=y0;y<y1;y+=32)for(int x=x0;x<x1;x+=64){
                    unsigned index=page+(y/32)*pitch+x/64;
                    if(!gsCompute::maskPage(index,0xff000000u,uint32_t(gs[1]))){
                        auto ptr=reinterpret_cast<__m128i*>(vram.data()+8192*index);
                        auto mask=_mm_set1_epi32(int(0xff000000u));
                        auto bits=_mm_set1_epi32(int(gs[1]&0xffffff));
                        for(int i=0;i<512;++i)
                            _mm_storeu_si128(ptr+i,_mm_or_si128(bits,_mm_and_si128(mask,_mm_loadu_si128(ptr+i))));
                    }
                }
                for(int j=y0;j<y1;++j)
                    std::fill_n(rgb.begin()+(page/160*512+j)*640+x0,x1-x0,color);
                return;
            }
            if(pageFill)gsCompute::resolvePages();
            if(x1>x0)for(int j=y0;j<y1;++j){
                std::fill_n(rgb.begin()+(page/160*512+j)*640+x0,x1-x0,color);
                for(int x=x0;x<x1;++x)
                    std::memcpy(vram.data()+byte32(page*32,pitch,x,j),&gs[1],3);
            }
            return;
        }
        check((tex>>20&63)==20 && (tex>>14&63) && !(tex>>14&1) && (gs[0]&256));
        hdSprite(page/160,left,top,right,bottom);
        for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
            unsigned x=(u0+int64_t(i*16-left)*du/(right-left))/16;
            unsigned y=(v0+int64_t(j*16-top)*dv/(bottom-top))/16;
            unsigned p=nibble4(tex&16383,tex>>14&63,x,y);
            unsigned index=vram.at(p/2)>>((p&1)*4)&15;
            // TEX2 loads a PSMT8 CSM1 palette. TEX0 selects a 16-entry slice.
            index+=16*(tex>>56&15);
            unsigned color=byte32(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&224)>>4));
            uint32_t pixel=0xff000000;
            for(unsigned c=0;c<3;c++){
                unsigned v=vram.at(color+c)*(gs[1]>>(8*c)&255)/128;
                pixel|=(v>255?255:v)<<(16-8*c);
            }
            rgb[(page/160*512+j)*640+i]=pixel;
        }
        ++sprites;
    }
void GraphicsBus::triangle(Vertex a,Vertex b,Vertex c){
    trianglePrepared(a,b,c,nullptr);
}
void GraphicsBus::trianglePrepared(Vertex a,Vertex b,Vertex c,const Setup* setup){
        if(strips.end)drainBands();
        DrawProfile profile(flips,gs);
        GsTiming timer(flips,0);
        struct Point {int x,y;};
        auto frame=gs[0x4c],sc=gs[0x40];
        unsigned page=frame&511;
        int originY=gs[0x18]>>32&65535;
        // A 256-line PAL field is doubled on the progressive display. Use
        // the centre of its two quarter-line sampling phases on scanout.
        if((page==0 || page==160) && (frame>>16&0x3fff)==0x10a &&
           (sc>>48&2047)<=255 && ((renderDisplay?renderDisplay:display)[2]&3)==3 && ((renderDisplay?renderDisplay:display)[10]>>44&2047)==511 &&
           (originY==0x7804 || originY==0x780c))originY=0x7808;
        auto point=[&](uint64_t v){
            return Point{int(v&65535)-int(gs[0x18]&65535),int(v>>16&65535)-originY};
        };
        auto edge=[](Point p,Point q,Point r){
            return int64_t(q.x-p.x)*(r.y-p.y)-int64_t(q.y-p.y)*(r.x-p.x);
        };
        auto p=point(a.xy),q=point(b.xy),r=point(c.xy);
        auto area=setup?setup->area:edge(p,q,r);
        if(!area){++degenerate;return;}
        if(area<0){std::swap(p,q);std::swap(a,b);area=-area;}
        const unsigned pitch=frame>>16&63,test=gs[0x47],zbuf=gs[0x4e];
        const unsigned psm=frame>>24&63;
        const bool depthTarget=psm==48 || psm==49;
        const bool local24=psm==49 || (psm==1 && !(pitch==10 && (page==0 || page==160)));
        const bool local16=psm==2;
        // VU1 7d4 writes only the alpha plane with FBW=0. byte32 then
        // reuses the same page row every 32 lines. Keep these draws serial.
        const bool alphaPlane=!psm && (frame>>32)==0x00ffffff;
        const bool local=alphaPlane || ((!psm || local24 || local16 || depthTarget) && pitch);
        const bool sceneGeometry=page==240 && pitch==10 && !psm &&
            ((zbuf&511)==80 || (!(zbuf&511) && originY==0x700c && (sc>>48)==511)) &&
            !alphaPlane && !(gs[0]&256);
        const bool overlay=!local && (gs[0]&16) && ((gs[6]>>20&63)==19 || (gs[6]>>20&63)==20);
        // Only isolated selector samples omit the already composed UI.
        // The authoritative GS and the verification replay keep all draws.
        if(!local && palHD::selectorSample && palHD::hasMenu(flips+1,page/160) &&
           triangles>=palHD::menuStart){
            ++triangles;return;
        }
        // The bike selector draws two jittered views into page 352. Keep
        // their relative offsets, centring the common PAL phase on copies.
        const bool bike=page==352 && pitch==10 && !psm && (zbuf&511)==80 &&
            (sc>>48)==255 && !(gs[0]&256) &&
            (((gs[0x18]&65535)==0x6c01 && (originY==0x7802 || originY==0x780a)) ||
             ((gs[0x18]&65535)==0x6c04 && (originY==0x7800 || originY==0x7808)));
        if(bike && palHD::enabled)++palHD::selectorDraws;
        if(palHD::enabled && (bike || overlay || sceneGeometry) && palHD::firstShift==SIZE_MAX)
            palHD::firstShift=palHD::gifStart;
        if(bike && palHD::selectorSample){
            for(auto pt:{&p,&q,&r}){
                pt->x-=palHD::sampleX;
                pt->y-=palHD::sampleY+(originY<0x7808?4:-4);
            }
        }
        if(sceneGeometry && palHD::enabled)++palHD::sceneDraws;
        if((palHD::sampleX || palHD::sampleY || (palHD::alignLate && originY==0x700c)) &&
           (sceneGeometry || overlay)){
            for(auto pt:{&p,&q,&r}){
                pt->x-=palHD::sampleX;
                // Field overlays cover two scene rows. Their vertical
                // subpixel positions are reconstructed after compositing.
                if(!overlay || !palHD::samplingRows)
                    pt->y-=palHD::sampleY-(palHD::alignLate && sceneGeometry && originY==0x700c?8:0);
            }
        }
        check(local || ((page==0 || page==160) && pitch==10 && (frame>>24&63)==1));
        check(!(gs[0]&~0x1ffull) && (!(test&0x4000) || local));
        const unsigned blend=gs[0]&64?unsigned(gs[0x42]&255):0;
        if(gs[0]&64)for(unsigned i=0;i<8;i+=2)check(((blend>>i)&3)<3);
        int ox=p.x-int(a.xy&65535),oy=p.y-int(a.xy>>16&65535);
        int x0=std::max(int(sc&2047),((setup?setup->left+ox:std::min({p.x,q.x,r.x}))+15)/16);
        int y0=std::max(int(sc>>32&2047),((setup?setup->top+oy:std::min({p.y,q.y,r.y}))+15)/16);
        int x1=std::min({639,int(sc>>16&2047),(setup?setup->right+ox:std::max({p.x,q.x,r.x}))/16});
        int y1=std::min({511,int(sc>>48&2047),(setup?setup->bottom+oy:std::max({p.y,q.y,r.y}))/16});
        static const bool watch=std::getenv("TT_WATCH_GEOMETRY")!=nullptr;
        if(watch && x1-x0>100 && y1-y0>30){
            static std::ofstream log("build/geometry.log");
            log<<triangles<<" "<<std::hex<<gs[0]<<" "<<frame<<" "<<test<<" "<<gs[0x4e]<<" "<<gs[6]<<std::dec;
            for(auto v:{a,b,c})log<<" "<<point(v.xy).x/16<<","<<point(v.xy).y/16<<","<<((v.xy>>32)&0xffffff)<<","<<std::bit_cast<float>(uint32_t(v.rgba>>32));
            log<<"\n";
        }
        auto tex=gs[6];
        bool textured=gs[0]&16;
        unsigned format=tex>>20&63;
        unsigned cpsm=tex>>51&15;
        const bool high4=format==36 || format==44; // PSMT4HL / PSMT4HH
        const bool indexed=format==19 || format==20 || format==27 || high4;
        if(textured)check((tex>>14&63) && (tex>>35&3)<=1 &&
            (format<=2 || format==48 || format==49 || ((high4 || format==27 || ((format==19 || format==20) && (!(tex>>14&1) || (tex>>30&15)<=(format==20?7:6)))) &&
              !(tex>>55&1) && (!cpsm || cpsm==2))));
        if(!local && palHD::enabled && (textured || (gs[0]&~0x81ull)==0x4c)){
            drainBands();
            palHD::draw(*this,page/160,p,q,r,a,b,c);
        }
        bool half=format==2 || (indexed && cpsm==2);
        bool shade=(gs[0]&8) && (uint32_t(a.rgba)!=uint32_t(c.rgba) ||
                                uint32_t(b.rgba)!=uint32_t(c.rgba));
        auto real=[](uint64_t bits){return double(std::bit_cast<float>(uint32_t(bits)));};
        if(x1<x0 || y1<y0){++triangles;return;}
        const bool noDepthWrite=!(test&0x10000) || (gs[0x4e]>>32&1);
        const bool noDepthTest=!(test&0x10000) || (test&0x60000)==0x20000;
        const unsigned wrap=gs[8]&15;
        // Full framebuffer mask, Z always, keep on failed alpha != 0.
        // Only the texture alpha and interpolated Z can affect the GS.
        const bool alphaDepth=(frame>>32)==0xffffffffu && test==0x3800f &&
            !noDepthWrite && (zbuf>>24&15)<=1 && textured && !format &&
            (gs[0]&256) && wrap==10 && !shade;
        const bool fixedCopy=textured && (gs[0]&256) && !(gs[0]&32) && !shade &&
            (format<=1 || (format==19 && !cpsm)) && noDepthWrite && noDepthTest &&
            !(test&0x4001) && !local16 && (wrap==10 || wrap==0 || wrap==3) &&
            (!blend || blend==0x44 || blend==0x64 || blend==0x58 || blend==0x68);
        const unsigned umin=gs[8]>>4&1023,umax=gs[8]>>14&1023;
        const unsigned vmin=gs[8]>>24&1023,vmax=gs[8]>>34&1023;
        const unsigned umask=(1u<<(tex>>26&15))-1,vmask=(1u<<(tex>>30&15))-1;
        // A 640x512 frame occupies exactly two texel rows per scanout
        // line. Verify the affine map at all corners before reducing it.
        auto movieCorner=[&](Point point,Vertex v){
            return (point.x==-8 || point.x==10232) && (point.y==-8 || point.y==4088) &&
                v.rgba==0x3f80000080808080ull &&
                real(v.st)*(umask+1)==(point.x+8)/16 &&
                real(v.st>>32)*(vmask+1)==(point.y+8)/8;
        };
        bool movie=!local && !format && gs[0]==0x5c && test==0x30000 && blend==0x44 &&
            !(frame>>32&0xffffff) && gs[8]==0x7fc009fc00aull &&
            movieCorner(p,a) && movieCorner(q,b) && movieCorner(r,c);
        if((fixedCopy || alphaDepth) && wrap==10)check(umin<=umax && vmin<=vmax);
        // Intersect each scanline with the three top-left half planes.
        // For narrow triangles keep the per-pixel test to avoid divisions.
        auto bias=[](Point l,Point h){return int(h.y>l.y || (h.y==l.y && h.x<=l.x));};
        const auto depthReg=gs[0x4e];
        const auto alphaReg=gs[0x42];
        const auto fogReg=gs[0x3d];
        const auto texaReg=gs[0x3b];
        const auto tex2Reg=gs[0x16];
        const auto clampReg=gs[8];
        const auto primReg=gs[0];
        // Specialize the hot GS states once per draw. Keep the same
        // fragment operations and rounding for replay comparisons.
        // Specialize full spans only after the same GS state checks.
        // XY and UV are 12.4. A unit slope and half-texel displacement
        // put every covered sample 0.5 away from a rounding boundary.
        static const bool plainSpans=!std::getenv("TT_GENERIC_SPANS");
        const int du16=int(a.st&16383)-p.x,dv16=int(a.st>>16&16383)-p.y;
        auto unitUV=[&](Point pt,Vertex v){
            return int(v.st&16383)-pt.x==du16 && int(v.st>>16&16383)-pt.y==dv16;
        };
        const bool normalCopy=plainSpans && local && !depthTarget && !local24 &&
            !(frame>>32) && !shade && !blend && !format && (primReg&0x1f8)==0x118 &&
            test==0x3820c && noDepthWrite && wrap==10 && (tex>>34&7)==1 &&
            unsigned(c.rgba)==0x80808080 && umin<=umax && vmin<=vmax;
        const bool directUV=normalCopy && (du16&15)==8 && (dv16&15)==8 &&
                            unitUV(q,b) && unitUV(r,c);
        const bool solid16=plainSpans && local16 && !textured && !shade &&
            !blend && !(primReg&32) && !test && !(frame>>32);
        const bool fade32=plainSpans && !psm && pitch && !textured && !shade &&
            blend==0xa9 && !(primReg&32) && test==0x3820c && noDepthWrite;
        // GS (Cs - 0) * Ad / 128, masked alpha. White modulation
        // produces an exact grey ramp, including saturation above 128.
        const bool alphaRamp=plainSpans && primReg==0x4e && !shade &&
            frame==0xff000000000401a1ull && test==0x3820c && noDepthWrite &&
            blend==0x98 && (unsigned(c.rgba)&0xffffff)==0xffffff;
        const bool layerCopy=plainSpans && primReg==0x11d && !shade &&
            !psm && pitch && !(frame>>32) && test==0x3820c && noDepthWrite &&
            (format==0 || (format==20 && !half)) && (tex>>34&7)==1 &&
            unsigned(c.rgba)==0x80808080 && (!wrap || (wrap==10 && umin<=umax && vmin<=vmax));
        const bool panel=plainSpans && !local && !textured && !shade &&
            blend==0x44 && !(primReg&32) && !(frame>>32&0xffffff) &&
            (test==0x30000 || (test==0x3820c && noDepthWrite)) &&
            (c.rgba>>24&255)<=128;
        auto to16=[](unsigned color){
            return uint16_t(((color>>3)&31)|((color>>6)&0x3e0)|((color>>9)&0x7c00)|((color>>16)&0x8000));
        };
        bool wideFog=false;
#if defined(__AVX2__)
        static const bool allowWide=!std::getenv("TT_SCALAR_SPANS");
        if(allowWide && x1-x0>=2 && !psm && pitch && area<=INT32_MAX && (zbuf>>24&15)==1 &&
           (test==0x5820d || test==0x5820c || test==0x5800d ||
            test==0x5b7fc || test==0x5b7fd) && (primReg==0x2c || primReg==0x3c ||
            (primReg==0x7c && (blend==0x44 || blend==0x58))) && local){
            auto valid=[&](Vertex v){
                double w=real(v.rgba>>32);
                return w>=1e-20 && w<=1e20 && std::abs(real(v.st)*(umask+1))<w*1e8 &&
                       std::abs(real(v.st>>32)*(vmask+1))<w*1e8;
            };
            wideFog=!textured || ((!format || ((format==20 || format==19) && !half)) &&
                (!(wrap&3) || ((wrap&3)==2 && umin<=umax)) &&
                (!(wrap>>2) || ((wrap>>2)==2 && vmin<=vmax)) && valid(a) && valid(b) && valid(c));
        }
#endif
        auto raster=[=,this]<unsigned path>(int start,int step,int end,bool grouped){
        const auto localState=local;
        const auto formatState=format;
        const auto primitiveState=primReg;
        const auto blendState=blend;
        const auto testState=test;
        const auto textureState=textured;
        const auto halfState=half;
        const auto indexedHigh=high4;
        const auto movieState=movie;
        const auto smallSurface=local16;
        const auto maskedDepth=alphaDepth;
        const auto copyState=fixedCopy;
        constexpr bool road=path==1 || path==8 || path==9,post=path==2,solidFog=path==3,sky=path==7,alphaFog=path==4 || sky;
        const bool local=road || (path<5 && (post || solidFog || alphaFog || localState));
        const unsigned format=(sky || path==8)?19:(road || alphaFog)?20:post?19:formatState;
        const auto primReg=road?0x3cull:solidFog?0x2cull:alphaFog?0x7cull:primitiveState;
        const unsigned blend=(road || solidFog)?0:post?0x68:alphaFog?0x44:blendState;
        const unsigned test=path==9?testState:(road || solidFog)?0x5820d:alphaFog?0x5820c:testState;
        const bool textured=path>=5 || (!solidFog && (road || post || alphaFog || textureState));
        const bool half=path==0 && halfState;
        const bool high4=path==0 && indexedHigh;
        const bool movie=path==0 && movieState;
        const bool local16=path==0 && smallSurface;
        const bool alphaDepth=path==0 && maskedDepth;
        const bool fixedCopy=post || (path==0 && copyState);
        for(int y=start;y<=end;y+=step){
          int first=x0,last=x1;
          auto clip=[&](int i,Point l,Point h){
              if(first>last)return;
              int64_t dx=setup?setup->dx[i]:l.y-h.y;
              int64_t dy=setup?setup->dy[i]:h.x-l.x;
              int64_t d=16*dx;
              int64_t e=dx*(first*16-l.x)+dy*(y*16-l.y)-(setup?setup->bias[i]:bias(l,h));
              if(e<0){
                  if(d<=0 || e+d*(last-first)<0){first=last+1;return;}
                  first+=int((-e+d-1)/d);
              }else if(d<0 && e+d*(last-first)<0)last=first+int(e/-d);
          };
          bool narrow=x1-x0<8 && !(grouped && wideFog);
          if(!narrow){clip(0,p,q);clip(1,q,r);clip(2,r,p);}
          if(first>last)continue;
          auto surface=[&](unsigned base){
              auto offset=byte32(base*32,pitch,0,y);
              check(offset+column32[last]<vram.size());
              return offset;
          };
          unsigned colorRow=local16 || alphaDepth?0:surface(page);
          // Constant screen panels use the same signed /128 blend as the
          // scalar path. Update RGB and the 24-bit swizzled mirror together.
          if(alphaRamp && !narrow){
              for(int x=first;x<=last;++x){
                  auto dst=vram.data()+colorRow+column32[x];
                  unsigned grey=std::min(255u,(255u*dst[3])>>7);
                  uint32_t pixel=(unsigned(dst[3])<<24)|grey*0x010101u;
                  std::memcpy(dst,&pixel,4);
              }
              continue;
          }
          // Fixed UV layers can feed subsequent draws, including the
          // current target. Keep the original fragment order and rounding.
          if(layerCopy && !narrow){
              auto uv=[](Vertex v){
                  return _mm_set_pd(double(v.st>>16&16383)/16,double(v.st&16383)/16);
              };
              const bool exchanged=(tex2Reg>>20&63)==19 && (tex2Reg>>61) && !(tex>>61) &&
                  ((tex2Reg^tex)&(0x7ffffull<<37))==0;
              for(int x=first;x<=last;++x){
                  Point pt{x*16,y*16};
                  auto w=_mm_div_pd(_mm_set_pd(double(edge(r,p,pt)),double(edge(q,r,pt))),
                                    _mm_set1_pd(double(area)));
                  double wa=_mm_cvtsd_f64(w),wb=_mm_cvtsd_f64(_mm_unpackhi_pd(w,w));
                  auto st=_mm_add_pd(_mm_add_pd(_mm_mul_pd(uv(a),_mm_set1_pd(wa)),
                                               _mm_mul_pd(uv(b),_mm_set1_pd(wb))),
                                    _mm_mul_pd(uv(c),_mm_set1_pd(1-wa-wb)));
                  auto pos=_mm_cvttpd_epi32(_mm_floor_pd(st));
                  int u=_mm_cvtsi128_si32(pos),v=_mm_extract_epi32(pos,1);
                  unsigned tx=wrap?unsigned(std::clamp(u,int(umin),int(umax))):unsigned(u)&umask;
                  unsigned ty=wrap?unsigned(std::clamp(v,int(vmin),int(vmax))):unsigned(v)&vmask;
                  unsigned at;
                  if(formatState==20){
                      auto bit=sample4(tex&16383,tex>>14&63,tx,ty);
                      auto idx=((vram.at(bit/2)>>((bit&1)*4))&15)+16*(tex>>56&15);
                      at=(tex>>37&16383)*256+(exchanged?clut32[idx]:slice32[idx]);
                      check(at<=vram.size()-4);
                  }else at=byte32(tex&16383,tex>>14&63,tx,ty);
                  uint32_t pixel;
                  std::memcpy(&pixel,vram.data()+at,4);
                  std::memcpy(vram.data()+colorRow+column32[x],&pixel,4);
              }
              continue;
          }
          if(panel && !narrow){
              auto src=_mm_cvtepu8_epi16(_mm_set1_epi32(int(c.rgba)));
              auto factor=_mm_set1_epi16(short(c.rgba>>24&255));
              auto mask=_mm_set1_epi32(0xffffff);
              auto screen=rgb.data()+(page/160*512+y)*640;
              auto reverse=[](__m128i v){
                  return _mm_shuffle_epi8(v,_mm_setr_epi8(2,1,0,3,6,5,4,7,-1,-1,-1,-1,-1,-1,-1,-1));
              };
              if(!(c.rgba>>24&255))continue;
              for(int x=first;x<=last;){
                  bool both=!(x&1) && x<last;
                  auto pixel=reinterpret_cast<__m128i*>(screen+x);
                  auto target=reinterpret_cast<__m128i*>(vram.data()+colorRow+column32[x]);
                  auto old=both?_mm_loadl_epi64(pixel):_mm_cvtsi32_si128(int(screen[x]));
                  auto dst=_mm_cvtepu8_epi16(reverse(old));
                  auto mixed=_mm_add_epi16(dst,_mm_srai_epi16(_mm_mullo_epi16(_mm_sub_epi16(src,dst),factor),7));
                  auto result=_mm_and_si128(mask,_mm_packus_epi16(mixed,mixed));
                  auto value=_mm_or_si128(reverse(result),_mm_andnot_si128(mask,old));
                  if(both){
                      _mm_storel_epi64(pixel,value);
                      _mm_storel_epi64(target,_mm_or_si128(result,_mm_andnot_si128(mask,_mm_loadl_epi64(target))));
                  }else{
                      screen[x]=_mm_cvtsi128_si32(value);
                      int v=_mm_cvtsi128_si32(result);
                      std::memcpy(target,&v,3);
                  }
                  x+=both?2:1;
              }
              continue;
          }
          unsigned depthRow=(zbuf>>24&15)<=1 && (alphaDepth || ((local || test!=0x30000) &&
              (test&0x10000) && !(noDepthWrite && noDepthTest)))?surface(zbuf&511):0;
#if defined(__AVX2__)
          if(!narrow && (solid16 || fade32 || directUV)){
              if(solid16){
                  const auto color=to16(unsigned(c.rgba));
                  for(int x=first;x<=last;++x)
                      std::memcpy(vram.data()+byte16(page*32,pitch,x,y),&color,2);
              }else if(fade32){
                  // ALPHA=(Cd-0)*FIX/128+0. Retain the frame mask,
                  // source alpha and upper saturation for FIX > 128.
                  auto factor=_mm_set1_epi16(short(alphaReg>>32&255));
                  for(int x=first;x<=last;++x){
                      auto dst=vram.data()+colorRow+column32[x];
                      unsigned old;
                      std::memcpy(&old,dst,4);
                      auto value=_mm_cvtepu8_epi16(_mm_cvtsi32_si128(int(old)));
                      auto result=_mm_srli_epi16(_mm_mullo_epi16(value,factor),7);
                      unsigned rgb=_mm_cvtsi128_si32(_mm_packus_epi16(result,result));
                      unsigned color=(rgb&0xffffff)|(unsigned(c.rgba)&0xff000000);
                      unsigned mask=frame>>32;
                      color=(old&mask)|(color&~mask);
                      std::memcpy(dst,&color,4);
                  }
              }else{
                  int ty=std::clamp(y+(dv16>>4),int(vmin),int(vmax));
                  for(int x=first;x<=last;++x){
                      int tx=std::clamp(x+(du16>>4),int(umin),int(umax));
                      unsigned color;
                      std::memcpy(&color,vram.data()+byte32(tex&16383,tex>>14&63,tx,ty),4);
                      if(local16){
                          auto packed=to16(color);
                          std::memcpy(vram.data()+byte16(page*32,pitch,x,y),&packed,2);
                      }else std::memcpy(vram.data()+colorRow+column32[x],&color,4);
                  }
              }
              continue;
          }
          if(movie && !narrow){
              // Consecutive even/odd pixels are one aligned GS pair in
              // both surfaces. A partial overlap of a pair is impossible.
              auto target=rgb.data()+(page/160*512+y)*640;
              while(first<=last){
                  auto source=vram.data()+byte32(tex&16383,tex>>14&63,first,y*2+1);
                  auto dest=vram.data()+colorRow+column32[first];
                  if(!(first&1) && first<last){
                      uint64_t pair,old;
                      std::memcpy(&pair,source,8);
                      constexpr uint64_t alpha=0xff000000ff000000ull;
                      if((pair&alpha)!=0x8000000080000000ull)break;
                      std::memcpy(&old,dest,8);
                      old=(old&alpha)|(pair&~alpha);
                      std::memcpy(dest,&old,8);
                      std::memcpy(&old,target+first,8);
                      old=(old&alpha)|(pair&0xff000000ff00ull)|
                          ((pair>>16)&0xff000000ffull)|((pair&0xff000000ffull)<<16);
                      std::memcpy(target+first,&old,8);
                      first+=2;
                  }else{
                      unsigned sample;
                      std::memcpy(&sample,source,4);
                      if(sample>>24!=128)break;
                      std::memcpy(dest,&sample,3);
                      target[first]=(target[first]&0xff000000)|(sample>>16&255)|
                          (sample&0xff00)|((sample&255)<<16);
                      ++first;
                  }
              }
          }
          if(!narrow && fixedCopy && normalCopy && !local16){
              // Compute four UV pairs together. Overlapping copies must still
              // read and write each texel in the original left-to-right order.
              for(;first+3<=last;first+=4){
                  Point pos{first*16,y*16};
                  auto weights=[&](Point l,Point h){
                      double e=double(edge(l,h,pos)),d=16.*(l.y-h.y);
                      return _mm256_div_pd(_mm256_setr_pd(e,e+d,e+2*d,e+3*d),_mm256_set1_pd(double(area)));
                  };
                  auto wa=weights(q,r),wb=weights(r,p);
                  auto wc=_mm256_sub_pd(_mm256_sub_pd(_mm256_set1_pd(1.),wa),wb);
                  auto coord=[&](int shift,unsigned lo,unsigned hi){
                      auto term=[&](Vertex v,__m256d w){
                          return _mm256_mul_pd(_mm256_set1_pd(double((v.st>>shift)&16383)),w);
                      };
                      auto sum=_mm256_add_pd(_mm256_add_pd(term(a,wa),term(b,wb)),term(c,wc));
                      auto uv=_mm256_cvttpd_epi32(_mm256_floor_pd(_mm256_mul_pd(sum,_mm256_set1_pd(1./16))));
                      return _mm_min_epi32(_mm_max_epi32(uv,_mm_set1_epi32(lo)),_mm_set1_epi32(hi));
                  };
                  alignas(16) unsigned u[4],v[4];
                  _mm_store_si128(reinterpret_cast<__m128i*>(u),coord(0,umin,umax));
                  _mm_store_si128(reinterpret_cast<__m128i*>(v),coord(16,vmin,vmax));
                  for(int i=0;i<4;i++){
                      unsigned color;
                      std::memcpy(&color,vram.data()+byte32(tex&16383,tex>>14&63,u[i],v[i]),4);
                      std::memcpy(vram.data()+colorRow+column32[first+i],&color,4);
                  }
              }
          }
          if(grouped && wideFog && last>first){
              FogSpan span{a,b,c,tex,tex2Reg,unsigned(fogReg),unsigned(frame>>32),
                   umask,vmask,umin,umax,vmin,vmax,wrap,shade,!(depthReg>>32&1),test,blend==0x58,
                   double(area),16*(q.y-r.y),16*(r.y-p.y),vram.data()};
              Point v{first*16,y*16};
              int ea=int(edge(q,r,v)),eb=int(edge(r,p,v));
              auto draw=[&]<int fmt,bool alpha>(){
                  first=span.draw<fmt,alpha>(first,last,colorRow,depthRow,ea,eb);
              };
              if(!textured)draw.template operator()<-1,false>();
              else if(!format){
                  if(blend)draw.template operator()<0,true>();
                  else draw.template operator()<0,false>();
              }else if(format==19){
                  if(blend)draw.template operator()<19,true>();
                  else draw.template operator()<19,false>();
              }else if(blend)draw.template operator()<20,true>();
              else draw.template operator()<20,false>();
          }
#endif
          for(int x=first;x<=last;++x){
            if(movie){
                uint32_t sample;
                std::memcpy(&sample,vram.data()+byte32(tex&16383,tex>>14&63,x,y*2+1),4);
                if(sample>>24==128){
                    std::memcpy(vram.data()+colorRow+column32[x],&sample,3);
                    auto& target=rgb[(page/160*512+y)*640+x];
                    target=(target&0xff000000)|(sample>>16&255)|(sample&0xff00)|((sample&255)<<16);
                    continue;
                }
            }
            Point v{x*16,y*16};
            if(narrow && (edge(p,q,v)<bias(p,q)||edge(q,r,v)<bias(q,r)||edge(r,p,v)<bias(r,p)))continue;
            uint32_t pixel=0;
            unsigned address=0;
            if(local && !alphaDepth){
                address=local16?byte16(page*32,pitch,x,y):colorRow+column32[x];
                if(depthTarget)address^=24*256;
                if(local16){
                    uint16_t p16;
                    std::memcpy(&p16,vram.data()+address,2);
                    pixel=((p16&31u)<<3)|((p16&0x3e0u)<<6)|((p16&0x7c00u)<<9)|((p16&0x8000u)<<16);
                }else std::memcpy(&pixel,vram.data()+address,4);
                if((test&0x4000) && ((pixel>>31)!=((test>>15)&1)))continue;
            }
            auto& dst=local?pixel:rgb[(page/160*512+y)*640+x];
            // PSMCT24 scanout is also sampled by subsequent GS passes.
            auto storeDisplay=[&]{
                uint32_t bgr=(dst>>16&255)|(dst&0xff00)|((dst&255)<<16);
                std::memcpy(vram.data()+colorRow+column32[x],&bgr,3);
            };
            double wa=0,wb=0;
            if(textured || shade || local || test!=0x30000 || (primReg&32)){
                // Two independent double divisions, preserving the original
                // rounding (reciprocal multiplication changes boundary pixels).
                const auto weights=_mm_div_pd(_mm_set_pd(double(edge(r,p,v)),double(edge(q,r,v))),
                                               _mm_set1_pd(double(area)));
                wa=_mm_cvtsd_f64(weights);
                wb=_mm_cvtsd_f64(_mm_unpackhi_pd(weights,weights));
            }
            double wc=1-wa-wb;
            auto mix=[&](double l,double m,double n){return l*wa+m*wb+n*wc;};
            // Non-local indexed layers have disjoint RGB and palette
            // storage. Resolve the common GS state before the pixel loop.
            if constexpr(path==5 || path==6){
                constexpr bool fixed=path==6;
                double u,vv;
                if constexpr(fixed){
                    u=mix(a.st&16383,b.st&16383,c.st&16383)/16;
                    vv=mix(a.st>>16&16383,b.st>>16&16383,c.st>>16&16383)/16;
                }else{
                    const double div=mix(real(a.rgba>>32),real(b.rgba>>32),real(c.rgba>>32));
                    check(div!=0 && std::isfinite(div));
                    auto uv=[&](unsigned shift,unsigned size){
                        return mix(real(a.st>>shift)*size,real(b.st>>shift)*size,real(c.st>>shift)*size)/div;
                    };
                    u=uv(0,umask+1);vv=uv(32,vmask+1);
                    check(std::isfinite(u) && std::isfinite(vv));
                }
                unsigned tx=unsigned(std::clamp(u,double(umin),double(umax)));
                unsigned ty=unsigned(std::clamp(vv,double(vmin),double(vmax)));
                unsigned pos;
                if constexpr(!fixed){
                    unsigned idx=vram.at(byte8(tex&16383,tex>>14&63,tx,ty));
                    pos=(tex>>37&16383)*256+clut32[idx];
                }else{
                    unsigned n=sample4(tex&16383,tex>>14&63,tx,ty);
                    unsigned idx=((vram.at(n/2)>>((n&1)*4))&15)+16*(tex>>56&15);
                    bool swap=(tex2Reg>>20&63)==19 && (tex2Reg>>61) && !(tex>>61) &&
                              ((tex2Reg^tex)&(0x7ffffull<<37))==0;
                    pos=(tex>>37&16383)*256+(swap?clut32[idx]:slice32[idx]);
                }
                check(pos<=vram.size()-4);
                unsigned sample;
                std::memcpy(&sample,vram.data()+pos,4);
                auto expand=[](unsigned n){return _mm_cvtepu8_epi32(_mm_cvtsi32_si128(int(n)));};
                auto channels=expand(sample);
                if(!(tex>>35&1))channels=_mm_min_epi32(_mm_set1_epi32(255),
                   _mm_srli_epi32(_mm_mullo_epi32(channels,expand(unsigned(c.rgba))),7));
                int alpha=(tex>>34&1)?_mm_extract_epi32(channels,3):int(c.rgba>>24&255);
                if(!alpha)continue;
                auto before=expand(dst);
                auto delta=_mm_sub_epi32(_mm_shuffle_epi32(channels,_MM_SHUFFLE(3,0,1,2)),before);
                auto mixed=_mm_add_epi32(before,_mm_srai_epi32(_mm_mullo_epi32(delta,_mm_set1_epi32(alpha)),7));
                auto shorts=_mm_packs_epi32(mixed,mixed);
                auto packed=unsigned(_mm_cvtsi128_si32(_mm_packus_epi16(shorts,shorts)));
                dst=(dst&0xff000000)|(packed&0xffffff);
                storeDisplay();
                continue;
            }
            if(fixedCopy || alphaDepth){
                // Same interpolation and channel rounding as the general GS path.
                int u=int(std::floor(mix(a.st&16383,b.st&16383,c.st&16383)/16));
                int t=int(std::floor(mix(a.st>>16&16383,b.st>>16&16383,c.st>>16&16383)/16));
                unsigned xtex=wrap==10?unsigned(std::clamp(u,int(umin),int(umax))):
                              wrap==3?(unsigned(u)&umin)|umax:unsigned(u)&umask;
                unsigned ytex=wrap==10?unsigned(std::clamp(t,int(vmin),int(vmax))):unsigned(t)&vmask;
                uint32_t sample;
                if(format==19){
                    // VU1 post-processing uses fixed UV with CSM1 and
                    // region repeat. Read the palette before modifying VRAM.
                    unsigned index=vram.at(byte8(tex&16383,tex>>14&63,xtex,ytex));
                    auto clut=(tex>>37&16383)*256+clut32[index];
                    check(clut+4<=vram.size());
                    std::memcpy(&sample,vram.data()+clut,4);
                }else{
                    std::memcpy(&sample,vram.data()+byte32(tex&16383,tex>>14&63,xtex,ytex),4);
                    if(format)sample=(sample&0xffffff)|uint32_t(texaReg&255)<<24;
                }
                if(normalCopy){
                    std::memcpy(vram.data()+address,&sample,4);
                    continue;
                }
                auto channel=[&](unsigned k){
                    unsigned s=sample>>(8*k)&255,v=c.rgba>>(8*k)&255;
                    if(k==3 && !(tex>>34&1))return v;
                    return (tex>>35&1)?s:std::min(255u,s*v/128);
                };
                if(alphaDepth){
                    if(channel(3)){
                        auto depth=[](Vertex v){return unsigned(v.xy>>32)&0xffffff;};
                        unsigned z=unsigned(std::max(0.,mix(depth(a),depth(b),depth(c))));
                        unsigned za=(depthRow+column32[x])^(24*256);
                        std::memcpy(vram.data()+za,&z,(zbuf>>24&1)?3:4);
                    }
                    continue;
                }
                int alpha=(blend==0x64 || blend==0x68)?int(alphaReg>>32&255):
                          blend==0x58?(local?int(dst>>24):128):int(channel(3));
                uint32_t result=local && !local24?channel(3)<<24:dst&0xff000000;
                for(unsigned k=0;k<3;++k){
                    unsigned shift=local?8*k:16-8*k;
                    int old=dst>>shift&255,s=channel(k);
                    int value=(blend==0x58 || blend==0x68)?old+((s*alpha)>>7):blend?old+(((s-old)*alpha)>>7):s;
                    result|=unsigned(std::clamp(value,0,255))<<shift;
                }
                unsigned preserve=frame>>32;
                dst=(dst&preserve)|(result&~preserve);
                if(local)std::memcpy(vram.data()+address,&pixel,4);
                else storeDisplay();
                continue;
            }
            // Depth rejection precedes texture sampling. Commit only after alpha testing.
            unsigned za=0,mask=0,z=0;
            uint32_t old=0;
            if((local || test!=0x30000) && (test&0x10000) && !(noDepthWrite && noDepthTest)){
                bool half=(zbuf>>24&15)>1;
                za=half?depth16(zbuf,pitch,x,y):(depthRow+column32[x])^(24*256);
                std::memcpy(&old,vram.data()+za,half?2:4);
                mask=half?0xffffu:(zbuf>>24&1)?0xffffffu:0xffffffffu;
                auto depth=[](Vertex v){return unsigned(v.xy>>32)&0xffffff;};
                z=unsigned(std::max(0.,mix(depth(a),depth(b),depth(c))));
                if(half)z&=mask;
                unsigned cmp=test>>17&3;
                if(!cmp || (cmp==2 && z<(old&mask)) || (cmp==3 && z<=(old&mask)))continue;
            }
            unsigned color=0;
            if(textured){
                bool fixed=primReg&256;
                double div=fixed?1:mix(real(a.rgba>>32),real(b.rgba>>32),real(c.rgba>>32));
                check(div!=0 && std::isfinite(div));
                const auto sizes=_mm_set_pd(double(1u<<(tex>>30&15)),double(1u<<(tex>>26&15)));
                auto uv=[&](Vertex pt){
                    if(fixed)return _mm_set_pd(double(pt.st>>16&16383)/16,double(pt.st&16383)/16);
                    return _mm_mul_pd(_mm_cvtps_pd(_mm_castsi128_ps(_mm_cvtsi64_si128(pt.st))),sizes);
                };
                const auto ab=_mm_add_pd(_mm_mul_pd(uv(a),_mm_set1_pd(wa)),
                                         _mm_mul_pd(uv(b),_mm_set1_pd(wb)));
                const auto st=_mm_div_pd(_mm_add_pd(ab,_mm_mul_pd(uv(c),_mm_set1_pd(wc))),
                                         _mm_set1_pd(div));
                auto coord=[&](unsigned axis){
                    unsigned size=1u<<(tex>>(26+4*axis)&15);
                    double f=_mm_cvtsd_f64(axis?_mm_unpackhi_pd(st,st):st);
                    check(std::isfinite(f));
                    unsigned mode=(clampReg>>(axis*2))&3;
                    if(mode==0 || mode==3)f=std::floor(f);
                    if(!mode)return unsigned(int(f>=-2147483648. && f<2147483648. ? f : std::fmod(f,double(size))))&(size-1);
                    int lo=mode==1?0:int(clampReg>>(4+20*axis)&1023);
                    int hi=mode==1?int(size-1):int(clampReg>>(14+20*axis)&1023);
                    if(mode==3)return (unsigned(int(std::fmod(f,1024.)))&unsigned(lo))|unsigned(hi);
                    check(lo<=hi);
                    return unsigned(std::clamp(f,double(lo),double(hi)));
                };
                if(format<=1)color=byte32(tex&16383,tex>>14&63,coord(0),coord(1));
                else if(format==48 || format==49)color=byte32(tex&16383,tex>>14&63,coord(0),coord(1))^(24*256);
                else if(format==2)color=byte16(tex&16383,tex>>14&63,coord(0),coord(1));
                else if(format==19 || format==27){
                    // PSMT8H uses the high byte of a PSMCT32 word as the CSM1 index.
                    unsigned index=vram.at(format==27 ?
                        byte32(tex&16383,tex>>14&63,coord(0),coord(1))+3 :
                        byte8(tex&16383,tex>>14&63,coord(0),coord(1)));
                    color=half?byte16(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&224)>>4)):
                        (tex>>37&16383)*256+clut32[index];
                }else{
                    // High formats address a 32-bit texel, then select bits
                    // 24..27 or 28..31. The palette is the same as PSMT4.
                    auto pos=high4 ? 2*(byte32(tex&16383,tex>>14&63,coord(0),coord(1))+3)+(format==44)
                                   : sample4(tex&16383,tex>>14&63,coord(0),coord(1));
                    unsigned index=(vram.at(pos/2)>>((pos&1)*4))&15;
                    unsigned palette=tex>>56&(half?31:15);
                    // TEX2 can load a 256-entry CSM1 CLUT before TEX0 selects
                    // one 16-entry slice. That load exchanges index bits 3 and 4.
                    const auto load=tex2Reg;
                    if((load>>20&63)==19 && (load>>61) && !(tex>>61) &&
                       ((load^tex)&(0x7ffffull<<37))==0){
                        index+=16*palette;
                        color=half?byte16(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&~31u)>>4)):
                            (tex>>37&16383)*256+clut32[index];
                    }else color=half?byte16(tex>>37&16383,1,index&7,2*palette+index/8):
                        (tex>>37&16383)*256+slice32[16*palette+index];
                }
            }
            auto channel=[&](unsigned k){
                unsigned shift=8*k;
                int value=c.rgba>>shift&255;
                if(shade){
                    double v=mix(a.rgba>>shift&255,b.rgba>>shift&255,value);
                    value=int(v)+(v-int(v)>=0.5);
                }
                if(textured && (k!=3 || (tex>>34&1))){
                    int sample;
                    if(half){
                        unsigned pixel=vram.at(color)|(vram.at(color+1)<<8);
                        sample=k<3?((pixel>>(5*k)&31)<<3):(texaReg>>(pixel&0x8000?32:0)&255);
                        if(k==3 && !pixel && (texaReg&0x8000))sample=0;
                    }else if((format==1 || format==49) && k==3)sample=texaReg&255;
                    else sample=vram.at(color+k);
                    value=(tex>>35&1)?sample:std::min(255,value*sample/128);
                }
                return value;
            };
            // All four lanes share the same interpolation, texture and
            // fog. Keep double precision and the scalar tie rule.
#if defined(__AVX2__)
            if constexpr(road || solidFog || alphaFog){
                auto expand=[](uint32_t x){return _mm_cvtepu8_epi32(_mm_cvtsi32_si128(int(x)));};
                auto channels=expand(uint32_t(c.rgba));
                if(shade){
                    auto weighted=[&](uint32_t x,double weight){
                        return _mm256_mul_pd(_mm256_cvtepi32_pd(expand(x)),_mm256_set1_pd(weight));
                    };
                    auto value=_mm256_add_pd(_mm256_add_pd(weighted(a.rgba,wa),weighted(b.rgba,wb)),weighted(c.rgba,wc));
                    channels=_mm256_cvttpd_epi32(value);
                    auto frac=_mm256_sub_pd(value,_mm256_cvtepi32_pd(channels));
                    channels=_mm_add_epi32(channels,_mm256_cvttpd_epi32(_mm256_and_pd(
                        _mm256_cmp_pd(frac,_mm256_set1_pd(.5),_CMP_GE_OQ),_mm256_set1_pd(1.))));
                }
                if constexpr(!solidFog){
                    uint32_t texel;
                    check(color<=vram.size()-4);
                    std::memcpy(&texel,vram.data()+color,4);
                    auto sampled=expand(texel);
                    if(!(tex>>35&1))sampled=_mm_min_epi32(_mm_set1_epi32(255),
                        _mm_srli_epi32(_mm_mullo_epi32(sampled,channels),7));
                    channels=(tex>>34&1)?sampled:_mm_blend_epi16(sampled,channels,0xc0);
                }
                const int srcA=_mm_extract_epi32(channels,3);
                if constexpr(sky)if(!srcA)continue;
                // TEST 5820d keeps both buffers on failure. 5820c skips ATE.
                const bool pass=alphaFog || !(test&1) || srcA>int((test>>4)&255);
                if(!pass)continue;
                if(!(depthReg>>32&1)){
                    old=(old&~mask)|(z&mask);
                    std::memcpy(vram.data()+za,&old,mask==0xffffu?2:4);
                }
                const int fog=std::clamp(int(mix(a.xy>>56,b.xy>>56,c.xy>>56)),0,255);
                auto sum=_mm_add_epi32(_mm_mullo_epi32(channels,_mm_set1_epi32(fog)),
                                      _mm_mullo_epi32(expand(unsigned(fogReg)),_mm_set1_epi32(255-fog)));
                // For 0..65025, floor(n/255) = (n+1+(n>>8))>>8.
                auto rgbValue=_mm_srli_epi32(_mm_add_epi32(_mm_add_epi32(sum,_mm_set1_epi32(1)),_mm_srli_epi32(sum,8)),8);
                if constexpr(alphaFog){
                    auto before=expand(sky?dst:pixel);
                    if constexpr(sky)rgbValue=_mm_shuffle_epi32(rgbValue,_MM_SHUFFLE(3,0,1,2));
                    rgbValue=_mm_add_epi32(before,_mm_srai_epi32(_mm_mullo_epi32(
                        _mm_sub_epi32(rgbValue,before),_mm_set1_epi32(srcA)),7));
                }
                rgbValue=_mm_insert_epi32(rgbValue,srcA,3);
                auto packed=_mm_packs_epi32(rgbValue,rgbValue);
                unsigned result=_mm_cvtsi128_si32(_mm_packus_epi16(packed,packed));
                if constexpr(sky){
                    dst=(dst&0xff000000)|(result&0xffffff);
                    storeDisplay();
                    continue;
                }
                unsigned keep=unsigned(frame>>32)|(local24?0xff000000u:0u);
                pixel=(pixel&keep)|(result&~keep);
                std::memcpy(vram.data()+address,&pixel,4);
                continue;
            }
#endif
            const int sourceAlpha=channel(3);
            bool writeColor=true,writeAlpha=true,writeZ=!(depthReg>>32&1);
            if(local || test!=0x30000){
                int alpha=sourceAlpha,ref=(test>>4)&255;
                bool pass[]={false,true,alpha<ref,alpha<=ref,alpha==ref,alpha>=ref,alpha>ref,alpha!=ref};
                if((test&1) && !pass[test>>1&7]){
                    unsigned fail=test>>12&3;
                    if(!fail)continue;
                    writeColor=fail!=2;writeAlpha=fail==1;writeZ&=fail==2;
                }
                if((test&0x10000) && writeZ){
                    old=(old&~mask)|(z&mask);
                    std::memcpy(vram.data()+za,&old,mask==0xffffu?2:4);
                }
            }
            if(!writeColor || (frame>>32)==0xffffffffu)continue;
            const int alpha=(blend>>4&3)==2?int(alphaReg>>32&255):(blend>>4&3)==1?(local?int(pixel>>24):128):sourceAlpha;
            if(blend==0x44 && !alpha && !(local && writeAlpha))continue;
            const int fog=(primReg&32)?std::clamp(int(mix(a.xy>>56,b.xy>>56,c.xy>>56)),0,255):0;
            for(unsigned k=0;k<3;++k){
                unsigned shift=local?8*k:16-8*k;
                int src=channel(k),old=dst>>shift&255;
                if(primReg&32){
                    src=(src*fog+int(fogReg>>(8*k)&255)*(255-fog))/255;
                }
                auto term=[&](unsigned pos){unsigned sel=(blend>>pos)&3;return sel==0?src:sel==1?old:0;};
                int mixed=!blend?src:(((term(0)-term(2))*alpha)>>7)+term(6);
                unsigned val=std::clamp(mixed,0,255);
                unsigned mask=(~(frame>>(32+8*k))&255)<<shift;
                dst=(dst&~mask)|((val<<shift)&mask);
            }
            if(local){
                unsigned mask=writeAlpha && !local24?unsigned(~(frame>>32))&0xff000000u:0;
                pixel=(pixel&~mask)|((unsigned(sourceAlpha)<<24)&mask);
                if(local16){
                    uint16_t p16=((pixel>>3)&31)|((pixel>>6)&0x3e0)|((pixel>>9)&0x7c00)|((pixel>>16)&0x8000);
                    std::memcpy(vram.data()+address,&p16,2);
                }else std::memcpy(vram.data()+address,&pixel,4);
            }else storeDisplay();
        }
        }
        };
        const bool roadState=local && !local16 && primReg==0x3c && format==20 && !half && test==0x5820d;
        const bool postState=local && fixedCopy && format==19 && blend==0x68;
        const bool solidFogState=local && !local16 && primReg==0x2c && test==0x5820d;
        const bool alphaFogState=local && !local16 && primReg==0x7c && format==20 &&
                                 !half && blend==0x44 && test==0x5820c;
        const bool indexedOverlay=plainSpans && !local && !shade && !half &&
            (test==0x30000 || ((test==0x3820c || test==0x3840c) && noDepthWrite)) && blend==0x44 && !(frame>>32&0xffffff) &&
            wrap==10 && umin<=umax && vmin<=vmax &&
            ((primReg==0x5c && format==19) || (primReg==0x15c && format==20));
        auto rows=[=](int start,int step,int end,bool grouped=false){
            // PSMT8 and the two other KEEP alpha states share the same
            // depth, fog, modulation and per-channel rounding as the road.
            if(local && !local16 && primReg==0x3c && !half){
                if(format==19 && test==0x5820d){
                    raster.template operator()<8>(start,step,end,grouped);return;
                }
                if(format==20 && (test==0x5800d || test==0x5820c)){
                    raster.template operator()<9>(start,step,end,grouped);return;
                }
            }
            if(!local && primReg==0x7c && format==19 && !half && blend==0x44 &&
               test==0x5820c && noDepthWrite && (frame>>32)==0xff000000){
                raster.template operator()<7>(start,step,end,grouped);
                return;
            }
            if(indexedOverlay){
                if(format==19)raster.template operator()<5>(start,step,end,grouped);
                else raster.template operator()<6>(start,step,end,grouped);
                return;
            }
            if(roadState)raster.template operator()<1>(start,step,end,grouped);
            else if(postState)raster.template operator()<2>(start,step,end,grouped);
            else if(solidFogState)raster.template operator()<3>(start,step,end,grouped);
            else if(alphaFogState)raster.template operator()<4>(start,step,end,grouped);
            else raster.template operator()<0>(start,step,end,grouped);
        };
        // A GS row can run independently only when the color, depth and
        // sampled pages cannot alias. PSMZ32 swaps blocks within each page.
        static const bool serial=std::getenv("TT_SERIAL_GS")!=nullptr;
        bool independent=false;
        if(!local16 && x1<int(64*pitch)){
            unsigned span=(y1/32)*pitch+x1/64+1,zpage=zbuf&511;
            bool depth=(test&0x10000) && !(noDepthWrite && noDepthTest);
            auto safe=[&](unsigned begin,unsigned end){
                return (end<=page || begin>=page+span) &&
                       (!depth || noDepthWrite || end<=zpage || begin>=zpage+span);
            };
            independent=!depth || page+span<=zpage || zpage+span<=page;
            if(textured){
                unsigned base=(tex&16383)/32;
                auto bound=[&](unsigned axis,unsigned mask,unsigned upper){
                    unsigned mode=(gs[8]>>(axis*2))&3;
                    return mode==3?1023u:mode==2?upper:mask;
                };
                unsigned tx=bound(0,umask,umax),ty=bound(1,vmask,vmax);
                unsigned stride=tex>>14&63;
                unsigned limit=base+ty/32*stride+tx/64+2;
                if(format==19 || format==20)
                    limit=base+ty/(format==19?64:128)*(stride/2)+tx/128+2;
                if(indexed){
                    unsigned palette=(tex>>37&16383)/32;
                    independent&=safe(palette,palette+3);
                }
                independent&=safe(base,limit);
            }
        }
        // A batch shares the same color and depth layout. Check sampled
        // pages against the full batch, not just the current bounding box.
        const bool compact=pitch==2 && page==240 && !psm && (zbuf&511)==256 && x1<128 && y1<256;
        const bool lateDepth=pitch==10 && page==240 && !psm && !(zbuf&511) &&
                             originY==0x700c && (sc>>48)==511;
        const bool scene=compact || lateDepth || (pitch==10 && page==240 && !psm && (zbuf&511)==80);
        const bool copy=noDepthTest && noDepthWrite && psm<=1 &&
                        (local || !palHD::enabled);
        // Off-screen PSMCT32 draws may only touch scratch pages above
        // the scene. Snapshot texture inputs of earlier batches first.
        // With writes masked, only actual depth tests need Z data.
        const unsigned scratchZ=zbuf&511;
        const bool scratchTest=!noDepthTest && (zbuf>>24&15)<=1 && scratchZ+pitch*16<=240;
        bool privateCopy=gsCompute::sampleGeometry && (sceneBatch || gsCompute::pending) &&
            page>=400 && !psm && pitch && x1<int(64*pitch) && (noDepthTest || scratchTest) && noDepthWrite &&
            !alphaDepth && page+(y1/32)*pitch+x1/64<512;
        if(privateCopy && textured){
            const unsigned u=wrap&3,v=wrap>>2;
            unsigned tx=u==2?umax:umask,ty=v==2?vmax:vmask;
            unsigned stride=tex>>14&63,block=tex&16383;
            unsigned last=ty/(format==2?64:32)*stride+tx/64;
            if(format==19 || format==20)
                last=ty/(format==19?64:128)*(stride/2)+tx/128;
            unsigned palette=(tex>>37&16383)/32;
            privateCopy=(format<=2 || format==19 || format==20) &&
                u!=3 && v!=3 && (u!=2 || umin<=umax) && (v!=2 || vmin<=vmax) &&
                block/32>=400 && (block+31)/32+last<512 &&
                (!indexed || (palette>=400 && palette+3<=512));
        }
        if(privateCopy && scratchTest){
            // Preview geometry reuses the scene depth with a narrower pitch.
            // Fetch its Z range once, preserving color and all unrelated Z.
            drainBands(false,true);
            gsCompute::resolveDepth(scratchZ,scratchZ+pitch*16);
        }
        // A separate batch class for arbitrary offscreen surfaces. Every
        // job in a batch must prove that its texture and CLUT do not overlap
        // any writable page of the full layout, even on a different row.
        static const bool legacyBands=std::getenv("TT_LEGACY_BANDS")!=nullptr;
        bool extra=false;
        unsigned layout=0;
        if(!legacyBands && batching && !serial && !worker && local && !movie &&
           psm<=2 && pitch && x1<int(64*pitch) && x1<640 && y1<512 &&
           (!scene || alphaDepth) && !(copy && pitch==10)){
            const unsigned height=y1<256?256:512;
            const unsigned colorEnd=page+pitch*(height/(local16?64:32));
            const bool depth=(test&0x10000) && !(noDepthWrite && noDepthTest);
            const unsigned z=zbuf&511,zEnd=z+pitch*(height/32);
            // The alpha-only depth path never accesses the color target.
            auto safe=[&](unsigned begin,unsigned end){
                return end<=512 && (alphaDepth || end<=page || begin>=colorEnd) &&
                       (!depth || end<=z || begin>=zEnd);
            };
            extra=colorEnd<=512 && (!depth || ((zbuf>>24&15)<=1 && zEnd<=512 &&
                  (alphaDepth || colorEnd<=z || zEnd<=page)));
            if(extra && textured){
                const unsigned u=wrap&3,v=wrap>>2;
                unsigned tx=u==2?umax:umask,ty=v==2?vmax:vmask;
                unsigned stride=tex>>14&63,block=tex&16383;
                unsigned last=ty/(format==2?64:32)*stride+tx/64;
                if(format==19 || format==20)
                    last=ty/(format==19?64:128)*(stride/2)+tx/128;
                const unsigned palette=(tex>>37&16383)/32;
                extra=u!=3 && v!=3 && (u!=2 || umin<=umax) && (v!=2 || vmin<=vmax) &&
                      safe(block/32,(block+31)/32+last+1) && (!indexed || safe(palette,palette+3));
            }
            // Z XOR changes only the word within a GS page. For equal
            // layouts different scanlines therefore never share a pixel.
            layout=0x80000000u|page|(pitch<<9)|(z<<15)|(psm<<24)|
                   (unsigned(height==512)<<26)|(unsigned(depth)<<27)|(unsigned(alphaDepth)<<28);
        }
        if(extra || (batching && !serial && (compact || pitch==10) && x1<640 && y1<512 && (scene || copy) && !movie)){
            unsigned base=(tex&16383)/32,clut=(tex>>37&16383)/32;
            const bool tall=y1>=256 || (scene && base>=400 && (!indexed || clut>=400));
            const unsigned pages=compact?16:tall?160:80;
            const unsigned depthBase=zbuf&511;
            auto external=[=](unsigned first,unsigned last){
                return (last<=page || first>=page+pages) &&
                       (!scene || last<=depthBase || first>=depthBase+pages);
            };
            const unsigned modeU=wrap&3,modeV=wrap>>2;
            const bool region=(modeU==0 || (modeU==2 && umin<=umax)) &&
                              (modeV==0 || (modeV==2 && vmin<=vmax));
            unsigned tx=modeU==2?umax:umask,ty=modeV==2?vmax:vmask;
            unsigned end=base+((ty/32)*(tex>>14&63))+tx/64+2;
            // PSMT4 uses 128x128 pages and TBW in units of 64 pixels.
            if(format==20)end=base+(ty/128)*((tex>>14&63)/2)+tx/128+1+unsigned((tex&31)!=0);
            if(extra || (page+pages<=512 && (!textured || (scene && base>=(compact?272:240+pages)) || (region && external(base,end))))){
                if(extra || !textured || !indexed || external(clut,clut+3)){
                    // Private Ultra samples have no nested workers. The
                    // batch alias tests above permit the same wide spans
                    // directly in command order, without job allocations.
                    if(palRaster::sampleWorker && !gsCompute::sampleGeometry){
                        // This lane never queues geometry. Any sprite strips
                        // were already flushed at triangle entry.
                        if(finishBands)drainBands();
                        rows(y0,1,y1,true);
                        ++triangles;return;
                    }
                    static thread_local unsigned target;
                    unsigned key=extra?layout:page|(unsigned(scene)<<9)|(unsigned(tall)<<10)|(unsigned(compact)<<11)|(unsigned(lateDepth)<<12);
                    static thread_local std::vector<gsCompute::Road> roads;
                    static thread_local uint8_t* memory;
                    static const bool gpuRoad=[]{
                        auto e=std::getenv("TT_GPU");
                        auto roads=std::getenv("TT_GPU_ROADS");
                        // In Ultra the PAL strips stay on the CPU. An explicit GPU
                        // request uses only supported primary scene geometry.
                        return e && !std::strcmp(e,"1") && (roads?!std::strcmp(roads,"1"):
                            std::getenv("TT_SCENE_HD")!=nullptr);
                    }();
                    // An off-screen vertex may be far outside the viewport.
                    // Bound all edge values over the clipped rectangle before
                    // admitting such triangles to the signed 32-bit shader.
                    auto bounded=[&](Point a,Point b){
                        auto fits=[&](int x,int y){
                            auto v=edge(a,b,Point{x*16,y*16});
                            return v>=INT32_MIN && v<=INT32_MAX;
                        };
                        return fits(x0,y0) && fits(x0,y1) && fits(x1,y0) && fits(x1,y1);
                    };
                    auto valid=[&](Point pt,Vertex v){
                        double w=real(v.rgba>>32);
                        return ((std::abs(pt.x)<=15000 && std::abs(pt.y)<=15000) ||
                            (bounded(p,q) && bounded(q,r) && bounded(r,p))) && (!textured || (
                            w>=1e-20 && w<=1e20 && std::abs(real(v.st)*(umask+1))<w*1e8 &&
                            std::abs(real(v.st>>32)*(vmask+1))<w*1e8));
                    };
                    // Region clamps are encoded independently per axis.
                    static const bool regionRoad=std::getenv("TT_GPU_REGION_ROADS")!=nullptr;
                    static const bool extendedPrimary=std::getenv("TT_GPU_SCENE")!=nullptr;
                    const bool extended=gsCompute::sampleGeometry || extendedPrimary;
                    const bool solid=extended && solidFogState;
                    const bool alpha=extended && alphaFogState && (frame>>32)==0xff000000;
                    const bool red=extended && primReg==0x3c && test==0x5820c &&
                                   format==20 && !half && (frame>>32)==0xffffff00;
                    const bool opaque=roadState || (extended && primReg==0x3c &&
                                      format==20 && !half && test==0x5800d);
                    const auto depthState=0x1000000ull+depthBase;
                    bool send=!extra && (gsCompute::sampleGeometry || (!lateDepth && gpuRoad)) && scene && area<=INT32_MAX &&
                        ((!(frame>>32) && depthReg==depthState && (solid || opaque)) ||
                         ((alpha || red) && depthReg==(depthState|(1ull<<32)))) &&
                        (solid || ((!wrap || (regionRoad && wrap==10) || extended) && region &&
                         end<=512 && clut+3<=512 && external(base,end) && (extended || area>=512))) &&
                        valid(p,a) && valid(q,b) && valid(r,c);
                    // Private DX12 samples can mix the following GS modes in
                    // submission order without closing the current tile list.
                    unsigned sceneMode=0;
                    if(!send && !extra && gsCompute::sampleGeometry && scene && area<=INT32_MAX &&
                       (!textured || (tex>>35&3)<=1) &&
                       (primReg==0x3c || ((primReg==0x7c || primReg==0x6c) && (blend==0x44 || blend==0x58))) &&
                       (!textured || format==0 || format==2 || ((format==19 || format==20) && !half)) &&
                       (test>>16)==5 && (!(test&1) || ((test>>1&7)==6 && (!(test&0x3000) || (test&0x3000)==0x3000))) &&
                       (!(frame>>32) || (frame>>32)==0xff000000 ||
                        ((frame>>32)==0xffffff && !(test&1) && noDepthWrite && primReg==0x3c)) &&
                       (depthReg&~(1ull<<32))==depthState && (!textured || region) &&
                       valid(p,a) && valid(q,b) && valid(r,c) && gsCompute::parallelGeometry()){
                        unsigned last=format==20?ty/128*((tex>>14&63)/2)+tx/128:
                                      format==19?ty/64*((tex>>14&63)/2)+tx/128:
                                      ty/(format==2?64:32)*(tex>>14&63)+tx/64;
                        end=base+unsigned((tex&31)!=0)+last+1;
                        if(!textured || (end<=512 && external(base,end) && (!indexed || clut+3<=512))){
                            send=true;
                            // High bits of word 31 encode untextured, destination
                            // alpha, RGB-only failure, writes and blend equation.
                            sceneMode=4u | unsigned((frame>>32)==0xffffff) |
                                (textured?0u:2048u) | (blend==0x44?8u:blend==0x58?16u:0u) |
                                (noDepthWrite?0u:32u) | ((frame>>32)?0u:64u) |
                                ((test&1)?128u:0u) | ((test&0x3000)?256u:0u) |
                                ((test&0x4000)?512u:0u) | ((test&0x8000)?1024u:0u);
                        }
                    }
                    if(!send && palRaster::sampleWorker){
                        // Submitting a previous draw is not a reason to map
                        // it. Only CPU accesses to its dirty GS pages are.
                        drainBands(false,true);
                        if(gsCompute::pending && !privateCopy){
                            bool alias=extra || !scene || psm || (zbuf>>24&15)>1;
                            if(!alias && textured){
                                alias=!region || !(format==0 || format==19 || format==20) ||
                                    gsCompute::conflicts(base,end) ||
                                    (indexed && gsCompute::conflicts(clut,clut+3));
                            }
                            for(unsigned y=unsigned(y0)/32;!alias && y<=unsigned(y1)/32;++y){
                                unsigned lo=y*pitch+unsigned(x0)/64,hi=y*pitch+unsigned(x1)/64+1;
                                alias=gsCompute::conflicts(page+lo,page+hi) ||
                                      gsCompute::conflicts(depthBase+lo,depthBase+hi);
                            }
                            if(alias)gsCompute::resolvePages();
                        }
                        rows(y0,1,y1,true);
                        ++triangles;return;
                    }
                    // Bit 12 selects depth page 0. Keep it independent of GPU eligibility.
                    if(send)key|=8192;
                    if(key!=target){drainBands(sceneOwner==this,send && gsCompute::sampleGeometry);target=key;}
                    struct Job{int lo,hi;decltype(rows) draw;};
                    static thread_local std::vector<Job> jobs;
                    static thread_local std::array<std::vector<unsigned>,64> queues;
                    static const bool verifyBatch=std::getenv("TT_VERIFY_ROADS")!=nullptr;
                    if(!finishBands){
                        sceneBatch=send && (gsCompute::sampleGeometry || (sceneOwner==this && std::getenv("TT_GPU_CHAIN")));
                        if(sceneBatch){
                            scenePages.reset();
                            for(unsigned i=0;i<pages;++i){
                                scenePages.set(page+i);
                                scenePages.set(depthBase+i);
                            }
                        }
                        jobs.clear();
                        roads.clear();
                        memory=vram.data();
                        for(auto& queue:queues)queue.clear();
                        finishBands=[](bool overlap){
                            auto execute=[](auto& work,auto& lists,auto& roads,unsigned target,uint8_t* memory){
                            RenderTimer render(0x10000+target);
                            static const bool trace=std::getenv("TT_TRACE_BANDS")!=nullptr;
                            if(trace)std::fprintf(stderr,"bands %u %zu %zu\n",target,work.size(),roads.size());
                            // Tiny batches cost more in readback than their CPU work.
                            // The private worker can execute the same rows immediately.
                            if(gsCompute::sampleGeometry && roads.size()<480 && !gsCompute::pending){
                                for(auto& job:work)job.draw(job.lo,1,job.hi,true);
                                work.clear();return;
                            }
                            if(roads.size()>=64 && verifyBatch){
                                std::vector<uint8_t> copy(memory,memory+4194304);
                                const bool bisect=std::getenv("TT_BISECT_ROADS")!=nullptr;
                                std::vector<uint8_t> initial;
                                if(bisect)initial=copy;
                                if(gsCompute::roads(roads,target&2048?2:10,target&2048?16:target&1024?160:80,copy.data(),bool(target&4096))){
                                    for(auto& job:work)job.draw(job.lo,1,job.hi);
                                    auto pos=std::mismatch(copy.begin(),copy.end(),memory).first-copy.begin();
                                    std::fprintf(stderr,"road %zu key %u %s\n",roads.size(),target,pos<4194304?"diff":"ok");
                                    if(pos<4194304 && bisect){
                                        auto gpu=copy[pos];
                                        // Locate a divergent prefix without changing the reference output.
                                        std::vector<uint8_t> result(memory,memory+4194304);
                                        size_t lo=0,hi=roads.size();
                                        while(lo+1<hi){
                                            auto mid=(lo+hi)/2;
                                            copy=initial;
                                            if(!gsCompute::roads(std::span(roads).first(mid),target&2048?2:10,
                                                target&2048?16:target&1024?160:80,copy.data(),bool(target&4096)))break;
                                            std::memcpy(memory,initial.data(),initial.size());
                                            for(size_t i=0;i<mid;++i)work[i].draw(work[i].lo,1,work[i].hi);
                                            if(std::memcmp(copy.data(),memory,initial.size()))hi=mid;
                                            else lo=mid;
                                        }
                                        auto& t=roads[hi-1];
                                        std::fprintf(stderr,"first GPU %u tri %d,%d,%u %d,%d,%u %d,%d,%u\n",
                                            unsigned(gpu),int(t[0]),int(t[1]),t[2]&0xffffff,int(t[8]),int(t[9]),t[10]&0xffffff,
                                            int(t[16]),int(t[17]),t[18]&0xffffff);
                                        std::fprintf(stderr,"prefix %zu area %u box %u %u %u %u state %x uv %x %x at %lld values %u %u\n",
                                            hi,t[28],t[24],t[25],t[26],t[27],t[31],t[15],t[23],
                                            (long long)pos,unsigned(result[pos]),unsigned(initial[pos]));
                                        std::memcpy(memory,result.data(),result.size());
                                    }
                                    work.clear();return;
                                }
                            }
                            // A small follow-up can consume resident color/Z.
                            // Sending it costs less than reading both surfaces.
                            if((roads.size()>=64 || (gsCompute::sampleGeometry && gsCompute::pending &&
                                gsCompute::parallelGeometry() && !roads.empty())) &&
                               (gsCompute::sampleGeometry || roads.size()==work.size()) &&
                               gsCompute::roads(roads,target&2048?2:10,target&2048?16:target&1024?160:80,memory,bool(target&4096))){
                                work.clear();return;
                            }
                            // A large private batch only stores compact GS commands.
                            // Retry the isolated sample on CPU if submission failed.
                            if(gsCompute::sampleGeometry && work.size()!=roads.size())throw gsCompute::RetrySample{};
                            // Each 8-line strip owns its pixels for the full batch.
                            // The pool pops from the end. Start long strips first.
                            if(gsCompute::sampleGeometry){
                                gsCompute::resolvePages();
                                for(auto& job:work)job.draw(job.lo,1,job.hi,true);
                                work.clear();return;
                            }
                            std::array<int,64> bands;
                            int count=0;
                            for(int i=0;i<64;i++)if(!lists[i].empty())bands[count++]=i;
                            std::sort(bands.begin(),bands.begin()+count,[&](int a,int b){
                                return lists[a].size()<lists[b].size();
                            });
                            std::array<std::exception_ptr,64> errors{};
                            palRaster::rasterFor(bands.begin(),bands.begin()+count,[&](int n){
                                try{
                                    for(unsigned ticket:lists[n]){
                                        auto& job=work[ticket>>9];
                                        int y=ticket&511;
                                        job.draw(std::max(y,job.lo),1,std::min(y+7,job.hi),true);
                                    }
                                }catch(...){errors[n]=std::current_exception();}
                            });
                            work.clear();
                            for(auto& error:errors)if(error)std::rethrow_exception(error);
                            };
                            if(overlap && jobs.size()>=64){
                                // Swap buffers instead of copying closures or command lists.
                                static thread_local std::vector<Job> back;
                                static thread_local decltype(queues) bins;
                                static thread_local decltype(roads) commands;
                                jobs.swap(back);
                                queues.swap(bins);
                                roads.swap(commands);
                                worker->submit([execute,w=&back,b=&bins,r=&commands,t=target,m=memory]{
                                    execute(*w,*b,*r,t,m);
                                });
                            }else execute(jobs,queues,roads,target,memory);
                        };
                    }
                    if(send){
                        if(sceneBatch && textured){
                            for(unsigned i=base;i<end;++i)scenePages.set(i);
                            if(indexed)for(unsigned i=clut;i<clut+3;++i)scenePages.set(i);
                        }
                        gsCompute::Road t{};
                        auto put=[&](int i,Point pt,Vertex v){
                            t[i]=unsigned(pt.x);t[i+1]=unsigned(pt.y);t[i+2]=unsigned(v.xy>>32);
                            t[i+3]=unsigned(v.rgba);t[i+4]=unsigned(v.st);t[i+5]=unsigned(v.st>>32);
                            t[i+6]=unsigned(v.rgba>>32);
                        };
                        put(0,p,a);put(8,q,b);put(16,r,c);
                        t[7]=(unsigned(fogReg)&0xffffff)|((test>>4&255)<<24);
                        if(modeU==2)t[15]=0x80000000u|(umax<<10)|umin;
                        if(modeV==2)t[23]=0x80000000u|(vmax<<10)|vmin;
                        t[24]=x0;t[25]=x1;t[26]=y0;t[27]=y1;t[28]=unsigned(area);
                        t[29]=unsigned(tex);t[30]=unsigned(tex>>32);
                        t[31]=unsigned(tex>>37&16383)|unsigned(tex>>56&15)<<16;
                        // Bits 20..21 encode the verified framebuffer/depth state.
                        t[31]|=(solid?1u:alpha?2u:red?3u:0u)<<20;
                        if(sceneMode){
                            t[31]=(t[31]&0xfffff)|(sceneMode<<20);
                            if(format==2)t[30]=(t[30]&255)|unsigned(texaReg&255)<<8|
                                unsigned(texaReg>>32&255)<<16|unsigned(texaReg&0x8000)<<9;
                        }
                        if((tex2Reg>>20&63)==19 && (tex2Reg>>61) && !(tex>>61) &&
                            ((tex2Reg^tex)&(0x7ffffull<<37))==0)t[31]|=0x8000;
                        roads.push_back(t);
                    }
                    if(!gsCompute::sampleGeometry)for(int y=y0&~7;y<=y1;y+=8)
                        queues[y/8].push_back((unsigned(jobs.size())<<9)|y);
                    if(!gsCompute::sampleGeometry || verifyBatch || roads.size()<480)
                        jobs.push_back({y0,y1,rows});
                    ++triangles;
                    return;
                }
            }
        }
        drainBands(false,privateCopy);
        RenderTimer render(unsigned(primReg)|(format<<10));
        if(palRaster::sampleWorker && palHD::selectorSample && bike && independent){
            // These private samples already run on different cores. The
            // page check permits four-wide depth and texture operations.
            rows(y0,1,y1,true);
            ++triangles;return;
        }
        if(!serial && independent
           && (x1-x0+1)*(y1-y0+1)>=8192 && y1-y0>=16){
            std::array<int,12> lanes;
            std::iota(lanes.begin(),lanes.end(),0);
            std::array<std::exception_ptr,12> errors{};
            palRaster::rasterFor(lanes.begin(),lanes.end(),[&](int lane){
                try{rows(y0+lane,int(lanes.size()),y1);}
                catch(...){errors[lane]=std::current_exception();}
            });
            for(auto& error:errors)if(error)std::rethrow_exception(error);
        }else rows(y0,1,y1);
        ++triangles;
    }


void GraphicsBus::hdSprite(unsigned page,int left,int top,int right,int bottom){
    if(!palHD::enabled || gs[0]!=0x11e || uv0 || gs[3]!=0x1c002800 ||
        left!=-8 || right-left!=10240 || bottom-top!=3584 || (top!=244 && top!=252))return;
    auto tex=gs[6];
    uint32_t palette[16]{};
    for(unsigned i=0;i<16;++i){
        unsigned index=i+16*(tex>>56&15);
        auto address=byte32(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&224)>>4));
        for(unsigned k=0;k<3;++k)
            palette[i]|=std::min(255u,unsigned(vram.at(address+k)*(gs[1]>>(8*k)&255)/128))<<(16-8*k);
    }
    static std::vector<uint32_t> source(640*512),output(1920*1080);
    for(unsigned y=0;y<448;++y)for(unsigned x=0;x<640;++x){
        auto n=nibble4(tex&16383,tex>>14&63,x,y);
        source[(y+32)*640+x]=palette[(vram.at(n/2)>>(4*(n&1)))&15];
    }
    palHD::render(source.data(),output.data(),false);
    palHD::videoBase[page]=nullptr;
    auto& dst=palHD::pages[page];dst.resize(1440*1080);
    for(int y=0;y<1080;++y)std::copy_n(output.data()+y*1920+240,1440,dst.data()+y*1440);
    palHD::owner=this;palHD::frameId[page]=flips;
}
void GraphicsBus::kickPairs(unsigned src,unsigned pairs){
    unsigned next=src;
    bool last;
    do{
        auto& tag=vuData.at(vifTop+next);
        unsigned n=tag[1]>>28,fmt=tag[1]>>26&3;
        check(fmt<2);
        unsigned count=(tag[0]&32767)*(n?n:16);
        last=tag[0]&32768;
        next+=1+(fmt?(count+1)/2:count);
        check(next<=src+2*pairs && vifTop+next<=vuData.size());
    }while(!last);
    submitVifGif(*this,Bytes(reinterpret_cast<const uint8_t*>(&vuData.at(vifTop+src)),16*(next-src)));
}

void GraphicsBus::run7d4(){
    auto q=[&](unsigned i)->Quad&{return vuData.at(vifTop+i);};
    // XTOP, ILWR, MFIR and MR32 alternate the two XGKICK bases.
    unsigned src=q(0)[1]&65535, dst=242, pairs=q(0)[2]&65535;
    check(pairs && src>=6 && src+2*pairs<=dst && vifTop+dst+2*pairs<=vuData.size());
    for(unsigned i=0;i<2*pairs;++i)q(dst+i)=q(src+i);
    if(q(0)[3]&65535)std::swap(src,dst);
    Quad values{},steps{},offsets=q(1);
    for(unsigned k=0;k<4;++k){
        values[k]=q(k+2)[0];
        steps[k]=q(k+2)[1];
        offsets[k]&=65535;
        check(offsets[k]<2*pairs);
    }
    // 7f2..7f5 SQ.x reads the old lane in parallel with ADDy.x.
    for(unsigned n=(q(2)[2]&65535)+1;n;--n){
        for(unsigned k=0;k<4;++k){
            q(src+offsets[k])[0]=values[k];
            values[k]=std::bit_cast<uint32_t>(std::bit_cast<float>(values[k])+std::bit_cast<float>(steps[k]));
        }
        kickPairs(src,pairs);
        std::swap(src,dst);
    }
}

void GraphicsBus::run7aa(){
    auto q=[&](unsigned i)->Quad&{return vuData.at(vifTop+i);};
    auto word=[&](unsigned i,unsigned k){return q(i)[k]&65535u;};
    // 7aa..7b9: LQI pairs, mirrored to the second XGKICK buffer.
    unsigned src=word(0,1),dst=242,pairs=word(0,2);
    check(pairs && src+2*pairs<=dst && vifTop+dst+2*pairs<=vuData.size());
    for(unsigned i=0;i<2*pairs;++i)q(dst+i)=q(src+i);
    if(word(0,3))std::swap(src,dst);
    auto f=[](uint32_t x){return std::bit_cast<float>(x);};
    auto bits=[](float x){return std::bit_cast<uint32_t>(x);};
    float base=f(q(2)[0]),step=f(q(4)[2]),delta=f(q(4)[3]);
    float end=f(q(5)[2]),increment=f(q(5)[3]);
    // IBNE reads the counters before the delay-slot decrements.
    for(unsigned row=0;row<=word(3,3);++row){
        float u=step,v=end;
        for(unsigned col=0;col<=word(3,2);++col){
            q(src+word(1,0))[0]=bits(base);
            unsigned p=src+word(1,1);
            for(unsigned i=0;i<8;++i,p+=3){
                q(p+1)[2]=bits(u);q(p+2)[2]=bits(v);
                u+=delta;v+=increment;
            }
            kickPairs(src,pairs);
            std::swap(src,dst);
            base+=f(q(2)[1]);
        }
        base+=f(q(2)[2]);
        step*=16;delta*=16;end*=16;increment*=16;
    }
}

void GraphicsBus::upload(Bytes data){
        unsigned base=(gs[0x50]>>32)&16383,w=gs[0x52]&4095,h=(gs[0x52]>>32)&4095;
        unsigned stride=gs[0x50]>>48&63,fmt=gs[0x50]>>56&63;
        unsigned dx=(gs[0x51]>>32)&2047,dy=(gs[0x51]>>48)&2047;
        // CORE uploads single-page CLUTs with DBW zero. The row pitch is
        // unused until the transfer crosses a page boundary.
        if(!stride && fmt<=1 && dx+w<=64 && dy+h<=32)stride=1;
        // A texture upload can proceed before queued draws only when it
        // cannot touch any sampled texel, palette, colour or depth page.
        bool independent=sceneBatch && (!worker || !worker->pending) && (sceneOwner==this || gsCompute::sampleGeometry) && w && h && fmt<=1 && stride;
        if(independent){
            unsigned last=(base+31)/32+((dy+h-1)/32)*stride+(dx+w-1)/64;
            if(last>=512)independent=false;
            else for(unsigned p=base/32;p<=last;++p)if(scenePages.test(p)){independent=false;break;}
        }
        if(gsCompute::sampleGeometry && fmt<=1 && w && h && stride){
            // A transfer can replace a texture for the next draw. Finish
            // recording prior draws first, then wait only on target aliases.
            if(!independent)drainBands(false,true);
            unsigned last=(base+31)/32+((dy+h-1)/32)*stride+(dx+w-1)/64;
            if(last>=512 || gsCompute::conflicts(base/32,last+1))gsCompute::resolvePages();
        }else if(!independent)drainBands();
        traceDraw(*this,data.size(),2,data);
        GsTiming timer(flips,1);
        check(stride && w && dx+w<=stride*64 && h && dy+h<=2048 && !gs[0x53]);
        check(!(gs[0x51]&~0x07ff07ff00000000ull) && (fmt<=1 || !(dx|dy)));
        if(fmt==1){
            // PSMCT24 packs RGB on the wire and preserves the high byte in VRAM.
            check(data.size()==((3u*w*h+15u)&~15u));
            for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)
                std::memcpy(&vram[byte32(base,stride,dx+x,dy+y)],data.data()+3*(y*w+x),3);
            ++images;imageBytes+=data.size();return;
        }
        if(fmt==20){
            check((!(stride&1) || h<=128) && data.size()==((w*h+31u)/32u)*16u);
            // Rows y and y+2 are the low and high nibbles of the same
            // byte after exchanging X bit 2. Write each byte only once.
            unsigned y=0;
            if(!(w&7) && !(stride&1)){
                for(;y+4<=h;y+=4)for(unsigned r=0;r<2;++r){
                    auto low=data.data()+((y+r)*w)/2;
                    auto high=low+w;
                    for(unsigned x=0;x<w;x+=8){
                        unsigned offset=sample4(base,stride,x,y+r)/2;
                        // The low and high rows differ by bit 6 in nibble
                        // space. The partner texel is four columns away.
                        for(unsigned k=0;k<8;++k){
                            unsigned j=k^4;
                            auto a=(low[(x+k)/2]>>((k&1)*4))&15;
                            auto b=(high[(x+j)/2]>>((j&1)*4))&15;
                            vram.at(offset^((k&1)*4+(k&6)*8))=uint8_t(a|(b<<4));
                        }
                    }
                }
            }
            for(unsigned i=y*w;i<w*h;++i){
                unsigned p=nibble4(base,stride,i%w,i/w),shift=(p&1)*4;
                auto& dest=vram.at(p/2);
                dest=(dest&~(15u<<shift))|(((data[i/2]>>((i&1)*4))&15)<<shift);
            }
            ++images;imageBytes+=data.size();return;
        }
        if(fmt==2){
            check(data.size()==((2u*w*h+15u)&~15u));
            for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)
                std::memcpy(&vram[byte16(base,stride,x,y)],data.data()+2*(y*w+x),2);
            ++images;imageBytes+=data.size();return;
        }
        if(fmt==19){
            // GIF IMAGE payloads end on a 16-byte boundary.
            if(((stride&1) && h>64) || data.size()!=((w*h+15u)&~15u))throw std::runtime_error("PSMT8 stride "+std::to_string(stride)+" size "+std::to_string(w)+"x"+std::to_string(h)+" bytes "+std::to_string(data.size()));
            for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)vram.at(byte8(base,stride,x,y))=data[y*w+x];
            ++images;imageBytes+=data.size();return;
        }
        if(fmt || data.size()!=((4u*w*h+15u)&~15u))throw std::runtime_error("GS upload format "+std::to_string(fmt)+
            " size "+std::to_string(w)+"x"+std::to_string(h)+" bytes "+std::to_string(data.size()));
        for(unsigned y=0;y<h;y++){
            unsigned x=0;
            if(!(dx&7))for(;x+8<=w;x+=8){
                auto dst=vram.data()+byte32(base,stride,x+dx,y+dy);
                auto src=data.data()+4*(y*w+x);
                for(unsigned i=0;i<4;i++)std::memcpy(dst+16*i,src+8*i,8);
            }
            for(;x<w;x++)std::memcpy(&vram[byte32(base,stride,x+dx,y+dy)],data.data()+4*(y*w+x),4);
        }
        ++images;imageBytes+=data.size();
    }

void GraphicsBus::vif(unsigned ch,Bytes b){
        static const bool threaded=std::getenv("TT_NATIVE_FAST") && !std::getenv("TT_SYNC_GS") &&
            (std::getenv("TT_PRESENT") || std::getenv("TT_PAD_SEQUENCE") || std::getenv("TT_FIFO_REPLAY")) &&
            !std::getenv("TT_GPU") && !std::getenv("TT_DRAW_THREAD") && !std::getenv("TT_GPU_CHAIN") &&
            !std::getenv("TT_RECORD_FRAME") && !std::getenv("TT_RECORD_RANGES") &&
            !std::getenv("TT_TRACE_DOWNLOAD") && !std::getenv("TT_REPLAY_FLIP") && !DrawProfile::enabled;
        if(ch==1 && !fifo && poolOwner && threaded && flips>=200 && !palHD::enabled){
            fifo=new PalGsFifo(*this);
            std::fprintf(stderr,"PAL GS FIFO active at flip %u\n",flips);
        }
        struct Publish {
            ~Publish(){if(fifo)fifo->publish();}
        } publish;
        auto gif=[this](Bytes packet){submitVifGif(*this,packet);};
        if(ch==1)recordFrame(1,b);
        GsTiming timer(flips,2);
        // Flush deferred raster jobs before the inclusive VIF timer stops.
        PacketBands packetBands(*this,ch==1 && !DrawProfile::enabled);
        check(ch<2);
        check(ch!=1 || !vif1IRQ);
        std::span<uint8_t> mem=ch?std::span<uint8_t>(vu1):std::span<uint8_t>(vu0);
        auto& itop=vifItop;
        if(!ch && !b.empty() && std::getenv("TT_VU_TRACE")){
            std::ofstream out("vif0-packet.bin",std::ios::binary);
            out.write(reinterpret_cast<const char*>(b.data()),b.size());
        }
        // The I bit belongs to the command, not the opcode. Finish its
        // payload and side effects before publishing the interrupt. A
        // rejected command must not expose an IRQ or a partial resume tail.
        uint32_t interrupt=0;
        while(!b.empty() && !interrupt){
            auto cmd=take<uint32_t>(b);
            if(cmd>>31)interrupt=cmd;
            unsigned op=(cmd>>24)&127,imm=cmd&65535,num=(cmd>>16)&255;
            if(op==0x4a){
                size_t len=(num?num:256)*8,off=imm*8;
                check(off+len<=mem.size() && len<=b.size());
                std::memcpy(mem.data()+off,b.data(),len);
                uploaded[ch]+=len;b=b.subspan(len);
                continue;
            }
            if(!ch){
                if(op==1)vif0Cycle=imm;
                else if(op==0x20)vif0Mask=take<uint32_t>(b);
                else if(op>=0x60 && op<0x80){
                    unsigned width=1+((op>>2)&3),size=4>>(op&3);
                    unsigned cl=vif0Cycle&255,wl=vif0Cycle>>8&255;
                    if(!wl)wl=256;
                    if(!num)num=256;
                    check((size || width==4) && cl>=wl);
                    unsigned bytes=(size?width*size:2)*num;
                    check(b.size()>=((bytes+3)&~3u));
                    for(unsigned i=0;i<num;++i){
                        unsigned index=((imm&255)+i/wl*cl+i%wl)&255;
                        uint32_t src[4]{};
                        if(!size){
                            // V4-5 expands the three 5-bit skin weights into
                            // multiples of eight before VU0 applies 1/128.
                            uint16_t packed;
                            std::memcpy(&packed,b.data()+2*i,2);
                            for(unsigned k=0;k<3;++k)src[k]=((packed>>(5*k))&31)<<3;
                            src[3]=(packed>>15)<<7;
                        }else for(unsigned k=0;k<width;++k){
                            std::memcpy(&src[k],b.data()+(i*width+k)*size,size);
                            if(!(imm&0x4000) && size<4)src[k]=size==1?int8_t(src[k]):int16_t(src[k]);
                        }
                        for(unsigned k=0;k<4;++k){
                            unsigned mask=op&16?(vif0Mask>>(8*std::min(i%wl,3u)+2*k))&3:0;
                            check(!mask || mask==3);
                            if(!mask)std::memcpy(vu0Data.data()+16*index+4*k,&src[k%width],4);
                        }
                    }
                    b=b.subspan((bytes+3)&~3u);
                }else if(op!=0 && op!=0x10 && op!=0x11 && op!=0x13)
                    throw std::runtime_error("VIF0 op "+std::to_string(cmd));
                continue;
            }
            if(op==0x20){vifMask=take<uint32_t>(b);continue;}
            if(ch==1){
                if(op==6){ // MSKPATH3 affects GIF DMA only.
                    path3Masked=(imm&0x8000)!=0;
                    if(!path3Masked){
                        for(auto& packet:deferredPath3)gif(packet);
                        deferredPath3.clear();
                    }
                    continue;
                }
                // FLUSHA waits for VU1 and all GIF paths. Kicks and transfers
                // run synchronously here. An unfinished IMAGE cannot retire.
                if(op==0x13){check(!pending);continue;}
                if(op==1){vifCycle=imm;continue;}
                if(op==2){vifOffset=imm&1023;vifTop=vifBase;secondBuffer=false;continue;}
                if(op==3){vifBase=imm&1023;continue;}
                if(op==4){itop=imm&1023;continue;}
                if(op==5){vifMode=imm&3;continue;}
                if(op==0x30){vifRow=take<Quad>(b);continue;}
                if(op>=0x60 && op<0x80){unpack(op,imm,num?num:256,b);continue;}
                if(op==0x14 || op==0x15){
                    // MSCALF waits for PATH1/2, whose kicks run synchronously.
                    if(op==0x15)check(!pending);
                    auto tracePacket=[&]{
                        if(std::getenv("TT_VU_TRACE") || std::getenv("TT_TIMINGS")){
                            std::ofstream out("vu-packet.log");
                            if(imm==0x7aa || imm==0x7d4){
                                const std::string prefix=imm==0x7aa?"vu1-7aa":"vu1-7d4";
                                std::ofstream code(prefix+".bin",std::ios::binary);
                                code.write(reinterpret_cast<const char*>(vu1.data()),vu1.size());
                                std::ofstream data(prefix+"-data.bin",std::ios::binary);
                                data.write(reinterpret_cast<const char*>(vuData.data()),sizeof(vuData));
                                if(imm==0x7d4){
                                    std::ofstream state(prefix+"-gs.bin",std::ios::binary);
                                    state.write(reinterpret_cast<const char*>(gs),sizeof(gs));
                                }
                            }
                            out<<std::hex<<imm<<" "<<itop<<" "<<vifTop<<"\n";
                            for(unsigned i=0;i<241 && vifTop+i<vuData.size();++i){
                                out<<std::dec<<i<<std::hex;
                                for(auto word:vuData[vifTop+i])out<<" "<<word;
                                out<<"\n";
                            }
                        }
                    };
                    try{
                    if(imm==0x7aa){
                        if(std::getenv("TT_CAPTURE_VU1")){
                            std::ofstream state("vu1-7aa-gs.bin",std::ios::binary);
                            state.write(reinterpret_cast<const char*>(gs),sizeof(gs));
                        }
                        run7aa();
                    }else if(imm==0x7d4){
                        run7d4();
                    }else if(imm==0x361){
                        for(unsigned i=0;i<8;++i)vuTransform[i]=vuData.at(vifTop+193+i);
                        vuTransformReady=true;
                        if(fifo)fifo->wait();
                        try{runStrip(vifTop);}
                        catch(...){
                            if(std::getenv("TT_TRACE_LICENSE")){
                                std::ofstream out("license-vu361.bin",std::ios::binary);
                                out.write(reinterpret_cast<const char*>(vuData.data()),sizeof vuData);
                                out.write(reinterpret_cast<const char*>(vu1.data()),vu1.size());
                                std::cerr<<"Strip failure top "<<vifTop<<" itop "<<itop<<" flip "<<flips<<"\n";
                            }
                            throw;
                        }
                    }
                    else if(imm>=0x361 && imm<=0x3d5 && (imm-0x361)%5<=1){
                        // Pre-39d entries use already transformed material data.
                        unsigned program=imm<0x39d?0:itop;
                        unsigned prep=0;
                        // XITOP 10h branches to 302h then returns through 16h.
                        // Positions are signed integers, ST is signed 12-bit
                        // fixed point and the packed vertex colour is retained.
                        // 12h/14h call the same 332h/347h morph routines as
                        // 1fh/21h, then return to 16h without the lighting pass.
                        if(program==0x10 || program==0x12 || program==0x14){
                            prep=0x16-program;program=0;
                        }
                        for(unsigned base:{0x23u,0x52u,0x83u,0xb6u,0xf1u,0x12cu,0x169u,0x195u,0x1d4u,0x215u,0x259u,0x2a1u,0x2c1u}){
                            if(program && itop<base && base-itop<=10 && !((base-itop)&1)){
                                prep=base-itop;program=base;break;
                            }
                        }
                        unsigned squares=program==0x23?2:program==0x52?3:program==0x83?4:0;
                        const unsigned specSquares=program==0xb6?2:program==0xf1?3:program==0x12c?4:0;
                        if(program && !squares && !specSquares && program!=0x169 && program!=0x195 && program!=0x1d4 && program!=0x215 && program!=0x259 && program!=0x2a1 && program!=0x2c1 && program!=0x2df)
                            throw std::runtime_error("VU1 material "+std::to_string(itop));
                        // CourseRoot: XITOP selects the planar ST generator.
                        // 2c1 writes XY at +64 and FTOI0 colour at +128.
                        auto q=[&](unsigned i)->Quad&{return vuData.at(vifTop+i);};
                        // BAL 0 loads VF28..31,25,26,24,23. Entry at XTOP
                        // reuses those registers across VIF buffer swaps.
                        unsigned entry=(imm-0x361)%10;
                        if(entry==0 || entry==5){
                            for(unsigned i=0;i<8;++i)vuTransform[i]=q(193+i);
                            vuTransformReady=true;
                        }
                        check(vuTransformReady);
                        auto f=[&](unsigned i,unsigned k){
                            auto bits=(i>=193 && i<=200?vuTransform[i-193]:q(i))[k];
                            // VU uses the top exponent for finite values.
                            if((bits&0x7fffffff)>0x7f7fffff)bits=(bits&0x80000000)|0x7f7fffff;
                            return std::bit_cast<float>(bits);
                        };
                        auto kick=[&](unsigned i){
                            auto& tag=q(i);
                            unsigned len=1+(tag[0]&32767)*(tag[1]>>28);
                            check((tag[0]&32768) && vifTop+i+len<=vuData.size());
                            gif(Bytes(reinterpret_cast<const uint8_t*>(&tag),16*len));
                        };
                        unsigned count=q(192)[0]&32767;
                        check(count && count<=64 && (q(192)[2]&4095)==0x412 && q(192)[1]>>28==3);
                        Quad color{};
                        // 2df selects an opacity by index. The branch at 2e9
                        // ends the packet when the selected layer is transparent.
                        unsigned opacity=255;
                        if(program==0x2df){
                            unsigned index=q(202)[0]&65535;
                            check(index<14);
                            opacity=q(203+index)[0]&65535;
                            q(242)[0]=0;
                        }
                        if(program==0x2df && !opacity){
                            if(entry<5)kick(217);
                        }else{
                        if(program==0x2c1)for(unsigned k=0;k<4;++k)color[k]=uint32_t(int32_t(f(205,k)));
                        for(unsigned i=0;i<count;++i){
                            if(program==0x2df){
                                for(unsigned k=0;k<4;++k){
                                    auto& value=q(128+i)[k];
                                    float factor=k==3?float(opacity)*(1.f/255.f):f(201,k);
                                    value=uint32_t(int32_t(std::clamp(float(int32_t(value))*factor,-2147483648.f,255.f)));
                                }
                                continue;
                            }
                            if(prep==6 && !program){
                                for(unsigned k=0;k<3;++k)
                                    q(i)[k]=std::bit_cast<uint32_t>(float(int32_t(q(i)[k])));
                                for(unsigned k=0;k<2;++k)
                                    q(64+i)[k]=std::bit_cast<uint32_t>(float(int32_t(q(64+i)[k]))/4096.f);
                            }
                            if(prep==4 || prep==2){
                                // BAL 332/347 interpolates the two 32-vertex
                                // sets using the W component of the morph weight.
                                check(count<=32);
                                float w=f(242,3);
                                for(unsigned offset:{0u,64u,128u}){
                                    for(unsigned k=0;k<(offset==128?4u:3u);++k){
                                        auto val=[&](unsigned j){
                                            return offset==128 && prep==2?float(int32_t(q(j)[k])):f(j,k);
                                        };
                                        float v=val(i+offset)*(1.f-w)+val(i+offset+32)*w;
                                        q(i+offset)[k]=offset==128 && prep==2?uint32_t(int32_t(v)):std::bit_cast<uint32_t>(v);
                                    }
                                }
                            }
                            if(prep==8 || prep==10){
                                for(unsigned k=0;k<3;++k){
                                    auto convert=[&](unsigned j,float factor){
                                        q(j)[k]=std::bit_cast<uint32_t>(float(int32_t(q(j)[k]))*factor);
                                    };
                                    convert(i,1.f);
                                    if(prep==8)convert(64+i,1.f/4096.f);
                                    convert((prep==8?128:64)+i,std::bit_cast<float>(0x3c010204u));
                                }
                            }
                            if(!program)continue;
                            if(program==0x195 || program==0x1d4){
                                // Reflect the view vector about the normal. VRSQRT
                                // normalizes it before MAXx and repeated squaring.
                                float eye[3],normal[3],dot=0,mag=0;
                                for(unsigned k=0;k<3;++k){
                                    eye[k]=f(i,k)-f(204,k);
                                    normal[k]=f(128+i,k);
                                    dot+=eye[k]*normal[k];
                                    mag+=eye[k]*eye[k];
                                }
                                float light=0;
                                for(unsigned k=0;k<3;++k)
                                    light+=(eye[k]-2*dot*normal[k])*f(201+k,0);
                                light=mag>0?std::max(0.f,light/std::sqrt(mag)):0.f;
                                for(int j=0;j<(program==0x195?3:4);++j)light*=light;
                                for(unsigned k=0;k<3;++k)
                                    q(128+i)[k]=uint32_t(int32_t(std::clamp(double(light)*f(205,k),-2147483648.,2147483647.)));
                                q(128+i)[3]=128;
                                continue;
                            }
                            if(program==0x259){
                                // 259..296: ERLENG of the view vector, then
                                // FMAND selects one of four azimuth sectors.
                                float eye[3],dir[3]{},dot=0,mag=0;
                                for(unsigned j=0;j<3;++j){
                                    eye[j]=f(i,j)-f(204,j);
                                    dot+=eye[j]*f(64+i,j);
                                    mag+=eye[j]*eye[j];
                                }
                                float scale=mag>0?1.f/std::sqrt(mag):0.f;
                                for(unsigned j=0;j<3;++j)for(unsigned k=0;k<3;++k)
                                    dir[k]+=(eye[j]-2*dot*f(64+i,j))*f(201+j,k);
                                float x=dir[0],y=dir[1]*scale,z=dir[2];
                                bool a=x<z,b=x<-z;
                                float angle=a==b?(a?0.f:4.f)+(x?z/x:0.f)
                                                 :(a?6.f:2.f)-(z?x/z:0.f);
                                q(64+i)[0]=std::bit_cast<uint32_t>(f(202,3)+angle*f(201,3));
                                q(64+i)[1]=std::bit_cast<uint32_t>(f(204,3)+(y*y*y+2*y)*f(203,3));
                                for(unsigned k=0;k<4;++k){
                                    float gain=f(205,k)+std::min(dot*scale,0.f)*f(206,k);
                                    auto& value=q(128+i)[k];
                                    value=uint32_t(int32_t(std::clamp(double(int32_t(value))*gain,-2147483648.,2147483647.)));
                                }
                                continue;
                            }
                            if(program==0x215){
                                // Sphere map from eye-relative position and normal.
                                float eye[3],dot=0,mag=0;
                                for(unsigned k=0;k<3;++k){
                                    eye[k]=f(i,k)-f(204,k);
                                    dot+=eye[k]*f(64+i,k);
                                    mag+=eye[k]*eye[k];
                                }
                                float dir[3]{},len=0;
                                for(unsigned k=0;k<3;++k){
                                    for(unsigned j=0;j<3;++j)dir[k]+=(eye[j]-2*dot*f(64+i,j))*f(201+j,k);
                                    if(k==2)dir[k]+=std::sqrt(mag);
                                    len+=dir[k]*dir[k];
                                }
                                float scale=len>0?0.5f/std::sqrt(len):0.f;
                                q(64+i)[0]=std::bit_cast<uint32_t>(0.5f+dir[0]*scale);
                                q(64+i)[1]=std::bit_cast<uint32_t>(0.5f-dir[1]*scale);
                                for(unsigned k=0;k<4;++k){
                                    auto& value=q(128+i)[k];
                                    value=uint32_t(int32_t((f(205,k)+f(206,k)*float(int32_t(value)))*f(205,k)));
                                }
                                continue;
                            }
                            if(prep==6){
                                // BAL 302 before 2a1: ITOF0.xyz, ITOF12.xy.
                                for(unsigned k=0;k<3;++k)
                                    q(i)[k]=std::bit_cast<uint32_t>(float(int32_t(q(i)[k])));
                                for(unsigned k=0;k<2;++k)
                                    q(64+i)[k]=std::bit_cast<uint32_t>(float(int32_t(q(64+i)[k]))/4096.f);
                            }
                            if(specSquares){
                                // XITOP B6/F1/12C: VF7..9 and VF15..17 are
                                // separate diffuse and specular normal matrices.
                                // VF10 + VF11..14*diffuse + VF18..21*specular.
                                float diffuse[4]{},specular[4]{};
                                for(unsigned k=0;k<4;++k){
                                    for(unsigned j=0;j<3;++j){
                                        const float normal=f(128+i,j);
                                        diffuse[k]+=f(201+j,k)*normal;
                                        specular[k]+=f(209+j,k)*normal;
                                    }
                                    diffuse[k]=std::max(0.f,diffuse[k]);
                                    specular[k]=std::max(0.f,specular[k]);
                                    for(unsigned j=0;j<specSquares;++j)specular[k]*=specular[k];
                                }
                                for(unsigned k=0;k<4;++k){
                                    float v=f(204,k);
                                    for(unsigned j=0;j<4;++j)v+=f(205+j,k)*diffuse[j];
                                    for(unsigned j=0;j<4;++j)v+=f(212+j,k)*specular[j];
                                    q(128+i)[k]=uint32_t(int32_t(std::min(std::max(0.f,v),f(216,k))));
                                }
                                continue;
                            }
                            if(program==0x169 || squares){
                                // VU1 169: normal matrix, MAXx, colour matrix,
                                // MINI against the material ceiling and FTOI0.
                                float light[4]{};
                                for(unsigned k=0;k<4;++k){
                                    for(unsigned j=0;j<3;++j)light[k]+=f(201+j,k)*f(128+i,j);
                                    light[k]=std::max(0.f,light[k]);
                                    if(k>=2)for(unsigned j=0;j<squares;++j)light[k]*=light[k];
                                }
                                for(unsigned k=0;k<4;++k){
                                    float v=f(204,k);
                                    for(unsigned j=0;j<4;++j)v+=light[j]*f(205+j,k);
                                    q(128+i)[k]=uint32_t(int32_t(std::clamp(v,squares?0.f:-2147483648.f,f(209,k))));
                                }
                                continue;
                            }
                            if(itop==0x2a1 || itop==0x29b){
                                // ITOF0, colour scale/bias, saturate, FTOI0.
                                for(unsigned k=0;k<4;++k){
                                    auto& value=q(128+i)[k];
                                    float v=f(203,k)+float(int32_t(value))*f(201,k);
                                    value=uint32_t(std::min(std::max(0.f,v),f(202,k)));
                                }
                                continue;
                            }
                            q(128+i)=color;
                            for(unsigned k=0;k<2;++k){
                                float st=f(204,k);
                                for(unsigned j=0;j<3;++j)st+=f(201+j,k)*f(i,j);
                                q(64+i)[k]=std::bit_cast<uint32_t>(st);
                            }
                        }
                        // 460 transforms the strip groups and emits STQ/RGBA/XYZF.
                        static const bool watchGeometry=std::getenv("TT_WATCH_GEOMETRY")!=nullptr;
                        if(watchGeometry){
                            static std::ofstream mat("build/matrices.log");
                            mat<<triangles<<" "<<std::hex<<imm<<std::dec<<" "<<count;
                            for(unsigned i=193;i<=200;++i)for(unsigned j=0;j<4;++j)mat<<" "<<f(i,j);
                            mat<<" "<<itop;
                            for(unsigned i=0;i<4;i++)mat<<" "<<f(i,0)<<" "<<f(i,1)<<" "<<f(i,2);
                            mat<<"\n";
                        }
                        q(241)=q(192);
                        // 481/4b8/5fc: CLIP first tests the three original vertices,
                        // then VF23 scales them to the guard band for clipping.
                        struct ClipPoint { double p[4],uv[2],rgba[4]; };
                        ClipPoint history[3];
                        // 4f5 tests the Z sign/zero MAC bits (VI07 = 0x22).
                        // VF17 = v0-v1 and VF16 = v2-v1, so their cross
                        // product has the opposite sign to the signed area.
                        // 55b exchanges the cross-product operands. Both
                        // alternate the edge order within each strip.
                        const unsigned mode=(imm-0x361)%30;
                        auto culled=[mode](unsigned i,const Quad& a,const Quad& b,const Quad& c){
                            if(mode<10)return false;
                            auto delta=[](unsigned x,unsigned y){return double(int32_t(x))-int32_t(y);};
                            double area=delta(b[0],a[0])*delta(c[1],a[1])-delta(b[1],a[1])*delta(c[0],a[0]);
                            return ((mode>=20)^(i&1))?area<=0:area>=0;
                        };
                        std::vector<Quad> expanded;
                        unsigned copied=0;
                        auto emitClipped=[&](unsigned i,unsigned first){
                            std::array<ClipPoint,12> poly,tmp;
                            for(unsigned j=0;j<3;++j)poly[j]=history[(i-2+j)%3];
                            unsigned size=3;
                            for(unsigned plane=0;plane<6 && size;++plane){
                                unsigned axis=plane/2;
                                auto dist=[&](const ClipPoint& a){
                                    return a.p[3]*f(200,3)+(plane&1?1.:-1.)*a.p[axis]*f(200,axis);
                                };
                                unsigned out=0;
                                for(unsigned j=0;j<size;++j){
                                    auto& a=poly[(j+size-1)%size];auto& b=poly[j];
                                    double da=dist(a),db=dist(b);
                                    if((da<0)!=(db<0)){
                                        double t=da/(da-db);
                                        auto& v=tmp.at(out++);
                                        for(unsigned k=0;k<4;++k){
                                            v.p[k]=std::lerp(a.p[k],b.p[k],t);
                                            v.rgba[k]=std::lerp(a.rgba[k],b.rgba[k],t);
                                            if(k<2)v.uv[k]=std::lerp(a.uv[k],b.uv[k],t);
                                        }
                                    }
                                    if(db>=0)tmp.at(out++)=b;
                                }
                                std::copy_n(tmp.begin(),out,poly.begin());size=out;
                            }
                            if(size<3)return;
                            struct Output { Quad st,color,xyz; };
                            Output vertices[12];
                            for(unsigned j=0;j<size;++j){
                                auto& a=poly[j];auto& v=vertices[j];
                                if(a.p[3]<=0)return;
                                for(unsigned k=0;k<4;++k){
                                    double pos=f(198,k)+std::min(a.p[k],double(f(199,k)))/a.p[3]*f(197,k);
                                    v.xyz[k]=uint32_t(int32_t(std::clamp(pos*16,-2147483648.,2147483647.)));
                                    v.st[k]=std::bit_cast<uint32_t>(float((k<2?a.uv[k]:1.)/a.p[3]));
                                    v.color[k]=uint32_t(int32_t(a.rgba[k]));
                                }
                                v.xyz[3]&=0xff0;
                            }
                            for(unsigned j=2;j<size;++j){
                                auto& a=vertices[0].xyz;auto& b=vertices[j-1].xyz;auto& c=vertices[j].xyz;
                                if(culled(i-first,a,b,c))continue;
                                if(expanded.empty())expanded.push_back(q(241));
                                while(copied<3*i)expanded.push_back(q(242+copied++));
                                for(unsigned index:{0u,j-1,j}){
                                    auto v=vertices[index];
                                    if(index!=j)v.xyz[3]|=0x8000;
                                    expanded.insert(expanded.end(),{v.st,v.color,v.xyz});
                                }
                            }
                            if(!expanded.empty() && copied==3*i){
                                // Restore strip history with ADC before the next original vertex.
                                for(unsigned k=0;k<3;++k)expanded.push_back(q(242+3*(i-1)+k));
                                expanded.back()[3]|=0x8000;
                            }
                        };
                        // VF28..31,25,26,24,23 stay fixed until the next MSCAL.
                        // Decode the VU exponent once per lane per strip packet.
                        // Keep the original accumulation order and the float
                        // rounding of MINI before the perspective divide.
                        double matrix[8][4];
                        for(unsigned row=0;row<8;++row)
                            for(unsigned k=0;k<4;++k)matrix[row][k]=f(193+row,k);
                        const bool perspective=matrix[0][3]!=0 || matrix[1][3]!=0 || matrix[2][3]!=0;
                        unsigned groups=q(64)[3]&65535,first=0;
                        check(groups && groups<=count);
                        for(unsigned g=0;g<groups;++g){
                            unsigned n=2+(q(65+g)[3]&65535)/3;
                            check(n>=3 && first+n<=count);
                            unsigned older=0,previous=0;
                            for(unsigned i=first;i<first+n;++i){
                                auto& h=history[i%3];
                                const auto x=_mm_set1_pd(f(i,0)),y=_mm_set1_pd(f(i,1)),z=_mm_set1_pd(f(i,2));
                                for(unsigned k=0;k<4;k+=2){
                                    auto v=_mm_loadu_pd(matrix[3]+k);
                                    v=_mm_add_pd(v,_mm_mul_pd(_mm_loadu_pd(matrix[0]+k),x));
                                    v=_mm_add_pd(v,_mm_mul_pd(_mm_loadu_pd(matrix[1]+k),y));
                                    v=_mm_add_pd(v,_mm_mul_pd(_mm_loadu_pd(matrix[2]+k),z));
                                    _mm_storeu_pd(h.p+k,v);
                                }
                                float clip[4];
                                for(unsigned k=0;k<4;++k){
                                    h.rgba[k]=int32_t(q(128+i)[k]);
                                    if(k<2)h.uv[k]=f(64+i,k);
                                    clip[k]=float(std::clamp(h.p[k],-double(FLT_MAX),matrix[6][k]));
                                }
                                // DIV reads VF03.w, not the MINI result in VF06.
                                const float w=float(std::clamp(h.p[3],-double(FLT_MAX),double(FLT_MAX)));
                                check(std::isfinite(w));
                                // VU DIV saturates Q on signed zero. Keep the
                                // host value finite through the perspective divide.
                                float inv=std::fabs(w)<FLT_MIN?std::copysign(FLT_MAX,w):1.f/w;
                                Quad st{},xyz{};
                                for(unsigned k=0;k<4;++k){
                                    double v=matrix[5][k]+double(clip[k])*inv*matrix[4][k];
                                    check(std::isfinite(v));
                                    xyz[k]=uint32_t(int32_t(std::clamp(double(v)*16,-2147483648.,2147483647.)));
                                    double uv=(k<2?h.uv[k]:1.)*inv;
                                    st[k]=std::bit_cast<uint32_t>(float(std::clamp(uv,-double(FLT_MAX),double(FLT_MAX))));
                                }
                                unsigned outside=w<=0?64u:0u;
                                const double limit=h.p[3]*matrix[7][3];
                                for(unsigned k=0;perspective && k<3;++k){
                                    double d=h.p[k]*matrix[7][k];
                                    if(d>limit)outside|=1u<<(2*k);
                                    if(d< -limit)outside|=2u<<(2*k);
                                }
                                bool suppress=i<first+2 || (older&previous&outside);
                                if(!suppress && (older|previous|outside)){
                                    emitClipped(i,first);
                                    suppress=true;
                                }
                                older=previous;
                                previous=outside;
                                if(!suppress)suppress=culled(i-first,q(244+(i-2)*3),q(244+(i-1)*3),xyz);
                                xyz[3]=(xyz[3]&0xff0)|(suppress?0x8000:0);
                                q(242+i*3)=st;q(243+i*3)=q(128+i);q(244+i*3)=xyz;
                            }
                            first+=n;
                        }
                        check(first==count);
                        if(entry<5)kick(217);
                        if(expanded.empty())kick(241);
                        else{
                            while(copied<3*count)expanded.push_back(q(242+copied++));
                            expanded[0][0]=(expanded[0][0]&~32767u)|unsigned((expanded.size()-1)/3);
                            gif(Bytes(reinterpret_cast<const uint8_t*>(expanded.data()),16*expanded.size()));
                        }
                        }
                    }else {
                        throw std::runtime_error("Unhandled MSCAL "+std::to_string(imm)+" ITOP "+std::to_string(itop));}
                    }catch(...){tracePacket();throw;}
                    secondBuffer=!secondBuffer;
                    vifTop=vifBase+(secondBuffer?vifOffset:0);continue;
                }
            }
            if(op==0 || op==0x10 || op==0x11 || op==1 || op==2 || op==3 || op==5)continue; // NOP or FLUSHE with idle VU
            if((op==0x50 || op==0x51) && ch==1){
                size_t len=(imm?imm:65536)*16;
                check(len<=b.size());gif(b.first(len));b=b.subspan(len);
            }else throw std::runtime_error("Unhandled VIF command "+std::to_string(cmd));
        }
        if(!interrupt)return;
        if(ch==0){
            vif0IRQ=interrupt;
            vif0Tail.assign(b.begin(),b.end());
        }else{
            vif1IRQ=interrupt;
            ++vif1Serial;
            vif1Tail.retain(b);
        }
    }

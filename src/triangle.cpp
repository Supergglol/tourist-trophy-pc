#include <cfloat>
#include <emmintrin.h>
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

// For 32-bit surfaces the horizontal and vertical address bits are
// disjoint inside a page. Add the page stride separately on each row.
const auto column32=[]{
    std::array<unsigned,640> result{};
    for(unsigned x=0;x<result.size();++x)result[x]=GraphicsBus::byte32(0,10,x,0);
    return result;
}();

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
void drainBands(bool overlap=false){
    if(worker)worker->wait();
    sceneBatch=false;
    if(auto finish=finishBands){finishBands=nullptr;finish(overlap && worker && !strips.end);}
    if(strips.end)strips.flush();
}
struct PacketBands {
    GraphicsBus& bus;
    PacketBands(GraphicsBus& g,bool active):bus(g){
        if((sceneBatch || worker) && (!active || sceneOwner!=&bus))drainBands();
        batching=active;
    }
    ~PacketBands() noexcept(false){
        batching=false;
        if(std::uncaught_exceptions()){finishBands=nullptr;sceneBatch=false;strips.end=0;strips.even=false;strips.fallback.clear();return;}
        bool more=sceneOwner==&bus && bus.vif1IRQ && !bus.vif1Tail.empty();
        if(more && sceneBatch)return;
        drainBands(more);
    }
};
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
    static inline const bool enabled=std::getenv("TT_TIMINGS")!=nullptr;
    static inline long long ns[3]{};
    static inline unsigned group=0;
    Clock::time_point start;
    int slot;
    GsTiming(unsigned flip,int s):slot(s){
        if(!enabled)return;
        if(group!=flip/50){
            std::ofstream("gs-times.log",std::ios::app)<<group*50<<" ms tri/upload/vif(inclusive) "
                <<ns[0]/1000000<<' '<<ns[1]/1000000<<' '<<ns[2]/1000000<<'\n';
            group=flip/50;
            ns[0]=ns[1]=ns[2]=0;
        }
        start=Clock::now();
    }
    ~GsTiming(){
        if(enabled)ns[slot]+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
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
GraphicsBus::SceneWindow::SceneWindow(GraphicsBus& bus){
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
    if(sceneBatch || worker)drainBands();
}
void GraphicsBus::vertex(uint64_t xy,bool kick){
        if((sceneBatch || worker) && (sceneOwner!=this || !batching))drainBands();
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
            if(xStart>=0x6c00 && xEnd>xStart && xEnd<=0x9400 && !(xStart&15) &&
               (xEnd-xStart==512 || xEnd-xStart==1024) && pitch==10 &&
               (off&65535)==0x6c08 && (gs[0x40]&0xffffffffffffull)==0x27f0000){
                unsigned x0=(xStart-0x6c00)/16,x1=(xEnd-0x6c00)/16;
                bool full=yStart==0x7000 && yEnd==0x9000 && (off>>32)==0x7004 &&
                          (gs[0x40]>>48)==511 && frame==0xa00f0;
                bool field=yStart==0x7800 && yEnd==0x8800 && (off>>32)>=0x7801 &&
                           (off>>32)<=0x7808 && (gs[0x40]>>48)==255;
                bool normal=gs[0x47]==0x3820c && (gs[0x4e]>>32&1);
                bool sceneTex=(tex&0x1fffffffffull)==0x668029e00ull;
                bool mapped=wrap==0x7fc009fc00aull && (a.st&16383)==x0*16 &&
                    (d.st&16383)==x1*16 && (d.st>>16&16383)==(a.st>>16&16383)+8192;
                unsigned v0=a.st>>16&16383;
                bool alphaZ=prim==0x15e && frame==0xffffffff000a00f0ull &&
                    yStart==0x7000 && yEnd==0x9000 && off>>32==0x7004 && gs[0x40]>>48==511 &&
                    gs[0x47]==0x3800f && gs[0x4e]==0x1000050 && sceneTex && mapped && !v0 &&
                    uint32_t(gs[1])==0x80808080;
                bool shadePass=full && normal && prim==0x4e && gs[0x42]==0x7f000000a9ull &&
                    uint32_t(gs[1])==0x80000000;
                bool lightPass=full && normal && prim==0x15e && gs[0x42]==0x58 &&
                    (tex&0x1fffffffffull)==0x598007fa0ull && wrap==0xfc000fc00a &&
                    uint32_t(gs[1])==0x80404040 && (d.st&16383)>=(a.st&16383) &&
                    (d.st>>16&16383)>=(a.st>>16&16383);
                bool copyZ=field && normal && mapped && !v0 && prim==0x11e &&
                    (tex&0x1fffffffffull)==0x66b128a00ull && uint32_t(gs[1])==0x80808080 &&
                    (frame&0xfffffe00ull)==0x310a0000 && !(frame>>32) && page>=240 && page<=432;
                bool output=field && normal && mapped && sceneTex && display24 && !(frame>>32) &&
                    (off>>32)<0x7808 && (off>>32)!=0x7804 &&
                    uint32_t(gs[1])==0x80ffffff && ((prim==0x11e && !v0) ||
                    (prim==0x15e && v0==16 && gs[0x42]==0x4000000064ull));
                if(alphaZ || shadePass || copyZ || output || lightPass){
                    auto cpu=[=,this]{
                    unsigned height=field?256:512;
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
                        unsigned sy=field?2*y+v0/16+((off>>32)==0x7808):y;
                        unsigned src=byte32((copyZ?80:240)*32,10,0,sy);
                        unsigned dest=byte32((alphaZ?80:page)*32,10,0,y);
                        if(lightPass){
                            unsigned dv=(d.st>>16&16383)-v0;
                            unsigned ty=(v0+(4*y+1)*dv/2048)/16;
                            auto row=vram.data()+byte32(tex&16383,1,0,std::min(ty,63u));
                            for(unsigned x=x0;x<x1;++x){
                                auto in=row+lightX[x-x0];
                                auto out=vram.data()+dest+column32[x];
                                for(unsigned k=0;k<3;++k)
                                    out[k]=uint8_t(std::min(255,out[k]+((in[k]/2*out[3])>>7)));
                                out[3]=in[3];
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
                            }else if(copyZ){
                                std::memcpy(out,in,3);
                            }else{
                                auto& target=rgb[(page/160*512+y)*640+x];
                                unsigned result=target&0xff000000;
                                for(unsigned k=0;k<3;++k){
                                    unsigned value=std::min(255,in[k]*255/128);
                                    if(v0)value=(value+(target>>(16-8*k)&255))/2;
                                    out[k]=uint8_t(value);
                                    result|=value<<(16-8*k);
                                }
                                target=result;
                            }
                        }
                    }
                    };
                    static const bool gpu=[]{
                        auto value=std::getenv("TT_GPU");
                        return value && std::strcmp(value,"1")==0;
                    }();
                    if((gpu || shadePass || alphaZ) && batching && (!lightPass || x1-x0==32)){
                        using namespace gsCompute;
                        unsigned op=alphaZ?AlphaZ:shadePass?Shade:copyZ?CopyZ:output?Output:Light;
                        unsigned offset=field?v0/16+((off>>32)==0x7808):0;
                        unsigned z=alphaZ?unsigned(xy>>32)&0xffffff:0;
                        auto& b=strips.batch;
                        // Fuse only consecutive complete fields within this packet.
                        // A gap or another VRAM access replays pending strips on CPU.
                        if(strips.even && strips.end==640 && !x0 && op==Output &&
                           b.page==page && offset==1){
                            strips.end=0;
                            b.offset=1;
                        }
                        if(finishBands || x0!=strips.end || b.pass!=op || b.page!=page ||
                           b.offset!=offset || b.z!=z)drainBands();
                        if(x0==strips.end){
                            if(!x0)b={op,page,offset,z,{}};
                            if(lightPass)b.strips[x0/32]={unsigned(a.st&16383),unsigned((d.st&16383)-(a.st&16383)),
                                v0,unsigned((d.st>>16&16383)-v0)};
                            strips.fallback.push_back(cpu);
                            strips.end=x1;
                            if(x1==640){
                                if(gpu && op==Output && !offset){
                                    strips.even=true;
                                    triangles+=2;++sprites;return;
                                }
                                if(strips.even)b.pass=BothFields;
                                // A complete 640x512 surface occupies 160 whole GS pages.
                                // Shade in place, avoiding a GPU round trip for this pass.
                                if(shadePass){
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
                                }else if(alphaZ){
                                    // The depth layout permutes 2 KiB blocks within a GS page.
                                    const auto value=_mm_set1_epi32(int(z));
                                    const auto mask=_mm_set1_epi32(0xffffff);
                                    for(unsigned i=0;i<640*512*4;i+=16){
                                        auto src=reinterpret_cast<const __m128i*>(vram.data()+240*8192+i);
                                        auto dst=reinterpret_cast<__m128i*>(vram.data()+80*8192+(i^6144));
                                        auto skip=_mm_cmpeq_epi32(_mm_srli_epi32(_mm_loadu_si128(src),24),_mm_setzero_si128());
                                        auto write=_mm_andnot_si128(skip,mask);
                                        auto old=_mm_loadu_si128(dst);
                                        _mm_storeu_si128(dst,_mm_or_si128(_mm_and_si128(write,value),_mm_andnot_si128(write,old)));
                                    }
                                    strips.end=0;strips.even=false;strips.fallback.clear();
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
        drainBands();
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
        if(strips.end)strips.flush();
        DrawProfile profile(flips,gs);
        GsTiming timer(flips,0);
        struct Point {int x,y;};
        auto frame=gs[0x4c],sc=gs[0x40];
        unsigned page=frame&511;
        int originY=gs[0x18]>>32&65535;
        // A 256-line PAL field is doubled on the progressive display. Use
        // the centre of its two quarter-line sampling phases on scanout.
        if((page==0 || page==160) && (frame>>16&0x3fff)==0x10a &&
           (sc>>48&2047)<=255 && (display[2]&3)==3 && (display[10]>>44&2047)==511 &&
           (originY==0x7804 || originY==0x780c))originY=0x7808;
        auto point=[&](uint64_t v){
            return Point{int(v&65535)-int(gs[0x18]&65535),int(v>>16&65535)-originY};
        };
        auto edge=[](Point p,Point q,Point r){
            return int64_t(q.x-p.x)*(r.y-p.y)-int64_t(q.y-p.y)*(r.x-p.x);
        };
        auto p=point(a.xy),q=point(b.xy),r=point(c.xy);
        auto area=edge(p,q,r);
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
        const bool sceneGeometry=page==240 && pitch==10 && !psm && (zbuf&511)==80 && !alphaPlane && !(gs[0]&256);
        const bool overlay=!local && (gs[0]&16) && ((gs[6]>>20&63)==19 || (gs[6]>>20&63)==20);
        if(sceneGeometry && palHD::enabled)++palHD::sceneDraws;
        if((palHD::sampleX || palHD::sampleY) && (sceneGeometry || overlay)){
            for(auto pt:{&p,&q,&r}){
                pt->x-=palHD::sampleX;
                pt->y-=palHD::sampleY;
            }
        }
        check(local || ((page==0 || page==160) && pitch==10 && (frame>>24&63)==1));
        check(!(gs[0]&~0x1ffull) && (!(test&0x4000) || local));
        const unsigned blend=gs[0]&64?unsigned(gs[0x42]&255):0;
        if(gs[0]&64)for(unsigned i=0;i<8;i+=2)check(((blend>>i)&3)<3);
        int x0=std::max(int(sc&2047),(std::min({p.x,q.x,r.x})+15)/16);
        int y0=std::max(int(sc>>32&2047),(std::min({p.y,q.y,r.y})+15)/16);
        int x1=std::min({639,int(sc>>16&2047),std::max({p.x,q.x,r.x})/16});
        int y1=std::min({511,int(sc>>48&2047),std::max({p.y,q.y,r.y})/16});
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
        if(!local && palHD::enabled && (textured || gs[0]==0xcc)){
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
        auto raster=[=,this]<unsigned path>(int start,int step,int end){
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
        constexpr bool road=path==1,post=path==2,solidFog=path==3,alphaFog=path==4;
        const bool local=road || post || solidFog || alphaFog || localState;
        const unsigned format=(road || alphaFog)?20:post?19:formatState;
        const auto primReg=road?0x3cull:solidFog?0x2cull:alphaFog?0x7cull:primitiveState;
        const unsigned blend=(road || solidFog)?0:post?0x68:alphaFog?0x44:blendState;
        const unsigned test=(road || solidFog)?0x5820d:alphaFog?0x5820c:testState;
        const bool textured=!solidFog && (road || post || alphaFog || textureState);
        const bool half=path==0 && halfState;
        const bool high4=path==0 && indexedHigh;
        const bool movie=path==0 && movieState;
        const bool local16=path==0 && smallSurface;
        const bool alphaDepth=path==0 && maskedDepth;
        const bool fixedCopy=post || (path==0 && copyState);
        for(int y=start;y<=end;y+=step){
          int first=x0,last=x1;
          auto clip=[&](Point l,Point h){
              if(first>last)return;
              int64_t d=16ll*(l.y-h.y);
              int64_t e=edge(l,h,{first*16,y*16})-bias(l,h);
              if(e<0){
                  if(d<=0 || e+d*(last-first)<0){first=last+1;return;}
                  first+=int((-e+d-1)/d);
              }else if(d<0 && e+d*(last-first)<0)last=first+int(e/-d);
          };
          bool narrow=x1-x0<8;
          if(!narrow){clip(p,q);clip(q,r);clip(r,p);}
          if(first>last)continue;
          auto surface=[&](unsigned base){
              auto offset=byte32(base*32,pitch,0,y);
              check(offset+column32[last]<vram.size());
              return offset;
          };
          unsigned colorRow=local16 || alphaDepth?0:surface(page);
          unsigned depthRow=(zbuf>>24&15)<=1 && (alphaDepth || ((local || test!=0x30000) &&
              (test&0x10000) && !(noDepthWrite && noDepthTest)))?surface(zbuf&511):0;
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
                wa=double(edge(q,r,v))/area;
                wb=double(edge(r,p,v))/area;
            }
            double wc=1-wa-wb;
            auto mix=[&](double l,double m,double n){return l*wa+m*wb+n*wc;};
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
                auto coord=[&](unsigned axis){
                    unsigned shift=axis*32,size=1u<<(tex>>(26+4*axis)&15);
                    auto uv=[&](Vertex v){return fixed?double(v.st>>(16*axis)&16383)/16:real(v.st>>shift)*size;};
                    double f=mix(uv(a),uv(b),uv(c))/div;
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
                    color=(half?byte16:byte32)(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&224)>>4));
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
                        color=(half?byte16:byte32)(tex>>37&16383,1,(index&7)+((index&16)>>1),((index&8)>>3)+((index&~31u)>>4));
                    }else color=(half?byte16:byte32)(tex>>37&16383,1,index&7,2*palette+index/8);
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
        auto rows=[=](int start,int step,int end){
            if(roadState)raster.template operator()<1>(start,step,end);
            else if(postState)raster.template operator()<2>(start,step,end);
            else if(solidFogState)raster.template operator()<3>(start,step,end);
            else if(alphaFogState)raster.template operator()<4>(start,step,end);
            else raster.template operator()<0>(start,step,end);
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
        const bool scene=compact || (pitch==10 && page==240 && !psm && (zbuf&511)==80);
        const bool copy=noDepthTest && noDepthWrite && psm<=1 &&
                        (local || !palHD::enabled);
        if(batching && !serial && (compact || pitch==10) && x1<640 && y1<512 && (scene || copy) && !movie){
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
            if(page+pages<=512 && (!textured || (scene && base>=(compact?272:240+pages)) || (region && external(base,end)))){
                if(!textured || !indexed || external(clut,clut+3)){
                    static thread_local unsigned target;
                    unsigned key=page|(unsigned(scene)<<9)|(unsigned(tall)<<10)|(unsigned(compact)<<11);
                    static thread_local std::vector<gsCompute::Road> roads;
                    static thread_local uint8_t* memory;
                    static const bool gpuRoad=[]{
                        auto e=std::getenv("TT_GPU");
                        auto roads=std::getenv("TT_GPU_ROADS");
                        return e && !std::strcmp(e,"1") && roads && !std::strcmp(roads,"1");
                    }();
                    auto valid=[&](Point pt,Vertex v){
                        double w=real(v.rgba>>32);
                        return std::abs(pt.x)<=15000 && std::abs(pt.y)<=15000 &&
                            w>=1e-20 && w<=1e20 && std::abs(real(v.st)*(umask+1))<w*1e8 &&
                            std::abs(real(v.st>>32)*(vmask+1))<w*1e8;
                    };
                    // Region clamps are encoded independently per axis.
                    static const bool regionRoad=std::getenv("TT_GPU_REGION_ROADS")!=nullptr;
                    static const bool extended=std::getenv("TT_GPU_SCENE")!=nullptr;
                    const bool solid=extended && solidFogState;
                    const bool alpha=extended && alphaFogState && (frame>>32)==0xff000000;
                    const bool red=extended && primReg==0x3c && test==0x5820c &&
                                   format==20 && !half && (frame>>32)==0xffffff00;
                    const bool opaque=roadState || (extended && primReg==0x3c &&
                                      format==20 && !half && test==0x5800d);
                    const auto depthState=0x1000000ull+depthBase;
                    bool send=gpuRoad && scene && area<=INT32_MAX &&
                        ((!(frame>>32) && depthReg==depthState && (solid || opaque)) ||
                         ((alpha || red) && depthReg==(depthState|(1ull<<32)))) &&
                        (solid || ((!wrap || (regionRoad && wrap==10) || extended) && region &&
                         end<=512 && clut+3<=512 && external(base,end) && (extended || area>=512))) &&
                        valid(p,a) && valid(q,b) && valid(r,c);
                    if(send)key|=4096;
                    if(key!=target){drainBands(sceneOwner==this);target=key;}
                    struct Job{int lo,hi;decltype(rows) draw;};
                    static thread_local std::vector<Job> jobs;
                    static thread_local std::array<std::vector<unsigned>,12> queues;
                    if(!finishBands){
                        sceneBatch=send && sceneOwner==this && std::getenv("TT_GPU_CHAIN");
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
                            if(roads.size()>=64 && std::getenv("TT_VERIFY_ROADS")){
                                std::vector<uint8_t> copy(memory,memory+4194304);
                                const bool bisect=std::getenv("TT_BISECT_ROADS")!=nullptr;
                                std::vector<uint8_t> initial;
                                if(bisect)initial=copy;
                                if(gsCompute::roads(roads,target&2048?2:10,target&2048?16:target&1024?160:80,copy.data())){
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
                                                target&2048?16:target&1024?160:80,copy.data()))break;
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
                            if(roads.size()>=64 && roads.size()==work.size() &&
                               gsCompute::roads(roads,target&2048?2:10,target&2048?16:target&1024?160:80,memory)){
                                work.clear();return;
                            }
                            std::array<int,12> bands;
                            std::iota(bands.begin(),bands.end(),0);
                            std::array<std::exception_ptr,12> errors{};
                            std::for_each(std::execution::par,bands.begin(),bands.end(),[&](int n){
                                try{
                                    for(unsigned ticket:lists[n]){
                                        auto& job=work[ticket>>9];
                                        int y=ticket&511;
                                        job.draw(std::max(y,job.lo),1,std::min(y+7,job.hi));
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
                        if(sceneBatch && !solid){
                            for(unsigned i=base;i<end;++i)scenePages.set(i);
                            for(unsigned i=clut;i<clut+3;++i)scenePages.set(i);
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
                        if((tex2Reg>>20&63)==19 && (tex2Reg>>61) && !(tex>>61) &&
                            ((tex2Reg^tex)&(0x7ffffull<<37))==0)t[31]|=0x8000;
                        roads.push_back(t);
                    }
                    for(int y=y0&~7;y<=y1;y+=8)
                        queues[(y/8)%12].push_back((unsigned(jobs.size())<<9)|y);
                    jobs.push_back({y0,y1,rows});
                    ++triangles;
                    return;
                }
            }
        }
        drainBands();
        RenderTimer render(unsigned(primReg)|(format<<10));
        if(!serial && independent
           && (x1-x0+1)*(y1-y0+1)>=8192 && y1-y0>=16){
            std::array<int,12> lanes;
            std::iota(lanes.begin(),lanes.end(),0);
            std::array<std::exception_ptr,12> errors{};
            std::for_each(std::execution::par,lanes.begin(),lanes.end(),[&](int lane){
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
    gif(Bytes(reinterpret_cast<const uint8_t*>(&vuData.at(vifTop+src)),16*(next-src)));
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
        bool independent=sceneBatch && (!worker || !worker->pending) && sceneOwner==this && w && h && fmt<=1 && stride;
        if(independent){
            unsigned last=(base+31)/32+((dy+h-1)/32)*stride+(dx+w-1)/64;
            if(last>=512)independent=false;
            else for(unsigned p=base/32;p<=last;++p)if(scenePages.test(p)){independent=false;break;}
        }
        if(!independent)drainBands();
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
            for(unsigned i=0;i<w*h;++i){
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
        while(!b.empty()){
            auto cmd=take<uint32_t>(b);
            unsigned op=cmd>>24,imm=cmd&65535,num=(cmd>>16)&255;
            if(!ch){
                bool irq=op&128;op&=127;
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
                }else if(op!=0 && op!=0x10 && op!=0x11 && op!=0x13 && op!=0x4a)
                    throw std::runtime_error("VIF0 op "+std::to_string(cmd));
                if(irq){vif0IRQ=cmd;vif0Tail.assign(b.begin(),b.end());return;}
                if(op!=0x4a)continue;
            }
            if(ch==1 && op==0x91){
                vif1IRQ=cmd;
                ++vif1Serial;
                vif1Tail.retain(b);
                return;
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
                        unsigned groups=q(64)[3]&65535,first=0;
                        check(groups && groups<=count);
                        for(unsigned g=0;g<groups;++g){
                            unsigned n=2+(q(65+g)[3]&65535)/3;
                            check(n>=3 && first+n<=count);
                            unsigned older=0,previous=0;
                            for(unsigned i=first;i<first+n;++i){
                                float clip[4],w=0;
                                for(unsigned k=0;k<4;++k){
                                    double v=f(196,k);
                                    for(unsigned j=0;j<3;++j)v+=double(f(193+j,k))*f(i,j);
                                    history[i%3].p[k]=v;
                                    history[i%3].rgba[k]=int32_t(q(128+i)[k]);
                                    if(k<2)history[i%3].uv[k]=f(64+i,k);
                                    // DIV reads VF03.w, not the MINI result in VF06.
                                    if(k==3)w=float(std::clamp(v,-double(FLT_MAX),double(FLT_MAX)));
                                    clip[k]=float(std::clamp(v,-double(FLT_MAX),double(f(199,k))));
                                }
                                check(std::isfinite(w));
                                // VU DIV saturates Q on signed zero. Keep the
                                // host value finite through the perspective divide.
                                float inv=std::fabs(w)<FLT_MIN?std::copysign(FLT_MAX,w):1.f/w;
                                Quad st{},xyz{};
                                for(unsigned k=0;k<4;++k){
                                    double v=f(198,k)+double(clip[k])*inv*f(197,k);
                                    check(std::isfinite(v));
                                    xyz[k]=uint32_t(int32_t(std::clamp(double(v)*16,-2147483648.,2147483647.)));
                                    double uv=(k<2?double(f(64+i,k)):1.)*inv;
                                    st[k]=std::bit_cast<uint32_t>(float(std::clamp(uv,-double(FLT_MAX),double(FLT_MAX))));
                                }
                                auto& h=history[i%3];
                                const bool perspective=f(193,3)!=0 || f(194,3)!=0 || f(195,3)!=0;
                                unsigned outside=w<=0?64u:0u;
                                for(unsigned k=0;perspective && k<3;++k){
                                    double d=h.p[k]*f(200,k),limit=h.p[3]*f(200,3);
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
            if(op==0x4a){
                size_t len=(num?num:256)*8,off=imm*8;
                check(off+len<=mem.size() && len<=b.size());
                std::memcpy(mem.data()+off,b.data(),len);
                uploaded[ch]+=len;b=b.subspan(len);
            }else if((op==0x50 || op==0x51) && ch==1){
                size_t len=(imm?imm:65536)*16;
                check(len<=b.size());gif(b.first(len));b=b.subspan(len);
            }else throw std::runtime_error("Unhandled VIF command "+std::to_string(cmd));
        }
    }

#include "frame_capture.hpp"
#include "gif_plan.hpp"
#include "field_bmp.hpp"
#include <cstdlib>
#include <chrono>
#include "gs_compute.hpp"

#include "selector_hd.hpp"
#include <memory>

namespace palHD {
// Separate GS copies for subpixel samples. Never feed their output back to EE.
static bool sampling=false;
static OverlayMask overlay;
// PAL scene resolve. Keep both samples from the same instant only where
// replaying the game's two strip passes exactly predicts the final RGB.
// Later draws (HUD, fades, effects) retain the composited field colour.
static bool rowsReady(const GraphicsBus& g){
    return resolvedBus==&g && resolvedFrame==g.flips+1 && resolvedPage==(g.display[9]&511) &&
       (g.display[2]&3)==3 && ((g.display[10]>>44)&2047)==511 &&
       ((g.display[9]>>15)&31)<=1 && (g.gs[0x40]>>48&2047)==255 &&
       resolvedBytes.size()>=640*512*4;
}
static bool decodeRows(const uint8_t* samples,const uint32_t* src,const uint8_t* palette,
                       bool late,bool graded,int shift,unsigned frame,uint32_t* rows){
    std::array<int,256> hits{};
    scanlines(0,256,[&](int y){
        int count=0;
        if(!samplingRows)std::fill_n(overlay.data()+80*y,80,0);
        for(int x=0;x<640;++x){
            auto sample=[&](int line){
                auto p=samples+GraphicsBus::byte32(0,10,x,std::min(line,511));
                auto expand=[](unsigned n){return std::min(255u,n*255/128);};
                return (expand(p[0])<<16)|(expand(p[1])<<8)|expand(p[2]);
            };
            auto a=sample(y*2),b=sample(y*2+1),c=src[640*y+x];
            auto first=late?b:a,second=late?sample(y*2+2):b;
            auto mean=(first&second)+(((first^second)&0xfefefeu)>>1);
            if(graded){
                auto map=[palette](unsigned p)->unsigned{
                    return (palette[p>>16]<<16)|(palette[256+(p>>8&255)]<<8)|palette[512+(p&255)];
                };
                mean=map(mean);a=map(a);b=map(b);
            }
            if(mean!=(c&0xffffff)){
                // A field pixel sits halfway between the two output rows.
                // Interpolate at -1/4 and +1/4 without borrowing another field.
                auto interpolate=[&](unsigned other,int weight){
                    if(weight!=8){
                        unsigned value=0;
                        for(int k=0;k<24;k+=8)
                            value|=((((c>>k)&255)*(32-weight)+((other>>k)&255)*weight+16)>>5)<<k;
                        return value;
                    }
                    auto mix=[&](unsigned mask){
                        return (((c&mask)*3+(other&mask)+0x20002)>>2)&mask;
                    };
                    return mix(0xff00ff)|((((c&0xff00)*3+(other&0xff00)+512)>>2)&0xff00);
                };
                if(!samplingRows)overlay[80*y+x/8]=1;
                a=interpolate(src[640*std::max(0,y-1)+x],8-shift);
                b=interpolate(src[640*std::min(255,y+1)+x],8+shift);
            }
            else ++count;
            rows[1280*y+x]=a|(c&0xff000000);
            rows[1280*y+640+x]=b|(c&0xff000000);
        }
        hits[y]=count;
    });
    int total=std::accumulate(hits.begin(),hits.end(),0);
    if(std::getenv("TT_TRACE_ROWS"))std::fprintf(stderr,"PAL rows %u matched %d/163840\n",frame,total);
    return total>=640*128;
}
static bool recoverRows(const GraphicsBus& g,std::vector<uint32_t>& rows){
    if(!rowsReady(g))return false;
    rows.resize(640*512);
    return decodeRows(resolvedBytes.data(),g.rgb.data()+640*512*(resolvedPage/160),
        reinterpret_cast<const uint8_t*>(tone),lateField,toneMask==7,samplingRows?sampleY:0,g.flips+1,rows.data());
}
static void captureScene(GraphicsBus& g,unsigned channel){
    static auto initial=std::make_unique<GraphicsBus>();
    // Initialize once on this frame producer, before the first race. The
    // launcher chooses automatic Direct3D, forced CPU or forced GPU.
    static thread_local bool automatic=false;
    static thread_local bool gridEnabled=[]{
        auto value=std::getenv("TT_GRID_GPU");
        automatic=!value || *value=='a';
        return (automatic || *value=='1') && gsCompute::prepareGrid();
    }();
    static bool recording=false;
    // VU output is independent of raster sample position. Retain the actual
    // GS commands once, in submission order, including deferred path 3.
    static std::vector<uint8_t> stream;
    static std::vector<size_t> starts;
    if(channel!=3){
        if(!recording){
            *initial=g;
            recording=true;
            firstShift=SIZE_MAX;
            selectorDraws=sceneDraws=0;
            stream.clear();starts.clear();
            GraphicsBus::observeGif=[](GraphicsBus::Bytes bytes){
                gifStart=stream.size();
                stream.insert(stream.end(),bytes.begin(),bytes.end());
            };
        }
        if(starts.empty() || stream.size()!=starts.back())starts.push_back(stream.size());
        return;
    }
    GraphicsBus::observeGif=nullptr;
    auto base=recording?initial.get():nullptr;
    recording=false;
    sceneFrame=0;
    sceneFiltered=false;
    static const bool ultraSelector=!std::getenv("TT_FAST_SELECTOR");
    if(!base || (sceneDraws<500 && (!ultraSelector || selectorDraws<500)) || (g.display[9]&511)>160 ||
       ((g.display[9]>>15)&31)==2 || (g.gs[0x40]>>48&2047)!=255)return;
    const unsigned offset=640*512*((g.display[9]&511)/160);
    const bool full=resolvedBus==&g && resolvedFrame==g.flips+1 && toneMask==7;
    starts.push_back(stream.size());
    const int lines=full?512:256,ny=full?3:5,passes=3*ny;
    const bool shifted=full && lateField;
    struct Guard {
        Guard(){sampling=true;enabled=false;}
        ~Guard(){selectorSample=alignLate=samplingRows=false;resolvedBus=nullptr;sampling=false;enabled=true;sampleX=sampleY=0;}
    } guard;
    samplingRows=full;
    static std::vector<uint32_t> grid;
    grid.resize(1920*lines*ny);
    auto scratch=[](){
        static thread_local auto copy=std::make_unique<GraphicsBus>();
        return copy.get();
    };
    static const bool verify=std::getenv("TT_VERIFY_GIF")!=nullptr;
    // GIF packets preceding the first sample-dependent draw are identical
    // for the whole grid. Materialize their effects once on the isolated GS.
    using Timer=std::chrono::steady_clock;
    static const bool measure=std::getenv("TT_GRID_TIMINGS")!=nullptr;
    auto now=[](){return measure?Timer::now():Timer::time_point{};};
    const auto startGrid=now();
    size_t begin=0;
    if(firstShift && firstShift<stream.size() && !std::getenv("TT_FULL_GIF")){
        while(begin+1<starts.size() && starts[begin]<firstShift){
            auto end=std::min(firstShift,starts[begin+1]);
            base->replayGif({stream.data()+starts[begin],end-starts[begin]});
            if(end<starts[begin+1]){starts[begin]=end;break;}
            ++begin;
        }
        GraphicsBus::sceneBarrier();
    }
    static GifPlan plan;
    // Both the 3x3 scene and 3x5 selector use immutable GIF packets.
    // Only the private coverage offsets vary between their samples.
    const bool shared=(full || selectorDraws>=500) && !std::getenv("TT_RAW_GIF") && !std::getenv("TT_DRAW_PROFILE") &&
        !std::getenv("TT_REPLAY_FLIP") && !std::getenv("TT_WATCH_GEOMETRY");
    if(shared){
        plan.begin(*base);
        for(size_t k=begin+1;k<starts.size();++k)if(starts[k]!=starts[k-1])
            plan.packet({stream.data()+starts[k-1],starts[k]-starts[k-1]});
        if(measure)std::fprintf(stderr,"Shared GIF %zu triangles %zu images %zu ops\n",
            plan.draws.size(),plan.images.size(),plan.ops.size());
    }
    auto raster=[&]{
        auto bus=scratch();
        resolvedBus=nullptr;
        *bus=*base;
        if(shared)plan.run(*bus);
        else for(size_t k=begin+1;k<starts.size();++k)
            if(starts[k]!=starts[k-1])
                bus->replayGif({stream.data()+starts[k-1],starts[k]-starts[k-1]});
        GraphicsBus::sceneBarrier();
        std::copy_n(g.display,std::size(g.display),bus->display);
    };
    if(verify){
        raster();
        auto bus=scratch();
        if(bus->rgb!=g.rgb || bus->vram!=g.vram){
            std::fprintf(stderr,"HD scene rejected: center mismatch GIF %zu draws %u/%u RGB %td VRAM %td\n",
                stream.size(),bus->triangles-base->triangles,g.triangles-base->triangles,
                std::mismatch(bus->rgb.begin(),bus->rgb.end(),g.rgb.begin()).first-bus->rgb.begin(),
                std::mismatch(bus->vram.begin(),bus->vram.end(),g.vram.begin()).first-bus->vram.begin());
            return;
        }
    }
    const auto startSamples=now();
    alignLate=shifted;
    selectorSample=!full && selectorDraws>=500;
    static thread_local std::vector<uint32_t> inputs;
    auto* useGrid=full && gridEnabled?gsCompute::beginGrid():nullptr;
    // DX12 exposes nine disjoint mapped planes. Write each once and keep
    // them available for the exceptional CPU recovery path.
    auto* mapped=useGrid?gsCompute::mappedGrid(useGrid):nullptr;
    if(useGrid && !mapped)inputs.resize(9*gsCompute::planeWords);
    static const bool geometry=[] {
        auto value=std::getenv("TT_SAMPLE_GEOMETRY");
        return !value || *value!='0';
    }();
    static thread_local unsigned trials=0,slower=0;
    static thread_local bool preferCpu=false;
    static const bool autoGeometry=!std::getenv("TT_SAMPLE_GEOMETRY");
    const bool submitGeometry=geometry && useGrid && !preferCpu && gsCompute::prepareGeometry();
    auto* staging=mapped?mapped:inputs.data();
    auto draw=[&](int pass){
        static thread_local std::vector<uint32_t> rows;
        int i=(pass+passes/2)%passes;
        sampleX=(i%3-1)*5;
        sampleY=(i/3-ny/2)*(full?5:3);
        gsCompute::gridX=sampleX;
        gsCompute::gridY=sampleY;
        if(pass || shifted || selectorSample){
            raster();
            // Validate deferred execution including interleaved masks and
            // transfers. The usual per-batch verifier forces eager readback.
            static const bool checkPrivate=std::getenv("TT_VERIFY_PRIVATE")!=nullptr;
            if(checkPrivate && gsCompute::sampleGeometry){
                auto bus=scratch();
                auto gpu=std::make_unique<GraphicsBus>(*bus);
                auto resolved=resolvedBytes;
                gsCompute::sampleGeometry=false;
                raster();
                gsCompute::sampleGeometry=true;
                const bool equal=gpu->vram==bus->vram && gpu->rgb==bus->rgb && resolved==resolvedBytes;
                std::fprintf(stderr,"Private %d %s VRAM %td\n",pass,equal?"ok":"diff",
                    std::mismatch(gpu->vram.begin(),gpu->vram.end(),bus->vram.begin()).first-gpu->vram.begin());
                if(!equal)throw std::runtime_error("Private sample diverged");
            }
        }
        const auto& sample=(pass || shifted || selectorSample || verify)?*scratch():g;
        if(useGrid){
            if(!rowsReady(sample))return false;
            auto at=staging+i*gsCompute::planeWords;
            std::memcpy(at,resolvedBytes.data(),640*512*4);
            std::memcpy(at+640*512,sample.rgb.data()+offset,640*256*4);
            std::memcpy(at+640*768,tone,768);
            at[640*768+192]=unsigned(lateField)|(unsigned(toneMask==7)<<1);
            at[gsCompute::planeWords-1]=i;
            if(!mapped)gsCompute::sendPlane(useGrid,at);
            return true;
        }
        if(full && !recoverRows(sample,rows))return false;
        auto source=full?rows.data():sample.rgb.data()+offset;
        // Contiguous sample planes avoid multiple workers invalidating
        // the same cache lines during the final writes of each pass.
        std::copy_n(source,640*lines,grid.data()+i*640*lines);
        return true;
    };
    // Private sample memory is independent of the authoritative bus.
    // One lane owns the deferred geometry queue until its final barrier.
    static const bool parallel=!std::getenv("TT_DRAW_THREAD") &&
        !std::getenv("TT_DRAW_PROFILE") && !std::getenv("TT_WATCH_GEOMETRY") &&
        !std::getenv("TT_REPLAY_FLIP") && !std::getenv("TT_SERIAL_SAMPLES");
    if(parallel && palRaster::rasterPool){
        // Jobs write disjoint lattice sites. A worker owns its GS copy and
        // must never submit nested row work to the same pool.
        const int first=shifted || selectorSample?0:1;
        if(first && !draw(0))return;
        std::array<int,15> jobs;
        std::iota(jobs.begin(),jobs.end(),0);
        std::array<std::exception_ptr,15> errors{};
        std::array<bool,15> valid{};
        std::array<double,15> durations{};
        // On the six-core desktop, eight workers complete the fifteen
        // selector samples in two balanced waves with fewer GS copies.
        static const bool sixCores=std::thread::hardware_concurrency()==12 && !std::getenv("TT_POOL");
        const int lanes=selectorSample && sixCores?8:passes;
        // Time whole groups. Reverse each quartet to balance scene changes
        // and give all four choices both even and odd PAL fields.
        static thread_local unsigned probe=0;
        static thread_local std::array<std::array<double,6>,4> timings{};
        static thread_local int chosen=4;
        constexpr unsigned order[]={0,1,2,3,3,2,1,0};
        const bool multi=submitGeometry && gsCompute::parallelGeometry() && !std::getenv("TT_SINGLE_GEOMETRY");
        const bool calibrate=multi && autoGeometry && probe<25;
        const unsigned mode=probe?order[(probe-1)%8]:3;
        const bool activeGpu=submitGeometry && (!calibrate || mode!=0);
        auto groupStart=calibrate?Timer::now():Timer::time_point{};
        static const int gpuCap=[]{
            const char* cap=std::getenv("TT_GPU_LANES");
            return cap?std::clamp(std::atoi(cap),1,9):9;
        }();
        const int gpuLimit=autoGeometry?std::min(gpuCap,calibrate?(mode==3?8:mode==2?6:4):chosen):gpuCap;
        const int gpuLanes=multi?std::min(lanes-first,gpuLimit):1;
        if(activeGpu && multi)gsCompute::beginRoadGroup(gpuLanes);
        const bool reportGeometry=measure || (!multi && !trials && autoGeometry);
        palRaster::rasterFor(jobs.begin()+first,jobs.begin()+lanes,[&](int lane){
            palRaster::sampleWorker=true;
            gsCompute::sampleIndex=multi?unsigned(lane):0;
            const bool assigned=activeGpu && lane>=lanes-gpuLanes;
            gsCompute::sampleGeometry=assigned;
            auto before=gsCompute::counters;
            gsCompute::sync={};
            auto started=submitGeometry?Timer::now():Timer::time_point{};
            for(int pass=lane;pass<passes;pass+=lanes){
                try{valid[pass]=draw(pass);}
                catch(const gsCompute::RetrySample&){
                    // Nothing from this private sample has been presented.
                    // Reconstruct from the GS snapshot without advancing EE.
                    gsCompute::discardPages();
                    gsCompute::sampleGeometry=false;
                    try{valid[pass]=draw(pass);}
                    catch(...){errors[pass]=std::current_exception();}
                }
                catch(...){gsCompute::discardPages();errors[pass]=std::current_exception();}
            }
            if(assigned && multi)gsCompute::leaveRoadGroup();
            if(submitGeometry)durations[lane]=std::chrono::duration<double,std::milli>(Timer::now()-started).count();
            sampleX=sampleY=0;resolvedBus=nullptr;
            if(gsCompute::sampleGeometry && reportGeometry)
                std::fprintf(stderr,"Geometry batches %u triangles %u failed %u\n",
                    gsCompute::counters.completed-before.completed,gsCompute::counters.triangles-before.triangles,
                    gsCompute::counters.failed-before.failed);
            if(measure && gsCompute::sampleGeometry){
                auto stats=gsCompute::sync;
                std::fprintf(stderr,"Sync submits %u reads %u pages %u wait_ms %.3f\n",
                    stats.submissions,stats.reads,stats.pages,stats.waitMs);
            }
            gsCompute::sampleGeometry=false;
            gsCompute::sampleIndex=0;
            palRaster::sampleWorker=false;
        });
        if(calibrate){
            if(probe)timings[mode][(probe-1)/4]=
                std::chrono::duration<double,std::milli>(Timer::now()-groupStart).count();
            if(++probe==25){
                auto median=[](auto& t){
                    std::sort(t.begin(),t.end());
                    return (t[2]+t[3])/2;
                };
                double cpu=median(timings[0]),four=median(timings[1]),six=median(timings[2]);
                double eight=median(timings[3]);
                // Within measurement noise prefer the smaller GPU working set.
                double best=std::min({cpu,four,six,eight});
                chosen=four<=best*1.02?4:six<=best*1.02?6:8;
                preferCpu=cpu<=best*1.02;
                std::fprintf(stderr,"PAL samples CPU %.2f GPU4 %.2f GPU6 %.2f GPU8 %.2f selected %d GPU lanes\n",
                    cpu,four,six,eight,preferCpu?0:std::min(chosen,gpuCap));
            }
        }
        if(submitGeometry && autoGeometry && !multi){
            // Compare against the other private samples of the same frame.
            // Avoid repeatedly stalling low-end adapters on readback.
            double gpu=durations[lanes-1];
            auto middle=durations.begin()+(first+lanes-1)/2;
            std::nth_element(durations.begin()+first,middle,durations.begin()+lanes-1);
            slower+=gpu>*middle*1.05;
            if(++trials==12){
                preferCpu=slower>=8;
                if(preferCpu)std::fprintf(stderr,"PAL geometry: CPU faster, retaining GPU composition\n");
                trials=slower=0;
            }
        }
        for(int i=first;i<passes;++i){
            if(errors[i])std::rethrow_exception(errors[i]);
            if(!valid[i])return;
        }
    }else{
        for(int i=0;i<passes;++i)if(!draw(i))return;
    }
    const auto startScale=useGrid?Timer::now():now();
    scenePixels.assign(width*height,0);
    bool combined=false;
    if(useGrid){
        unsigned hits[9]{};
        combined=gsCompute::combineGrid(useGrid,scenePixels.data(),hits);
        if(measure)std::fprintf(stderr,"GPU grid %u combined %d min_hits %u\n",
            g.flips+1,int(combined),*std::min_element(hits,hits+9));
        if(automatic && combined){
            // Expensive staging reads on integrated adapters can outweigh
            // the entire PAL filter. Fall back only after a sustained cost.
            static thread_local unsigned trials=0,slow=0;
            if(++trials>2){
                slow+=Timer::now()-startScale>std::chrono::milliseconds(8);
                if(trials>=14){
                    if(slow>=10){
                        gridEnabled=false;
                        std::fprintf(stderr,"PAL grid: slow readback, retaining CPU compositing\n");
                    }
                    trials=2;slow=0;
                }
            }
        }
        if(combined){
            for(auto count:hits)if(count<640*128)return;
        }else{
            // Device loss after rasterization: the exact same captured planes
            // are still available, so no simulation work has to be repeated.
            for(int i=0;i<9;++i){
                auto at=staging+i*gsCompute::planeWords;
                unsigned flags=at[640*768+192];
                if(!decodeRows(reinterpret_cast<const uint8_t*>(at),at+640*512,
                    reinterpret_cast<const uint8_t*>(at+640*768),flags&1,flags&2,
                    (i/3-1)*5,g.flips+1,grid.data()+i*640*512))return;
            }
        }
    }
    if(!combined)scanlines(0,height,[&](int y){
        float sy=(y+.5f)*(lines*ny)/height-.5f;
        int j=int(sy);
        for(int x=0;x<active;++x){
            float sx=(x+.5f)*1920/active-.5f;
            int k=int(sx);
            auto row=[&](int r){
                auto at=[&](int col){
                    int plane=(r%ny)*3+col%3;
                    return grid[(plane*lines+r/ny)*640+col/3];
                };
                return lerp(unpack(at(k)),unpack(at(k+1)),sx-k);
            };
            scenePixels[y*width+margin+x]=pack(lerp(row(j),row(j+1),sy-j));
        }
    });
    if(selectorSample && hasMenu(g.flips+1,(g.display[9]&511)/160))compositeMenu();
    sceneFiltered=combined;
    sceneFrame=g.flips+1;
    ultraFrame=sceneFrame;
    ultraHeight=lines*ny;
    if(measure){
        auto ms=[](auto t){return std::chrono::duration<double,std::milli>(t).count();};
        std::fprintf(stderr,"Grid flip %u packets %zu bytes %zu prefix %zu passes %d parallel %d prep_ms %.3f samples_ms %.3f scale_ms %.3f\n",
            sceneFrame,starts.size()-1,stream.size(),starts[begin],passes-int(!shifted && !selectorSample),
            int(parallel && palRaster::rasterPool!=nullptr),ms(startSamples-startGrid),
            ms(startScale-startSamples),ms(now()-startScale));
    }
    if(verify || std::getenv("TT_TRACE_ROWS"))
        std::fprintf(stderr,"HD scene %u 1920x%d%s\n",sceneFrame,lines*ny,verify?" center verified":"");
}
}
void GraphicsBus::recordFrame(unsigned channel,Bytes data){
    if(channel==2 && !palHD::enabled){
        extern bool palStagePath3(GraphicsBus&,Bytes);
        if(palStagePath3(*this,data))return;
    }
    if(channel==3){sceneBarrier();palHD::sceneFiltered=false;}
    if(palHD::sampling)return;
    static bool sceneHD=[]{
        auto value=std::getenv("TT_SCENE_HD");
        return value && !std::strcmp(value,"1");
    }();
    if(channel==3 && palHD::enabled && (std::getenv("TT_DESKTOP_FRAMES") || (flips+1)%100==0)){
        std::fprintf(stderr,"Render %u ultra=%d geometry=%u selector=%u resolve=%d page=%u sc=%u format=%u\n",
            flips+1,int(sceneHD),palHD::sceneDraws,palHD::selectorDraws,int(palHD::resolvedBus==this),
            unsigned(display[9]&511),unsigned(gs[0x40]>>48&2047),unsigned(display[9]>>15&31));
    }
    if(sceneHD && palHD::enabled){
        try{palHD::captureScene(*this,channel);}
        catch(const std::exception& e){
            observeGif=nullptr;
            sceneHD=false;
            palHD::sceneFrame=0;
            std::fprintf(stderr,"HD scene disabled: %s\n",e.what());
        }
    }
    if(channel==3){
        palHD::sceneDraws=0;
        if(palHD::enabled && (palHD::selectorDraws>=500 || palHD::hasMenu(flips+1,(display[9]&511)/160)) && palHD::sceneFrame!=flips+1 &&
           (display[9]&511)<=160 && ((display[9]>>15)&31)<=1 && (display[2]&3)==3 &&
           ((display[10]>>44)&2047)==511 && (gs[0x40]>>48&2047)==255 &&
           !std::getenv("TT_LEGACY_FIELD")){
            palHD::scenePixels.resize(palHD::width*palHD::height);
            unsigned page=(display[9]&511)/160;
            bool separate=palHD::hasMenu(flips+1,page);
            palHD::scale(separate?palHD::underlay.data():rgb.data()+640*512*page,palHD::scenePixels.data(),256);
            if(separate)palHD::compositeMenu();
            palHD::sceneFrame=flips+1;
        }
        palHD::selectorDraws=0;
        // The overlay has already been consumed. Replaying a captured frame
        // with the same flip number must start with an empty overlay too.
        palHD::menuFrame=0;
        palHD::displayDrawFrame=0;
        palHD::selectorResolve[0]=palHD::selectorResolve[1]=0;
        if(palHD::enabled && palHD::resolvedBus){
            static std::vector<uint32_t> rows;
            if(palHD::sceneFrame!=flips+1 && !std::getenv("TT_LEGACY_FIELD") && palHD::recoverRows(*this,rows)){
                palHD::scenePixels.resize(palHD::width*palHD::height);
                palHD::scale(rows.data(),palHD::scenePixels.data(),512,palHD::lateField?-1:1,&palHD::overlay);
                palHD::sceneFrame=flips+1;
            }
            palHD::resolvedBus=nullptr;
        }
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
    static const char* ranges=std::getenv("TT_RECORD_RANGES");
    if(ranges){
        static unsigned selected=0;
        if(selected!=flips+1){
            for(auto p=ranges;*p;){
                char* next=nullptr;
                auto first=std::strtoul(p,&next,10);
                check(next!=p && first>0);
                auto last=first;
                if(*next=='-')last=std::strtoul(next+1,&next,10);
                check(last>=first && (!*next || *next==','));
                if(first<=flips+1 && flips+1<=last){selected=flips+1;break;}
                if(!*next)break;
                p=next+1;
            }
            if(selected!=flips+1)return;
        }
    }else if(!number || flips+1!=number)return;
    static std::ofstream out;
    auto write=[](auto& v){
        auto b=frameCapture::bytes(v);
        out.write(reinterpret_cast<const char*>(b.data()),b.size());
    };
    if(!out.is_open()){
        auto path=std::getenv("TT_FRAME_PATH");
        check(path && deferredPath3.empty());
        out.exceptions(std::ios::badbit|std::ios::failbit);
        std::string file=path;
        if(ranges){
            file+=std::to_string(flips+1)+".bin";
            check(!std::ifstream(file,std::ios::binary));
        }
        out.open(file,std::ios::binary);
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

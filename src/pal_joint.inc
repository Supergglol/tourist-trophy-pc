// The GS can issue a different number of batches at each subpixel.
// Publish only complete packets. A dependency flushes all published lanes.
// Never require a worker that is still in the pool's queue.
struct JointRoad {
    static constexpr unsigned bytes=4194304;
    struct Slice {
        struct Recording {
            // Optional diagnostics. Read queries only after the existing lane fence.
            ComPtr<ID3D12QueryHeap> queries;
            ComPtr<ID3D12Resource> times;
            UINT64 hz=0;
            unsigned stamps=0;
            void begin(Pal12& g,size_t rounds){
                static const bool profile=std::getenv("TT_ROAD_TIMES")!=nullptr;
                if(!profile || !rounds || rounds>256)return;
                if(!queries){
                    D3D12_QUERY_HEAP_DESC desc{D3D12_QUERY_HEAP_TYPE_TIMESTAMP,512,0};
                    Pal12::check(g.queue->GetTimestampFrequency(&hz));
                    g.buffer(times,1024,D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
                    Pal12::check(g.dev->CreateQueryHeap(&desc,IID_PPV_ARGS(&queries)));
                }
                stamps=unsigned(rounds*2);
            }
            void report(){
                if(!stamps)return;
                void* raw=nullptr;
                D3D12_RANGE span{0,stamps*sizeof(UINT64)};
                Pal12::check(times->Map(0,&span,&raw));
                auto p=static_cast<UINT64*>(raw);
                UINT64 ticks=0;
                for(unsigned j=0;j<stamps;j+=2)ticks+=p[j+1]-p[j];
                D3D12_RANGE empty{};
                times->Unmap(0,&empty);
                std::fprintf(stderr,"DX12 dispatches %u shade_ms %.4f\n",stamps/2,1000.0*ticks/hz);
                stamps=0;
            }
            ComPtr<ID3D12CommandAllocator> allocator;
            ComPtr<ID3D12GraphicsCommandList> list;
        };
        Recording recordings[2];
        bool ahead=false;
        UINT64 done=0;
        struct Range {unsigned off,size;};
        struct Step {unsigned cmd,size,tiles,src,begin,end;};
        std::vector<Step> steps;
        std::vector<Range> up;
        std::array<Range,512> down;
        unsigned reads=0,cmdUsed=0,dataUsed=0;
        void reset(){
            steps.clear();up.clear();
            reads=cmdUsed=dataUsed=0;
            ahead=false;
        }
    };
    Slice slices[9];
    std::mutex mutex;
    std::condition_variable changed;
    unsigned queued=0,workers=1;
    bool broken=false,first=false;
    void flush(){
        auto& g=dxRoad();
        try{
            // Allocator zero may still be executing the early submission.
            // The second buffer finishes the same lane on the same queue.
            auto& lane=slices[std::countr_zero(queued)];
            auto& leader=lane.recordings[lane.ahead];
            if(!leader.list){
                auto type=D3D12_COMMAND_LIST_TYPE_COMPUTE;
                Pal12::check(g.dev->CreateCommandAllocator(type,IID_PPV_ARGS(&leader.allocator)));
                Pal12::check(g.dev->CreateCommandList(0,type,leader.allocator.Get(),nullptr,IID_PPV_ARGS(&leader.list)));
                Pal12::check(leader.list->Close());
            }
            g.alloc=leader.allocator;
            g.list=leader.list;
            g.start();
            auto srv=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
            auto dest=D3D12_RESOURCE_STATE_COPY_DEST;
            auto src=D3D12_RESOURCE_STATE_COPY_SOURCE;
            g.list->SetPipelineState(g.road.Get());
            // Each lane records its successive texture versions separately.
            // A transition orders writes before the next draw, without a
            // round trip through host memory between the two dispatches.
            size_t rounds=0;
            bool read=false;
            for(unsigned i=0;i<9;++i)if(queued&(1u<<i)){
                rounds=std::max(rounds,slices[i].steps.size());
                read|=slices[i].reads!=0;
            }
            leader.begin(g,rounds);
            for(size_t n=0;n<rounds;++n){
                g.transition(g.a.Get(),Pal12::uav,dest);
                g.transition(g.commands.Get(),srv,dest);
                unsigned x=0,z=0;
                for(unsigned i=0;i<9;++i)if(queued&(1u<<i)){
                    auto& s=slices[i];
                    if(n>=s.steps.size())continue;
                    auto step=s.steps[n];
                    unsigned base=i*bytes;
                    x=std::max(x,step.tiles);
                    g.list->CopyBufferRegion(g.commands.Get(),z++*bytes,g.input.Get(),base+step.cmd,step.size);
                    unsigned from=9*bytes+base+step.src;
                    for(unsigned j=step.begin;j<step.end;++j){
                        auto r=s.up[j];
                        g.list->CopyBufferRegion(g.a.Get(),base+r.off,g.input.Get(),from,r.size);
                        from+=r.size;
                    }
                }
                g.transition(g.commands.Get(),dest,srv);
                g.transition(g.a.Get(),dest,Pal12::uav);
                if(leader.stamps)g.list->EndQuery(leader.queries.Get(),D3D12_QUERY_TYPE_TIMESTAMP,UINT(2*n));
                g.list->Dispatch(x,1,z);
                if(leader.stamps)g.list->EndQuery(leader.queries.Get(),D3D12_QUERY_TYPE_TIMESTAMP,UINT(2*n+1));
                static const bool trace=std::getenv("TT_GRID_TIMINGS")!=nullptr;
                if(trace)std::fprintf(stderr,"Joint tiles %u lanes %u mask %x\n",x,z,queued);
            }
            if(read)g.transition(g.a.Get(),Pal12::uav,src);
            for(unsigned i=0;i<9;++i)if(queued&(1u<<i)){
                auto& s=slices[i];
                for(unsigned j=0;j<s.reads;++j){
                    auto r=s.down[j];
                    unsigned at=i*bytes+r.off;
                    g.list->CopyBufferRegion(g.read.Get(),at,g.a.Get(),at,r.size);
                }
            }
            if(read)g.transition(g.a.Get(),src,Pal12::uav);
            if(leader.stamps)g.list->ResolveQueryData(leader.queries.Get(),D3D12_QUERY_TYPE_TIMESTAMP,
                0,leader.stamps,leader.times.Get(),0);
            auto done=g.submit();
            for(unsigned i=0;i<9;++i)if(queued&(1u<<i))slices[i].done=done;
            first=false;
        }catch(HRESULT){broken=true;}
        queued=0;
        changed.notify_all();
    }
    void publish(){
        std::lock_guard lock(mutex);
        if(broken)throw HRESULT(E_FAIL);
        queued|=1u<<sampleIndex;
        if(std::popcount(queued)>=workers)flush();
        if(broken)throw HRESULT(E_FAIL);
    }
    void wait(){
        std::unique_lock lock(mutex);
        unsigned bit=1u<<sampleIndex;
        if(queued&bit){
            static const int overrideUs=[]{
                auto p=std::getenv("TT_JOINT_US");
                return p?std::clamp(std::atoi(p),0,10000):-1;
            }();
            // The center-reuse path only has eight lanes. Waiting for all
            // of them on every field cost 2-5 ms in the PAL road traces.
            const int us=overrideUs>=0?overrideUs:(first && workers==9?500:0);
            if(us)changed.wait_for(lock,std::chrono::microseconds(us),[&]{return !(queued&bit);});
            // While another dispatch is running, collect any ready slices
            // instead of submitting a long tail of independent command lists.
            if(!us && (queued&bit) && !slices[sampleIndex].ahead){
                auto& gpu=dxRoad();
                const auto fence=gpu.serial;
                if(gpu.fence->GetCompletedValue()<fence){
                    lock.unlock();
                    Pal12::check(gpu.fence->SetEventOnCompletion(fence,nullptr));
                    lock.lock();
                }
            }
            if(queued&bit)flush();
        }
        if(broken)throw HRESULT(E_FAIL);
        auto done=slices[sampleIndex].done;
        lock.unlock();
        auto& g=dxRoad();
        if(g.fence->GetCompletedValue()<done){
            // Null event waits on this value only, outside the queue lock.
            Pal12::check(g.fence->SetEventOnCompletion(done,nullptr));
        }
        Pal12::check(g.dev->GetDeviceRemovedReason());
        for(auto& rec:slices[sampleIndex].recordings)rec.report();
    }
    void startEarly(unsigned triangles){
        static const int threshold=[]{
            auto p=std::getenv("TT_EARLY_ROADS");
            // Publish at the next dependency. Other lanes can join while
            // the queue is busy, without a timed barrier.
            return p?std::max(std::atoi(p),0):0;
        }();
        auto& s=slices[sampleIndex];
        if(!threshold || triangles<unsigned(threshold) || s.ahead || s.steps.empty())return;
        std::lock_guard lock(mutex);
        if(broken)throw HRESULT(E_FAIL);
        queued|=1u<<sampleIndex;
        flush();
        if(broken)throw HRESULT(E_FAIL);
        // Keep the command and texture cursors past the in-flight data.
        // Color and Z stay resident. The final fence retires both lists.
        s.steps.clear();
        s.up.clear();
        s.ahead=true;
    }
    void cancel(){
        try{wait();}catch(HRESULT){std::lock_guard lock(mutex);broken=true;}
        slices[sampleIndex].reset();
    }
    void submitAndWait(){
        publish();
        wait();
        slices[sampleIndex].reset();
    }
};
JointRoad joint;

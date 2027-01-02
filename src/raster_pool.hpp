#pragma once
#include <atomic>
#include <thread>
#include <execution>
#include <vector>
#include <cstdlib>
namespace palRaster {
// Only a successful acquire claim gives access to the current callback.
// Delayed idle threads are never part of a completion barrier.
class RasterPool {
    alignas(64) std::atomic<int> available{0};
    alignas(64) std::atomic<int> remaining{0};
    alignas(64) void* context{};
    void (*invoke)(void*,int){};
    std::vector<std::thread> threads;
    void consume(){
        int n=available.load(std::memory_order_relaxed);
        while(n>0){
            if(!available.compare_exchange_weak(n,n-1,std::memory_order_acquire))continue;
            invoke(context,n-1);
            if(remaining.fetch_sub(1,std::memory_order_acq_rel)==1)remaining.notify_one();
            n=available.load(std::memory_order_relaxed);
        }
    }
    void stop(){
        available.store(-1);
        available.notify_all();
        for(auto& thread:threads)thread.join();
    }
public:
    RasterPool(){
        auto limit=std::min(12u,std::thread::hardware_concurrency());
        if(auto setting=std::getenv("TT_POOL"))limit=std::clamp(unsigned(std::atoi(setting)),1u,limit?limit:1u);
        try{
            for(unsigned i=1;i<limit;++i)threads.emplace_back([this]{
                for(;;){
                    available.wait(0);
                    if(available.load()<0)return;
                    consume();
                }
            });
        }catch(...){stop();throw;}
    }
    ~RasterPool(){stop();}
    template<class Iterator,class F> void run(Iterator first,Iterator last,F fn){
        struct Task {Iterator first;F& fn;} task{first,fn};
        context=&task;
        invoke=[](void* data,int i){
            auto& t=*static_cast<Task*>(data);
            t.fn(t.first[i]);
        };
        remaining.store(int(last-first),std::memory_order_relaxed);
        available.store(int(last-first),std::memory_order_release);
        available.notify_all();
        consume();
        for(int n;(n=remaining.load(std::memory_order_acquire));)remaining.wait(n);
    }
};
inline thread_local RasterPool* rasterPool=nullptr;
inline thread_local bool sampleWorker=false;
template<class Iterator,class F> void rasterFor(Iterator first,Iterator last,F fn){
    if(sampleWorker)std::for_each(first,last,fn);
    else if(rasterPool)rasterPool->run(first,last,fn);
    else std::for_each(std::execution::par,first,last,fn);
}
}

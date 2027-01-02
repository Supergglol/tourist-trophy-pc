#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <memory>
#include <mmsystem.h>
#pragma comment(lib,"winmm.lib")

// Independent presentation clock. No callbacks to CORE or changes to its timebase.
class PalPresenter {
    using Clock=std::chrono::steady_clock;
    using Image=std::vector<uint32_t>;
    std::mutex guard;
    std::condition_variable_any ready;
    std::shared_ptr<const Image> latest;
    std::shared_ptr<Image> buffers[4];
    uint64_t serial=0;
    std::jthread worker;
    void loop(HWND window,std::stop_token stop){
        auto report=Clock::now();
        uint64_t shown=0,count=0,changed=0,missed=0;
        const bool measure=std::getenv("TT_TIMINGS")!=nullptr;
        std::shared_ptr<const Image> previous;
        timeBeginPeriod(1);
        while(!stop.stop_requested()){
            std::shared_ptr<const Image> current;
            {
                std::unique_lock lock(guard);
                ready.wait(lock,stop,[&]{return serial!=shown;});
                if(stop.stop_requested())break;
                missed+=serial-shown-1;
                shown=serial;
                current=latest;
            }
            if(auto dc=GetDC(window)){
                drawPal(window,dc,current->data(),false);
                GdiFlush();
                ReleaseDC(window,dc);
                ++count;
                if(measure){
                    if(!previous || *previous!=*current)++changed;
                    previous=current;
                }
            }
            auto now=Clock::now();
            if(measure && now-report>=std::chrono::seconds(2)){
                const auto seconds=std::chrono::duration<double>(now-report).count();
                palPresentedTenths.store(unsigned(10.0*count/seconds+0.5),std::memory_order_relaxed);
                std::ofstream out("pal-present.log",std::ios::app);
                out<<GetTickCount64()<<" ms presentations/s "<<count/seconds
                   <<" changed_images/s "<<changed/seconds<<" superseded "<<missed<<"\n";
                report=now;count=changed=missed=0;
            }
        }
        timeEndPeriod(1);
    }
public:
    void submit(HWND window,Image& image,bool keepScanout){
        std::shared_ptr<Image> next;
        for(auto& buffer:buffers){
            if(!buffer)buffer=std::make_shared<Image>();
            if(buffer.use_count()==1){next=buffer;break;}
        }
        if(!next)next=std::make_shared<Image>();
        if(keepScanout)*next=image;
        else{
            next->resize(image.size());
            next->swap(image);
        }
        {
            std::lock_guard lock(guard);
            latest=std::move(next);
            ++serial;
        }
        ready.notify_one();
        if(!worker.joinable())worker=std::jthread([this,window](std::stop_token stop){loop(window,stop);});
    }
    void close(){
        if(worker.joinable()){worker.request_stop();worker.join();}
    }
};

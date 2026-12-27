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
    struct Pair {
        std::shared_ptr<const Image> before,after;
        Clock::time_point stamp;
        bool smooth=false;
    };
    std::mutex guard;
    std::condition_variable_any ready;
    Pair pair;
    std::shared_ptr<Image> buffers[4];
    std::jthread worker;
    static void tween(Image& dst,const Image& a,const Image& b,int t){
        const auto factor=_mm_set1_epi16(short(t)),zero=_mm_setzero_si128();
        auto mix=[&](__m128i x,__m128i y){
            return _mm_add_epi16(x,_mm_srai_epi16(_mm_add_epi16(_mm_set1_epi16(32),
                _mm_mullo_epi16(_mm_sub_epi16(y,x),factor)),6));
        };
        for(size_t i=0;i<a.size();i+=4){
            auto x=_mm_loadu_si128((const __m128i*)(a.data()+i));
            auto y=_mm_loadu_si128((const __m128i*)(b.data()+i));
            auto v=_mm_packus_epi16(mix(_mm_unpacklo_epi8(x,zero),_mm_unpacklo_epi8(y,zero)),
                mix(_mm_unpackhi_epi8(x,zero),_mm_unpackhi_epi8(y,zero)));
            _mm_storeu_si128((__m128i*)(dst.data()+i),v);
        }
    }
    void loop(HWND window,std::stop_token stop){
        Image temp(1920*1080);
        auto origin=Clock::now(),report=origin;
        unsigned tick=0,count=0;
        timeBeginPeriod(1);
        Clock::time_point shown{};
        while(!stop.stop_requested()){
            Pair current;
            {
                std::unique_lock lock(guard);
                ready.wait(lock,stop,[&]{return pair.smooth || pair.stamp!=shown;});
                if(stop.stop_requested())break;
                current=pair;
                shown=current.stamp;
            }
            auto now=Clock::now();
            auto pixels=current.after->data();
            int t=std::clamp(int(std::chrono::duration<double>(now-current.stamp).count()*1600),0,64);
            if(current.before && current.smooth && t<64){
                tween(temp,*current.before,*current.after,t);
                pixels=temp.data();
            }
            if(auto dc=GetDC(window)){
                drawPal(window,dc,pixels,false);
                GdiFlush();
                ReleaseDC(window,dc);
                ++count;
            }
            if(now-report>=std::chrono::seconds(2)){
                if(std::getenv("TT_TIMINGS")){
                    std::ofstream out("pal-present.log",std::ios::app);
                    out<<GetTickCount64()<<" ms presentations/s "<<count/std::chrono::duration<double>(now-report).count()<<"\n";
                }
                report=now;count=0;
            }
            if(!current.smooth)continue;
            auto deadline=origin+std::chrono::nanoseconds(++tick*1000000000ull/60);
            if(Clock::now()>deadline+std::chrono::milliseconds(17)){origin=Clock::now();tick=0;}
            else std::this_thread::sleep_until(deadline);
        }
        timeEndPeriod(1);
    }
public:
    void submit(HWND window,Image& image,bool smooth,bool keepScanout){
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
            pair={pair.after,std::move(next),Clock::now(),smooth};
        }
        ready.notify_one();
        if(!worker.joinable())worker=std::jthread([this,window](std::stop_token stop){loop(window,stop);});
    }
    void close(){
        if(worker.joinable()){worker.request_stop();worker.join();}
    }
};

#pragma once
#define NOMINMAX
#include <windows.h>
#include <cstdlib>
#include <cwchar>
#include <atomic>
#include <vector>
#include "selector_hd.hpp"
#include "pal_wide.hpp"

// Diagnostic output of the PAL display register. No image file is read.
static HWND palWindow;
// Only expand the active area when the guest is supplying anamorphic 16:9.
static std::atomic_bool palAnamorphic=false;
static std::atomic_bool showGraphics=false;
static std::atomic<const wchar_t*> renderLabel{L"PAL"};
static std::atomic<unsigned> palPresentedTenths{};
static std::vector<uint32_t> scanout;
static bool nativePalOutput(){
    static const bool enabled=std::getenv("TT_NATIVE_FAST")!=nullptr;
    return enabled;
}
static void drawPal(HWND h,HDC dc,const uint32_t* pixels,bool printing){
        BITMAPINFO info{};
        auto& b=info.bmiHeader;
        b.biSize=sizeof b;b.biWidth=1920;b.biHeight=-1080;b.biPlanes=1;b.biBitCount=32;
        RECT r{};GetClientRect(h,&r);
        if(nativePalOutput() && palAnamorphic && !printing){
            static thread_local std::vector<uint32_t> wide(1920*1080);
            palWide::scale(pixels,wide.data());
            if(r.right==1920 && r.bottom==1080)
                SetDIBitsToDevice(dc,0,0,1920,1080,0,0,0,1080,wide.data(),&info,DIB_RGB_COLORS);
            else{
                SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
                StretchDIBits(dc,0,0,r.right,r.bottom,0,0,1920,1080,wide.data(),&info,DIB_RGB_COLORS,SRCCOPY);
            }
        }else if(nativePalOutput()){
            b.biWidth=640;b.biHeight=-512;
            if(printing){
                SetDIBitsToDevice(dc,0,0,640,512,0,0,0,512,pixels,&info,DIB_RGB_COLORS);
                return;
            }
            const int w=palAnamorphic?r.right:std::min(r.right,r.bottom*4/3);
            const int x=(r.right-w)/2;
            if(x){
                PatBlt(dc,0,0,x,r.bottom,BLACKNESS);
                PatBlt(dc,x+w,0,r.right-w-x,r.bottom,BLACKNESS);
            }
            SetStretchBltMode(dc,COLORONCOLOR);
            StretchDIBits(dc,x,0,w,r.bottom,0,0,640,512,pixels,&info,DIB_RGB_COLORS,SRCCOPY);
        }else if(!printing && palAnamorphic){
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
            StretchDIBits(dc,0,0,r.right,r.bottom,palHD::margin,0,palHD::active,palHD::height,
                          pixels,&info,DIB_RGB_COLORS,SRCCOPY);
        }else if(printing || (r.right==1920 && r.bottom==1080))
            SetDIBitsToDevice(dc,0,0,1920,1080,0,0,0,1080,pixels,&info,DIB_RGB_COLORS);
        else{
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
            StretchDIBits(dc,0,0,r.right,r.bottom,0,0,1920,1080,pixels,&info,DIB_RGB_COLORS,SRCCOPY);
        }
        if(!printing && showGraphics){
            auto label=renderLabel.load();
            wchar_t rate[128]{};
            const auto fps=palPresentedTenths.load(std::memory_order_relaxed);
            if(fps && std::swprintf(rate,128,L"%ls | %u.%u FPS presentados ",label,fps/10,fps%10)>0)
                label=rate;
            auto saved=SaveDC(dc);
            SetBkColor(dc,RGB(14,18,24));SetTextColor(dc,RGB(230,246,255));
            TextOutW(dc,12,12,label,lstrlenW(label));
            if(saved)RestoreDC(dc,saved);
        }
}
#include "pal_presenter.hpp"
static PalPresenter presenter;
static bool presenting=false;
static LRESULT CALLBACK palProc(HWND h,UINT msg,WPARAM key,LPARAM data){
    if(msg==WM_KEYDOWN && key==VK_F9 && !(data&(1L<<30))){
        showGraphics=!showGraphics;
        return 0;
    }
    if(msg==WM_KEYDOWN && key==VK_F10 && !(data&(1L<<30))){
        palAnamorphic=!palAnamorphic;
        return 0;
    }
    if((msg==WM_KEYDOWN && key==VK_ESCAPE) || msg==WM_CLOSE){presenter.close();DestroyWindow(h);return 0;}
    if(msg==WM_DESTROY){presenter.close();PostQuitMessage(0);return 0;}
    if(msg==WM_PAINT || msg==WM_PRINTCLIENT){
        PAINTSTRUCT ps{};
        auto dc=msg==WM_PAINT?BeginPaint(h,&ps):reinterpret_cast<HDC>(key);
        if(msg==WM_PRINTCLIENT || !presenting)drawPal(h,dc,scanout.data(),msg==WM_PRINTCLIENT);
        if(msg==WM_PAINT)EndPaint(h,&ps);
        return 0;
    }
    return DefWindowProcW(h,msg,key,data);
}
static void pumpPal(){
    MSG msg;
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
        if(msg.message==WM_QUIT)std::exit(0);
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
}
static void showPal(const uint32_t* pixels,unsigned number){
    const bool fast=nativePalOutput();
    static const char* audit=interactivePal?nullptr:std::getenv("TT_DESKTOP_FRAMES");
    // Optional consecutive route-test frames. Keep only the requested BMPs
    // and measure guest + rendering time between completed compositions.
    static const unsigned burst=[]{
        auto value=std::getenv("TT_DESKTOP_BURST");
        return value?std::clamp(unsigned(std::strtoul(value,nullptr,10)),1u,120u):1u;
    }();
    bool save=false;
    bool following=false;
    if(audit){
        bool render=false;
        for(auto p=audit;*p;){
            char* next=nullptr;
            auto n=std::strtoul(p,&next,10);
            if(n==number)save=true;
            render|=number>=n && number-n<burst;
            following|=number+1>=n && number+1-n<burst;
            if(*next!=',')break;
            p=next+1;
        }
        if(!render){palHD::enabled=following && !fast;return;}
    }
    if(scanout.empty())scanout.resize(fast?640*512:1920*1080);
    if(!audit && !palWindow){
        palAnamorphic=std::getenv("TT_WIDE_OUTPUT")!=nullptr;
        WNDCLASSW cls{};
        cls.lpfnWndProc=palProc;cls.lpszClassName=L"TTBootPAL";
        cls.hInstance=GetModuleHandleW(nullptr);cls.hCursor=LoadCursor(nullptr,IDC_ARROW);
        require(RegisterClassW(&cls)!=0);
        SetProcessDPIAware();
        int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);
        int unit=std::min({120,w/16,h/9});
        palWindow=CreateWindowW(cls.lpszClassName,L"Tourist Trophy | PAL",WS_POPUP,
            (w-unit*16)/2,(h-unit*9)/2,unit*16,unit*9,nullptr,nullptr,cls.hInstance,nullptr);
        require(palWindow!=nullptr);
        ShowWindow(palWindow,SW_SHOW);
    }
    using Clock=std::chrono::steady_clock;
    const auto entered=Clock::now();
    static auto next=entered;
    static uint64_t previous=palScanoutField;
    const auto interval=PalVideo::scanoutInterval(previous,palScanoutField);
    previous=palScanoutField;
    if(interval.count()==0 || number==127)next=Clock::now();
    else next+=interval;
    while(Clock::now()<next){pumpPal();std::this_thread::sleep_until(std::min(next,Clock::now()+std::chrono::milliseconds(2)));}
    if(Clock::now()>next+PalVideo::period)next=Clock::now();
    pumpPal();
    const auto prepared=Clock::now();
    palHD::enabled=!fast;
    static std::vector<uint32_t> composed(fast?0:palHD::width*palHD::height);
    // A completed HD scene is immutable until we return to the producer.
    // Feed it directly to the synchronous filter, saving a full 1080p copy.
    const bool scene=!fast && number==palHD::sceneFrame && palHD::scenePixels.size()==composed.size();
    auto source=fast?nullptr:scene?palHD::scenePixels.data():palHD::directVideo(number);
    const bool direct=fast || source || palHD::display(composed.data(),number);
    auto label=fast?L" Ultra rendimiento | PAL 640 x 512 ":scene && number==palHD::ultraFrame
        ?(palHD::ultraHeight==1536?L" Ultra 3D  1920 x 1536 ":L" Ultra 3D  1920 x 1280 ")
        :scene?L" HD 3D ":direct?L" PAL 2D / Video HD ":L" PAL base ";
    if(renderLabel.exchange(label)!=label)
        std::cerr<<"Scanout "<<number<<" "<<(fast?"Native":scene && number==palHD::ultraFrame?"Ultra":scene?"HD":direct?"2D":"base")
                 <<" sample_height "<<(scene && number==palHD::ultraFrame?palHD::ultraHeight:0)<<std::endl;
    if(!direct){
        bool doubled=true;
        for(int y=0;y<512 && doubled;y+=2)
            doubled=!std::memcmp(pixels+y*640,pixels+(y+1)*640,640*4);
        palHD::render(pixels,composed.data(),doubled);
    }
    else if(!fast && (number==420 || number==170))std::cerr<<"HD GS 1440x1080 flip "<<number<<std::endl;
    const auto filtered=Clock::now();
    if(fast)std::copy_n(pixels,640*512,scanout.data());
    else if(scene && palHD::sceneFiltered)scanout.swap(palHD::scenePixels);
    else palHD::finishTo(source?source:composed.data(),scanout.data());
    if(audit){
        static Clock::time_point resumed{};
        static unsigned lastNumber=0;
        auto completed=Clock::now();
        if(burst>1 && lastNumber+1==number && lastNumber){
            auto ms=[](Clock::duration d){return std::chrono::duration<double,std::milli>(d).count();};
            std::cerr<<"RouteWork "<<number<<" guest_render_ms "<<ms(entered-resumed)
                     <<" compose_ms "<<ms(completed-prepared)<<" wait_ms "<<ms(prepared-entered)
                     <<" work_ms "<<ms(entered-resumed+completed-prepared)<<std::endl;
        }
        if(save){
        std::ofstream out("desktop-"+std::to_string(number)+".bmp",std::ios::binary);
        const uint32_t w=fast?640:1920,h=fast?512:1080,bytes=w*h*4;
        uint32_t header[]={54+bytes,0,54,40,w,uint32_t(-int(h)),0x200001,0,bytes,0,0,0,0};
        out.write("BM",2).write(reinterpret_cast<char*>(header),sizeof header)
           .write(reinterpret_cast<const char*>(scanout.data()),bytes);
        require(bool(out));
        std::cerr<<"Desktop flip "<<number<<" direct "<<direct<<" scene "<<scene<<std::endl;
        }
        palHD::enabled=following && !fast;
        lastNumber=number;
        resumed=Clock::now();
        return;
    }
    const auto composedAt=Clock::now();
    if(number>126 && (interactivePal || std::getenv("TT_PRESENT"))){
        presenting=true;
        presenter.submit(palWindow,scanout,!interactivePal);
        immediatePadFrame=false;
    }else{
        InvalidateRect(palWindow,nullptr,FALSE);UpdateWindow(palWindow);
    }
    static const bool measure=std::getenv("TT_TIMINGS")!=nullptr;
    if(measure){
        // Wall-clock averages per scanout. Outside includes all guest work
        // and any host processing between consecutive showPal calls.
        static auto last=entered;
        static unsigned samples=0,directCount=0;
        static double outside=0,pacing=0,compose=0,filter=0,submit=0;
        const auto done=Clock::now();
        auto ms=[](Clock::duration d){return std::chrono::duration<double,std::milli>(d).count();};
        outside+=ms(entered-last);pacing+=ms(prepared-entered);compose+=ms(filtered-prepared);
        filter+=ms(composedAt-filtered);submit+=ms(done-composedAt);
        last=done;++samples;directCount+=direct;
        if(number%50==0){
            std::ofstream out("pal-scanout.log",std::ios::app);
            out<<GetTickCount64()<<" ms flip "<<number<<" samples "<<samples<<" direct "<<directCount
               <<" outside_ms "<<outside/samples<<" pacing_pump_ms "<<pacing/samples
               <<" compose_ms "<<compose/samples<<" filter_ms "<<filter/samples
               <<" submit_ms "<<submit/samples<<"\n";
            samples=directCount=0;
            outside=pacing=compose=filter=submit=0;
        }
    }
}
static void waitPal(){
    SetWindowTextW(palWindow,L"Tourist Trophy | Fin de la prueba PAL - Esc para salir");
    for(;;){pumpPal();WaitMessage();}
}

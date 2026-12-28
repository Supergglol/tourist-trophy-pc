#pragma once
#define NOMINMAX
#include <windows.h>
#include <cstdlib>
#include <vector>
#include "selector_hd.hpp"

// Diagnostic output of the PAL display register. No image file is read.
static HWND palWindow;
static std::vector<uint32_t> scanout(1920*1080);
static void drawPal(HWND h,HDC dc,const uint32_t* pixels,bool printing){
        BITMAPINFO info{};
        auto& b=info.bmiHeader;
        b.biSize=sizeof b;b.biWidth=1920;b.biHeight=-1080;b.biPlanes=1;b.biBitCount=32;
        RECT r{};GetClientRect(h,&r);
        if(printing || (r.right==1920 && r.bottom==1080))
            SetDIBitsToDevice(dc,0,0,1920,1080,0,0,0,1080,pixels,&info,DIB_RGB_COLORS);
        else{
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,nullptr);
            StretchDIBits(dc,0,0,r.right,r.bottom,0,0,1920,1080,pixels,&info,DIB_RGB_COLORS,SRCCOPY);
        }
}
#include "pal_presenter.hpp"
static PalPresenter presenter;
static bool presenting=false;
static LRESULT CALLBACK palProc(HWND h,UINT msg,WPARAM key,LPARAM data){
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
    if(!palWindow){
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
    static auto next=Clock::now();
    static uint64_t previous=palScanoutField;
    const auto interval=PalVideo::scanoutInterval(previous,palScanoutField);
    previous=palScanoutField;
    if(interval.count()==0 || number==127)next=Clock::now();
    else next+=interval;
    while(Clock::now()<next){pumpPal();std::this_thread::sleep_until(std::min(next,Clock::now()+std::chrono::milliseconds(2)));}
    if(Clock::now()>next+PalVideo::period)next=Clock::now();
    pumpPal();
    bool doubled=true;
    for(int y=0;y<512 && doubled;y+=2)
        doubled=!std::memcmp(pixels+y*640,pixels+(y+1)*640,640*4);
    palHD::enabled=true;
    if(!palHD::display(scanout.data(),number))palHD::render(pixels,scanout.data(),doubled);
    else if(number==420 || number==170)std::cerr<<"HD GS 1440x1080 flip "<<number<<std::endl;
    palHD::finish(scanout.data());
    if(number>126 && (interactivePal || std::getenv("TT_PRESENT"))){
        presenting=true;
        const bool smooth=!interactivePal && !std::getenv("TT_NATIVE_PRESENT") &&
                          number>127 && number!=347 && !immediatePadFrame;
        presenter.submit(palWindow,scanout,smooth,!interactivePal);
        immediatePadFrame=false;
        return;
    }
    InvalidateRect(palWindow,nullptr,FALSE);UpdateWindow(palWindow);
}
static void waitPal(){
    SetWindowTextW(palWindow,L"Tourist Trophy | Fin de la prueba PAL - Esc para salir");
    for(;;){pumpPal();WaitMessage();}
}

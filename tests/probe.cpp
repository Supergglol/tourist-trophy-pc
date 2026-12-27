#include "ranges_test.hpp"
#include "iop_inventory.hpp"
#include "../src/pal_window.hpp"
static void capturePal(const char* path){
    if(!std::getenv("TT_CAPTURE_PAL"))return;
    auto windowDC=GetDC(palWindow);
    auto dc=CreateCompatibleDC(windowDC);
    auto bitmap=CreateCompatibleBitmap(windowDC,1920,1080);
    require(windowDC && dc && bitmap);
    auto prev=SelectObject(dc,bitmap);
    SendMessageW(palWindow,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
    for(unsigned i=0;i<scanout.size();i+=1543){
        auto rgb=GetPixel(dc,i%1920,i/1920);
        auto pixel=scanout[i];
        require(rgb==RGB(pixel>>16,pixel>>8,pixel));
    }
    SelectObject(dc,prev);
    DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(palWindow,windowDC);
    BITMAPINFOHEADER info{};
    info.biSize=sizeof info;info.biWidth=1920;info.biHeight=-1080;
    info.biPlanes=1;info.biBitCount=32;
    BITMAPFILEHEADER header{};
    header.bfType=0x4d42;header.bfOffBits=sizeof header+sizeof info;
    header.bfSize=header.bfOffBits+1920*1080*4;
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(&header),sizeof header);
    out.write(reinterpret_cast<const char*>(&info),sizeof info);
    out.write(reinterpret_cast<const char*>(scanout.data()),1920*1080*4);
    require(bool(out));
}
static void verifyFrame(const uint32_t* pixels,unsigned number){
    showPal(pixels,number);
    if(number==128)capturePal("pal-128.bmp");
    if(number==170)capturePal("pal-170.bmp");
    if(padSequence){
        if(number>=1145 && number<=1148){
            auto path="pal-"+std::to_string(number)+".bmp";
            capturePal(path.c_str());
        }
        if(number>=1659 && (number-1659)%75==0 && std::getenv("TT_BIKE_SWEEP")){
            auto path="bike-sweep-"+std::to_string(number)+".bmp";
            capturePal(path.c_str());
        }
        if(number==419)capturePal("pal-419.bmp");
        if(number==420)capturePal("pal-420.bmp");
        if(number==434)capturePal("pal-434.bmp");
        if(number==489)capturePal("pal-489.bmp");
        if(number==505)capturePal("pal-505.bmp");
        if(number==620)capturePal("pal-620.bmp");
        if(number==819)capturePal("pal-819.bmp");
        if(number==900)capturePal("pal-900.bmp");
        if(number==930)capturePal("pal-930.bmp");
        if(number==1149)capturePal("pal-1149.bmp");
        if(number==1174)capturePal("pal-1174.bmp");
        if(number==1199)capturePal("pal-1199.bmp");
        if(number==1429)capturePal("pal-1429.bmp");
        if(number==1569)capturePal("pal-1569.bmp");
        if(number==1619)capturePal("pal-1619.bmp");
        if(number==1659)capturePal("pal-1659.bmp");
        if(number>=1655 && number<=1658){
            auto path="pal-"+std::to_string(number)+".bmp";
            capturePal(path.c_str());
        }
        if(number==2040)capturePal("pal-2040.bmp");
        if(number==2110)capturePal("pal-2110.bmp");
        if(number==2155)capturePal("pal-2155.bmp");
        if(number==2156)capturePal("pal-2156.bmp");
        if(number==2200)capturePal("pal-2200.bmp");
        if(number==2250)capturePal("pal-2250.bmp");
        if(number==1920)capturePal("pal-1920.bmp");
        if(number==1759)capturePal("pal-1759.bmp");
    }
    if(number==14 || number==126){
            RECT client{};GetClientRect(palWindow,&client);
            if(client.right!=1920 || client.bottom!=1080){capturePal("pal-check.bmp");return;}
            auto dc=GetDC(palWindow);
            require(dc!=nullptr);
            unsigned visible=0;
            for(unsigned i=0;i<scanout.size();i+=1543){
                auto color=GetPixel(dc,i%1920,i/1920);
                require(color!=CLR_INVALID && (scanout[i]&0xffffff)==color);
                visible+=color!=0;
            }
            ReleaseDC(palWindow,dc);
            if(number==14)require(visible>0);
            if(number==126)require(visible==0);
            std::cerr<<"GDI pixels verified, visible samples "<<visible<<std::endl;
    }
}
#ifdef TT_DESKTOP
int checkPalPad(const std::filesystem::path& path){
    std::ofstream log(path);
    if(!log)return 4;
    pad::LiveInput live;
    bool seen=false;
    std::array<bool,XUSER_MAX_COUNT> connected{};
    std::array<std::array<uint8_t,32>,XUSER_MAX_COUNT> previous{};
    auto start=GetTickCount64();
    while(GetTickCount64()-start<10000){
        for(unsigned i=0;i<XUSER_MAX_COUNT;++i){
            XINPUT_GAMEPAD state{};
            bool keys=false;
            bool ok=live.read(i,state,keys) && !keys;
            auto report=pad::encode(state);
            if(ok!=connected[i] || (ok && report!=previous[i])){
                log<<GetTickCount64()-start<<" ms XInput "<<i;
                if(ok){
                    seen=true;
                    log<<" DS2";
                    for(int j=2;j<8;++j)log<<" "<<unsigned(report[j]);
                }else log<<" desconectado";
                log<<std::endl;
                connected[i]=ok;
                previous[i]=report;
            }
        }
        Sleep(16);
    }
    if(!seen)log<<"Sin mando XInput\n";
    return seen?0:3;
}
int runPalDesktop(bool bootTest){
    std::atexit(selectorAudio::close);
    if(bootTest){
        padSequence=std::getenv("TT_PAD_SEQUENCE")!=nullptr;
        testFlow(true);return 0;
    }
    interactivePal=true;
    presentFrame=showPal;
    testFlow(true);
    waitPal();
    return 0;
}
#else
#ifdef CORE_PASS
#include "pal_services.hpp"
#endif
int main(int argc,char** argv){
#ifdef CORE_PASS
    if(argc==2 && !std::strcmp(argv[1],"--pal-services"))return checkPalServices();
#endif
    std::atexit(selectorAudio::close);
    padSequence=argc==2 && (std::strcmp(argv[1],"--live-test")==0 || std::strcmp(argv[1],"--stream")==0)
        && GetEnvironmentVariableA("TT_PAD_SEQUENCE",nullptr,0)>1;
    if(argc==2 && !std::strcmp(argv[1],"--iop-inventory")){
        checkIopInventory();return 0;
    }
    if(argc==2 && !std::strcmp(argv[1],"--live")){
        interactivePal=true;presentFrame=showPal;testFlow(true);waitPal();return 0;
    }
    if(argc==2 && (!std::strcmp(argv[1],"--window") || !std::strcmp(argv[1],"--window-test") || !std::strcmp(argv[1],"--live-test"))){
        presentFrame=std::strcmp(argv[1],"--window")?verifyFrame:showPal;
        testFlow(!std::strcmp(argv[1],"--live-test"));
        if(!std::strcmp(argv[1],"--live-test"))capturePal("pal-last.bmp");
        if(std::strcmp(argv[1],"--window")){
            DestroyWindow(palWindow);
            return 0;
        }
        waitPal();
        return 0;
    }
    if(argc==2 && !std::strcmp(argv[1],"--stream")){
        if(std::getenv("TT_TRACE_WINDOW"))presentFrame=verifyFrame;
        testFlow(true);
        if(palWindow){capturePal("pal-last.bmp");DestroyWindow(palWindow);}
        return 0;
    }
    testRanges();
    for(uint32_t x:{0u,1u,0x7fffffffu,0x80000000u,0xffffffffu}){
        State s;
        s.value=x;
        s.hi[2]=123;
        s.lo[31]=0x12345678;
        block_1000230(s);
        uint64_t expected=x;
        if(x>=0x80000000u) expected|=0xffffffff00000000ull;
        if(s.lo[2]!=expected || s.pc!=0x12345678 || s.hi[2]!=123) return 1;
        s.lo[31]=0x4000;
        block_1000240(s);
        if(s.lo[2]!=0x1043984 || s.pc!=0x4000 || s.hi[2]!=123) return 2;
    }
    std::cout<<"Two blocks passed, five input pairs\n";
}
#endif

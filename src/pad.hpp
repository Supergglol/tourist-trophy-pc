#pragma once
#define NOMINMAX
#include <windows.h>
#include <Xinput.h>
#include <thread>
#include <mutex>
#include <chrono>
#pragma comment(lib,"xinput.lib")
namespace pad {
// Sample independently of slow EE fields. A short press survives until
// the next DS2 report. Sticks and held buttons always use the latest state.
struct Sample {
    XINPUT_GAMEPAD current{};
    WORD pressed=0;
    BYTE leftEdge=0,rightEdge=0;
    bool connected=false;
    void update(const XINPUT_GAMEPAD* p){
        if(!p){*this={};return;}
        pressed|=p->wButtons & ~current.wButtons;
        // DS2 analog mode 0x73 reports L2/R2 as digital buttons.
        if(p->bLeftTrigger>30 && current.bLeftTrigger<=30)leftEdge=p->bLeftTrigger;
        if(p->bRightTrigger>30 && current.bRightTrigger<=30)rightEdge=p->bRightTrigger;
        current=*p;
        connected=true;
    }
    bool take(XINPUT_GAMEPAD& out){
        out=current;
        out.wButtons|=pressed;
        out.bLeftTrigger=std::max(out.bLeftTrigger,leftEdge);
        out.bRightTrigger=std::max(out.bRightTrigger,rightEdge);
        leftEdge=rightEdge=0;
        pressed=0;
        return connected;
    }
};
template<class Down> XINPUT_GAMEPAD keyboardState(Down down){
    XINPUT_GAMEPAD p{};
    constexpr int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_BACK,'C','V',
                          'Q','E',0,0,'W','S',VK_SPACE,'T'};
    for(unsigned i=0;i<16;++i)if(keys[i] && down(keys[i]))p.wButtons|=WORD(1u<<i);
    p.bLeftTrigger=down('Z')?255:0;
    p.bRightTrigger=down('X')?255:0;
    p.sThumbLX=short((int(down('D'))-int(down('A')))*32767);
    return p;
}
class LiveInput {
    std::mutex guard;
    Sample pads[XUSER_MAX_COUNT]{};
    Sample keyboard;
    std::jthread worker;
public:
    LiveInput():worker([this](std::stop_token stop){
        using namespace std::chrono;
        steady_clock::time_point retry[XUSER_MAX_COUNT]{};
        while(!stop.stop_requested()){
            auto now=steady_clock::now();
            for(unsigned i=0;i<XUSER_MAX_COUNT;++i){
                if(now<retry[i])continue;
                XINPUT_STATE state{};
                bool ok=XInputGetState(i,&state)==ERROR_SUCCESS;
                if(!ok)retry[i]=now+milliseconds(500);
                std::lock_guard lock(guard);
                pads[i].update(ok?&state.Gamepad:nullptr);
            }
            DWORD owner=0;
            GetWindowThreadProcessId(GetForegroundWindow(),&owner);
            {
                std::lock_guard lock(guard);
                bool enabled=owner==GetCurrentProcessId();
                for(auto& pad:pads)if(pad.connected)enabled=false;
                if(enabled){
                    auto keys=keyboardState([](int v){return (GetAsyncKeyState(v)&0x8000)!=0;});
                    keyboard.update(&keys);
                }else keyboard.update(nullptr);
            }
            std::this_thread::sleep_for(milliseconds(4));
        }
    }){}
    bool read(unsigned i,XINPUT_GAMEPAD& out,bool& keys){
        std::lock_guard lock(guard);
        keys=i==0 && keyboard.connected;
        if(keys)return keyboard.take(out);
        return pads[i].take(out);
    }
};
inline bool readLive(unsigned slot,XINPUT_GAMEPAD& out,bool& keys){
    static LiveInput input;
    return input.read(slot,out,keys);
}
inline std::array<uint8_t,32> encode(const XINPUT_GAMEPAD& p){
    std::array<uint8_t,32> b{};
    b[1]=0x73;b[2]=b[3]=255;
    constexpr WORD buttons[]={XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,
        XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_DOWN,
        XINPUT_GAMEPAD_DPAD_LEFT,0,0,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,
        XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_X};
    for(unsigned i=0;i<16;++i)if(p.wButtons&buttons[i])b[2+i/8]&=~(1u<<(i%8));
    if(p.bLeftTrigger>30)b[3]&=~1;
    if(p.bRightTrigger>30)b[3]&=~2;
    auto axis=[](int x){return uint8_t(std::clamp((x+32768)/256,0,255));};
    b[4]=axis(p.sThumbRX);b[5]=axis(-p.sThumbRY);
    b[6]=axis(p.sThumbLX);b[7]=axis(-p.sThumbLY);
    return b;
}
// DS2U_D 0x1234, analog mode 0x73. CORE compares the two counters at +124.
inline void publishDbc(Machine& s,unsigned addr,unsigned seq,const XINPUT_GAMEPAD* p){
    require(addr && addr<=s.ram.size()-128 && seq);
    auto dst=s.ram.data()+addr;
    std::memset(dst,0,128);
    if(p){
        auto data=encode(*p);
        dst[0]=1;dst[1]=10;dst[2]=6;dst[3]=4;dst[4]=1;
        std::memcpy(dst+28,data.data()+2,6);
        s.store(addr+34,2,0xffff);
        dst[36]=15;
    }
    s.store(addr+124,4,seq);
}
inline void publish(Machine& s,uint32_t addr,unsigned seq,const XINPUT_GAMEPAD* p){
    require(addr && !(addr&63) && addr<=s.ram.size()-256 && seq);
    auto dest=addr+128*(seq&1);
    auto bytes=p?encode(*p):std::array<uint8_t,32>{};
    std::memcpy(&s.ram[dest],bytes.data(),bytes.size());
    s.store(dest+0x60,4,p?8:0);
    s.store(dest+0x70,1,p?6:0);
    s.store(dest+0x71,1,0);
    s.store(dest+0x58,4,seq);
}
inline bool poll(Machine& s,uint32_t addr,unsigned seq){
    XINPUT_STATE state{};
    for(unsigned i=0;i<XUSER_MAX_COUNT;i++)
        if(XInputGetState(i,&state)==ERROR_SUCCESS){publish(s,addr,seq,&state.Gamepad);return true;}
    publish(s,addr,seq,nullptr);return false;
}
}

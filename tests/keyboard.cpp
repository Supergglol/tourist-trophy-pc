#include "../src/runtime/machine.hpp"
#include "../src/pad.hpp"
int main(){
    auto gas=pad::keyboardState([](int k){return k=='W' || k=='A';});
    auto brake=pad::keyboardState([](int k){return k==VK_SPACE || k=='D';});
    auto menu=pad::keyboardState([](int k){return k==VK_RETURN || k==VK_UP;});
    if(gas.wButtons!=XINPUT_GAMEPAD_A || gas.sThumbLX!=-32767)return 1;
    if(brake.wButtons!=XINPUT_GAMEPAD_X || brake.sThumbLX!=32767)return 2;
    if(menu.wButtons!=(XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_DPAD_UP))return 3;
    if(pad::encode(gas)[3]!=0xbf || pad::encode(brake)[3]!=0x7f)return 4;
    pad::Sample sampled;
    XINPUT_GAMEPAD idle{},out{};
    sampled.update(&menu);
    sampled.update(&idle);
    if(!sampled.take(out) || out.wButtons!=menu.wButtons)return 5;
    if(!sampled.take(out) || out.wButtons)return 6;
    XINPUT_GAMEPAD stick{};
    stick.sThumbLX=-32768;
    stick.sThumbLY=32767;
    stick.wButtons=XINPUT_GAMEPAD_A;
    sampled.update(&stick);
    if(!sampled.take(out) || pad::encode(out)[6]!=0 || pad::encode(out)[7]!=0)return 7;
    stick.sThumbLX=32767;
    stick.sThumbLY=-32768;
    stick.wButtons=XINPUT_GAMEPAD_X;
    sampled.update(&stick);
    if(!sampled.take(out) || pad::encode(out)[6]!=255 || pad::encode(out)[7]!=255 ||
       pad::encode(out)[3]!=0x7f)return 8;
    sampled.update(nullptr);
    if(sampled.take(out) || out.wButtons || out.sThumbLX)return 9;
    sampled.update(&idle);
    if(!sampled.take(out) || pad::encode(out)[6]!=128)return 10;
    XINPUT_GAMEPAD triggers{};
    triggers.bLeftTrigger=30;triggers.bRightTrigger=31;
    sampled.update(&triggers);
    sampled.update(&idle);
    if(!sampled.take(out) || pad::encode(out)[3]!=0xfd)return 11;
    if(!sampled.take(out) || pad::encode(out)[3]!=0xff)return 12;
    triggers.bLeftTrigger=255;
    sampled.update(&triggers);
    if(!sampled.take(out) || pad::encode(out)[3]!=0xfc)return 13;
    if(!sampled.take(out) || pad::encode(out)[3]!=0xfc)return 14;
    sampled.update(&idle);
    sampled.update(&triggers);
    sampled.update(nullptr);
    sampled.update(&idle);
    if(!sampled.take(out) || pad::encode(out)[3]!=0xff)return 15;
    return 0;
}

#define NOMINMAX
#include <windows.h>
#include <vector>
#include <algorithm>
#include <iostream>
#include "../src/selector_audio.hpp"

int main(){
    auto& t=selectorAudio::tracks[0];
    uint8_t bytes[48]{};
    bytes[2]=0xf1;
    bytes[17]=7;
    if(!t.decode(bytes,48) || t.encoded.size()!=32 || t.loop!=28 || t.flags!=7 ||
       t.pcm.size()!=112 || t.pcm[0]!=4096 || t.pcm[1]!=4096 || t.pcm[2]!=-4096)return 1;
    const auto ref=t.pcm;
    t.stop();
    bytes[39]=255;
    if(!t.decode(bytes,32) || t.pcm!=ref)return 2;
    bytes[2]=0x87;
    if(!t.decode(bytes,32) || t.pcm[0]!=28672 || t.pcm[2]!=-32768)return 3;
    if(t.decode(bytes,31) || !t.encoded.empty())return 4;
    for(unsigned header:{0x50,0x0d}){
        bytes[0]=uint8_t(header);
        if(t.decode(bytes,32))return 5;
    }
    bytes[0]=0;
    bytes[17]=8;
    if(t.decode(bytes,32))return 6;
    bytes[17]=1;
    if(!t.decode(bytes,32) || t.loop || t.flags!=1)return 7;
    t.sample=bytes;t.encodedBytes=32;
    selectorAudio::invalidate(bytes+32,16);
    if(!t.sample)return 8;
    selectorAudio::invalidate(bytes+31,1);
    if(t.sample)return 9;
    std::cout<<"SPU retrigger, loop, rewrite, DMA and truncation OK\n";
}

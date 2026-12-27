#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <iostream>
#include <vector>
#include <cstdint>
#include "../src/selector_audio.hpp"

int main(){
    using namespace selectorAudio;
    if(!openMixer())return 77;
    std::atexit(close);
    if(FAILED(master->SetVolume(0)))return 1;
    std::vector<uint8_t> data(16*4096);
    data[2]=0x12;
    auto queued=[](unsigned id){
        XAUDIO2_VOICE_STATE state{};
        if(voices[id].source)voices[id].source->GetState(&state);
        return state.BuffersQueued;
    };
    play(0,data.data(),data.size(),4096,16384,0);
    play(23,data.data(),data.size(),4096,0,16384);
    if(queued(0)!=1 || queued(23)!=1 || voices[0].pcm[0]!=8192 ||
       voices[23].pcm[0]!=0 || voices[23].pcm[1]!=8192)return 2;
    play(0,data.data(),data.size(),8192,0,16384);
    if(queued(0)!=1 || queued(23)!=1 || voices[0].pcm.size()*2!=voices[23].pcm.size())return 3;
    Sleep(100);
    for(unsigned i:{0u,23u}){
        XAUDIO2_VOICE_STATE state{};
        voices[i].source->GetState(&state);
        std::cout<<i<<" samples "<<state.SamplesPlayed<<"\n";
        if(!state.SamplesPlayed)return 4;
    }
    close();
    return 0;
}

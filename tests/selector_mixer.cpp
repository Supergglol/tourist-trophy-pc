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
    uint8_t loop[48]{};
    loop[1]=6;loop[2]=0x21;loop[17]=3;
    track(2,loop,sizeof loop,4096,16384,0);
    auto active=tracks[2].source;
    if(!active || tracks[2].pcm.size()!=112 || tracks[2].pcm[0]!=4096)return 20;
    track(2,loop,sizeof loop,2048,0,8192);
    float ratio=0,gain[2]{};
    if(tracks[2].source!=active)return 21;
    // XAudio2 commits changes at a processing boundary.
    for(unsigned retry=0;retry<50;++retry){
        active->GetFrequencyRatio(&ratio);
        active->GetChannelVolumes(2,gain);
        if(ratio==0.5f && gain[0]==0 && gain[1]==0.5f)break;
        Sleep(5);
    }
    std::cout<<"track ratio "<<ratio<<" gains "<<gain[0]<<" "<<gain[1]<<"\n";
    if(ratio!=0.5f || gain[0]!=0 || gain[1]!=0.5f)return 22;
    XAUDIO2_VOICE_STATE loopState{};
    for(unsigned retry=0;retry<50;++retry){
        active->GetState(&loopState);
        if(loopState.SamplesPlayed>112)break;
        Sleep(5);
    }
    if(loopState.SamplesPlayed<=112 || loopState.BuffersQueued!=1)return 24;
    // The sample ends in block 2. DMA to block 3 must leave the loop intact.
    if(tracks[2].encodedBytes!=32)return 25;
    invalidate(loop+32,16);
    if(tracks[2].source!=active)return 26;
    invalidate(loop+16,16);
    if(tracks[2].source || tracks[2].sample)return 27;
    loop[2]=0x23;
    track(2,loop,sizeof loop,4096,16384,16384);
    if(!tracks[2].source || tracks[2].pcm[0]!=12288)return 28;
    track(2,nullptr,0,0,0,0);
    if(tracks[2].source)return 23;
    track(2,loop,sizeof loop,4096,8192,8192);
    if(!tracks[2].source)return 29;
    play(2,loop,sizeof loop,4096,-8192,8192);
    if(tracks[2].source || !voices[2].source || voices[2].pcm[0]!=-6144 || voices[2].pcm[1]!=6144)return 30;
    track(2,loop,sizeof loop,4096,8192,8192);
    if(!tracks[2].source || voices[2].source)return 31;
    tracks[2].stop();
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

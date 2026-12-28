#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iostream>
#include <memory>
#include <vector>
#include "selector_audio.hpp"

namespace pssAudio {
constexpr size_t interleave=1024, framesPerPair=interleave/16*28;
using Stereo=std::array<int16_t,framesPerPair*2>;

namespace detail {
struct History { int a{},b{}; };
inline bool decode(const uint8_t* pair,History (&history)[2],Stereo& pcm){
    static constexpr int co[][2]={{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
    for(unsigned ch=0;ch<2;++ch){
        auto& h=history[ch];
        for(size_t p=0;p<interleave;p+=16){
            const auto* block=pair+ch*interleave+p;
            unsigned filter=block[0]>>4,shift=block[0]&15;
            if(filter>4 || shift>12)return false;
            for(unsigned i=0;i<28;++i){
                int nibble=(block[2+i/2]>>(4*(i&1)))&15;
                int residual=((nibble>=8?nibble-16:nibble)*4096)>>shift;
                int x=residual+((h.a*co[filter][0]+h.b*co[filter][1]+32)>>6);
                h.b=h.a;
                h.a=std::clamp(x,-32768,32767);
                pcm[2*(p/16*28+i)+ch]=int16_t(h.a);
            }
        }
    }
    return true;
}

// Source buffers are consumed in FIFO order. Only advance the ring after
// successful submission. DestroyVoice fences all buffer reads on shutdown.
struct Output {
    IXAudio2SourceVoice* voice{};
    std::array<Stereo,16> buffers{};
    size_t next{};
    Output(){
        if(!selectorAudio::openMixer())return;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
        IXAudio2SourceVoice* source=nullptr;
        if(FAILED(selectorAudio::engine->CreateSourceVoice(&source,&fmt,XAUDIO2_VOICE_NOPITCH)))return;
        if(FAILED(source->Start())){source->DestroyVoice();return;}
        voice=source;
    }
    ~Output(){if(voice)voice->DestroyVoice();}
    Output(const Output&)=delete;
    Output& operator=(const Output&)=delete;
    bool queue(const Stereo& samples){
        if(!voice)return false;
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if(state.BuffersQueued>=buffers.size())return false;
        auto& slot=buffers[next];
        slot=samples;
        XAUDIO2_BUFFER buf{};
        buf.AudioBytes=UINT32(sizeof(slot));
        buf.pAudioData=reinterpret_cast<const BYTE*>(slot.data());
        if(FAILED(voice->SubmitSourceBuffer(&buf)))return false;
        next=(next+1)%buffers.size();
        return true;
    }
};
}

class Stream {
    std::unique_ptr<detail::Output> output;
    // Movie reads arrive in bursts. Keep unsent blocks in order and retry
    // them on subsequent fields without blocking the emulated device.
    std::deque<Stereo> backlog;
    std::array<uint8_t,interleave*2> pending{};
    detail::History history[2]{};
    size_t used{};
    uint32_t remaining{};
    uint64_t decodedFrames{},queuedFrames{},lostFrames{};
    static uint32_t le(const uint8_t* p){
        return p[0]|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
    }
public:
    void reset(){*this=Stream{};}
    uint64_t frames() const{return decodedFrames;}
    uint64_t submitted() const{return queuedFrames;}
    uint64_t dropped() const{return lostFrames;}
    uint64_t waiting() const{return backlog.size()*framesPerPair;}
    void pump(){
        while(!backlog.empty() && output && output->queue(backlog.front())){
            queuedFrames+=framesPerPair;
            backlog.pop_front();
        }
    }

    // PES payload starts immediately after PES_packet_length. The PAL intro
    // multiplexes independent A1 tracks 1 and 2, plus private stream 90.
    void push(const uint8_t* p,size_t bytes,bool present){
        if(!p || bytes<7 || (p[0]&0xc0)!=0x80 || size_t(p[2])+7>bytes)return;
        size_t header=3+p[2];
        if(std::memcmp(p+header,"\xff\xa1\x00\x01",4))return;
        p+=header+4;
        bytes-=header+4;
        if(bytes>=4 && !std::memcmp(p,"SShd",4)){
            reset();
            if(bytes<40 || le(p+4)!=24 || le(p+8)!=0x10 || le(p+12)!=48000 ||
               le(p+16)!=2 || le(p+20)!=interleave || std::memcmp(p+32,"SSbd",4))return;
            uint32_t length=le(p+36);
            if(!length || length%pending.size())return;
            remaining=length;
            p+=40;
            bytes-=40;
        }
        while(bytes && remaining){
            size_t n=std::min({bytes,pending.size()-used,size_t(remaining)});
            std::memcpy(pending.data()+used,p,n);
            used+=n;p+=n;bytes-=n;remaining-=uint32_t(n);
            if(used!=pending.size())continue;
            used=0;
            Stereo samples;
            if(!detail::decode(pending.data(),history,samples)){remaining=0;return;}
            decodedFrames+=framesPerPair;
            if(!present)continue;
            if(!output)output=std::make_unique<detail::Output>();
            if(!output->voice || backlog.size()>=512){lostFrames+=framesPerPair;continue;}
            backlog.push_back(samples);
            pump();
        }
    }
};
}

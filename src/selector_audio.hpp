#pragma once
#include <xaudio2.h>
#pragma comment(lib,"xaudio2.lib")
#pragma comment(lib,"ole32.lib")
namespace selectorAudio {
struct Voice { IXAudio2SourceVoice* source{}; std::vector<short> pcm; };
inline IXAudio2* engine{};
inline IXAudio2MasteringVoice* master{};
inline Voice voices[24];
inline bool comOwned=false;
inline void close(){
    for(auto& voice:voices)if(voice.source){
        voice.source->DestroyVoice();
        voice.source=nullptr;
    }
    if(master){master->DestroyVoice();master=nullptr;}
    if(engine){engine->Release();engine=nullptr;}
    if(comOwned){CoUninitialize();comOwned=false;}
}
inline bool openMixer(){
    if(master)return true;
    auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    comOwned=SUCCEEDED(hr);
    if(comOwned || hr==RPC_E_CHANGED_MODE)hr=XAudio2Create(&engine);
    if(SUCCEEDED(hr))hr=engine->CreateMasteringVoice(&master);
    if(FAILED(hr)){
        std::cerr<<"Selector mixer unavailable "<<hr<<"\n";
        close();return false;
    }
    return true;
}
inline void play(unsigned id,const uint8_t* src,size_t size,int pitch,int left,int right){
    if(id>=24 || pitch<=0 || pitch>65535)return;
    static constexpr int co[][2]={{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
    std::vector<int> samples;
    int a=0,b=0;
    for(size_t p=0;p+16<=size;p+=16){
        unsigned filter=src[p]>>4,shift=src[p]&15;
        if(filter>4 || shift>12)return;
        for(int i=0;i<28;i++){
            int v=(src[p+2+i/2]>>(4*(i&1)))&15;
            int x=((v>=8?v-16:v)*4096>>shift)+((a*co[filter][0]+b*co[filter][1]+32)>>6);
            b=a;a=std::clamp(x,-32768,32767);samples.push_back(a);
        }
        if(src[p+1]&1)break;
    }
    if(samples.empty())return;
    if(!openMixer())return;
    auto& voice=voices[id];
    // DestroyVoice waits for reads of the old PCM to finish before reuse.
    if(voice.source){
        voice.source->DestroyVoice();
        voice.source=nullptr;
    }
    {
        auto& pcm=voice.pcm;pcm.clear();
        int peak=0;
        for(size_t t=0;t/4096<samples.size();t+=pitch){
            size_t i=t/4096;int f=t&4095;
            int x=(samples[i]*(4096-f)+samples[std::min(i+1,samples.size()-1)]*f)>>12;
            for(int gain:{left,right}){
                int y=std::clamp((x*gain)>>14,-32768,32767);
                peak=std::max(peak,std::abs(y));pcm.push_back(short(y));
            }
        }
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
        auto hr=engine->CreateSourceVoice(&voice.source,&fmt,XAUDIO2_VOICE_NOPITCH);
        XAUDIO2_BUFFER buffer{};
        buffer.Flags=XAUDIO2_END_OF_STREAM;
        buffer.AudioBytes=UINT32(pcm.size()*sizeof(short));
        buffer.pAudioData=reinterpret_cast<const BYTE*>(pcm.data());
        if(SUCCEEDED(hr))hr=voice.source->SubmitSourceBuffer(&buffer);
        if(SUCCEEDED(hr))hr=voice.source->Start();
        std::cerr<<"Selector audio frames "<<pcm.size()/2<<" peak "<<peak<<" voice "<<id<<" XAudio2 "<<hr<<"\n";
    }
}
}

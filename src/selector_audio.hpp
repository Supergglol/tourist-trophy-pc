#pragma once
#include <array>
#include <cstring>
#include <cstdint>
#include <xaudio2.h>
#pragma comment(lib,"xaudio2.lib")
#pragma comment(lib,"ole32.lib")
namespace selectorAudio {
struct Voice {
    IXAudio2SourceVoice* source{};
    std::vector<short> pcm;
    void stop(){
        if(source)source->DestroyVoice();
        source=nullptr;
    }
};
inline IXAudio2* engine{};
inline IXAudio2MasteringVoice* master{};
inline Voice voices[48];
// PDISPU2 RPC 4, IRX 11b8/1328/161c. Dirty records and key events
// are independent. SSA is latched at KON, even for an identical sample.
struct Registers {
    struct Channel {
        unsigned address{},playing{},pitch{};
        int left{},right{};
        bool active{},mapped{};
    } channels[48];
    template<class Emit> void apply(const std::array<uint8_t,960>& packet,Emit emit){
        auto word=[&](unsigned p){uint32_t x;std::memcpy(&x,packet.data()+p,4);return x;};
        const auto flags=word(0)|word(0x1d0);
        for(unsigned base:{0u,0x1d0u}){
            const auto dirty=word(base+4);
            const auto on=(flags&0x800)?word(base+0x1b4):0u;
            const auto off=(flags&0x1000)?word(base+0x1b8):0u;
            for(unsigned v=0;v<24;++v){
                const unsigned bit=1u<<v,id=(base?24:0)+v;
                if(!((dirty|on|off)&bit))continue;
                auto& c=channels[id];
                const auto p=base+8+16*v;
                if(dirty&bit){
                    const auto f=word(p);
                    if(f&1)c.pitch=f>>16;
                    if(f&2)c.left=int16_t(word(p+4));
                    if(f&4)c.right=int16_t(word(p+4)>>16);
                    if(f&8){c.address=word(p+8);c.mapped=true;}
                }
                if(on&bit){c.playing=c.address;c.active=c.mapped;}
                else if(off&bit)c.active=false;
                if(c.active || ((on|off)&bit))emit(id,c,bool(on&bit));
            }
        }
    }
};
struct TrackVoice {
    IXAudio2SourceVoice* source{};
    std::vector<short> pcm;
    // A key-on restarts playback even if the PCM can be reused. Compare
    // encoded bytes, since DMA can overwrite a stopped voice at the same SSA.
    std::vector<uint8_t> encoded;
    unsigned loop{},flags{};
    bool decode(const uint8_t* src,size_t size){
        if(!encoded.empty() && size>=encoded.size() &&
           !std::memcmp(src,encoded.data(),encoded.size()))return true;
        encoded.clear();
        pcm.clear();
        static constexpr int co[][2]={{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
        int a=0,b=0;
        loop=flags=0;
        for(size_t p=0;p+16<=size;p+=16){
            unsigned filter=src[p]>>4,shift=src[p]&15;
            flags=src[p+1];
            if(filter>4 || shift>12 || flags>7)return false;
            if(flags&4)loop=unsigned(pcm.size()/2);
            for(unsigned i=0;i<28;i++){
                int v=src[p+2+i/2]>>(4*(i&1))&15;
                int x=((v>=8?v-16:v)*4096>>shift)+((a*co[filter][0]+b*co[filter][1]+32)>>6);
                b=a;a=std::clamp(x,-32768,32767);
                pcm.push_back(short(a));pcm.push_back(short(a));
            }
            if(flags&1)break;
        }
        if(!(flags&1) || pcm.empty())return false;
        const size_t used=pcm.size()/56*16;
        if(used<=65536)encoded.assign(src,src+used);
        return true;
    }
    const uint8_t* sample{};
    size_t encodedBytes{};
    unsigned lastPitch{};
    int lastLeft{},lastRight{};
    bool sameMix(unsigned pitch,int left,int right)const{
        return lastPitch==pitch && lastLeft==left && lastRight==right;
    }
    void stop(){
        if(source)source->DestroyVoice();
        source=nullptr;sample=nullptr;encodedBytes=0;lastPitch=0;
    }
};
inline TrackVoice tracks[48];
// DMA can replace a live sample without changing its address. Check the
// decoded byte range only, not the entire bank following its start.
inline void invalidate(const uint8_t* dst,size_t bytes){
    if(!dst || !bytes)return;
    const auto write=reinterpret_cast<uintptr_t>(dst);
    for(auto& t:tracks)if(t.sample){
        const auto first=reinterpret_cast<uintptr_t>(t.sample);
        if(write>=first?write-first<t.encodedBytes:first-write<bytes)t.stop();
    }
}
inline bool comOwned=false;
inline void close(){
    for(auto& track:tracks)track.stop();
    for(auto& voice:voices)voice.stop();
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
// The game sends the active voices repeatedly, including changes in pitch.
// Keep the voice running while the same sample is selected.
inline void track(unsigned id,const uint8_t* src,size_t size,unsigned pitch,int left,int right){
    if(id>=48)return;
    auto& t=tracks[id];
    if(!src || pitch<4 || pitch>0x3fff){t.stop();return;}
    voices[id].stop();
    const bool start=src!=t.sample;
    if(!start && t.sameMix(pitch,left,right))return;
    if(start){
        t.stop();
        if(!t.decode(src,size) || !openMixer())return;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
        if(FAILED(engine->CreateSourceVoice(&t.source,&fmt,0,4.f)))return;
        XAUDIO2_BUFFER buf{};
        buf.AudioBytes=UINT32(t.pcm.size()*sizeof(short));
        buf.pAudioData=reinterpret_cast<const BYTE*>(t.pcm.data());
        if(t.flags&2){
            buf.LoopBegin=t.loop;
            buf.LoopLength=unsigned(t.pcm.size()/2)-t.loop;
            buf.LoopCount=XAUDIO2_LOOP_INFINITE;
        }else buf.Flags=XAUDIO2_END_OF_STREAM;
        if(FAILED(t.source->SubmitSourceBuffer(&buf))){t.stop();return;}
        t.sample=src;
        t.encodedBytes=t.pcm.size()/56*16;
    }
    float gain[]={left/16384.f,right/16384.f};
    if(((start || left!=t.lastLeft || right!=t.lastRight) &&
        FAILED(t.source->SetChannelVolumes(2,gain))) ||
       ((start || pitch!=t.lastPitch) &&
        FAILED(t.source->SetFrequencyRatio(pitch/4096.f)))){t.stop();return;}
    t.lastLeft=left;t.lastRight=right;t.lastPitch=pitch;
    if(start && FAILED(t.source->Start()))t.stop();
}
inline void play(unsigned id,const uint8_t* src,size_t size,int pitch,int left,int right){
    if(id>=24 || !src || pitch<=0 || pitch>65535)return;
    tracks[id].stop();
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
    voice.stop();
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
        if(FAILED(hr))voice.stop();
        std::cerr<<"Selector audio frames "<<pcm.size()/2<<" peak "<<peak<<" voice "<<id<<" XAudio2 "<<hr<<"\n";
    }
}
}

#include "../src/pss_audio.hpp"
#include "../src/spu_ram.hpp"
#include "../src/selector_audio.hpp"

// Synthetic ADPCM blocks only. No ISO access and no audio device.
namespace {
using Bytes=std::vector<uint8_t>;
void field(Bytes& data,size_t off,uint32_t value){
    for(int i=0;i<4;i++)data[off+i]=uint8_t(value>>(8*i));
}
Bytes packet(size_t bytes,bool first=true){
    Bytes p(17+(first?40:0)+bytes);
    p[0]=0x83;p[2]=10;p[13]=0xff;p[14]=0xa1;p[16]=1;
    if(first){
        std::memcpy(p.data()+17,"SShd",4);
        field(p,21,24);field(p,25,16);field(p,29,48000);
        field(p,33,2);field(p,37,1024);
        std::memcpy(p.data()+49,"SSbd",4);
        field(p,53,4096);
    }
    return p;
}
}

int main(){
    selectorAudio::Registers regs{};
    std::array<uint8_t,960> packet4{};
    auto put=[&](unsigned p,uint32_t x){std::memcpy(packet4.data()+p,&x,4);};
    unsigned events=0,starts=0,last=0;
    auto run=[&]{regs.apply(packet4,[&](unsigned id,const auto&,bool start){
        ++events;starts+=start;last=id;
    });packet4.fill(0);};
    constexpr unsigned b=0x1d0,p=b+8+23*16,key=1u<<23;
    put(b+4,key);put(p,4096u<<16|15);put(p+4,0x1000fffe);put(p+8,0x3400);run();
    if(events)return 90;
    put(0,0x800);put(b+0x1b4,key);run();
    auto& ch=regs.channels[47];
    if(last!=47 || starts!=1 || !ch.active || ch.playing!=0x3400 || ch.left!=-2 || ch.right!=4096)return 91;
    put(b+0x1b8,key);run();
    if(events!=1 || !ch.active)return 92;
    put(b+4,key);put(p,2048u<<16|9);put(p+8,0x4500);run();
    if(ch.pitch!=2048 || ch.left!=-2 || ch.playing!=0x3400 || starts!=1)return 93;
    put(b,0x1800);put(b+0x1b4,key);put(b+0x1b8,key);run();
    if(starts!=2 || !ch.active || ch.playing!=0x4500)return 94;
    put(b,0x1000);put(b+0x1b8,key);run();
    if(ch.active || events!=4 || regs.channels[23].active)return 95;
    selectorAudio::TrackVoice track;
    track.lastPitch=4096;track.lastLeft=-2048;track.lastRight=8192;
    if(!track.sameMix(4096,-2048,8192) || track.sameMix(4097,-2048,8192) ||
       track.sameMix(4096,2048,8192) || track.sameMix(4096,-2048,8191))return 80;
    track.stop();
    if(track.sameMix(4096,-2048,8192))return 81;
    using namespace pssAudio;
    Stream s;
    auto push=[&](const Bytes& p){s.push(p.data(),p.size(),false);};
    s.push(nullptr,10,false);
    auto first=packet(19);
    for(size_t n=0;n<57;n++)s.push(first.data(),n,false);
    push(packet(4096,false));
    if(s.frames())return 1;
    for(size_t offset:{13,14,16,17,21,25,29,33,37,49,53}){
        auto bad=packet(4096);
        bad[offset]^=1;
        push(bad);
        if(s.frames())return 2;
    }
    push(first);
    auto other=packet(4096);
    other[16]=2;
    push(other);
    if(s.frames())return 3;
    push(packet(2029,false));
    if(s.frames()!=1792)return 4;
    push(packet(4096,false)); // extra data after the advertised length
    if(s.frames()!=3584 || s.submitted() || s.dropped())return 5;
    s.reset();
    push(first);
    s.reset();
    push(packet(4096,false));
    if(s.frames())return 6;

    // Last sample of each channel seeds the next pair's filter 1.
    detail::History history[2]{};
    Stereo pcm{};
    std::array<uint8_t,2048> pair{};
    pair[1023]=0x10;
    pair[2047]=0xf0;
    if(!detail::decode(pair.data(),history,pcm))return 7;
    if(pcm[3582]!=4096 || pcm[3583]!=-4096)return 8;
    pair.fill(0);
    pair[0]=pair[1024]=0x10;
    if(!detail::decode(pair.data(),history,pcm))return 9;
    if(pcm[0]!=3840 || pcm[1]!=-3840)return 10;
    auto invalid=packet(4096);
    invalid[57]=0x50;
    push(invalid);
    if(s.frames())return 11;
    push(packet(4096));
    if(s.frames()!=3584)return 12;
    selectorAudio::SpuRam ram;
    ram.write(64,16)[0]=91;
    ram.write(32,16)[0]=32;
    if(ram.available(32)!=16 || ram.read(48))return 13;
    ram.write(48,16)[0]=48;
    if(ram.available(32)!=48 || ram.read(32)[32]!=91)return 14;
    for(unsigned i=0;i<1000;++i)ram.write(48,8)[0]=uint8_t(i);
    if(ram.read(32)[16]!=uint8_t(999) || ram.read(64)[0]!=91 || ram.available(80))return 15;
    if(ram.transfers!=1003 || ram.firstAddress!=64 || ram.firstLength!=16)return 16;
    try {ram.write(0x1ffff0,17);return 17;}catch(const std::out_of_range&){}
    return 0;
}

#include "../src/pss_audio.hpp"
#include "../src/spu_ram.hpp"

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

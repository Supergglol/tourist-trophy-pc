#include <array>
#include <vector>
#include <iostream>
#include <fstream>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <cstdint>
int main(){
    std::ifstream input("notice.tex",std::ios::binary);
    std::vector<uint8_t> buf(118160),mem(4194304);
    if(!input.read((char*)buf.data(),buf.size())||memcmp(buf.data(),"Tex1",4))return 1;
    auto word=[&](int i){uint32_t x;memcpy(&x,&buf.at(i),4);return x;};
    auto block=[](unsigned x,unsigned y){return (x&1)+2*(y&1)+2*(x&2)+4*(y&2)+4*(x&4);};
    for(int i=88;i<136;i+=12){
        unsigned start=word(i),base=word(i+4)&65535,w=word(i+8)&65535,h=word(i+8)>>16;
        if(w>64 || h>448 || start+uint64_t(w)*h*4>buf.size())return 2;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned b=base+32*(y/32)+block(x/8,y/8%4);
            unsigned p=(y%8/2)*16+2*(y&1)+2*(x&6)+(x&1);
            if(b>=16384)return 3;
            memcpy(&mem[b*256+p*4],&buf[start+4*(y*w+x)],4);
        }
    }
    uint64_t tex=word(48)|(uint64_t(word(52))<<32);
    unsigned cbp=tex>>37&16383,W=(tex>>14&63)*64,H=512;
    uint64_t clamp=word(80)|(uint64_t(word(84))<<32);
    unsigned w=1+((clamp>>14)&1023),h=1+((clamp>>34)&1023);
    if(w!=587 || h!=302 || W!=640 || (tex>>20&63)!=20)return 4;
    std::ofstream out("notice.bmp",std::ios::binary);
    uint32_t size=W*H*4+54;
    out.write("BM",2);
    for(uint32_t n:{size,0u,54u,40u,W,0u-H,0x200001u,0u,size-54,0u,0u,0u,0u})out.write((char*)&n,4);
    for(unsigned row=0;row<H;row++)for(unsigned col=0;col<W;col++){
        unsigned x=col-(W-w)/2,y=row-(H-h)/2;
        if(x>=w || y>=h){out.write("\0\0\0\xff",4);continue;}
        unsigned b=32*(y/128*(W/128)+x/128)+block(y/16%8,x/32%4);
        unsigned p=128*(y%16/4)+16*(y&1)+((y&2)>>1)+2*(x%32/8)+8*(x&1)+16*(x&6);
        p^=(((y>>1)^(y>>2))&1)*64;
        unsigned index=mem[b*256+p/2]>>((p&1)*4)&15;
        unsigned color=cbp*256+4*((index&7)/2*4+(index&1)+2*(index/8));
        for(int j:{2,1,0})out.put(mem.at(color+j));
        out.put(static_cast<char>(255));
    }
    out.close();
    return out.good()?0:5;
}


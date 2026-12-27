#include "../src/video.hpp"
#include "../src/pal_hd.hpp"
#include <iostream>
using namespace std::chrono_literals;
int main(){
    PalVideo v;
    v.advance(20ms-1ns);
    if(v.fields || v.csr())return 1;
    v.advance(1ns);
    if(v.fields!=1 || v.csr()!=0x2008 || !v.irq())return 2;
    v.mask=0x800;
    if(v.irq() || !v.pending)return 3;
    v.write(8);
    if(v.csr()!=0x2000)return 4;
    v.advance(7ms);
    v.idleUntilField();
    if(v.fields!=2 || v.csr()!=8 || v.phase!=0ns)return 5;
    for(int i=0;i<100000;i++)v.advance(600us);
    if(v.fields!=3002 || v.phase!=0ns)return 6;
    v.write(0x200);
    if(v.pending || v.mask)return 7;
    using namespace palHD;
    static_assert(width==1920 && height==1080 && active*3==height*4);
    std::vector<uint32_t> src(640*512,0x123456),dst(width*height),rows(src.size());
    for(int y=0;y<256;++y)
        std::fill_n(src.data()+y*1280+128+y*2,640-128-y*2,0xfefefe);
    reconstruct(src.data(),rows.data(),1280);
    if(rows[640+128]!=0x123456 || rows[640+129]!=0xfefefe)return 8;
    for(int y=0;y<256;++y)
        if(!std::equal(rows.begin()+1280*y,rows.begin()+1280*y+640,src.begin()+1280*y))return 9;
    for(int lines:{256,480,512}){
        std::fill(src.begin(),src.end(),0x456789);
        if(lines==480)scale(src.data(),dst.data(),lines);
        else videoScale(src.data(),dst.data(),lines);
        finish(dst.data());
        for(int i=0;i<width*height;++i){
            int x=i%width;
            if(dst[i]!=(x>=margin && x<width-margin?0x456789u:0u))return 10;
        }
    }
    std::cout<<"PAL field cadence, phase, mask, acknowledgement and reset passed\n";
}

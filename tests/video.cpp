#include "../src/video.hpp"
#include "../src/pal_hd.hpp"
#include <iostream>
using namespace std::chrono_literals;
int main(){
    static_assert(PalVideo::scanoutInterval(1327,1328)==20ms);
    static_assert(PalVideo::scanoutInterval(1327,1329)==40ms);
    static_assert(PalVideo::scanoutInterval(2,2)==0ms);
    static_assert(PalVideo::scanoutInterval(600,1)==0ms);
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
    for(int y=0;y<512;++y)
        for(int x=0;x<640;++x)src[y*640+x]=uint32_t((y/2)*640+x);
    src.back()^=1;
    rows=src;
    if(compactVideoRows(src.data(),512)!=512 || src!=rows)return 11;
    src.back()^=1;
    if(compactVideoRows(src.data(),512)!=256)return 12;
    for(unsigned i=0;i<640*256;++i)if(src[i]!=i)return 13;
    rows=src;
    if(compactVideoRows(src.data(),256)!=256 || src!=rows)return 14;
    // Each decoded pair is horizontally uniform. Once compacted, a sharp
    // colour transition between pairs needs scaling only, no chroma bleed.
    for(int y=0;y<512;++y)
        std::fill_n(src.data()+y*640,640,y<256?0x80559855u:0x80a567a5u);
    if(compactVideoRows(src.data(),512)!=256)return 15;
    std::vector<uint32_t> reference(width*height);
    scale(src.data(),reference.data(),256);
    videoScale(src.data(),dst.data(),256,true);
    if(dst!=reference)return 16;
    videoScale(src.data(),dst.data(),256);
    if(dst==reference)return 17;
    // A movie cut must not acquire bright or dark rings on either axis.
    for(int y=0;y<256;++y)for(int x=0;x<640;++x)
        src[y*640+x]=(x>=320 && y>=128)?0xb0b0b0u:0x303030u;
    scale(src.data(),reference.data(),256);
    videoScale(src.data(),dst.data(),256,true,true);
    for(int y=0;y<height;++y)for(int x=margin;x<width-margin;++x){
        auto v=dst[y*width+x]&255;
        if(v<48 || v>176)return 31;
    }
    scale(src.data(),dst.data(),256);
    if(dst!=reference)return 32;
    // Independent scalar reference, including alpha, edges and both margins.
    uint32_t seed=1234567;
    for(auto& pixel:reference)pixel=seed=1664525u*seed+1013904223u;
    finishTo(reference.data(),dst.data());
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        int i=y*width+x;
        auto expected=reference[i];
        if(y>0 && y<height-1 && x>margin && x<width-margin-1){
            expected=0;
            for(int shift=0;shift<32;shift+=8){
                auto channel=[&](int j){return int((reference[i+j]>>shift)&255);};
                int c=channel(0),lo=c,hi=c,sum=0;
                for(int offset:{-1,1,-width,width}){
                    int v=channel(offset);sum+=v;
                    lo=std::min(lo,v);hi=std::max(hi,v);
                }
                float sharpened=c+(4*c-sum)*.18f;
                expected|=uint32_t(std::clamp(int(std::nearbyint(sharpened)),lo,hi))<<shift;
            }
        }
        if(dst[i]!=expected)return 18;
    }
    std::cout<<"PAL field cadence, phase, mask, acknowledgement, reset and video rows passed\n";
}

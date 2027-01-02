#include "../src/pal_wide.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    std::vector<uint32_t> src(640*512,0x76543210),dst(1920*1080);
    palWide::scale(src.data(),dst.data());
    for(auto x:dst)if(x!=src[0])return 1;
    if(argc==1){
        // Deterministic high contrast input covering all channels, no disc required.
        uint32_t state=42;
        for(auto& pixel:src)pixel=state=1664525u*state+1013904223u;
    }else if(argc==2){
        std::ifstream in(argv[1],std::ios::binary);
        if(!in.seekg(54).read((char*)src.data(),640*512*4))return 3;
    }else return 2;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<60;i++)palWide::scale(src.data(),dst.data());
    std::cout<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/60<<" ms/frame\n";
    // Independent scalar reference at borders, centre and intermediate columns.
    for(int y=0;y<1080;y++)for(int x:{0,1,2,3,200,959,960,961,1917,1918,1919})
    for(int ch=0;ch<32;ch+=8){
        auto cubic=[](int a,int b,int c,int d,double t){
            double u=1-t;
            int wa=int(std::round(-32*t*u*u)),wd=int(std::round(-32*u*t*t));
            int wb=int(std::round(64*(1-2.5*t*t+1.5*t*t*t)));
            return std::clamp((wa*a+wb*b+(64-wa-wb-wd)*c+wd*d+32)>>6,0,255);
        };
        double sy=(y+.5)*512/1080-.5,sx=(x+.5)/3-.5;
        int iy=int(std::floor(sy)),ix=int(std::floor(sx));
        auto row=[&](int j){
            auto px=[&](int k){return int((src[640*std::clamp(j+iy,0,511)+std::clamp(k+ix,0,639)]>>ch)&255);};
            return cubic(px(-1),px(0),px(1),px(2),sx-ix);
        };
        if(cubic(row(-1),row(0),row(1),row(2),sy-iy)!=int((dst[y*1920+x]>>ch)&255))return 4;
    }
    std::cout<<"1080p reference OK\n";
}

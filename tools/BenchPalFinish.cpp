#include "../src/pal_hd.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace palHD;
using Image=std::vector<uint32_t>;
static void previous(Image& dst){
    static Image copy(width*height);
    std::copy(dst.begin(),dst.end(),copy.begin());
    scanlines(1,height-1,[&](int y){
        const auto row=copy.data()+y*width;
        for(int x=margin+1;x<margin+active-1;++x){
            auto c=unpack(row[x]),a=unpack(row[x-1]),b=unpack(row[x+1]);
            auto u=unpack(row[x-width]),v=unpack(row[x+width]);
            auto lo=_mm_min_ps(_mm_min_ps(a,b),_mm_min_ps(u,v));
            auto hi=_mm_max_ps(_mm_max_ps(a,b),_mm_max_ps(u,v));
            auto sum=_mm_add_ps(_mm_add_ps(a,b),_mm_add_ps(u,v));
            auto delta=_mm_sub_ps(_mm_mul_ps(c,_mm_set1_ps(4.f)),sum);
            auto sharp=_mm_add_ps(c,_mm_mul_ps(delta,_mm_set1_ps(.18f)));
            dst[y*width+x]=pack(_mm_min_ps(_mm_max_ps(c,hi),_mm_max_ps(_mm_min_ps(c,lo),sharp)));
        }
    });
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    Image src(width*height),a,b(src.size());
    std::ifstream in(argv[1],std::ios::binary);
    if(!in.seekg(54).read(reinterpret_cast<char*>(src.data()),src.size()*4))return 2;
    std::vector<double> samples[2];
    for(int i=0;i<42;++i){
        a=src;
        for(int j=0;j<2;++j){
            int k=j^(i&1);
            auto start=std::chrono::steady_clock::now();
            if(k)finishTo(src.data(),b.data());else previous(a);
            auto dt=std::chrono::steady_clock::now()-start;
            if(i>=2)samples[k].push_back(std::chrono::duration<double,std::milli>(dt).count());
        }
        if(a!=b)return 3;
    }
    for(auto& s:samples){
        std::sort(s.begin(),s.end());
        std::cout<<(s[19]+s[20])/2<<" ms ";
    }
    std::cout<<"42 identical images\n";
}

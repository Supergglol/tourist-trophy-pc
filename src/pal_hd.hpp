#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <emmintrin.h>
#include <array>
#include <execution>
#include <numeric>
namespace palHD {
template<class Fn> inline void scanlines(int begin,int end,Fn fn){
    if(end-begin<96){
        for(int y=begin;y<end;++y)fn(y);
        return;
    }
    std::array<int,12> bands;
    std::iota(bands.begin(),bands.end(),0);
    std::array<std::exception_ptr,12> errors{};
    std::for_each(std::execution::par,bands.begin(),bands.end(),[&](int i){
        try{
            int first=begin+(end-begin)*i/12,last=begin+(end-begin)*(i+1)/12;
            for(int y=first;y<last;++y)fn(y);
        }catch(...){errors[i]=std::current_exception();}
    });
    for(auto& error:errors)if(error)std::rethrow_exception(error);
}
constexpr int width=1920,height=1080,active=1440,margin=(width-active)/2;
struct Tap { int index[4]; __m128 weight[4]; };
template<int N> auto taps(int source){
    std::vector<Tap> t(N);
    for(int i=0;i<N;++i){
        double x=(i+.5)*source/N-.5;
        int j=int(std::floor(x));float f=float(x-j),g=1-f;
        float w[]={-.5f*f*g*g,1-f*f*(2.5f-1.5f*f),1-g*g*(2.5f-1.5f*g),-.5f*g*f*f};
        for(int k=0;k<4;++k){
            t[i].index[k]=std::clamp(j+k-1,0,source-1);
            t[i].weight[k]=_mm_set1_ps(w[k]);
        }
    }
    return t;
}
inline __m128 unpack(uint32_t c){
    auto z=_mm_setzero_si128();
    return _mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(c),z),z));
}
inline uint32_t pack(__m128 x){
    auto c=_mm_cvtps_epi32(x);
    auto h=_mm_packs_epi32(c,c);
    return _mm_cvtsi128_si32(_mm_packus_epi16(h,h));
}
// Reconstruct intermediate PAL rows along contours within one field.
// Never weave different instants or change pixels visible to the EE.
inline void reconstruct(const uint32_t* src,uint32_t* dst,int stride){
    auto luma=[](uint32_t c){return int(((c>>16&255)*77+(c>>8&255)*150+(c&255)*29)>>8);};
    scanlines(0,256,[&](int y){
        const auto a=src+y*stride,b=src+std::min(y+1,255)*stride;
        auto out=dst+y*1280;
        std::copy_n(a,640,out);
        for(int x=0;x<640;++x){
            int direction=0;
            if(x>=3 && x<637 && std::abs(luma(a[x])-luma(b[x]))>12){
                auto score=[&](int d){
                    int sum=0;
                    for(int i=-1;i<=1;++i)
                        sum+=std::abs(luma(a[x+i-d])-luma(b[x+i+d]));
                    return sum+std::abs(d)*18;
                };
                // Thin lettering often matches both diagonals. Only follow
                // a contour if its direction is unambiguous.
                int best=score(0),second=best;
                for(int d:{-1,1}){
                    int cost=score(d);
                    if(cost<best){second=best;best=cost;direction=d;}
                    else second=std::min(second,cost);
                }
                if(best*2>=second)direction=0;
            }
            unsigned u=a[x-direction],v=b[x+direction];
            out[640+x]=(u&v)+(((u^v)&0xfefefefeu)>>1);
        }
    });
}
inline void scale(const uint32_t* src,uint32_t* dst,int rows){
    static const auto columns=taps<active>(640);
    static const auto lines=taps<height>(512),menu=taps<height>(480),movie=taps<height>(256);
    static std::vector<__m128> temp(active*512);
    scanlines(0,rows,[&](int y){
        const auto row=src+y*640;
        for(int x=0;x<active;x++){
            auto& t=columns[x];auto v=_mm_setzero_ps();
            for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(unpack(row[t.index[k]]),t.weight[k]));
            temp[y*active+x]=v;
        }
    });
    scanlines(0,height,[&](int y){
        auto& t=(rows==256?movie:rows==480?menu:lines)[y];
        auto out=dst+y*width+margin;
        for(int x=0;x<active;x++){
            auto v=_mm_setzero_ps();
            for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(temp[t.index[k]*active+x],t.weight[k]));
            out[x]=pack(v);
        }
    });
}
// Compact the presentation scratch buffer only after checking every pair.
// A single different pixel can be genuine detail in a full-height texture.
inline int compactVideoRows(uint32_t* pixels,int rows){
    if(rows!=512)return rows;
    for(int y=0;y<256;++y){
        const auto row=pixels+y*1280;
        if(!std::equal(row,row+640,row+640))return rows;
    }
    for(int y=1;y<256;++y)
        std::copy_n(pixels+y*1280,640,pixels+y*640);
    return 256;
}
// IPU CSC duplicates each chroma pair over a 2x2 square. Smooth only
// colour differences, retaining the luma of the original decoded sample.
inline void videoScale(const uint32_t* src,uint32_t* dst,int rows,bool pairedRowsRemoved=false){
    std::vector<uint32_t> filtered(640*rows);
    auto luma=[](uint32_t c){return int((c>>16&255)*77+(c>>8&255)*150+(c&255)*29);};
    scanlines(0,rows,[&](int y){
        for(int x=0;x<640;++x){
            int i=y*640+x;
            int dx=x==0 || x==639?0:(x&1?1:-1);
            // After compacting 512 pairwise identical lines into 256 rows each
            // remaining row has its own chroma. An extra vertical 3:1 filter
            // would bleed colour from an unrelated pair across that edge.
            int dy=pairedRowsRemoved || y==0 || y==rows-1?0:(y&1?640:-640);
            auto a=src[i],b=src[i+dx],c=src[i+dy],d=src[i+dx+dy];
            int correction=7*luma(a)-3*luma(b)-3*luma(c)-luma(d);
            unsigned result=a&0xff000000;
            for(int k=0;k<24;k+=8){
                int sum=9*(a>>k&255)+3*(b>>k&255)+3*(c>>k&255)+(d>>k&255);
                result|=unsigned(std::clamp((sum*256+correction+2048)>>12,0,255))<<k;
            }
            filtered[i]=result;
        }
    });
    scale(filtered.data(),dst,rows);
}
inline void render(const uint32_t* src,uint32_t* dst,bool doubled){
    if(!doubled){scale(src,dst,512);return;}
    static std::vector<uint32_t> progressive(640*512);
    reconstruct(src,progressive.data(),1280);
    scale(progressive.data(),dst,512);
}
// Bounded local contrast after compositing, including menu glyphs and video.
inline void finish(uint32_t* dst){
    static std::vector<uint32_t> copy(width*height);
    std::copy_n(dst,width*height,copy.data());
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
}

#pragma once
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
inline void render(const uint32_t* src,uint32_t* dst,bool doubled){
    static auto columns=taps<active>(640);
    static auto lines=taps<height>(512),fields=taps<height>(256);
    static std::vector<__m128> temp(active*512);
    scanlines(0,doubled?256:512,[&](int y){
        const auto row=src+y*(doubled?1280:640);
        for(int x=0;x<active;x++){
            auto& t=columns[x];auto v=_mm_setzero_ps();
            for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(unpack(row[t.index[k]]),t.weight[k]));
            temp[y*active+x]=v;
        }
    });
    scanlines(0,height,[&](int y){
        auto& t=(doubled?fields:lines)[y];
        auto out=dst+y*width+margin;
        for(int x=0;x<active;x++){
            auto v=_mm_setzero_ps();
            for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(temp[t.index[k]*active+x],t.weight[k]));
            out[x]=pack(v);
        }
    });
}
}

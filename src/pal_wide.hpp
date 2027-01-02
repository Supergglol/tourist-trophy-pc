#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <immintrin.h>
#include <vector>

// 640x512 anamorphic PAL to 1920x1080. Separable Catmull-Rom with
// clamped borders. Four rows per presentation thread, no guest state.
namespace palWide {
#ifdef __clang__
#pragma clang attribute push(__attribute__((target("ssse3"))), apply_to=function)
#endif
inline __m128i mix(__m128i a,__m128i b,__m128i c,__m128i d,__m128i ab,__m128i cd){
    auto pair=[&](__m128i l,__m128i r){
        auto sum=_mm_add_epi16(_mm_maddubs_epi16(l,ab),_mm_maddubs_epi16(r,cd));
        return _mm_srai_epi16(_mm_add_epi16(sum,_mm_set1_epi16(32)),6);
    };
    return _mm_packus_epi16(pair(_mm_unpacklo_epi8(a,b),_mm_unpacklo_epi8(c,d)),
                            pair(_mm_unpackhi_epi8(a,b),_mm_unpackhi_epi8(c,d)));
}
inline __m128i weights(int a,int b){
    return _mm_set1_epi16(short((a&255)|((b&255)<<8)));
}
inline void expand(const uint32_t* src,uint32_t* dst){
    for(int x=0;x<640;x++){
        auto pixel=[&](int i){return _mm_cvtsi32_si128(src[std::clamp(x+i,0,639)]);};
        auto b=pixel(-1),c=pixel(0),d=pixel(1);
        // Phases -1/3 and +1/3. Retain the source pixel at each centre.
        dst[3*x]=_mm_cvtsi128_si32(mix(pixel(-2),b,c,d,weights(-2,21),weights(50,-5)));
        dst[3*x+1]=src[x];
        dst[3*x+2]=_mm_cvtsi128_si32(mix(b,c,d,pixel(2),weights(-5,50),weights(21,-2)));
    }
}
inline void scale(const uint32_t* src,uint32_t* dst){
    alignas(16) uint32_t rows[4][1920];
    int loaded=-1;
    for(int y=0;y<1080;y++){
        const double sy=(y+.5)*512/1080-.5;
        int i=int(std::floor(sy));
        double t=sy-i,u=1-t;
        int a=int(std::round(-32*t*u*u)),d=int(std::round(-32*u*t*t));
        int b=int(std::round(64*(1-2.5*t*t+1.5*t*t*t)));
        auto ab=weights(a,b),cd=weights(64-a-b-d,d);
        while(loaded<std::min(i+2,511)){
            ++loaded;
            expand(src+640*loaded,rows[loaded%4]);
        }
        auto row=[&](int k){return reinterpret_cast<const __m128i*>(rows[std::clamp(i+k,0,511)%4]);};
        auto r0=row(-1),r1=row(0),r2=row(1),r3=row(2);
        for(int x=0;x<480;x++)
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst+y*1920+4*x),
                             mix(r0[x],r1[x],r2[x],r3[x],ab,cd));
    }
}
}
#ifdef __clang__
#pragma clang attribute pop
#endif

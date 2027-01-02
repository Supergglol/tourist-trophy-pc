#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <immintrin.h>
#include <cstring>
#include <array>
#include <execution>
#include <numeric>
#include "raster_pool.hpp"
namespace palHD {
template<class Fn> inline void scanlines(int begin,int end,Fn fn){
    if(end-begin<96){
        for(int y=begin;y<end;++y)fn(y);
        return;
    }
    std::array<int,12> bands;
    std::iota(bands.begin(),bands.end(),0);
    std::array<std::exception_ptr,12> errors{};
    palRaster::rasterFor(bands.begin(),bands.end(),[&](int i){
        try{
            int first=begin+(end-begin)*i/12,last=begin+(end-begin)*(i+1)/12;
            for(int y=first;y<last;++y)fn(y);
        }catch(...){errors[i]=std::current_exception();}
    });
    for(auto& error:errors)if(error)std::rethrow_exception(error);
}
constexpr int width=1920,height=1080,active=1440,margin=(width-active)/2;
struct Tap { int index[4]; __m128 weight[4]; };
template<int N> auto taps(int source,double phase=0){
    std::vector<Tap> t(N);
    for(int i=0;i<N;++i){
        double x=(i+.5)*source/N-.5+phase;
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
using OverlayMask=std::array<uint8_t,80*256>;
inline void scale(const uint32_t* src,uint32_t* dst,int rows,int phase=0,const OverlayMask* overlay=nullptr,bool bounded=false){
    static const auto columns=taps<active>(640);
    static const auto lines=taps<height>(512),menu=taps<height>(480),movie=taps<height>(256);
    static const auto early=taps<height>(512,.25),late=taps<height>(512,-.25);
    const auto& vertical=rows==256?movie:rows==480?menu:phase<0?late:phase>0?early:lines;
    static std::vector<__m128> temp(active*512);
    // The horizontal kernel only depends on the 640 pixels in this row.
    // Compare all bytes, including alpha, before reusing its float results.
    static std::vector<uint32_t> previous(640*512);
    static std::array<bool,512> valid{};
    static bool lastBounded=false;
    if(lastBounded!=bounded){valid.fill(false);lastBounded=bounded;}
    scanlines(0,rows,[&](int y){
        const auto row=src+y*640;
        auto saved=previous.data()+y*640;
        if(valid[y] && !std::memcmp(row,saved,640*4))return;
        std::copy_n(row,640,saved);
        for(int x=0;x<active;x++){
            auto& t=columns[x];auto v=_mm_setzero_ps();
            for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(unpack(row[t.index[k]]),t.weight[k]));
            if(bounded){
                auto a=unpack(row[t.index[1]]),b=unpack(row[t.index[2]]);
                v=_mm_min_ps(_mm_max_ps(a,b),_mm_max_ps(_mm_min_ps(a,b),v));
            }
            temp[y*active+x]=v;
        }
        valid[y]=true;
    });
    scanlines(0,height,[&](int y){
        auto out=dst+y*width+margin;
        auto span=[&](const Tap& t,int first,int end){
#if defined(__AVX2__)
            // Both the full row and overlay spans contain an even number
            // of pixels. Preserve the four tap order in each 128-bit lane.
            for(int x=first;x<end;x+=2){
                auto v=_mm256_setzero_ps();
                for(int k=0;k<4;++k){
                    auto pair=_mm256_loadu_ps(reinterpret_cast<const float*>(&temp[t.index[k]*active+x]));
                    v=_mm256_add_ps(v,_mm256_mul_ps(pair,_mm256_broadcast_ps(&t.weight[k])));
                }
                if(bounded){
                    auto a=_mm256_loadu_ps(reinterpret_cast<const float*>(&temp[t.index[1]*active+x]));
                    auto b=_mm256_loadu_ps(reinterpret_cast<const float*>(&temp[t.index[2]*active+x]));
                    v=_mm256_min_ps(_mm256_max_ps(a,b),_mm256_max_ps(_mm256_min_ps(a,b),v));
                }
                auto c=_mm256_cvtps_epi32(v);
                auto h=_mm_packs_epi32(_mm256_castsi256_si128(c),_mm256_extracti128_si256(c,1));
                _mm_storel_epi64(reinterpret_cast<__m128i*>(out+x),_mm_packus_epi16(h,h));
            }
#else
            for(int x=first;x<end;x++){
                auto v=_mm_setzero_ps();
                for(int k=0;k<4;++k)v=_mm_add_ps(v,_mm_mul_ps(temp[t.index[k]*active+x],t.weight[k]));
                if(bounded){
                    auto a=temp[t.index[1]*active+x],b=temp[t.index[2]*active+x];
                    v=_mm_min_ps(_mm_max_ps(a,b),_mm_max_ps(_mm_min_ps(a,b),v));
                }
                out[x]=pack(v);
            }
#endif
        };
        if(!overlay){span(vertical[y],0,active);return;}
        // Eight source pixels cover exactly 18 output columns. Composited
        // field overlays already use a centred origin, including their edges.
        int row=std::min(255,y*256/height);
        for(int i=0;i<80;i++){
            bool fixed=(*overlay)[row*80+i] || (*overlay)[std::max(0,row-1)*80+i] ||
                       (*overlay)[std::min(255,row+1)*80+i];
            span(fixed?lines[y]:vertical[y],18*i,18*i+18);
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
inline void videoScale(const uint32_t* src,uint32_t* dst,int rows,bool pairedRowsRemoved=false,bool bounded=false){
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
    // Reject cubic overshoot on both axes at high contrast movie edges.
    scale(filtered.data(),dst,rows,0,nullptr,bounded);
}
inline void render(const uint32_t* src,uint32_t* dst,bool doubled){
    if(!doubled){scale(src,dst,512);return;}
    static std::vector<uint32_t> progressive(640*512);
    reconstruct(src,progressive.data(),1280);
    scale(progressive.data(),dst,512);
}
// Bounded local contrast after compositing, including menu glyphs and video.
inline void finishTo(const uint32_t* src,uint32_t* dst){
    std::copy_n(src,width,dst);
    std::copy_n(src+(height-1)*width,width,dst+(height-1)*width);
    scanlines(1,height-1,[&](int y){
        const auto row=src+y*width;
        auto out=dst+y*width;
        std::copy_n(row,margin+1,out);
        std::copy_n(row+width-margin-1,margin+1,out+width-margin-1);
        int x=margin+1;
        // Four RGBA pixels per group. Neighbour bounds stay byte-exact;
        // preserve the original float multiply/add and rounding order.
        for(;x+4<=margin+active-1;x+=4){
            auto load=[&](int dx){return _mm_loadu_si128(reinterpret_cast<const __m128i*>(row+x+dx));};
            auto c=load(0),a=load(-1),b=load(1),u=load(-width),v=load(width);
            auto low=_mm_min_epu8(c,_mm_min_epu8(_mm_min_epu8(a,b),_mm_min_epu8(u,v)));
            auto high=_mm_max_epu8(c,_mm_max_epu8(_mm_max_epu8(a,b),_mm_max_epu8(u,v)));
            auto half=[&](bool upper){
                auto z=_mm_setzero_si128();
                auto widen=[&](__m128i p){return upper?_mm_unpackhi_epi8(p,z):_mm_unpacklo_epi8(p,z);};
                auto sum=_mm_add_epi16(_mm_add_epi16(widen(a),widen(b)),_mm_add_epi16(widen(u),widen(v)));
                auto mid=widen(c);
                auto delta=_mm_sub_epi16(_mm_slli_epi16(mid,2),sum);
                auto sign=_mm_srai_epi16(delta,15);
                auto sharp=[](__m128i m,__m128i d){
                    return _mm_cvtps_epi32(_mm_add_ps(_mm_cvtepi32_ps(m),
                        _mm_mul_ps(_mm_cvtepi32_ps(d),_mm_set1_ps(.18f))));
                };
                return _mm_packs_epi32(sharp(_mm_unpacklo_epi16(mid,z),_mm_unpacklo_epi16(delta,sign)),
                                       sharp(_mm_unpackhi_epi16(mid,z),_mm_unpackhi_epi16(delta,sign)));
            };
            auto result=_mm_packus_epi16(half(false),half(true));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(out+x),_mm_min_epu8(high,_mm_max_epu8(low,result)));
        }
        for(;x<margin+active-1;++x){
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
inline void finish(uint32_t* dst){
    static std::vector<uint32_t> copy(width*height);
    std::copy_n(dst,width*height,copy.data());
    finishTo(copy.data(),dst);
}
}

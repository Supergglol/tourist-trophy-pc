#pragma once
#include "pal_hd.hpp"
// Presentation only. The original GS surfaces remain authoritative for EE reads.
namespace palHD {
inline bool enabled=false;
inline int sampleX=0,sampleY=0;
inline unsigned sceneDraws=0,sceneFrame=0;
inline std::vector<uint32_t> scenePixels;
inline const GraphicsBus* owner=nullptr;
inline std::vector<uint32_t> pages[2];
inline unsigned frameId[2]{};
inline int fieldOrigin[2]{};
inline bool display(uint32_t* dst,unsigned number){
    if(number==sceneFrame && !scenePixels.empty()){
        std::copy(scenePixels.begin(),scenePixels.end(),dst);
        return true;
    }
    if(!owner || owner->flips!=number)return false;
    if(((owner->display[9]>>15)&31)==2)return false;
    unsigned page=(owner->display[9]&511)/160;
    if(page>1 || pages[page].empty() || number-frameId[page]>2)return false;
    for(int y=0;y<height;y++)
        std::copy_n(pages[page].data()+y*active,active,dst+y*width+margin);
    return true;
}
inline __m128 lerp(__m128 a,__m128 b,float f){
    return _mm_add_ps(a,_mm_mul_ps(_mm_sub_ps(b,a),_mm_set1_ps(f)));
}
template<class Point>
void draw(GraphicsBus& bus,unsigned page,Point p,Point q,Point r,GraphicsBus::Vertex a,GraphicsBus::Vertex b,GraphicsBus::Vertex c){
    auto& gs=bus.gs;auto tex=gs[6];
    auto& buf=pages[page];
    unsigned base=tex&16383,stride=tex>>14&63,fmt=tex>>20&63;
    unsigned uMax=gs[8]>>14&1023,vMax=gs[8]>>34&1023;
    bool flat=gs[0]==0xcc;
    if((gs[8]&15)!=10 || (fmt!=20 && fmt!=19 && fmt!=0) || (tex>>51&15) ||
        (!flat && gs[0]!=0x5c && gs[0]!=0x15c) || a.rgba!=b.rgba || a.rgba!=c.rgba ||
        a.rgba>>32!=0x3f800000 || (gs[0x40]>>48&2047)>255)return;
    auto read=[&](unsigned offset){
        uint32_t v;std::memcpy(&v,&bus.vram.at(offset),4);
        return (v&0xff00ff00)|((v&255)<<16)|((v>>16)&255);
    };
    uint32_t palette[256];
    if(fmt==19)for(unsigned i=0;i<256;++i)
        palette[i]=read(bus.byte32(tex>>37&16383,1,(i&7)+((i&16)>>1),((i&8)>>3)+((i&224)>>4)));
    if(fmt==20)for(unsigned i=0;i<16;++i)
        palette[i]=read(bus.byte32(tex>>37&16383,1,i&7,2*(tex>>56&15)+i/8));
    auto sample=[&](unsigned u,unsigned v){
        if(!fmt)return read(bus.byte32(base,stride,u,v));
        if(fmt==19)return palette[bus.vram.at(bus.byte8(base,stride,u,v))];
        auto n=bus.nibble4(base,stride,u,v);
        return palette[(bus.vram.at(n/2)>>(4*(n&1)))&15];
    };
    auto uv=[&](GraphicsBus::Vertex v,int axis){
        return gs[0]&256?float(v.st>>(16*axis)&16383)/16:
            std::bit_cast<float>(uint32_t(v.st>>(32*axis)))*(1<<(tex>>(26+4*axis)&15));
    };
    if(uMax==639 && (vMax==511 || vMax==255) && !fmt && gs[0]==0x5c){
        const int rows=int(vMax)+1;
        // Read all video lines before field reduction. The second
        // triangle uses the same UV map as the first one.
        if(p.x!=-8 || q.x!=10232 || q.y!=p.y || r.x!=-8 || r.y!=p.y+4096 ||
           uv(a,0)!=0 || uv(a,1)!=0 || std::abs(uv(b,0)-640)>.001f || std::abs(uv(c,1)-rows)>.001f ||
           uint32_t(a.rgba)!=0x80808080)return;
        static std::vector<uint32_t> raw(640*512),cached,full(width*height);
        raw.resize(640*rows);
        scanlines(0,rows,[&](int y){
            for(unsigned x=0;x<640;++x)raw[y*640+x]=sample(x,y);
        });
        if(raw!=cached){
            cached=raw;
            // Keep the original texture in the cache for the next comparison.
            const int videoRows=compactVideoRows(raw.data(),rows);
            videoScale(raw.data(),full.data(),videoRows,videoRows!=rows);
        }
        buf.resize(active*height);
        for(int y=0;y<height;++y)std::copy_n(full.data()+y*width+margin,active,buf.data()+y*active);
        owner=&bus;fieldOrigin[page]=p.y;frameId[page]=bus.flips;
        return;
    }
    if(uMax==639 && vMax==479 && (fmt==20 || fmt==19) && p.x==-8 && (p.y==-4 || p.y==-8 || p.y==-12) && q.x==10232 &&
       q.y==p.y && r.x==-8 && r.y==p.y+4096 && uv(a,0)==0 && uv(a,1)==0 &&
       ((std::abs(uv(b,0)-641)<.001f && std::abs(uv(c,1)-481)<.001f) || (uv(b,0)==640 && uv(c,1)==480)) && (a.rgba>>24&255)==128){
        // The two triangles of the full-screen strip share a single affine UV map.
        static std::vector<uint32_t> raw(640*480),previous,filtered(active*height);
        auto tint=_mm_mul_ps(unpack((a.rgba&0xff00ff00)|((a.rgba&255)<<16)|((a.rgba>>16)&255)),_mm_set1_ps(1.f/128));
        // A fade changes the tint, not the pixel indices. Apply the same
        // rounding once per palette entry, then reuse the decoded background
        // only if both the tinted palette and every source page match.
        const unsigned entries=fmt==19?256:16;
        for(unsigned i=0;i<entries;++i)
            palette[i]=pack(_mm_mul_ps(unpack(palette[i]),tint));
        static std::array<uint32_t,256> lastPalette{};
        static std::vector<uint8_t> blocks;
        static uint64_t lastTex=0;
        const auto data=bus.vram.data()+base*256;
        const size_t bytes=std::min<size_t>(bus.vram.size()-base*256,
            (479/(fmt==19?64:128)*(stride/2)+5)*8192);
        const bool changed=lastTex!=tex || blocks.size()!=bytes ||
            std::memcmp(lastPalette.data(),palette,entries*sizeof(uint32_t)) ||
            std::memcmp(blocks.data(),data,bytes);
        if(changed){
            for(int y=0;y<480;y++)for(int x=0;x<640;x++)raw[y*640+x]=sample(x,y);
            blocks.assign(data,data+bytes);
            std::copy_n(palette,entries,lastPalette.begin());
            lastTex=tex;
        }
        if(changed && raw!=previous){
            previous=raw;
            static std::vector<uint32_t> full(width*height);
            scale(raw.data(),full.data(),480);
            for(int y=0;y<height;++y)
                std::copy_n(full.data()+y*width+margin,active,filtered.data()+y*active);
        }
        owner=&bus;fieldOrigin[page]=p.y;buf=filtered;frameId[page]=bus.flips;
        return;
    }
    if(buf.empty() || frameId[page]!=bus.flips || (uMax==639 && vMax==479))return;
    auto transform=[&](Point v){return Point{(v.x+8)*active,(v.y-fieldOrigin[page])*height};};
    p=transform(p);q=transform(q);r=transform(r);
    auto edge=[](Point l,Point h,Point v){
        return int64_t(h.x-l.x)*(v.y-l.y)-int64_t(h.y-l.y)*(v.x-l.x);
    };
    auto bias=[](Point l,Point h){return h.y<l.y || (h.y==l.y && h.x>l.x)?0:1;};
    double inv=1./edge(p,q,r);
    auto sc=gs[0x40];
    int left=int(sc&2047)*16*active,right=(int(sc>>16&2047)+1)*16*active;
    int top=int(sc>>32&2047)*16*height,bottom=(int(sc>>48&2047)+1)*16*height;
    auto gain=unpack((c.rgba&0xff00ff00)|((c.rgba&255)<<16)|((c.rgba>>16)&255));
    gain=_mm_mul_ps(gain,_mm_set1_ps(1.f/128));
    // Cache filtered texels before tint and opacity. Geometry, texture
    // pages and palette must match; animated fades still blend every draw.
    struct Layer {
        std::array<uint64_t,11> key{};
        std::vector<uint8_t> blocks;
        std::array<uint32_t,256> clut;
        std::vector<__m128> colors;
        int x0,y0,w;
    };
    static Layer layers[2],glyphs[512];
    Layer* layer=nullptr;
    if(!flat && ((fmt==19 && uMax>=256 && uMax<1024 && vMax<512) ||
                 (fmt==20 && uMax<128 && vMax<512 && stride<=4 &&
                  std::max({p.x,q.x,r.x})-std::min({p.x,q.x,r.x})<=96*10240 &&
                  std::max({p.y,q.y,r.y})-std::min({p.y,q.y,r.y})<=96*4096))){
        int x0=std::max(0,std::min({p.x,q.x,r.x})/10240);
        int y0=std::max(0,std::min({p.y,q.y,r.y})/4096);
        int w=std::min(active,1+std::max({p.x,q.x,r.x})/10240)-x0;
        int h=std::min(height,1+std::max({p.y,q.y,r.y})/4096)-y0;
        if(w<=0 || h<=0)return;
        auto pos=[](Point v){return uint64_t(uint32_t(v.x))<<32|uint32_t(v.y);};
        std::array<uint64_t,11> key{pos(p),pos(q),pos(r),a.st,b.st,c.st,0,gs[0],gs[8],sc,tex};
        uint64_t hash=0;
        for(auto part:key)hash=(hash^part)*0x9e3779b97f4a7c15ull;
        auto& cache=fmt==19?layers[p.y==q.y ? 0 : 1]:glyphs[hash>>55];
        // Compare the swizzled pages directly instead of decoding every
        // texel twice just to verify that the layer is unchanged.
        auto data=bus.vram.data()+base*256;
        size_t bytes=std::min<size_t>(bus.vram.size()-base*256,
            (vMax/(fmt==19?64:128)*(stride/2)+uMax/128+1)*8192);
        unsigned entries=fmt==19?256:16;
        if(cache.key==key && cache.blocks.size()==bytes &&
           !std::memcmp(cache.clut.data(),palette,entries*sizeof(uint32_t)) &&
           !std::memcmp(cache.blocks.data(),data,bytes)){
            scanlines(0,h,[&](int y){
                for(int x=0;x<w;++x){
                    auto color=_mm_mul_ps(cache.colors[y*w+x],gain);
                    float alpha=_mm_cvtss_f32(_mm_shuffle_ps(color,color,255));
                    if(alpha==0)continue;
                    auto& dst=buf[(y0+y)*active+x0+x];
                    dst=pack(lerp(unpack(dst),color,alpha/128.f));
                }
            });
            return;
        }
        cache.key=key;
        cache.blocks.assign(data,data+bytes);
        std::copy_n(palette,entries,cache.clut.begin());
        cache.colors.assign(w*h,_mm_setzero_ps());
        cache.x0=x0;cache.y0=y0;cache.w=w;
        layer=&cache;
    }
    scanlines(std::max(0,std::min({p.y,q.y,r.y})/4096),std::min(height,1+std::max({p.y,q.y,r.y})/4096),[&](int y){
        for(int x=std::max(0,std::min({p.x,q.x,r.x})/10240);x<=std::min(active-1,std::max({p.x,q.x,r.x})/10240);x++){
            Point s{x*10240+5120,y*4096+2048};
            if(s.x<left || s.x>=right || s.y<top || s.y>=bottom)continue;
            auto ea=edge(q,r,s),eb=edge(r,p,s);
            if(ea<bias(q,r)||eb<bias(r,p)||edge(p,q,s)<bias(p,q))continue;
            if(flat){
                auto& dst=buf[y*active+x];
                dst=pack(lerp(unpack(dst),_mm_mul_ps(gain,_mm_set1_ps(128.f)),float(c.rgba>>24&255)/128.f));
                continue;
            }
            float wa=float(ea*inv),wb=float(eb*inv);
            auto coord=[&](int axis,unsigned m){
                return std::clamp(uv(a,axis)*wa+uv(b,axis)*wb+uv(c,axis)*(1-wa-wb)-.5f,0.f,float(m));
            };
            float u=coord(0,uMax),v=coord(1,vMax);
            unsigned i=unsigned(u),j=unsigned(v),k=std::min(i+1,uMax),l=std::min(j+1,vMax);
            auto lo=lerp(unpack(sample(i,j)),unpack(sample(k,j)),u-i);
            auto hi=lerp(unpack(sample(i,l)),unpack(sample(k,l)),u-i);
            auto filtered=lerp(lo,hi,v-j);
            if(layer)layer->colors[(y-layer->y0)*layer->w+x-layer->x0]=filtered;
            auto color=_mm_mul_ps(gain,filtered);
            auto& dst=buf[y*active+x];
            dst=pack(lerp(unpack(dst),color,_mm_cvtss_f32(_mm_shuffle_ps(color,color,255))/128.f));
        }
    });
}
}

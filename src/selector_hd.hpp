#pragma once
#include "pal_hd.hpp"
#include <memory>
// Presentation only. The original GS surfaces remain authoritative for EE reads.
namespace palHD {
inline bool enabled=false;
inline thread_local int sampleX=0,sampleY=0;
inline unsigned sceneDraws=0,sceneFrame=0;
inline unsigned ultraFrame=0,ultraHeight=0;
inline thread_local unsigned resolvedFrame=0,resolvedPage=0;
inline thread_local bool lateField=false;
inline thread_local const GraphicsBus* resolvedBus=nullptr;
inline thread_local std::vector<uint8_t> resolvedBytes;
inline thread_local uint8_t tone[3][256];
inline thread_local unsigned toneMask=0;
inline bool samplingRows=false;
inline bool alignLate=false;
inline bool selectorSample=false;
inline unsigned selectorDraws=0;
inline size_t gifStart=0,firstShift=SIZE_MAX;
inline bool keepRows(){
    static const bool legacy=std::getenv("TT_LEGACY_FIELD")!=nullptr;
    return !legacy && (enabled || samplingRows);
}
inline std::vector<uint32_t> scenePixels;
inline bool sceneFiltered=false;
inline const GraphicsBus* owner=nullptr;
inline std::vector<uint32_t> pages[2];
// Each page may reference a full, immutable decoded frame until an
// overlay actually needs a writable 1440-column surface.
inline const uint32_t* videoBase[2]{};
inline unsigned frameId[2]{};
inline int fieldOrigin[2]{};
// The selector finishes the 3D resolve before drawing its screen-space UI.
// Store premultiplied colour and coverage separately from the visible pages.
inline std::vector<uint32_t> menu,underlay;
inline unsigned menuFrame=0,menuPage=0,menuStart=0;
inline unsigned selectorResolve[2]{};
inline unsigned displayDrawFrame=0;
inline bool hasMenu(unsigned frame,unsigned page){
    return menuFrame==frame && menuPage==page && !menu.empty();
}
inline void compositeMenu(){
    scanlines(0,height,[&](int y){
        auto out=scenePixels.data()+y*width+margin;
        for(int x=0;x<active;x++){
            auto pixel=menu[y*active+x];
            if(!pixel)continue;
            auto remain=_mm_set1_ps(1.f-float(pixel>>24)/255.f);
            out[x]=pack(_mm_add_ps(unpack(pixel),_mm_mul_ps(unpack(out[x]),remain)));
        }
    });
}
inline const uint32_t* directVideo(unsigned number){
    if(!owner || owner->flips!=number || ((owner->display[9]>>15)&31)==2)return nullptr;
    unsigned page=(owner->display[9]&511)/160;
    return page<2 && number-frameId[page]<=2?videoBase[page]:nullptr;
}
inline bool display(uint32_t* dst,unsigned number){
    if(number==sceneFrame && !scenePixels.empty()){
        std::copy(scenePixels.begin(),scenePixels.end(),dst);
        return true;
    }
    if(auto video=directVideo(number)){
        std::copy_n(video,width*height,dst);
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
    const bool firstDraw=displayDrawFrame!=bus.flips+1;
    displayDrawFrame=bus.flips+1;
    auto& gs=bus.gs;auto tex=gs[6];
    unsigned base=tex&16383,stride=tex>>14&63,fmt=tex>>20&63;
    unsigned uMax=gs[8]>>14&1023,vMax=gs[8]>>34&1023;
    bool flat=(gs[0]&~0x81ull)==0x4c;
    if((gs[0x40]>>48&2047)>255)return;
    if(gs[0]==0x15e && (tex&0xffffffffull)==0x2802a200 &&
       unsigned(gs[0x47])==0x3820c && q.x==10232 && r.y==4088)
        selectorResolve[page]=bus.flips+1;
    if(!flat && ((gs[8]&15)!=10 || (fmt!=20 && fmt!=19 && fmt!=0) || (tex>>51&15) ||
        (gs[0]!=0x5c && gs[0]!=0x15c) || a.rgba!=b.rgba || a.rgba!=c.rgba ||
        a.rgba>>32!=0x3f800000))return;
    const unsigned frame=bus.flips+1;
    if((selectorDraws>=500 || selectorResolve[page]==frame) && !sceneDraws && !hasMenu(frame,page) &&
       gs[0]==0x5c && unsigned(gs[0x47])==0x3820c && (fmt==19 || fmt==20)){
        menuFrame=frame;menuPage=page;menuStart=bus.triangles;
        menu.assign(active*height,0);
        auto base=bus.rgb.data()+page*640*512;
        underlay.assign(base,base+640*256);
    }
    const bool separate=hasMenu(frame,page);
    auto& buf=separate?menu:pages[page];
    // During a menu fade the game keeps the previous GS image and submits
    // only a pointer or a translucent indexed layer. Seed the current page
    // from that field, before the pointer and fade are rasterized.
    if(!separate && firstDraw && !sceneDraws && !selectorDraws &&
       gs[0]==0x5c && (gs[0x42]&255)==0x44 && (bus.display[2]&3)==3 &&
       (bus.display[10]>>44&2047)==511 && gs[0x40]==0xff0000027f0000ull &&
       ((fmt==20 && uMax==31 && vMax==31 && unsigned(gs[0x47])==0x30000 &&
         a.st==0 && b.st==0x3f840000 && c.st==0x3f84000000000000ull) ||
        (fmt==19 && uMax==639 && vMax==511 && unsigned(gs[0x47])==0x3820c &&
         p.x==-8 && p.y==-8 && q.x==10232 && q.y==-8 && r.x==-8 && r.y==4088))){
        static std::vector<uint32_t> backdrop(width*height);
        scale(bus.rgb.data()+page*640*512,backdrop.data(),256);
        buf.resize(active*height);
        for(int y=0;y<height;y++)
            std::copy_n(backdrop.data()+y*width+margin,active,buf.data()+y*active);
        videoBase[page]=nullptr;fieldOrigin[page]=-8;
        owner=&bus;frameId[page]=bus.flips;
    }
    // The displacement picker builds its background in rectangular tiles.
    // Its first strip starts below the header, unlike a full-screen photo.
    if(!separate && gs[0]==0x5c && fmt==19 && uMax==639 && vMax==337 &&
       p.x<=-8 && p.y==760 && q.x>0 && q.y==p.y && r.x==p.x && r.y==3644 &&
       unsigned(gs[0x47])==0x30000){
        buf.assign(active*height,0);
        owner=&bus;fieldOrigin[page]=-8;frameId[page]=bus.flips;
        videoBase[page]=nullptr;
    }
    auto read=[&](unsigned offset){
        uint32_t v;std::memcpy(&v,&bus.vram.at(offset),4);
        return (v&0xff00ff00)|((v&255)<<16)|((v>>16)&255);
    };
    uint32_t palette[256];
    if(!flat && fmt==19)for(unsigned i=0;i<256;++i)
        palette[i]=read(bus.byte32(tex>>37&16383,1,(i&7)+((i&16)>>1),((i&8)>>3)+((i&224)>>4)));
    if(!flat && fmt==20)for(unsigned i=0;i<16;++i)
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
    // The loading card is mostly solid black. Bound its nonblack texels on
    // each source line. Leave a guard texel for bilinear reconstruction and
    // check the destination too, so a fading background is never discarded.
    static std::array<int,512> beginInk,endInk;
    static unsigned cardFrame=0;
    static uint64_t cardTex=0,cardColor=0;
    static std::array<uint32_t,256> blackAlpha;
    const bool card=!separate && gs[0]==0x5c && fmt==19 && stride==10 &&
        uMax==639 && vMax==511 && (gs[0x42]&255)==0x44 && gs[0x40]==0xff0000027f0000ull &&
        unsigned(gs[0x47])==0x3820c && frameId[page]==bus.flips &&
        q.x==10232 && q.y==-8 && uv(b,0)==640 && uv(b,1)==0 &&
        p.x==-8 && r.y==4088 && uv(a,0)==0 && uv(c,1)==512 &&
        ((firstDraw && p.y==-8 && r.x==-8 && !uv(a,1) && !uv(c,0)) ||
         (!firstDraw && cardFrame==frame && cardTex==tex && cardColor==c.rgba &&
          p.y==4088 && r.x==10232 &&
          uv(a,1)==512 && uv(c,0)==640));
    if(card && firstDraw){
        cardFrame=frame;cardTex=tex;cardColor=c.rgba;
        const float alpha=float(c.rgba>>24&255);
        for(unsigned i=0;i<256;i++)
            blackAlpha[i]=pack(lerp(unpack(i<<24),_mm_set1_ps(alpha),alpha/128.f))&0xff000000;
        scanlines(0,512,[&](int y){
            int l=640,h=-1;
            for(int x=0;x<640;x++)if(sample(x,y)!=0x80000000u){l=std::min(l,x);h=x;}
            beginInk[y]=l;endInk[y]=h;
        });
    }else cardFrame=0;
    if(!separate && uMax==639 && (vMax==511 || vMax==255) && !fmt && gs[0]==0x5c){
        const int rows=int(vMax)+1;
        // Read all video lines before field reduction. The second
        // triangle uses the same UV map as the first one.
        if(p.x!=-8 || q.x!=10232 || q.y!=p.y || r.x!=-8 || r.y!=p.y+4096 ||
           uv(a,0)!=0 || uv(a,1)!=0 || std::abs(uv(b,0)-640)>.001f || std::abs(uv(c,1)-rows)>.001f ||
           uint32_t(a.rgba)!=0x80808080)return;
        static std::vector<uint32_t> raw(640*512),cache[2],frames[2];
        auto& cached=cache[page];
        auto& full=frames[page];
        raw.resize(640*rows);
        scanlines(0,rows/2,[&](int pair){
            // PSMCT32 stores two rows intertwined in each 64-byte column.
            // Decode both while it is hot and check the whole column once.
            int y=2*pair;
            for(unsigned x=0;x<640;x+=8){
                auto offset=bus.byte32(base,stride,x,y);
                GraphicsBus::check(offset+64<=bus.vram.size());
                auto src=bus.vram.data()+offset;
                for(unsigned j=0;j<2;++j){
                    auto load=[&](unsigned at){
                        return _mm_loadu_si128(reinterpret_cast<const __m128i*>(src+at));
                    };
                    auto a=load(j*32),b=load(j*32+16);
                    auto write=[&](int row,__m128i color){
                        auto bgra=_mm_or_si128(_mm_and_si128(color,_mm_set1_epi32(int(0xff00ff00u))),
                            _mm_or_si128(_mm_slli_epi32(_mm_and_si128(color,_mm_set1_epi32(255)),16),
                                         _mm_and_si128(_mm_srli_epi32(color,16),_mm_set1_epi32(255))));
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(raw.data()+row*640+x+j*4),bgra);
                    };
                    write(y,_mm_unpacklo_epi64(a,b));
                    write(y+1,_mm_unpackhi_epi64(a,b));
                }
            }
        });
        if(raw!=cached){
            full.resize(width*height);
            cached=raw;
            // Keep the original texture in the cache for the next comparison.
            const int videoRows=compactVideoRows(raw.data(),rows);
            videoScale(raw.data(),full.data(),videoRows,videoRows!=rows,true);
        }
        // The preview quad spans the frame, but the GS scissor only exposes
        // a window. Keep the existing background outside the inclusive clip.
        auto clip=gs[0x40];
        int x0=clip&2047,x1=(clip>>16)&2047,y0=(clip>>32)&2047,y1=(clip>>48)&2047;
        if(rows==256 && (gs[0x42]&255)==0x44 &&
           (x0 || y0 || x1<639 || y1<255 || (raw[0]>>24)<128)){
            static std::vector<uint32_t> backdrop(width*height);
            scale(bus.rgb.data()+page*640*512,backdrop.data(),256);
            buf.resize(active*height);
            auto column=[](int x){return std::clamp((x*active+319)/640,0,active);};
            int left=column(x0),right=std::max(left,column(x1+1));
            scanlines(0,height,[&](int y){
                int sy=(2*y+1)*128/height;
                auto dst=buf.data()+y*active;
                auto bg=backdrop.data()+y*width+margin;
                auto fg=full.data()+y*width+margin;
                if(sy<y0 || sy>y1){std::copy_n(bg,active,dst);return;}
                std::copy_n(bg,left,dst);
                std::copy_n(bg+right,active-right,dst+right);
                for(int x=left;x<right;x++){
                    unsigned amount=fg[x]>>24;
                    dst[x]=amount>=128?fg[x]:pack(lerp(unpack(bg[x]),unpack(fg[x]),amount/128.f));
                }
            });
            videoBase[page]=nullptr;
        }else videoBase[page]=full.data();
        owner=&bus;fieldOrigin[page]=p.y;frameId[page]=bus.flips;
        return;
    }
    if(!separate && !flat && uMax==639 && vMax==479 && (fmt==20 || fmt==19) && p.x==-8 && (p.y==-4 || p.y==-8 || p.y==-12) && q.x==10232 &&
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
            scale(raw.data(),full.data(),480,0,nullptr,true);
            for(int y=0;y<height;++y)
                std::copy_n(full.data()+y*width+margin,active,filtered.data()+y*active);
        }
        videoBase[page]=nullptr;
        owner=&bus;fieldOrigin[page]=p.y;buf=filtered;frameId[page]=bus.flips;
        return;
    }
    if(!separate && (frameId[page]!=bus.flips || (buf.empty() && !videoBase[page]) || (!flat && uMax==639 && vMax==479)))return;
    if(auto video=videoBase[page];!separate && video){
        buf.resize(active*height);
        for(int y=0;y<height;++y)std::copy_n(video+y*width+margin,active,buf.data()+y*active);
        videoBase[page]=nullptr;
    }
    if(buf.empty())return;
    auto transform=[&](Point v){return Point{(v.x+8)*active,(v.y-(separate?-8:fieldOrigin[page]))*height};};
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
    const bool additive=(gs[0x42]&255)==0x48;
    auto blendPixel=[&](uint32_t& dst,__m128 color){
        float alpha=_mm_cvtss_f32(_mm_shuffle_ps(color,color,255))/128.f;
        if(alpha<=0)return;
        auto old=unpack(dst);
        auto result=additive?_mm_add_ps(old,_mm_mul_ps(color,_mm_set1_ps(alpha))):lerp(old,color,alpha);
        auto value=pack(result);
        if(separate){
            float opacity=additive?0.f:std::min(alpha,1.f);
            unsigned coverage=unsigned((dst>>24)+(255-(dst>>24))*opacity+.5f);
            value=(value&0xffffff)|(coverage<<24);
        }
        dst=value;
    };
    // Cache filtered texels before tint and opacity. Geometry, texture
    // pages and palette must match; animated fades still blend every draw.
    struct Layer {
        std::array<uint64_t,11> key{};
        std::vector<uint8_t> blocks;
        std::array<uint32_t,256> clut{};
        // Only pixels inside the recorded row spans are ever read. Avoid
        // clearing both rectangular halves when a triangle enters the cache.
        std::unique_ptr<__m128[]> colors;
        std::unique_ptr<uint32_t[]> before,after;
        size_t capacity{},savedCapacity{};
        bool saved{};
        uint32_t tint{};
        bool additive{};
        struct Span{int begin,end;};
        std::vector<Span> spans;
        bool second{};
        int x0{},y0{},w{};
    };
    static Layer layers[4],glyphs[512][2],tiles[32][2];
    Layer* layer=nullptr;
    const bool large=fmt==19 && uMax>=256 && uMax<1024 && vMax<512;
    if(!card && !flat && (large || ((fmt==19 || fmt==20) && uMax<256 && vMax<512 && stride<=4))){
        int x0=std::max(0,std::min({p.x,q.x,r.x})/10240);
        int y0=std::max(0,std::min({p.y,q.y,r.y})/4096);
        int w=std::min(active,1+std::max({p.x,q.x,r.x})/10240)-x0;
        int h=std::min(height,1+std::max({p.y,q.y,r.y})/4096)-y0;
        if(w<=0 || h<=0)return;
        auto pos=[](Point v){return uint64_t(uint32_t(v.x))<<32|uint32_t(v.y);};
        // Whole-pixel translations preserve all three edge values. Share
        // samples only for unclipped rectangles of identical size.
        bool interior=x0>0 && y0>0 && x0+w<active && y0+h<height &&
            x0*10240>=left && (x0+w)*10240<=right && y0*4096>=top && (y0+h)*4096<=bottom;
        auto at=[&](Point v){return interior?pos({v.x-x0*10240,v.y-y0*4096}):pos(v);};
        std::array<uint64_t,11> key{at(p),at(q),at(r),a.st,b.st,c.st,
            interior?(uint64_t(w)<<32)|h:0,gs[0]|(uint64_t(separate)<<63),gs[8],sc,tex};
        uint64_t hash=0;
        for(auto part:key)hash=(hash^part)*0x9e3779b97f4a7c15ull;
        hash^=hash>>30;hash*=0xbf58476d1ce4e5b9ull;hash^=hash>>27;
        // Bound storage per class even when a page is stretched to full screen.
        // The bike cutouts on the displacement panel are about 340x300
        // pixels each. Retain them in the same bounded two-way tile cache.
        if(large || w*h<=49152 || (fmt==19 && w*h<=114688 && !separate)){
            auto& pair=w*h<=4096 && fmt==20 && uMax<128 ? glyphs[hash>>55]:tiles[hash>>59];
            if(!large && pair[pair[0].second].key!=key)pair[0].second=!pair[0].second;
            // A short header must not evict the large motorcycle panel.
            auto& cache=large?layers[(p.y==q.y?0:1)+(h<=256?2:0)]:pair[pair[0].second];
            // Compare the swizzled pages directly instead of decoding every
            // texel twice just to verify that the layer is unchanged.
            auto data=bus.vram.data()+base*256;
            size_t bytes=std::min<size_t>(bus.vram.size()-base*256,
                (vMax/(fmt==19?64:128)*(stride/2)+uMax/128+1)*8192);
            unsigned entries=fmt==19?256:16;
            if(cache.key==key && cache.blocks.size()==bytes &&
               !std::memcmp(cache.clut.data(),palette,entries*sizeof(uint32_t)) &&
               !std::memcmp(cache.blocks.data(),data,bytes)){
                // Reuse a composited span only when both the decoded layer
                // and all background bytes underneath it are unchanged.
                const bool reuse=cache.saved && cache.tint==uint32_t(c.rgba)
                                 && cache.additive==additive && !separate;
                auto cachedRow=[&](int y){
                    const auto [begin,end]=cache.spans[y];
                    if(begin==end)return;
                    auto dstRow=buf.data()+(y0+y)*active+x0+begin;
                    int at=y*w+begin;
                    if(reuse && !std::memcmp(dstRow,cache.before.get()+at,(end-begin)*4)){
                        std::copy_n(cache.after.get()+at,end-begin,dstRow);
                        return;
                    }
                    for(int x=begin;x<end;++x){
                        auto color=_mm_mul_ps(cache.colors[y*w+x],gain);
                        float alpha=_mm_cvtss_f32(_mm_shuffle_ps(color,color,255));
                        if(alpha==0)continue;
                        auto& dst=buf[(y0+y)*active+x0+x];
                        blendPixel(dst,color);
                    }
                };
                // Blending a cached thumbnail takes less work than waking
                // the full raster pool twice per icon.
                if(w*h<=114688){
                    for(int y=0;y<h;y++)cachedRow(y);
                }else scanlines(0,h,cachedRow);
                return;
            }
            cache.key=key;
            cache.blocks.assign(data,data+bytes);
            std::copy_n(palette,entries,cache.clut.begin());
            if(cache.capacity<size_t(w*h)){
                cache.colors=std::make_unique_for_overwrite<__m128[]>(w*h);
                cache.capacity=w*h;
            }
            cache.tint=uint32_t(c.rgba);
            cache.additive=additive;
            size_t pixels=(!separate && fmt==19 && w*h>=32768)?w*h:0;
            if(cache.savedCapacity<pixels){
                cache.before=std::make_unique_for_overwrite<uint32_t[]>(pixels);
                cache.after=std::make_unique_for_overwrite<uint32_t[]>(pixels);
                cache.savedCapacity=pixels;
            }
            cache.saved=pixels!=0;
            cache.spans.assign(h,{0,0});
            cache.x0=x0;cache.y0=y0;cache.w=w;
            layer=&cache;
        }
    }
    scanlines(std::max(0,std::min({p.y,q.y,r.y})/4096),std::min(height,1+std::max({p.y,q.y,r.y})/4096),[&](int y){
        // Clip the line exactly at pixel centres. Only integer edges are
        // stepped, leaving floating point interpolation and tint unchanged.
        int first=std::max({0,(left+5119)/10240,std::min({p.x,q.x,r.x})/10240});
        int last=std::min({active-1,(right-5121)/10240,std::max({p.x,q.x,r.x})/10240});
        int sy=y*4096+2048;
        if(sy<top || sy>=bottom || right<=5120)return;
        auto clip=[&](Point l,Point h){
            if(first>last)return;
            int64_t e=edge(l,h,{first*10240+5120,sy})-bias(l,h);
            int64_t d=int64_t(l.y-h.y)*10240;
            if(e<0){
                if(d<=0 || e+d*(last-first)<0){first=last+1;return;}
                first+=int((-e+d-1)/d);
            }else if(d<0 && e+d*(last-first)<0)last=first+int(e/-d);
        };
        clip(q,r);clip(r,p);clip(p,q);
        if(first>last)return;
        if(card){
            int lo=640,hi=-1,mid=(2*y+1)*256/height;
            for(int j=std::max(0,mid-2);j<=std::min(511,mid+2);++j){
                lo=std::min(lo,beginInk[j]);hi=std::max(hi,endInk[j]);
            }
            int l=(lo-2)*active/640,h=(hi+3)*active/640;
            auto row=buf.data()+y*active;
            while(first<=last && first<l && !(row[first]&0xffffff)){
                row[first]=blackAlpha[row[first]>>24];++first;
            }
            while(first<=last && last>h && !(row[last]&0xffffff)){
                row[last]=blackAlpha[row[last]>>24];--last;
            }
            if(first>last)return;
        }
        if(flat && !separate && !additive && a.rgba==b.rgba && a.rgba==c.rgba &&
           !(uint32_t(c.rgba)&0xffffff) && (c.rgba>>24&255)<=128){
            // Round x*(128-alpha)/128 to nearest even exactly as pack().
            int opacity=c.rgba>>24&255;
            auto scale=_mm_set1_epi16(short(128-opacity));
            auto extra=_mm_set_epi16(short(opacity*opacity),0,0,0,short(opacity*opacity),0,0,0);
            auto round=[&](__m128i pixels){
                auto n=_mm_add_epi16(_mm_mullo_epi16(pixels,scale),extra);
                auto bit=_mm_and_si128(_mm_srli_epi16(n,7),_mm_set1_epi16(1));
                return _mm_srli_epi16(_mm_add_epi16(n,_mm_add_epi16(_mm_set1_epi16(63),bit)),7);
            };
            for(;first+3<=last;first+=4){
                auto target=reinterpret_cast<__m128i*>(buf.data()+y*active+first);
                auto v=_mm_loadu_si128(target);
                auto lo=round(_mm_unpacklo_epi8(v,_mm_setzero_si128()));
                auto hi=round(_mm_unpackhi_epi8(v,_mm_setzero_si128()));
                _mm_storeu_si128(target,_mm_packus_epi16(lo,hi));
            }
        }
        if(layer)layer->spans[y-layer->y0]={first-layer->x0,last-layer->x0+1};
        const bool save=layer && layer->saved;
        int at=save?(y-layer->y0)*layer->w+first-layer->x0:0;
        if(save)std::copy_n(buf.data()+y*active+first,last-first+1,layer->before.get()+at);
        for(int x=first;x<=last;++x){
            Point s{x*10240+5120,sy};
            auto ea=edge(q,r,s),eb=edge(r,p,s);
            if(flat){
                auto& dst=buf[y*active+x];
                auto rgba=[](uint32_t v){return unpack((v&0xff00ff00)|((v&255)<<16)|((v>>16)&255));};
                auto col=rgba(c.rgba);
                if(a.rgba!=c.rgba || b.rgba!=c.rgba)
                    col=_mm_add_ps(lerp(col,rgba(a.rgba),float(ea*inv)),
                        _mm_mul_ps(_mm_sub_ps(rgba(b.rgba),col),_mm_set1_ps(float(eb*inv))));
                blendPixel(dst,col);
                continue;
            }
            float wa=float(ea*inv),wb=float(eb*inv);
            auto coord=[&](int axis,unsigned m){
                return std::clamp(uv(a,axis)*wa+uv(b,axis)*wb+uv(c,axis)*(1-wa-wb)-.5f,0.f,float(m));
            };
            float u=coord(0,uMax),v=coord(1,vMax);
            unsigned i=unsigned(u),j=unsigned(v),k=std::min(i+1,uMax),l=std::min(j+1,vMax);
            // Tighten indexed glyph transitions without sampling across the
            // edge of a font atlas. Symmetry preserves half-texel positions.
            static const bool detail=!std::getenv("TT_LEGACY_FIELD");
            auto weight=[&](float f){
                return detail && (fmt==19 || fmt==20)?f+.65f*f*(1.f-f)*(2.f*f-1.f):f;
            };
            const float dx=weight(u-i),dy=weight(v-j);
            auto aa=sample(i,j),ab=sample(k,j),ba=sample(i,l),bb=sample(k,l);
            // Do not mix an invisible palette entry's RGB into visible menu
            // lettering. Keep the original coverage for the GS alpha blend.
            const bool coverage=detail && !separate && (fmt==19 || fmt==20) &&
                (((aa^ab)|(aa^ba)|(aa^bb))>>24);
            auto fetch=[&](uint32_t t){
                auto v=unpack(t);
                if(!coverage)return v;
                return _mm_mul_ps(v,_mm_set_ps(1.f,float(t>>24),float(t>>24),float(t>>24)));
            };
            auto lo=lerp(fetch(aa),fetch(ab),dx);
            auto hi=lerp(fetch(ba),fetch(bb),dx);
            auto filtered=lerp(lo,hi,dy);
            if(coverage){
                float alpha=_mm_cvtss_f32(_mm_shuffle_ps(filtered,filtered,255));
                if(alpha>0.f)filtered=_mm_div_ps(filtered,_mm_set_ps(1.f,alpha,alpha,alpha));
            }
            if(layer)layer->colors[(y-layer->y0)*layer->w+x-layer->x0]=filtered;
            auto color=_mm_mul_ps(gain,filtered);
            auto& dst=buf[y*active+x];
            blendPixel(dst,color);
        }
        if(save)std::copy_n(buf.data()+y*active+first,last-first+1,layer->after.get()+at);
    });
}
}

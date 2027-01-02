// Four neighboring covered fragments. Only for proven independent 32-bit
// color and Z24 surfaces. No lane may sample a page being written.
// Keep the scalar order of every double operation, including both divisions.
#if defined(__AVX2__)
struct FogSpan {
    using V=GraphicsBus::Vertex;
    V a,b,c;
    uint64_t tex,load;
    unsigned fog,keep,umask,vmask,umin,umax,vmin,vmax,wrap;
    bool shade,writeZ;
    unsigned test;
    bool addDestinationAlpha;
    double area;
    int da,db;
    uint8_t* mem;
    template<int fmt,bool blend>
    int draw(int x,int last,unsigned row,unsigned depth,int ea,int eb) const{
        auto i=[](unsigned n){return _mm_set1_epi32(int(n));};
        auto d=[](double n){return _mm256_set1_pd(n);};
        auto real=[](uint64_t v){return double(std::bit_cast<float>(uint32_t(v)));};
        auto ramp=[&](int origin,int step){
            return _mm256_add_pd(d(origin),_mm256_mul_pd(d(step),_mm256_setr_pd(0,1,2,3)));
        };
        auto e0=ramp(ea,da),e1=ramp(eb,db);
        const auto mask=i(255),zmask=i(0xffffff);
        // Include the short tail in the vector path. Mask the column
        // lookup itself, so even the last pixel of a row is safe.
        const auto lanes=_mm_setr_epi32(0,1,2,3);
        auto z=[](V v){return (v.xy>>32)&0xffffff;};
        const auto farthest=i(unsigned(std::max({z(a),z(b),z(c)})));
        for(;x<=last;x+=4){
            auto covered=_mm_cmpgt_epi32(i(last-x+1),lanes);
            auto offsets=_mm_maskload_epi32(reinterpret_cast<const int*>(column32.data()+x),covered);
            auto za=_mm_xor_si128(_mm_add_epi32(offsets,i(depth)),i(6144));
            auto read=[&](__m128i addr){return _mm_i32gather_epi32(reinterpret_cast<const int*>(mem),addr,1);};
            auto oldZ=read(za);
            auto depth24=_mm_and_si128(oldZ,zmask);
            // Inside the triangle, no fragment exceeds all three vertex
            // depths. A strict comparison preserves ties in the GS test.
            if(_mm_testc_si128(_mm_cmpgt_epi32(depth24,farthest),covered)){
                e0=_mm256_add_pd(e0,d(4*da));e1=_mm256_add_pd(e1,d(4*db));
                continue;
            }
            auto wa=_mm256_div_pd(e0,d(area)),wb=_mm256_div_pd(e1,d(area));
            auto wc=_mm256_sub_pd(_mm256_sub_pd(d(1),wa),wb);
            e0=_mm256_add_pd(e0,d(4*da));e1=_mm256_add_pd(e1,d(4*db));
            auto mix=[&](double l,double m,double n){
                return _mm256_add_pd(_mm256_add_pd(_mm256_mul_pd(d(l),wa),_mm256_mul_pd(d(m),wb)),
                                     _mm256_mul_pd(d(n),wc));
            };
            auto value=_mm256_cvttpd_epi32(mix(z(a),z(b),z(c)));
            auto reject=_mm_cmpgt_epi32(depth24,value);
            int pass=_mm_movemask_ps(_mm_castsi128_ps(_mm_andnot_si128(reject,covered)));
            if(!pass)continue;
            __m128i texels{};
            if constexpr(fmt>=0){
                auto div=mix(real(a.rgba>>32),real(b.rgba>>32),real(c.rgba>>32));
                auto coord=[&](int shift,unsigned sizeMask,unsigned mode,unsigned lo,unsigned hi){
                    auto uv=[&](V v){return real(v.st>>shift)*(sizeMask+1);};
                    auto f=_mm256_div_pd(mix(uv(a),uv(b),uv(c)),div);
                    if(!mode)return _mm_and_si128(_mm256_cvttpd_epi32(_mm256_floor_pd(f)),i(sizeMask));
                    return _mm256_cvttpd_epi32(_mm256_min_pd(d(hi),_mm256_max_pd(d(lo),f)));
                };
                auto u=coord(0,umask,wrap&3,umin,umax);
                auto v=coord(32,vmask,wrap>>2,vmin,vmax);
                if constexpr(fmt==20){
                    // PSMT4 addresses are in nibbles. Read only aligned
                    // words inside VRAM, even at the last byte of a page.
                    auto active=_mm_cmpeq_epi32(_mm_and_si128(i(pass),_mm_setr_epi32(1,2,4,8)),
                                                 _mm_setr_epi32(1,2,4,8));
                    auto page=_mm_add_epi32(_mm_srli_epi32(u,7),
                        _mm_mullo_epi32(_mm_srli_epi32(v,7),i((tex>>15)&31)));
                    auto axis=[&](int k,__m128i coord){
                        return _mm_i32gather_epi32(reinterpret_cast<const int*>(nibbleAxes[k].data()),
                                                  _mm_and_si128(coord,i(127)),4);
                    };
                    auto pos=_mm_add_epi32(i((tex&16383)*512),_mm_add_epi32(_mm_slli_epi32(page,14),
                                          _mm_xor_si128(axis(0,u),axis(1,v))));
                    auto bad=_mm_cmpgt_epi32(pos,i(8388607));
                    GraphicsBus::check(_mm_testz_si128(active,bad));
                    auto addr=_mm_and_si128(_mm_srli_epi32(pos,1),i(4194300));
                    auto word=_mm_mask_i32gather_epi32(_mm_setzero_si128(),
                        reinterpret_cast<const int*>(mem),addr,active,1);
                    auto idx=_mm_and_si128(_mm_srlv_epi32(word,
                        _mm_slli_epi32(_mm_and_si128(pos,i(7)),2)),i(15));
                    const bool exchanged=(load>>20&63)==19 && (load>>61) && !(tex>>61) &&
                                          ((load^tex)&(0x7ffffull<<37))==0;
                    auto table=(exchanged?clut32:slice32).data()+16*(tex>>56&15);
                    auto off=_mm_i32gather_epi32(reinterpret_cast<const int*>(table),idx,4);
                    auto color=_mm_add_epi32(off,i((tex>>37&16383)*256));
                    GraphicsBus::check(_mm_testz_si128(active,_mm_cmpgt_epi32(color,i(4194300))));
                    texels=_mm_mask_i32gather_epi32(_mm_setzero_si128(),
                        reinterpret_cast<const int*>(mem),color,active,1);
                }else if constexpr(fmt==0){
                    // GS row and column bits are disjoint within a page.
                    static const auto row32=[]{
                        std::array<unsigned,32> offsets{};
                        for(unsigned y=0;y<32;++y)offsets[y]=GraphicsBus::byte32(0,1,0,y);
                        return offsets;
                    }();
                    auto col=_mm_i32gather_epi32(reinterpret_cast<const int*>(column32.data()),_mm_and_si128(u,i(63)),4);
                    auto line=_mm_i32gather_epi32(reinterpret_cast<const int*>(row32.data()),_mm_and_si128(v,i(31)),4);
                    auto page=_mm_add_epi32(_mm_srli_epi32(u,6),_mm_mullo_epi32(_mm_srli_epi32(v,5),i((tex>>14)&63)));
                    auto block=_mm_add_epi32(i(tex&16383),_mm_slli_epi32(page,5));
                    auto addr=_mm_add_epi32(_mm_slli_epi32(block,8),_mm_or_si128(col,line));
                    auto active=_mm_andnot_si128(reject,covered);
                    GraphicsBus::check(_mm_testz_si128(active,_mm_cmpgt_epi32(addr,i(4194300))));
                    texels=_mm_mask_i32gather_epi32(_mm_setzero_si128(),reinterpret_cast<const int*>(mem),addr,active,1);
                }else{
                    alignas(16) unsigned us[4],vs[4],addr[4]{};
                    _mm_store_si128((__m128i*)us,u);_mm_store_si128((__m128i*)vs,v);
                    for(unsigned j=0;j<4;++j){
                        if(!(pass&(1<<j)))continue;
                        if constexpr(fmt==19){
                            auto pos=GraphicsBus::byte8(tex&16383,tex>>14&63,us[j],vs[j]);
                            GraphicsBus::check(pos<4194304);
                            addr[j]=(tex>>37&16383)*256+clut32[mem[pos]];
                            GraphicsBus::check(addr[j]<=4194304-4);
                        }
                    }
                    // Do not read an arbitrary page through an inactive lane.
                    auto active=_mm_cmpeq_epi32(_mm_and_si128(i(pass),_mm_setr_epi32(1,2,4,8)),_mm_setzero_si128());
                    texels=_mm_mask_i32gather_epi32(_mm_setzero_si128(),reinterpret_cast<const int*>(mem),
                            _mm_load_si128((__m128i*)addr),_mm_xor_si128(active,i(~0u)),1);
                }
            }
            auto channel=[&](int shift){
                auto ch=[&](V v){return unsigned(v.rgba>>shift)&255;};
                auto src=i(ch(c));
                // The fourth channel is usually constant even on shaded
                // triangles. Its nearest-integer result is invariant.
                if(shade && (ch(a)!=ch(c) || ch(b)!=ch(c))){
                    auto f=mix(ch(a),ch(b),ch(c));
                    src=_mm256_cvttpd_epi32(f);
                    auto frac=_mm256_sub_pd(f,_mm256_cvtepi32_pd(src));
                    src=_mm_add_epi32(src,_mm256_cvttpd_epi32(_mm256_and_pd(
                        _mm256_cmp_pd(frac,d(.5),_CMP_GE_OQ),d(1))));
                }
                if constexpr(fmt>=0)if(shift!=24 || (tex>>34&1)){
                    auto s=_mm_and_si128(_mm_srli_epi32(texels,shift),mask);
                    src=tex>>35&1?s:_mm_min_epi32(mask,_mm_srli_epi32(_mm_mullo_epi32(s,src),7));
                }
                return src;
            };
            auto alpha=channel(24);
            // RGB_ONLY on alpha-test failure preserves destination alpha
            // and Z, but must still blend all three colour channels.
            int write=pass;
            auto preserve=i(keep);
            if(test&1){
                auto passing=_mm_cmpgt_epi32(alpha,i((test>>4)&255));
                write&=_mm_movemask_ps(_mm_castsi128_ps(passing));
                if(test==0x5b7fd)
                    preserve=_mm_or_si128(preserve,_mm_andnot_si128(passing,i(0xff000000u)));
                else pass=write;
            }
            if(!pass)continue;
            if(!writeZ && keep==0xffffff && test==0x5820c){
                // Only the alpha byte is writable. Fog and blending affect RGB.
                alignas(16) unsigned a8[4];
                _mm_store_si128((__m128i*)a8,alpha);
                for(int j=0;j<4;++j)if(pass&(1<<j))mem[row+column32[x+j]+3]=uint8_t(a8[j]);
                continue;
            }
            auto ca=_mm_add_epi32(offsets,i(row));
            // Full replacement has no destination dependency.
            const bool readColor=blend || keep || test==0x5b7fd;
            auto old=readColor?read(ca):_mm_setzero_si128();
            auto fogValue=_mm256_cvttpd_epi32(mix(a.xy>>56,b.xy>>56,c.xy>>56));
            // Four RGBA pixels in sixteen unsigned words. The weighted
            // fog sum is at most 65025, including both terms.
            __m128i rgba;
            if(!shade){
                // Modulate four packed texels with one constant RGBA.
                // 255*255 fits in an unsigned 16-bit lane.
                rgba=i(unsigned(c.rgba));
                if constexpr(fmt>=0){
                    if(tex>>35&1 || (unsigned(c.rgba)&0xffffff)==0x808080)rgba=texels;
                    else{
                        auto mod=_mm256_mullo_epi16(_mm256_cvtepu8_epi16(rgba),_mm256_cvtepu8_epi16(texels));
                        auto scaled=_mm256_srli_epi16(mod,7);
                        rgba=_mm_packus_epi16(_mm256_castsi256_si128(scaled),_mm256_extracti128_si256(scaled,1));
                    }
                    rgba=_mm_blendv_epi8(rgba,_mm_slli_epi32(alpha,24),i(0xff000000u));
                }
            }else{
                rgba=channel(0);
                rgba=_mm_or_si128(rgba,_mm_slli_epi32(channel(8),8));
                rgba=_mm_or_si128(rgba,_mm_slli_epi32(channel(16),16));
                rgba=_mm_or_si128(rgba,_mm_slli_epi32(alpha,24));
            }
            auto spread=[](__m128i x){
                return _mm256_cvtepu8_epi16(_mm_shuffle_epi8(x,_mm_setr_epi8(
                    0,0,0,0,4,4,4,4,8,8,8,8,12,12,12,12)));
            };
            auto factor=spread(fogValue);
            auto back=_mm256_cvtepu8_epi16(i(fog));
            auto sum=_mm256_add_epi16(_mm256_mullo_epi16(_mm256_cvtepu8_epi16(rgba),factor),
                _mm256_mullo_epi16(back,_mm256_sub_epi16(_mm256_set1_epi16(255),factor)));
            auto s=_mm256_srli_epi16(_mm256_add_epi16(_mm256_add_epi16(sum,
                _mm256_set1_epi16(1)),_mm256_srli_epi16(sum,8)),8);
            if constexpr(blend){
                // Signed high product gives floor(term * weight / 128).
                // Both shifted operands fit in a signed word.
                auto dst=_mm256_cvtepu8_epi16(old);
                auto term=addDestinationAlpha?s:_mm256_sub_epi16(s,dst);
                auto weight=spread(addDestinationAlpha?_mm_srli_epi32(old,24):alpha);
                s=_mm256_add_epi16(dst,_mm256_mulhi_epi16(_mm256_slli_epi16(term,6),
                                                          _mm256_slli_epi16(weight,3)));
            }
            auto packed=_mm_packus_epi16(_mm256_castsi256_si128(s),_mm256_extracti128_si256(s,1));
            auto result=_mm_blendv_epi8(packed,rgba,i(0xff000000u));
            result=_mm_or_si128(_mm_and_si128(old,preserve),_mm_andnot_si128(preserve,result));
            auto nz=_mm_or_si128(_mm_andnot_si128(zmask,oldZ),value);
            alignas(16) unsigned colors[4],zs[4];
            _mm_store_si128((__m128i*)colors,result);_mm_store_si128((__m128i*)zs,nz);
            // Each pair at an even X is contiguous in both swizzles.
            if(pass==15 && !(x&1) && (!writeZ || write==15)){
                for(int j:{0,2}){
                    unsigned off=column32[x+j];
                    if(writeZ)std::memcpy(mem+((depth+off)^6144),zs+j,8);
                    std::memcpy(mem+row+off,colors+j,8);
                }
                continue;
            }
            for(int j=0;j<4;++j)if(pass&(1<<j)){
                unsigned off=column32[x+j];
                if(writeZ && (write&(1<<j)))std::memcpy(mem+((depth+off)^6144),zs+j,4);
                std::memcpy(mem+row+off,colors+j,4);
            }
        }
        return x;
    }
};
#endif

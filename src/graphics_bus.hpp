#pragma once
#include <array>
#include <type_traits>
#include <span>
#include <vector>
#include <cstring>
#include <stdexcept>
#include <cstdint>
#include <algorithm>
#include <source_location>
#include <string>
#include <bit>
#include <cmath>
struct GraphicsBus {
    // Only the owning render loop may retain work over a VIF1 interrupt.
    struct SceneWindow {
        explicit SceneWindow(GraphicsBus&);
        SceneWindow(const SceneWindow&)=delete;
        ~SceneWindow() noexcept(false);
        bool active=false;
    };
    static void sceneBarrier();
    using Bytes=std::span<const uint8_t>;
    std::array<uint8_t,4096> vu0{};
    std::array<uint8_t,4096> vu0Data{};
    uint32_t vif0Mask=0,vif0Cycle=0x101,vif0IRQ=0;
    std::vector<uint8_t> vif0Tail;
    std::array<uint8_t,16384> vu1{};
    unsigned uploaded[2]{},packets=0;
    uint64_t gs[128]{};
    bool finishPending=false;
    std::vector<uint8_t> vram=std::vector<uint8_t>(4194304);
    unsigned pending=0,images=0,imageBytes=0;
    static constexpr unsigned nibble4(unsigned base,unsigned stride,unsigned x,unsigned y){
        unsigned u=y/16%8,v=x/32%4;
        unsigned block=(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
        unsigned b=base+32*(y/128*(stride/2)+x/128)+block;
        unsigned p=128*(y%16/4)+16*(y&1)+((y&2)>>1)+2*(x%32/8)+8*(x&1)+16*(x&6);
        return b*512+(p^((((y>>1)^(y>>2))&1)*64));
    }
    static unsigned byte32(unsigned base,unsigned stride,unsigned x,unsigned y){
        unsigned u=x/8%8,v=y/8%4;
        unsigned block=base+32*(y/32*stride+x/64)+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
        unsigned p=(y%8/2)*16+2*(y&1)+2*(x&6)+(x&1);
        check(block<16384);
        return block*256+p*4;
    }
    static unsigned byte16(unsigned base,unsigned stride,unsigned x,unsigned y){
        unsigned u=y/8%8,v=x/16%4;
        unsigned block=(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
        unsigned b=base+32*(y/64*stride+x/64)+block;
        unsigned p=32*(y%8/2)+4*(y&1)+(x%16/8)+2*(x&1)+4*(x&6);
        check(b<16384);
        return b*256+p*2;
    }
    static unsigned depth16(unsigned zbuf,unsigned pitch,unsigned x,unsigned y){
        unsigned layout=(zbuf>>24)&15;
        check(layout==2 || layout==10);
        unsigned addr=byte16((zbuf&511)*32,pitch,x,y);
        if(layout==10){
            // PSMZ16S swaps the high block bits within each 64x64 page.
            unsigned block=(addr>>8)&31;
            addr=(addr&~0x1f00u)|(((block&3)|((block&4)<<1)|
                  ((block&8)<<1)|((block&16)>>2))<<8);
        }
        return addr^(24*256);
    }
    static unsigned byte8(unsigned base,unsigned stride,unsigned x,unsigned y){
        unsigned u=x/16%8,v=y/16%4;
        unsigned block=(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
        unsigned b=base+32*(y/64*(stride/2)+x/128)+block;
        unsigned p=64*(y%16/4)+8*(y&1)+((y&2)>>1)+2*(x%16/8)+4*(x&1)+8*(x&6);
        return b*256+(p^((((y>>1)^(y>>2))&1)*32));
    }
    void upload(Bytes data);
    static void check(bool ok,std::source_location at=std::source_location::current()){
        if(!ok)throw std::runtime_error("unsupported or malformed graphics packet at line "+std::to_string(at.line()));
    }
    template<class T> static T take(Bytes& b){
        check(b.size()>=sizeof(T));
        T v;std::memcpy(&v,b.data(),sizeof v);b=b.subspan(sizeof v);return v;
    }
    // PAL boot path only. Keep the two RGB surfaces separate from indexed texture memory.
    std::vector<uint32_t> rgb=std::vector<uint32_t>(2*640*512);
    uint64_t display[16]{},first=0,uv0=0;
    // Split battle switches DISPFB2 to PSMCT16. These surfaces are
    // rendered directly into swizzled GS memory, outside the RGB mirror.
    const uint32_t* scanoutPixels(std::vector<uint32_t>& scratch) const{
        sceneBarrier();
        const auto fb=display[9];
        unsigned page=fb&511;
        check(page==0 || page==160);
        if(((fb>>15)&31)!=2)return rgb.data()+page/160*640*512;
        unsigned stride=(fb>>9)&63,ox=(fb>>32)&2047,oy=(fb>>43)&2047;
        check(stride==10 && !ox && !oy);
        scratch.resize(640*512);
        for(unsigned y=0;y<512;++y)for(unsigned x=0;x<640;++x){
            auto a=byte16(page*32,stride,x,y);
            unsigned p=vram[a]|unsigned(vram[a+1])<<8;
            unsigned c=((p&31)<<19)|((p&0x3e0)<<6)|((p&0x7c00)>>7);
            scratch[y*640+x]=0xff000000|c|((c>>5)&0x070707);
        }
        return scratch.data();
    }
    bool paired=false;
    uint64_t light=0;
    unsigned sprites=0,flips=0,clearStrips=0;
    unsigned stripCount=0,triangles=0,degenerate=0;
    struct Vertex {uint64_t xy,st,rgba;};
    Vertex strip[2]{};
    void triangle(Vertex a,Vertex b,Vertex c);
    struct Setup {
        int64_t area;
        uint16_t left,top,right,bottom;
        int dx[3],dy[3],bias[3];
    };
    void trianglePrepared(Vertex a,Vertex b,Vertex c,const Setup* setup);
    void hdSprite(unsigned page,int left,int top,int right,int bottom);
    void vertex(uint64_t xy,bool kick);
    void run7aa();
    void run7d4();
    void kickPairs(unsigned src,unsigned pairs);
    // Per-thread observer for presentation replays only. No bus layout change.
    static inline thread_local void (*observeGif)(Bytes)=nullptr;
    void replayGif(Bytes stream);
    void gif(Bytes b){
        if(observeGif)observeGif(b);
        decodeGif(b,*this);
    }
    template<class Output> static void decodeGif(Bytes b,Output& out){
        auto& pending=out.pending;
        auto& packets=out.packets;
        auto& paired=out.paired;
        auto& stripCount=out.stripCount;
        auto& finishPending=out.finishPending;
        auto& gs=out.gs;
        auto put=[&](unsigned reg,uint64_t value){
            if constexpr(std::is_same_v<Output,GraphicsBus>)gs[reg]=value;
            else out.put(reg,value);
        };
        while(!b.empty()){
            if(pending){
                check(b.size()>=pending);
                out.upload(b.first(pending));b=b.subspan(pending);pending=0;++packets;continue;
            }
            auto tag=take<uint64_t>(b),regs=take<uint64_t>(b);
            if(((tag>>58)&3)==2){
                check((tag&32768) && (tag&32767));
                pending=16*(tag&32767);continue;
            }
            unsigned n=tag>>60;
            if(!n)n=16;
            if(((tag>>58)&3)==1){
                unsigned count=(tag&32767)*n;
                for(unsigned i=0;i<count;i++){
                    unsigned reg=(regs>>(4*(i%n)))&15;
                    auto value=take<uint64_t>(b);
                    if(reg==15)continue;
                    check(reg<=7 || reg==12 || reg==13);
                    if(!reg){stripCount=0;paired=false;}
                    put(reg,value);
                    if(reg==4 || reg==5 || reg==12 || reg==13)out.vertex(value,reg<12);
                }
                if(count&1)take<uint64_t>(b);
                if(tag&32768)++packets;
                continue;
            }
            check(((tag>>58)&3)==0);
            if(tag&(1ull<<46)){put(0,tag>>47&2047);stripCount=0;paired=false;}
            // Packed STQ, RGBA, XYZF2 is the VU1 strip layout. Decode one
            // complete vertex at a time, retaining the original ADC decision.
            if(n==3 && (regs&0xfff)==0x412 && b.size()>=48*(tag&32767)){
                for(unsigned i=0;i<(tag&32767);++i){
                    auto v=take<std::array<uint64_t,6>>(b);
                    put(2,v[0]);
                    put(1,(v[2]&255)|((v[2]>>24)&0xff00)|((v[3]&255)<<16)|
                          ((v[3]>>8)&0xff000000)|(v[1]<<32));
                    put(4,(v[4]&65535)|((v[4]>>16)&0xffff0000)|
                          ((v[5]>>4&0xffffff)<<32)|((v[5]>>36&255)<<56));
                    out.vertex(gs[4],!(v[5]&(1ull<<47)));
                }
                if(tag&32768)++packets;
                continue;
            }
            uint32_t packedQ=0x3f800000;
            for(unsigned i=0;i<(tag&32767)*n;i++){
                unsigned reg=(regs>>(4*(i%n)))&15;
                auto data=take<uint64_t>(b),hi=take<uint64_t>(b),addr=hi&255;
                if(reg==15)continue;
                if(reg==2){put(2,data);packedQ=uint32_t(hi);continue;}
                if(reg==1){
                    put(1,(data&255)|((data>>24)&0xff00)|((hi&255)<<16)|((hi>>8)&0xff000000)|(uint64_t(packedQ)<<32));
                    continue;
                }
                if(reg==4){
                    put(4,(data&65535)|((data>>16)&0xffff0000)|((hi>>4&0xffffff)<<32)|((hi>>36&255)<<56));
                    out.vertex(gs[4],!(hi&(1ull<<47)));continue;
                }
                check(reg==14 && addr<128);
                if(!addr){stripCount=0;paired=false;}
                put(addr,data);
                if(addr==0x61)finishPending=true;
                // A+D uses the same GS vertex queue as REGLIST.
                if(addr==4 || addr==5 || addr==12 || addr==13)out.vertex(data,addr<12);
            }
            if(tag&32768)++packets;
        }
    }
    uint32_t vif1IRQ=0,vif1Serial=0;
    using Quad=std::array<uint32_t,4>;
    std::array<Quad,1024> vuData{};
    Quad vifRow{};
    unsigned vifMode=0;
    unsigned vifItop=0;
    std::array<Quad,8> vuTransform{};
    bool vuTransformReady=false;
    unsigned vifBase=0,vifOffset=0,vifTop=0,vifMask=0,vifCycle=0x101;
    bool secondBuffer=false;
    // PAL MSCAL 361: BAL 0, transform strip, XGKICK state then vertices.
    void runStrip(unsigned top){
        auto code=[&](unsigned i){uint64_t pair;std::memcpy(&pair,vu1.data()+i*8,8);return pair;};
        check(code(0x361)==0x000002ff420f049eull && code(0x3d9)==0x01e0d6db1003103full &&
              code(0x408)==0x000002ff800076fcull && code(0x409)==0x400002ff80003efcull);
        auto q=[&](unsigned i)->Quad&{return vuData.at(top+i);};
        auto read=[&](unsigned i,unsigned lane){return std::bit_cast<float>(q(i)[lane]);};
        auto kick=[&](unsigned i){
            auto& header=q(i);
            unsigned n=header[1]>>28;
            unsigned len=1+(header[0]&32767)*(n?n:16);
            check(top+i+len<=vuData.size() && (header[0]&32768) && !(header[1]>>26&3));
            gif(Bytes(reinterpret_cast<const uint8_t*>(vuData.data())+16*(top+i),16*len));
        };
        auto header=q(192);
        unsigned count=header[0]&32767;
        // NREG=3 consumes only the low three register descriptors.
        check(count && count<=64 && (header[2]&0xfff)==0x412 && header[1]>>28==3);
        q(241)=header;
        // LQI at 0x363 increments VI02 before the relative bases at 0x3d9.
        // Each group starts with two priming vertices. The loop bound
        // at VI05-1 counts output qwords after those vertices.
        unsigned groups=q(64)[3]&65535;
        check(groups && groups<=count/3);
        unsigned first=0;
        for(unsigned g=0;g<groups;++g){
          unsigned words=q(65+g)[3]&65535;
          check(words && words%3==0);
          unsigned end=first+2+words/3;
          check(end<=count);
          for(unsigned i=first;i<end;++i){
            Quad clip{},st{},xyz{};
            float w=0;
            for(unsigned k=0;k<4;++k){
                float v=read(193,k)*read(i,0)+read(194,k)*read(i,1);
                v+=read(195,k)*read(i,2);v+=read(196,k);
                // 3de issues DIV from VF03.w in parallel with MINI to VF06.
                if(k==3)w=v;
                clip[k]=std::bit_cast<uint32_t>(std::min(v,read(199,k)));
            }
            check(w!=0 && std::isfinite(w));
            float inv=1.f/w;
            for(unsigned k=0;k<4;++k){
                float pos=read(198,k)+std::bit_cast<float>(clip[k])*inv*read(197,k);
                check(std::isfinite(pos));
                xyz[k]=uint32_t(int32_t(std::clamp(double(pos)*16,-2147483648.,2147483647.)));
                st[k]=std::bit_cast<uint32_t>((k<2?read(64+i,k):1.f)*inv);
            }
            // LQI VF11, (VI04++) at 3e3/3ee/3f8, then SQI at 3ed/3f7/401.
            xyz[3]=(xyz[3]&0xff0)|(i<first+2?0x8000:0);
            q(242+i*3)=st;q(243+i*3)=q(128+i);q(244+i*3)=xyz;
          }
          first=end;
        }
        check(first==count);
        kick(217);kick(241);
    }
    void unpack(unsigned op,unsigned imm,unsigned count,Bytes& b){
        unsigned addr=(imm&1023)+((imm&0x8000)?vifTop:0);
        unsigned width=1+((op>>2)&3),size=4>>(op&3);
        unsigned cl=vifCycle&255,wl=vifCycle>>8&255;
        if(!wl)wl=256;
        // Skip inserts holes in VU memory. Fill inserts writes without
        // consuming the following vector or the next VIF command.
        check(size);
        const bool fill=cl<wl;
        const unsigned inputs=fill ? (count/wl)*cl+std::min(count%wl,cl) : count;
        const unsigned bytes=inputs*width*size;
        check(b.size()>=((bytes+3)&~3u));
        if(fill && cl){
            // Only row substitution and write protection have an unambiguous
            // source in a fill slot. Reject unsupported masks before writing.
            for(unsigned slot=0;slot<std::min(wl,count);++slot){
                unsigned mask=op&16?(vifMask>>(8*std::min(slot,3u)))&255:0;
                for(unsigned k=0;k<4;++k){
                    const unsigned select=(mask>>(2*k))&3;
                    check(select!=2 && (slot<cl || select!=0));
                }
            }
        }
        if(cl==wl && !(op&16) && addr+count<=vuData.size() && (vifMode==0 || vifMode==2)){
            // Fixed-size loads avoid a variable-size memcpy per component.
            auto decode=[&]<typename T,unsigned N,bool delta>(){
                for(unsigned i=0;i<count;++i){
                    std::array<T,N> v;
                    std::memcpy(v.data(),b.data()+sizeof(v)*i,sizeof(v));
                    Quad q=vifRow;
                    for(unsigned k=0;k<N;++k)q[k]=uint32_t(v[k]);
                    if constexpr(N==2){q[2]=q[0];q[3]=q[1];}
                    if constexpr(delta){
                        for(unsigned k=0;k<4;++k)q[k]+=vifRow[k];
                        vifRow=q;
                    }
                    vuData[addr+i]=q;
                }
            };
            bool done=true;
            if(!vifMode && op==0x6c)std::memcpy(vuData.data()+addr,b.data(),bytes);
            else if(!vifMode && op==0x6e && (imm&0x4000))decode.template operator()<uint8_t,4,false>();
            else if(!vifMode && op==0x65 && !(imm&0x4000))decode.template operator()<int16_t,2,false>();
            else if(!vifMode && op==0x64)decode.template operator()<uint32_t,2,false>();
            else if(!vifMode && op==0x68)decode.template operator()<uint32_t,3,false>();
            else if(op==0x69 && !(imm&0x4000)){
                if(vifMode)decode.template operator()<int16_t,3,true>();
                else decode.template operator()<int16_t,3,false>();
            }else if(op==0x6a && !(imm&0x4000)){
                if(vifMode)decode.template operator()<int8_t,3,true>();
                else decode.template operator()<int8_t,3,false>();
            }else done=false;
            if(done){b=b.subspan((bytes+3)&~3u);return;}
        }
        for(unsigned i=0;i<count;++i){
            Quad src=vifRow;
            if(!fill || i%wl<cl){
                const unsigned input=fill ? i/wl*cl+i%wl : i;
                for(unsigned j=0;j<width;++j){
                    unsigned v=0;
                    std::memcpy(&v,b.data()+(input*width+j)*size,size);
                    if(!(imm&0x4000) && size<4)v=size==1?uint32_t(int8_t(v)):uint32_t(int16_t(v));
                    src[j]=v;
                }
                if(width==1)src.fill(src[0]);
                if(width==2){src[2]=src[0];src[3]=src[1];}
            }
            unsigned offset=fill ? i : i/wl*cl+i%wl;
            auto& dst=vuData[(addr+offset)&1023];
            for(unsigned k=0;k<4;++k){
                unsigned mask=op&16?(vifMask>>(8*std::min(i%wl,3u)+2*k))&3:0;
                check(mask!=2);
                if(mask==3)continue;
                if(mask==1){dst[k]=vifRow[k];continue;}
                auto value=src[k];
                if(vifMode==1 || vifMode==2)value+=vifRow[k];
                if(vifMode>=2)vifRow[k]=value;
                dst[k]=value;
            }
        }
        b=b.subspan((bytes+3)&~3u);
    }
    struct VifTail {
        std::vector<uint8_t> storage;
        size_t cursor=0;
        size_t size() const{return storage.size()-cursor;}
        bool empty() const{return !size();}
        void clear(){cursor=storage.size();}
        Bytes takeRemaining(){
            auto tail=Bytes(storage).subspan(cursor);
            clear();
            return tail;
        }
        void retain(Bytes tail){
            // A resumed IRQ leaves a suffix of our own DMA snapshot.
            if(tail.empty()){clear();return;}
            if(tail.size()<=storage.size() &&
               tail.data()==storage.data()+(storage.size()-tail.size())){
                cursor=storage.size()-tail.size();
                return;
            }
            storage.assign(tail.begin(),tail.end());
            cursor=0;
        }
    } vif1Tail;
    std::vector<uint8_t> dmaStream;
    bool path3Masked=false;
    std::vector<std::vector<uint8_t>> deferredPath3;
    void resumeVif1(){
        check(vif1IRQ);
        auto tail=vif1Tail.takeRemaining();
        vif1IRQ=0;
        vif(1,tail);
    }
    void vif(unsigned ch,Bytes b);
    void recordFrame(unsigned channel,Bytes bytes={});
    void submitPath3(Bytes stream){
        if(path3Masked)deferredPath3.emplace_back(stream.begin(),stream.end());
        else gif(stream);
    }
    void transfer(unsigned ch,std::span<uint32_t> r,Bytes ram,Bytes scratch){
        check(r.size()>=4);
        check(ch<3 && (!ch || (r[0]&1)) && (r[0]&0x30)!=0x30);
        auto get=[&](uint32_t a,size_t n){
            auto mem=(a>>31)?scratch:ram;
            size_t p=a&0x7fffffff;
            check(!(p&15) && p<=mem.size() && n<=mem.size()-p);
            return mem.subspan(p,n);
        };
        auto& stream=dmaStream;
        stream.clear();
        auto append=[&](Bytes b){
            check(stream.size()+b.size()<=32*1024*1024);
            stream.insert(stream.end(),b.begin(),b.end());
        };
        unsigned mode=(r[0]>>2)&3;
        if(!mode){
            auto data=get(r[1],(r[2]&65535)*16);append(data);r[1]+=data.size();
        }else{
            check(mode==1 && !r[2]);
            // A legal chain can exceed 4096 tags. RAM is read-only until
            // submission, so a repeated tag address and active CALL stack
            // imply a cycle. Use Brent's algorithm without a per-tag table.
            std::array<uint32_t,4> anchor{};
            uint64_t power=1,span=0;
            for(uint64_t i=0;;i++){
                if(i>=4096){
                    unsigned depth=(r[0]>>4)&3;
                    check(depth<=2 && r.size()>=4+depth);
                    std::array<uint32_t,4> state{r[3],depth,depth?r[4]:0,depth==2?r[5]:0};
                    if(i==4096)anchor=state;
                    else{
                        check(state!=anchor);
                        if(++span==power){anchor=state;power*=2;span=0;}
                    }
                }
                auto tag=get(r[3],16);r[3]+=16;
                auto head=take<uint32_t>(tag),addr=take<uint32_t>(tag);
                unsigned id=head>>28&7,len=(head&65535)*16;
                check(id!=4); // REFS requires stall control.
                if(r[0]&64)append(tag);
                bool local=id==2 || id==1 || id>=5;
                r[1]=local?r[3]:addr;
                append(get(r[1],len));r[1]+=len;
                unsigned asp=(r[0]>>4)&3;
                bool end=!id || id==7;
                if(id==5){ // CALL pushes the tag after the inline payload.
                    check(asp<2 && 4+asp<r.size());
                    r[4+asp]=r[1];r[0]+=16;r[3]=addr;
                }else if(id==6){ // RET with no caller terminates the chain.
                    if(!asp){end=true;r[3]=r[1];}
                    else{
                        check(asp<=2 && 3+asp<r.size());
                        r[3]=r[3+asp];r[0]-=16;
                    }
                }else if(id==2)r[3]=addr;else if(local)r[3]+=len;
                r[0]=(r[0]&65535)|(head&0xffff0000);
                if(end || ((r[0]&128)&&(head>>31)))break;
            }
        }
        if(ch!=2)vif(ch,stream);
        else {
            // In native mode recordFrame may transfer the complete, unmasked
            // DMA stream to the GS queue. An empty GIF stream decodes no tags.
            recordFrame(2,stream);
            submitPath3(stream);
        }
        if(!ch && vif0IRQ)return;
        r[2]=0;r[0]&=~256u;
    }
};




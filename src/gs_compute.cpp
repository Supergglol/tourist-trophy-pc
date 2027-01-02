#define NOMINMAX
#include <algorithm>
#include <d3d11.h>
#include <d3d12.h>
#pragma comment(lib,"d3d12.lib")
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <bitset>
#include <atomic>
#include <mutex>
#include <bit>
#include <condition_variable>
#include <memory>
#include "gs_compute.hpp"
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d3dcompiler.lib")
namespace gsCompute {
using Microsoft::WRL::ComPtr;
namespace {
constexpr char kernel[]=R"(
cbuffer State : register(b0) { uint op,page,offset,z; uint4 strips[20]; }
RWBuffer<uint> mem : register(u0);
uint addr(uint x,uint y,uint stride){
    uint u=(x>>3)&7,v=(y>>3)&3;
    uint b=32*((y>>5)*stride+(x>>6))+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    return b*64+((y&7)>>1)*16+2*(y&1)+2*(x&6)+(x&1);
}
uint3 unpackRGB(uint c){return uint3(c,c>>8,c>>16)&255;}
uint packRGB(uint3 c){return c.x|(c.y<<8)|(c.z<<16);}
[numthreads(16,16,1)]
void main(uint3 id:SV_DispatchThreadID){
    uint x=id.x,y=id.y,i=addr(x,y,10);
    uint aux=327680;
    if(op==1){
        uint d=aux+(i^1536);
        if(mem[i]>>24)mem[d]=(mem[d]&0xff000000)|z;
    }else if(op==2){
        mem[i]=0x80000000|packRGB((unpackRGB(mem[i])*127)>>7);
    }else if(op==3){
        uint d=aux+(i^1536);
        mem[d]=(mem[d]&0xff000000)|(mem[addr(x,2*y+offset,10)^1536]&0xffffff);
    }else if(op==4 || op==6){
        uint r=491520+y*640+x;
        uint3 c=min(255,(unpackRGB(mem[addr(x,2*y+offset,10)])*255)>>7);
        uint old=mem[r];
        if(op==6){
            uint3 even=min(255,(unpackRGB(mem[addr(x,2*y,10)])*255)>>7);
            c=(c+even)>>1;
        }else if(offset!=0)c=(c+unpackRGB(old).zyx)>>1;
        mem[r]=(old&0xff000000)|packRGB(c.zyx);
        mem[aux+i]=(mem[aux+i]&0xff000000)|packRGB(c);
    }else{
        uint4 s=strips[x>>5];
        uint tx=(s.x+(2*(x&31)+1)*s.y/64)/16;
        uint ty=(s.z+(4*y+1)*s.w/2048)/16;
        uint light=mem[aux+addr(min(tx,63),min(ty,63),1)];
        uint dst=mem[i];
        uint3 sum=unpackRGB(dst)+(((unpackRGB(light)>>1)*(dst>>24))>>7);
        mem[i]=(light&0xff000000)|packRGB(min(255,sum));
    }
}
)";
constexpr unsigned field=640*256*4,scene=2*field;
#include "pal_dx12.inc"
#include "pal_joint.inc"
// Frame-local immutable row lists for translated private samples. A busy
// slot or a hash collision always uses the ordinary clipper, never waits.
struct SharedRows {
    std::atomic<unsigned> state{0};
    std::array<int,6> key;
    unsigned top,bottom;
    struct Range {uint8_t lo,hi;};
    Range rows[64];
};
std::array<SharedRows,512> sharedRows;
bool shareRows=false;
struct Renderer {
    ComPtr<ID3D11ComputeShader> roadShader;
    ComPtr<ID3D11Buffer> commands;
    ComPtr<ID3D11ShaderResourceView> commandView;
    bool triedRoad=false;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11Buffer> data,readback,state;
    ComPtr<ID3D11ComputeShader> shader;
    ComPtr<ID3D11UnorderedAccessView> view;
    bool available=false;
    // The CPU remains authoritative. Never assume a page survived a CPU write.
    std::vector<uint8_t> shadow;
    std::bitset<512> resident;
    ComPtr<ID3D11Query> disjoint,beginGPU,endGPU;
    Renderer(bool privateBus=false){
        if(privateBus && want12() && dxRoad().ok){available=true;return;}
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,
             D3D11_SDK_VERSION,&device,nullptr,&ctx)))return;
        ComPtr<ID3DBlob> code,errors;
        if(FAILED(D3DCompile(kernel,sizeof(kernel)-1,nullptr,nullptr,nullptr,"main","cs_5_0",
                D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors))){
            if(errors)std::fprintf(stderr,"%s\n",(char*)errors->GetBufferPointer());
            return;
        }
        if(FAILED(device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader)))return;
        D3D11_BUFFER_DESC b{4194304,D3D11_USAGE_DEFAULT,D3D11_BIND_UNORDERED_ACCESS};
        if(FAILED(device->CreateBuffer(&b,nullptr,&data)))return;
        D3D11_UNORDERED_ACCESS_VIEW_DESC u{};
        u.Format=DXGI_FORMAT_R32_UINT;u.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;
        u.Buffer.NumElements=b.ByteWidth/4;
        if(FAILED(device->CreateUnorderedAccessView(data.Get(),&u,&view)))return;
        b={4194304,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ};
        if(FAILED(device->CreateBuffer(&b,nullptr,&readback)))return;
        b={sizeof(Batch),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
        if(FAILED(device->CreateBuffer(&b,nullptr,&state)))return;
        ctx->CSSetShader(shader.Get(),nullptr,0);
        ctx->CSSetConstantBuffers(0,1,state.GetAddressOf());
        ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC desc{};
        if(SUCCEEDED(device.As(&dx)) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
           SUCCEEDED(adapter->GetDesc(&desc)))std::fprintf(stderr,"GS D3D11 %ls\n",desc.Description);
        if(std::getenv("TT_GPU_PROFILE")){
            D3D11_FEATURE_DATA_DOUBLES fp{};
            device->CheckFeatureSupport(D3D11_FEATURE_DOUBLES,&fp,sizeof fp);
            std::fprintf(stderr,"D3D level %x doubles %d VRAM_MiB %llu\n",unsigned(device->GetFeatureLevel()),
                         int(fp.DoublePrecisionFloatShaderOps),static_cast<unsigned long long>(desc.DedicatedVideoMemory>>20));
            D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP_DISJOINT,0};
            device->CreateQuery(&q,&disjoint);
            q.Query=D3D11_QUERY_TIMESTAMP;
            device->CreateQuery(&q,&beginGPU);
            device->CreateQuery(&q,&endGPU);
        }
        available=true;
    }
    bool run(const Batch& b,uint8_t* ram,uint32_t* rgb){
        resident.reset(); // strip kernels use a different VRAM layout
        ctx->CSSetShader(shader.Get(),nullptr,0);
        auto upload=[&](unsigned at,unsigned n,const void* p){
            D3D11_BOX box{at,0,0,at+n,1,1};
            ctx->UpdateSubresource(data.Get(),0,&box,p,0,0);
        };
        auto dest=ram+8192*(b.pass==AlphaZ?80:b.page);
        auto display=rgb+(b.page==160?640*512:0);
        upload(0,scene,ram+(b.pass==CopyZ?80:240)*8192);
        if(b.pass==Light)upload(scene,16384,ram+0x3fa0*256);
        if(b.pass==AlphaZ)upload(scene,scene,dest);
        const bool output=b.pass==Output || b.pass==BothFields;
        if(output || b.pass==CopyZ)upload(scene,field,dest);
        if(output)upload(scene+field,field,display);
        ctx->UpdateSubresource(state.Get(),0,nullptr,&b,0,0);
        ctx->CSSetUnorderedAccessViews(0,1,view.GetAddressOf(),nullptr);
        ctx->Dispatch(40,output || b.pass==CopyZ?16:32,1);
        ID3D11UnorderedAccessView* none=nullptr;
        ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
        unsigned begin=b.pass==Light || b.pass==Shade?0:scene;
        D3D11_BOX box{begin,0,0,begin+(b.pass==CopyZ?field:scene),1,1};
        ctx->CopySubresourceRegion(readback.Get(),0,0,0,0,data.Get(),0,&box);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)))return available=false;
        std::memcpy(dest,mapped.pData,b.pass==CopyZ || output?field:scene);
        if(output)std::memcpy(display,(uint8_t*)mapped.pData+field,field);
        ctx->Unmap(readback.Get(),0);
        return true;
    }
    std::bitset<512> dirty;
    std::bitset<512> clears;
    struct Mask {unsigned keep,bits;};
    std::array<Mask,512> masks;
    void applyMasks(){
        if(clears.none())return;
        auto& slice=joint.slices[sampleIndex];
        unsigned pages=unsigned(clears.count());
        unsigned size=(4+3*pages)*4;
        if(slice.cmdUsed+size>JointRoad::bytes)joint.submitAndWait();
        unsigned cmd[4+3*512]={0,0,pages*32,sampleIndex};
        unsigned k=4;
        for(unsigned p=0;p<512;++p)if(clears[p]){
            cmd[k++]=p;cmd[k++]=masks[p].keep;cmd[k++]=masks[p].bits;
        }
        std::memcpy(dxRoad().src+sampleIndex*JointRoad::bytes+slice.cmdUsed,cmd,size);
        slice.steps.push_back({slice.cmdUsed,size,pages*32,0,0,0});
        slice.cmdUsed+=size;
        clears.reset();
    }
    uint8_t* owner=nullptr;
    void discard(){
        if(!ctx && pending){
            joint.cancel();
            // Staged texture uploads may not have reached the device.
            resident.reset();
        }
        resident&=~dirty;
        clears.reset();
        dirty.reset();
        owner=nullptr;
        pending=false;
    }
    void resolve(unsigned firstPage=0,unsigned lastPage=512){
        if(!pending)return;
        // A scratch draw may test depth without sampling scene color.
        // Leave all other modified pages authoritative on the device.
        auto download=dirty;
        if(!ctx && (firstPage || lastPage<512)){
            download&=(std::bitset<512>().set()<<firstPage) &
                      (std::bitset<512>().set()>>(512-lastPage));
            if(download.none())return;
        }
        D3D11_MAPPED_SUBRESOURCE map{};
        const auto start=std::chrono::steady_clock::now();
        if(!ctx){
            try{
                // Only the last version of a modified page is observable.
                applyMasks();
                auto& s=joint.slices[sampleIndex];
                for(unsigned i=0;i<512;){
                    if(!download[i]){++i;continue;}
                    auto first=i++;
                    while(i<512 && download[i])++i;
                    s.down[s.reads++]={first*8192,(i-first)*8192};
                }
                joint.submitAndWait();
                map.pData=dxRoad().result+sampleIndex*JointRoad::bytes;
            }
            catch(HRESULT){discard();available=false;throw RetrySample{};}
        }else if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&map))){
            discard();
            available=false;
            throw RetrySample{};
        }
        ++sync.reads;
        sync.waitMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        sync.pages+=unsigned(download.count());
        for(unsigned i=0;i<512;){
            if(!download[i]){++i;continue;}
            unsigned at=i++;
            while(i<512 && download[i])++i;
            auto size=(i-at)*8192;
            std::memcpy(owner+at*8192,static_cast<uint8_t*>(map.pData)+at*8192,size);
            std::memcpy(shadow.data()+at*8192,owner+at*8192,size);
        }
        if(ctx)ctx->Unmap(readback.Get(),0);
        dirty&=~download;
        pending=dirty.any();
        if(!pending)owner=nullptr;
    }
    void stage(std::span<unsigned> stream,unsigned count,const std::array<unsigned,512>& ends,
               uint8_t* ram,bool defer){
        applyMasks();
        auto& gpu=dxRoad();
        auto& slice=joint.slices[sampleIndex];
        // Plan the deltas before touching the mapped upload ring.
        // An exhausted slice can be recycled without reading VRAM.
        std::array<JointRoad::Slice::Range,512> changes;
        unsigned uploads=0,total=0;
        unsigned size=unsigned(stream.size_bytes());
        stream[2]=count;stream[3]=sampleIndex;
        unsigned offset=sampleIndex*JointRoad::bytes;
        for(unsigned i=0;i<512;){
            if(!ends[i]){++i;continue;}
            unsigned end=ends[i];
            for(unsigned j=i;j<end;++j)end=std::max(end,ends[j]);
            auto unchanged=[&](unsigned j){
                return (defer && dirty[j]) || (resident[j] &&
                    !std::memcmp(shadow.data()+j*8192,ram+j*8192,8192));
            };
            while(i<end){
                if(unchanged(i)){++i;continue;}
                unsigned first=i++;
                while(i<end && !unchanged(i))++i;
                unsigned off=first*8192,bytes=(i-first)*8192;
                changes[uploads++]={off,bytes};
                total+=bytes;
            }
        }
        if(slice.cmdUsed+size>JointRoad::bytes || slice.dataUsed+total>JointRoad::bytes)
            joint.submitAndWait();
        std::memcpy(gpu.src+offset+slice.cmdUsed,stream.data(),size);
        unsigned begin=unsigned(slice.up.size());
        slice.steps.push_back({slice.cmdUsed,size,count,slice.dataUsed,begin,begin+uploads});
        slice.cmdUsed+=size;
        slice.up.insert(slice.up.end(),changes.begin(),changes.begin()+uploads);
        for(unsigned i=0;i<uploads;++i){
            auto [off,len]=changes[i];
            std::memcpy(gpu.src+9*JointRoad::bytes+offset+slice.dataUsed,ram+off,len);
            slice.dataUsed+=len;
            std::memcpy(shadow.data()+off,ram+off,len);
            for(unsigned p=off/8192;p<(off+len)/8192;++p)resident.set(p);
        }
    }
    void alphaToDepth(unsigned depth,unsigned z){
        std::array<unsigned,512> ends{};
        ends[depth]=depth+160;
        ends[240]=400;
        unsigned cmd[]={0,1,0,0,depth,z};
        try{stage(cmd,160*32,ends,owner,true);}
        catch(HRESULT){discard();available=false;throw RetrySample{};}
        for(unsigned i=depth;i<depth+160;++i)dirty.set(i);
    }
    void shadeScene(const Batch& b){
        // The full PAL scene lives at pages 240..399. The light texture
        // is external and may start at an unaligned 256-byte GS block.
        std::array<unsigned,512> ends{};
        ends[240]=400;
        unsigned data[6+20*4]={0,b.pass==Light?3u:2u,0,0,b.z&16383,b.z>>14};
        unsigned size=6;
        if(b.pass==Light){
            unsigned block=data[4];
            ends[block/32]=(block+64+31)/32;
            static_assert(sizeof(b.strips)==80*sizeof(unsigned));
            std::memcpy(data+6,b.strips,sizeof(b.strips));
            size+=80;
        }
        try{stage({data,size},160*32,ends,owner,true);}
        catch(HRESULT){discard();available=false;throw RetrySample{};}
        for(unsigned i=240;i<400;++i)dirty.set(i);
    }
    bool initRoad(){
        if(triedRoad)return roadShader!=nullptr;
        triedRoad=true;
        constexpr char source[]=
#include "gs_road.hlsl.inc"
        ;
        ComPtr<ID3DBlob> code,errors;
        if(FAILED(D3DCompile(source,sizeof(source)-1,nullptr,nullptr,nullptr,"main","cs_5_0",
              D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,0,&code,&errors))){
            if(errors)std::fprintf(stderr,"%s\n",(char*)errors->GetBufferPointer());
            return false;
        }
        D3D11_BUFFER_DESC b{4194304,D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE};
        if(FAILED(device->CreateBuffer(&b,nullptr,&commands)))return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC s{};
        s.Format=DXGI_FORMAT_R32_UINT;s.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
        s.Buffer.NumElements=b.ByteWidth/4;
        if(FAILED(device->CreateShaderResourceView(commands.Get(),&s,&commandView)))return false;
        return SUCCEEDED(device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&roadShader));
    }
    bool draw(std::span<const Road> input,unsigned pitch,unsigned pages,uint8_t* ram,bool late){
        const bool use12=sampleGeometry && want12() && dxRoad().ok;
        if(!use12 && (!device || !initRoad()))return false;
        static const bool immediate=std::getenv("TT_VERIFY_ROADS") || std::getenv("TT_SYNC_EACH");
        const bool defer=sampleGeometry && !immediate;
        if(defer && pending && owner!=ram)return false;
        static const bool timeRoad=std::getenv("TT_ROAD_TIMES")!=nullptr;
        using RoadClock=std::chrono::steady_clock;
        auto timeStart=timeRoad?RoadClock::now():RoadClock::time_point{};
        // A tile owns its color and Z pixels. Keep the original primitive order.
        // A triangle intersects at most one interval per tile row.
        // Count and scatter in issue order into a single packed list.
        struct TileSpan {uint16_t first,last;unsigned triangle;};
        static thread_local std::vector<TileSpan> spans;
        static thread_local std::array<unsigned,80*64> bins;
        static thread_local std::array<uint16_t,80*64> active;
        static thread_local std::vector<unsigned> stream;
        unsigned depth=pitch==2?256:late?0:80;
        static const bool partialPrimary=std::getenv("TT_GPU_PARTIAL_TRANSFERS")!=nullptr;
        const bool partial=sampleGeometry || partialPrimary;
        const bool sparse=sampleGeometry || (partial && std::getenv("TT_GPU_SPARSE"));
        std::bitset<160> touched,depthWrites;
        unsigned low=partial?pages:0,high=partial?0:pages;
        // Record half-open page intervals for the exact inputs of index4 and addr.
        std::array<unsigned,512> ends{};

        auto include=[&](unsigned begin,unsigned end){
            if(end>ends.size() || begin>=end)return false;
            ends[begin]=std::max(ends[begin],end);
            return true;
        };
        unsigned count=0;
        spans.clear();
        bins.fill(0);
        unsigned refs=0,reused=0;
        for(unsigned i=0;i<input.size();++i){
            auto& t=input[i];
            // Both GS surfaces use 64x32 pages. The Z xor stays within a page.
            if(partial){
                low=std::min(low,t[26]/32*pitch+t[24]/64);
                high=std::max(high,t[27]/32*pitch+t[25]/64+1);
                unsigned tex=t[29],palette=(t[31]&16383)/32;
                unsigned u=t[15]?((t[15]>>10)&1023):(1u<<((tex>>26)&15))-1;
                unsigned v=t[23]?((t[23]>>10)&1023):(1u<<(((tex>>30)|(t[30]<<2))&15))-1;
                unsigned fmt=tex>>20&63,stride=tex>>14&63;
                unsigned last=fmt==20?v/128*(stride/2)+u/128:fmt==19?v/64*(stride/2)+u/128:
                              v/(fmt==2?64:32)*stride+u/64;
                unsigned block=tex&16383;
                if((t[31]>>20)!=1 && !(t[31]>>31) && (!include(block/32,(block+31)/32+last+1) ||
                   ((fmt==19 || fmt==20) && !include(palette,palette+3))))return false;
            }
            // Reject 8x8 tiles wholly outside any directed edge. The
            // maximum edge value is at a corner, even on a clipped tile.
            // Use the GS top-left bias, including for subpixel triangles.
            struct Bound{int64_t dx,dy,c;};
            auto bound=[&](int a,int b){
                int64_t ax=int32_t(t[a]),ay=int32_t(t[a+1]);
                int64_t dx=int32_t(t[b])-ax,dy=int32_t(t[b+1])-ay;
                return Bound{-128*dy,128*dx,
                    ax*dy-ay*dx+112*(std::max<int64_t>(0,dx)+std::max<int64_t>(0,-dy))
                    -int(dy>0 || (!dy && dx<=0))};
            };
            const Bound edges[]={bound(0,8),bound(8,16),bound(16,0)};
            const bool writes=(t[31]>>20)<2 || (t[31]&(32u<<20));
            const unsigned left=t[24]/8,right=t[25]/8;
            const unsigned top=t[26]/8,bottom=t[27]/8;
            auto clip=[](unsigned y,const Bound* edge,unsigned& lo,unsigned& hi){
                for(int n=0;n<3;++n){
                    const auto& e=edge[n];
                    const int64_t start=e.c+e.dy*y+e.dx*lo;
                    const int64_t end=start+e.dx*(hi-lo);
                    if(start<0){
                        if(end<0){lo=hi+1;break;}
                        lo+=unsigned((-start+e.dx-1)/e.dx);
                    }else if(end<0)hi=lo+unsigned(start/-e.dx);
                }
            };
            const SharedRows::Range* list=nullptr;
            if(use12 && shareRows && bottom>=top+9 && right>left &&
               std::abs(gridX)<=5 && std::abs(gridY)<=5){
                std::array<int,6> key{int(t[0])+gridX,int(t[1])+gridY,int(t[8])+gridX,
                    int(t[9])+gridY,int(t[16])+gridX,int(t[17])+gridY};
                auto& slot=sharedRows[((t[28]*2654435761u)^(unsigned(key[0])*16777619u)^
                    (unsigned(key[1])*2246822519u))>>23];
                auto state=slot.state.load(std::memory_order_acquire);
                if(state==2 && slot.key==key && top>=slot.top && bottom<=slot.bottom){
                    list=slot.rows;
                    reused+=bottom-top+1;
                }else if(!state && slot.state.compare_exchange_strong(state,1,std::memory_order_relaxed)){
                    slot.key=key;
                    slot.top=top?top-1:0;slot.bottom=std::min(bottom+1,63u);
                    Bound envelope[3];
                    for(int n=0;n<3;++n){
                        auto e=edges[n];
                        // Translate to the center, then maximize over the
                        // entire +/-5 GS subpixel lattice. The shader still
                        // tests the exact three edges and scissor per pixel.
                        e.c+=(5*(std::abs(e.dx)+std::abs(e.dy))-gridX*e.dx-gridY*e.dy)/128;
                        envelope[n]=e;
                    }
                    for(unsigned y=slot.top;y<=slot.bottom;++y){
                        unsigned lo=0,hi=79;
                        clip(y,envelope,lo,hi);
                        slot.rows[y]={uint8_t(lo),uint8_t(hi)};
                    }
                    slot.state.store(2,std::memory_order_release);
                    list=slot.rows;
                }
            }
            for(unsigned y=top;y<=bottom;++y){
                unsigned lo=left,hi=right;
                if(list){
                    lo=std::max(lo,unsigned(list[y].lo));
                    hi=std::min(hi,unsigned(list[y].hi));
                }else clip(y,edges,lo,hi);
                if(lo>hi)continue;
                if(sparse){
                    unsigned first=y/4*pitch+lo/8,last=y/4*pitch+hi/8;
                    if(last>=pages)return false;
                    for(unsigned p=first;p<=last;++p){
                        touched.set(p);
                        if(writes)depthWrites.set(p);
                    }
                }
                refs+=hi-lo+1;
                if(refs>1048576)return false;
                lo+=80*y;hi+=80*y;
                spans.push_back({uint16_t(lo),uint16_t(hi),i});
                for(unsigned j=lo;j<=hi;++j)if(!bins[j]++)active[count++]=uint16_t(j);
            }
        }
        if(!count)return true;
        if(low>=high || high>pages)return false;
        if(!sparse)for(unsigned i=low;i<high;++i)touched.set(i);
        // Horizontal and vertical GS address permutations stay in the page.
        // Merge contiguous runs for both color and depth.
        struct Run{unsigned src,dst,size;};
        std::array<Run,320> runs;
        unsigned runCount=0,received=0;
        for(unsigned surface:{240u,depth})for(unsigned i=low;i<high;){
            if(!touched[i]){++i;continue;}
            unsigned start=i;
            while(i<high && touched[i])++i;
            if(!include(surface+start,surface+i))return false;
            // All touched Z pages are inputs. Only opaque and solid
            // primitives can modify them. Keep read-only pages resident.
            for(unsigned j=start;j<i;){
                auto dirty=[&](unsigned page){return !sparse || surface==240 || depthWrites[page];};
                if(!dirty(j)){++j;continue;}
                unsigned first=j;
                while(j<i && dirty(j))++j;
                runs[runCount++]={(surface+first)*8192,received,(j-first)*8192};
                received+=(j-first)*8192;
            }
        }
        if(received>2*scene)return false;

        unsigned base=4+3*count;
        const unsigned stride=use12?34:32;
        if(base+refs+input.size()*stride>1048576)return false;
        // Contiguous header, index lists and fixed-size triangles. Keep
        // all offsets relative to this slice even in a joint dispatch.
        stream.resize(base+refs+input.size()*stride);
        stream[0]=pitch;stream[1]=depth;
        unsigned h=4,k=base;
        for(unsigned j=0;j<count;++j){
            unsigned i=active[j];
            stream[h++]=i;stream[h++]=k;
            unsigned length=bins[i];bins[i]=k;k+=length;
            stream[h++]=k;
        }
        for(auto s:spans){
            unsigned at=base+refs+stride*s.triangle;
            for(unsigned j=s.first;j<=s.last;++j)stream[bins[j]++]=at;
        }
        if(use12){
            for(const auto& t:input){
                std::memcpy(stream.data()+k,t.data(),sizeof(t));
                const double inverse=1.0/double(t[28]);
                std::memcpy(stream.data()+k+32,&inverse,sizeof(inverse));
                k+=stride;
            }
        }else std::memcpy(stream.data()+k,input.data(),input.size_bytes());
        if(use12){
            auto& gpu=dxRoad();
            try{
                if(shadow.empty())shadow.resize(4194304);
                auto timePacked=timeRoad?RoadClock::now():RoadClock::time_point{};
                stage(stream,count,ends,ram,defer);
                if(timeRoad)std::fprintf(stderr,"Road %zu tiles %u refs %u shared_rows %u pack_ms %.4f stage_ms %.4f\n",
                    input.size(),count,refs,reused,std::chrono::duration<double,std::milli>(timePacked-timeStart).count(),
                    std::chrono::duration<double,std::milli>(RoadClock::now()-timePacked).count());
                auto& slice=joint.slices[sampleIndex];
                unsigned offset=sampleIndex*JointRoad::bytes;
                if(defer){
                    for(unsigned i=0;i<runCount;++i){
                        auto r=runs[i];
                        for(unsigned j=r.src/8192;j<(r.src+r.size)/8192;++j)dirty.set(j);
                    }
                    ++sync.submissions;owner=ram;pending=true;
                    joint.startEarly(unsigned(input.size()));
                    return true;
                }
                for(unsigned i=0;i<runCount;++i)
                    slice.down[slice.reads++]={runs[i].src,runs[i].size};
                auto start=std::chrono::steady_clock::now();
                joint.submitAndWait();
                ++sync.submissions;++sync.reads;sync.pages+=received/8192;
                sync.waitMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                for(unsigned i=0;i<runCount;++i){
                    auto r=runs[i];
                    std::memcpy(ram+r.src,gpu.result+offset+r.src,r.size);
                    std::memcpy(shadow.data()+r.src,ram+r.src,r.size);
                }
                return true;
            }catch(HRESULT){resident.reset();available=false;pending=true;discard();throw RetrySample{};}
        }
        D3D11_BOX range{0,0,0,UINT(stream.size()*4),1,1};
        using Clock=std::chrono::steady_clock;
        static const bool profile=std::getenv("TT_GPU_PROFILE")!=nullptr;
        auto start=profile?Clock::now():Clock::time_point{};
        ctx->UpdateSubresource(commands.Get(),0,&range,stream.data(),0,0);
        unsigned sent=0,uploads=0;
        if(sparse && shadow.empty())shadow.resize(4194304);
        if(!partial){
            ctx->UpdateSubresource(data.Get(),0,nullptr,ram,0,0);
            sent=512;uploads=1;
        }else for(unsigned i=0;i<ends.size();){
            if(!ends[i]){++i;continue;}
            unsigned begin=i,end=ends[i];
            while(++i<ends.size() && i<=end)end=std::max(end,ends[i]);
            auto unchanged=[&](unsigned page){
                if(defer && dirty[page])return true;
                return sparse && resident[page] &&
                       !std::memcmp(shadow.data()+8192*page,ram+8192*page,8192);
            };
            while(begin<end){
                if(unchanged(begin)){++begin;continue;}
                unsigned first=begin++;
                while(begin<end && !unchanged(begin))++begin;
                D3D11_BOX box{first*8192,0,0,begin*8192,1,1};
                ctx->UpdateSubresource(data.Get(),0,&box,ram+box.left,0,0);
                if(sparse){
                    std::memcpy(shadow.data()+box.left,ram+box.left,box.right-box.left);
                    for(unsigned p=first;p<begin;++p)resident.set(p);
                }
                sent+=begin-first;++uploads;
            }
        }
        auto uploaded=profile?Clock::now():Clock::time_point{};
        ctx->CSSetShader(roadShader.Get(),nullptr,0);
        ctx->CSSetShaderResources(0,1,commandView.GetAddressOf());
        ctx->CSSetUnorderedAccessViews(0,1,view.GetAddressOf(),nullptr);
        bool measure=disjoint && beginGPU && endGPU;
        if(measure){ctx->Begin(disjoint.Get());ctx->End(beginGPU.Get());}
        ctx->Dispatch(count,1,1);
        if(measure){ctx->End(endGPU.Get());ctx->End(disjoint.Get());}
        ID3D11UnorderedAccessView* none=nullptr;
        ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
        ID3D11ShaderResourceView* empty=nullptr;
        ctx->CSSetShaderResources(0,1,&empty);
        for(unsigned i=0;i<runCount;++i){
            auto r=runs[i];
            D3D11_BOX box{r.src,0,0,r.src+r.size,1,1};
            // The same staging offset always represents the same GS page.
            // A later dispatch may overwrite it before the CPU needs it.
            ctx->CopySubresourceRegion(readback.Get(),0,defer?r.src:r.dst,0,0,data.Get(),0,&box);
            if(defer)for(unsigned j=r.src/8192;j<(r.src+r.size)/8192;++j)dirty.set(j);
        }
        if(defer){
            // Launch immediately while the CPU parses the next GIF packet.
            ctx->Flush();
            ++sync.submissions;
            owner=ram;
            pending=true;
            return true;
        }
        auto beforeMap=(profile || sampleGeometry)?Clock::now():Clock::time_point{};
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)))return available=false;
        auto ready=(profile || sampleGeometry)?Clock::now():Clock::time_point{};
        if(sampleGeometry){
            ++sync.submissions;++sync.reads;sync.pages+=received/8192;
            sync.waitMs+=std::chrono::duration<double,std::milli>(ready-beforeMap).count();
        }
        for(unsigned i=0;i<runCount;++i){
            auto r=runs[i];
            std::memcpy(ram+r.src,static_cast<uint8_t*>(mapped.pData)+r.dst,r.size);
            if(sparse)std::memcpy(shadow.data()+r.src,ram+r.src,r.size);
        }
        ctx->Unmap(readback.Get(),0);
        if(profile){
            auto us=[](auto d){return (long long)std::chrono::duration_cast<std::chrono::microseconds>(d).count();};
            std::fprintf(stderr,"roads pages %u/%u sent %u upload_cpu_us %lld dispatch_to_map_us %lld copy_us %lld\n",
                high-low,pages,sent,us(uploaded-start),us(ready-uploaded),us(Clock::now()-ready));
        }
        if(profile){
            UINT64 a=0,b=0;
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
            double gpu=-1;
            if(measure && ctx->GetData(disjoint.Get(),&d,sizeof d,D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK &&
               !d.Disjoint && d.Frequency &&
               ctx->GetData(beginGPU.Get(),&a,sizeof a,D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK &&
               ctx->GetData(endGPU.Get(),&b,sizeof b,D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK && b>=a)
                gpu=1e6*double(b-a)/double(d.Frequency);
            std::fprintf(stderr,"transfers up %u down %u down_pages %u map_us %.2f shader_us %.2f\n",
                         uploads,runCount,received/8192,std::chrono::duration<double,std::micro>(ready-beforeMap).count(),gpu);
        }
        return true;
    }
};
#include "pal_grid.inc"
Renderer& sampleDevice(){
    static std::array<std::unique_ptr<Renderer>,9> lanes;
    auto& p=lanes[sampleIndex];
    if(!p)p=std::make_unique<Renderer>(true);
    return *p;
}
std::mutex sampleLock;
Renderer& getRenderer(){
    static thread_local Renderer renderer;
    return renderer;
}
}
void resolveDepth(unsigned first,unsigned last){
    if(pending)sampleDevice().resolve(first,last);
}
void resolvePages(){
    if(pending)sampleDevice().resolve();
}
void discardPages(){
    if(pending)sampleDevice().discard();
}
void shadeScene(const Batch& b){
    sampleDevice().shadeScene(b);
}
void alphaToDepth(unsigned depth,unsigned z){
    sampleDevice().alphaToDepth(depth,z);
}
bool maskPage(unsigned page,unsigned keep,unsigned bits){
    if(!pending || page>=512)return false;
    auto& r=sampleDevice();
    if(r.ctx || !r.dirty[page])return false;
    auto& m=r.masks[page];
    if(!r.clears[page])m={~0u,0};
    // Compose successive GS masks in issue order before the next draw.
    m.keep&=keep;
    m.bits=(m.bits&keep)|(bits&~keep);
    r.clears.set(page);
    return true;
}
bool conflicts(unsigned first,unsigned last){
    if(!pending)return false;
    auto& d=sampleDevice().dirty;
    for(unsigned i=first;i<last && i<512;++i)if(d[i])return true;
    return false;
}
void beginRoadGroup(unsigned workers){
    std::lock_guard lock(joint.mutex);
    static const bool enabled=!std::getenv("TT_LOCAL_TILES");
    shareRows=enabled && workers>1;
    if(shareRows)for(auto& row:sharedRows)row.state.store(0,std::memory_order_relaxed);
    joint.workers=workers;
    joint.first=true;
}
void leaveRoadGroup(){
    std::lock_guard lock(joint.mutex);
    if(joint.workers)--joint.workers;
    if(joint.queued && std::popcount(joint.queued)>=joint.workers)joint.flush();
    if(!joint.workers)joint.workers=1;
}
bool parallelGeometry(){return want12() && dxRoad().ok;}
bool prepareGeometry(){
    std::lock_guard lock(sampleLock);
    auto& r=sampleDevice();
    return r.available && ((want12() && dxRoad().ok) || (r.device && r.initRoad()));
}
bool roads(std::span<const Road> input,unsigned pitch,unsigned pages,uint8_t* ram,bool late){
    std::unique_lock lock(sampleLock,std::defer_lock);
    if(sampleGeometry && !want12())lock.lock();
    auto& renderer=sampleGeometry?sampleDevice():getRenderer();
    bool ok=renderer.available && renderer.draw(input,pitch,pages,ram,late);
    if(ok){++counters.completed;counters.triangles+=unsigned(input.size());}
    else ++counters.failed;
    return ok;
}
bool dispatch(const Batch& b,uint8_t* ram,uint32_t* rgb){
    auto& renderer=getRenderer();
    if(!renderer.available){++counters.failed;return false;}
    auto start=std::chrono::steady_clock::now();
    bool ok=renderer.run(b,ram,rgb);
    if(ok)++counters.completed;else ++counters.failed;
    if(std::getenv("TT_GPU_PROFILE"))std::fprintf(stderr,"GPU pass %u ok %d total_us %lld\n",b.pass,int(ok),
        (long long)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count());
    return ok;
}
}

namespace gsCompute {
struct GridSession { GridRenderer* owner; Pal12* dx; };
bool prepareGrid(){return (want12() && dxGrid().ok) || gridDevice().ready;}
GridSession* beginGrid(){
    static thread_local GridSession session{};
    if(want12() && dxGrid().ok){session.dx=&dxGrid();return &session;}
    session.dx=nullptr;
    session.owner=&gridDevice();
    if(!session.owner->ready)return nullptr;
    session.owner->begin();
    return &session;
}
uint32_t* mappedGrid(GridSession* session){
    return session->dx?reinterpret_cast<uint32_t*>(session->dx->src):nullptr;
}
void sendPlane(GridSession* session,const uint32_t* data){session->owner->submit(data);}
bool combineGrid(GridSession* session,uint32_t* pixels,unsigned* hits){
    return session->dx?session->dx->compose(pixels,hits):session->owner->run(pixels,hits);
}
}

#define NOMINMAX
#include <algorithm>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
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
    Renderer(){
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
        b={2*scene,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ};
        if(FAILED(device->CreateBuffer(&b,nullptr,&readback)))return;
        b={sizeof(Batch),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
        if(FAILED(device->CreateBuffer(&b,nullptr,&state)))return;
        ctx->CSSetShader(shader.Get(),nullptr,0);
        ctx->CSSetConstantBuffers(0,1,state.GetAddressOf());
        ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC desc{};
        if(SUCCEEDED(device.As(&dx)) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
           SUCCEEDED(adapter->GetDesc(&desc)))std::fprintf(stderr,"GS D3D11 %ls\n",desc.Description);
        available=true;
    }
    bool run(const Batch& b,uint8_t* ram,uint32_t* rgb){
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
    bool draw(std::span<const Road> input,unsigned pitch,unsigned pages,uint8_t* ram){
        if(!initRoad())return false;
        // A tile owns its color and Z pixels. Keep the original primitive order.
        static thread_local std::array<std::vector<unsigned>,80*64> bins;
        static thread_local std::vector<unsigned> stream;
        unsigned depth=pitch==2?256:80;
        static const bool partial=std::getenv("TT_GPU_PARTIAL_TRANSFERS")!=nullptr;
        unsigned low=partial?pages:0,high=partial?0:pages;
        // Record half-open page intervals for the exact inputs of index4 and addr.
        std::array<unsigned,512> ends{};

        auto include=[&](unsigned begin,unsigned end){
            if(end>ends.size() || begin>=end)return false;
            ends[begin]=std::max(ends[begin],end);
            return true;
        };
        unsigned count=0;
        for(auto& bin:bins)bin.clear();
        unsigned refs=0;
        for(unsigned i=0;i<input.size();++i){
            auto& t=input[i];
            // Both GS surfaces use 64x32 pages. The Z xor stays within a page.
            if(partial){
                low=std::min(low,t[26]/32*pitch+t[24]/64);
                high=std::max(high,t[27]/32*pitch+t[25]/64+1);
                unsigned tex=t[29],palette=(t[31]&16383)/32;
                unsigned u=t[15]?((t[15]>>10)&1023):(1u<<((tex>>26)&15))-1;
                unsigned v=t[23]?((t[23]>>10)&1023):(1u<<(((tex>>30)|(t[30]<<2))&15))-1;
                unsigned last=v/128*((tex>>14&63)/2)+u/128;
                unsigned block=tex&16383;
                if(!include(block/32,(block+31)/32+last+1) ||
                   !include(palette,palette+3))return false;
            }
            for(unsigned y=t[26]/8;y<=t[27]/8;++y)
                for(unsigned x=t[24]/8;x<=t[25]/8;++x){
                    auto& bin=bins[80*y+x];
                    count+=bin.empty();
                    bin.push_back(i);
                    if(++refs>1048576)return false;
                }
        }
        if(low>=high || high>pages)return false;
        if(!include(240+low,240+high) || !include(depth+low,depth+high))return false;
        unsigned first=(240+low)*8192,second=(depth+low)*8192,bytes=(high-low)*8192;
        unsigned base=4+3*count;
        if(base+refs+input.size()*32>1048576)return false;
        stream.resize(base);
        stream[0]=pitch;stream[1]=depth;
        unsigned h=4;
        for(unsigned i=0;i<bins.size();++i)if(!bins[i].empty()){
            stream[h++]=i;stream[h++]=unsigned(stream.size());
            for(unsigned t:bins[i])stream.push_back(base+refs+32*t);
            stream[h++]=unsigned(stream.size());
        }
        for(auto& t:input)stream.insert(stream.end(),t.begin(),t.end());
        D3D11_BOX range{0,0,0,UINT(stream.size()*4),1,1};
        using Clock=std::chrono::steady_clock;
        static const bool profile=std::getenv("TT_GPU_PROFILE")!=nullptr;
        auto start=profile?Clock::now():Clock::time_point{};
        ctx->UpdateSubresource(commands.Get(),0,&range,stream.data(),0,0);
        unsigned sent=0;
        if(!partial){
            ctx->UpdateSubresource(data.Get(),0,nullptr,ram,0,0);
            sent=512;
        }else for(unsigned i=0;i<ends.size();){
            if(!ends[i]){++i;continue;}
            unsigned begin=i,end=ends[i];
            while(++i<ends.size() && i<=end)end=std::max(end,ends[i]);
            D3D11_BOX box{begin*8192,0,0,end*8192,1,1};
            ctx->UpdateSubresource(data.Get(),0,&box,ram+box.left,0,0);
            sent+=end-begin;
        }
        auto uploaded=profile?Clock::now():Clock::time_point{};
        ctx->CSSetShader(roadShader.Get(),nullptr,0);
        ctx->CSSetShaderResources(0,1,commandView.GetAddressOf());
        ctx->CSSetUnorderedAccessViews(0,1,view.GetAddressOf(),nullptr);
        ctx->Dispatch(count,1,1);
        ID3D11UnorderedAccessView* none=nullptr;
        ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
        ID3D11ShaderResourceView* empty=nullptr;
        ctx->CSSetShaderResources(0,1,&empty);
        for(unsigned i=0;i<2;++i){
            unsigned p=i?second:first;
            D3D11_BOX box{p,0,0,p+bytes,1,1};
            ctx->CopySubresourceRegion(readback.Get(),0,i*bytes,0,0,data.Get(),0,&box);
        }
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&mapped)))return available=false;
        auto ready=profile?Clock::now():Clock::time_point{};
        std::memcpy(ram+first,mapped.pData,bytes);
        std::memcpy(ram+second,(uint8_t*)mapped.pData+bytes,bytes);
        ctx->Unmap(readback.Get(),0);
        if(profile){
            auto us=[](auto d){return (long long)std::chrono::duration_cast<std::chrono::microseconds>(d).count();};
            std::fprintf(stderr,"roads pages %u/%u sent %u upload_cpu_us %lld dispatch_to_map_us %lld copy_us %lld\n",
                high-low,pages,sent,us(uploaded-start),us(ready-uploaded),us(Clock::now()-ready));
        }
        return true;
    }
};
Renderer& getRenderer(){
    static thread_local Renderer renderer;
    return renderer;
}
}
bool roads(std::span<const Road> input,unsigned pitch,unsigned pages,uint8_t* ram){
    auto& renderer=getRenderer();
    bool ok=renderer.available && renderer.draw(input,pitch,pages,ram);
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

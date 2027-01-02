// This context belongs to the presentation thread. No upload or dispatch
// touches the EE's authoritative VRAM or the experimental road renderer.
struct GridRenderer {
    static constexpr unsigned inputWords=planeWords+1440+1080;
    static constexpr unsigned outputWords=1440*1080+9;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11ComputeShader> rows,scale,contrast;
    ComPtr<ID3D11Buffer> input,planes,output,readback;
    ComPtr<ID3D11ShaderResourceView> source;
    ComPtr<ID3D11UnorderedAccessView> grid,result;
    bool ready=false;
    GridRenderer(){
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,
                 D3D11_SDK_VERSION,&device,nullptr,&ctx)))return;
        constexpr char shader[]=
#include "pal_grid.hlsl.inc"
        ;
        auto compile=[&](const char* entry,ComPtr<ID3D11ComputeShader>& dest){
            ComPtr<ID3DBlob> code,errors;
            if(FAILED(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,entry,
                      "cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_IEEE_STRICTNESS,
                      0,&code,&errors))){
                if(errors)std::fprintf(stderr,"PAL grid %s: %s\n",entry,(char*)errors->GetBufferPointer());
                return false;
            }
            return SUCCEEDED(device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&dest));
        };
        if(!compile("rows",rows)||!compile("scale",scale)||!compile("contrast",contrast))return;
        D3D11_BUFFER_DESC b{4*inputWords,D3D11_USAGE_DYNAMIC,D3D11_BIND_SHADER_RESOURCE,D3D11_CPU_ACCESS_WRITE};
        if(FAILED(device->CreateBuffer(&b,nullptr,&input)))return;
        D3D11_SHADER_RESOURCE_VIEW_DESC s{};
        s.Format=DXGI_FORMAT_R32_UINT;s.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
        s.Buffer.NumElements=inputWords;
        if(FAILED(device->CreateShaderResourceView(input.Get(),&s,&source)))return;
        auto create=[&](unsigned words,ComPtr<ID3D11Buffer>& buffer,ComPtr<ID3D11UnorderedAccessView>& view){
            D3D11_BUFFER_DESC desc{4*words,D3D11_USAGE_DEFAULT,D3D11_BIND_UNORDERED_ACCESS};
            if(FAILED(device->CreateBuffer(&desc,nullptr,&buffer)))return false;
            D3D11_UNORDERED_ACCESS_VIEW_DESC u{};
            u.Format=DXGI_FORMAT_R32_UINT;u.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;
            u.Buffer.NumElements=words;
            return SUCCEEDED(device->CreateUnorderedAccessView(buffer.Get(),&u,&view));
        };
        if(!create(9*640*512,planes,grid)||!create(outputWords,output,result))return;
        b={4*outputWords,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ};
        if(FAILED(device->CreateBuffer(&b,nullptr,&readback)))return;
        ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC desc{};
        if(SUCCEEDED(device.As(&dx)) && SUCCEEDED(dx->GetAdapter(&adapter)) &&
           SUCCEEDED(adapter->GetDesc(&desc)))std::fprintf(stderr,"PAL grid D3D11 %ls\n",desc.Description);
        ready=true;
    }
    unsigned submitted=0;
    std::mutex guard;
    void begin(){
        submitted=0;
        const UINT zeros[4]{};
        ctx->ClearUnorderedAccessViewUint(result.Get(),zeros);
        ID3D11UnorderedAccessView* views[]={grid.Get(),result.Get()};
        ctx->CSSetUnorderedAccessViews(0,2,views,nullptr);
        ctx->CSSetShader(rows.Get(),nullptr,0);
    }
    void submit(const uint32_t* src){
        // Serialize only access to the immediate context. DISCARD leaves
        // earlier planes available to the GPU while the CPU draws the rest.
        std::lock_guard lock(guard);
        if(!ready)return;
        D3D11_MAPPED_SUBRESOURCE map{};
        if(FAILED(ctx->Map(input.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map))){ready=false;return;}
        std::memcpy(map.pData,src,planeWords*4);
        static const auto coords=[]{
            std::array<float,1440+1080> v;
            for(int x=0;x<1440;++x)v[x]=(x+.5f)*1920/1440-.5f;
            for(int y=0;y<1080;++y)v[1440+y]=(y+.5f)*1536/1080-.5f;
            return v;
        }();
        std::memcpy(static_cast<uint32_t*>(map.pData)+planeWords,coords.data(),sizeof(coords));
        ctx->Unmap(input.Get(),0);
        ctx->CSSetShaderResources(0,1,source.GetAddressOf());
        ctx->Dispatch(40,16,1);
        ++submitted;
    }
    bool run(uint32_t* dst,unsigned* hits){
        D3D11_MAPPED_SUBRESOURCE map{};
        if(!ready || submitted!=9)return false;
        ctx->CSSetShader(scale.Get(),nullptr,0);
        ctx->Dispatch(90,135,1);
        ctx->CSSetShader(contrast.Get(),nullptr,0);
        ctx->Dispatch(90,135,1);
        ID3D11UnorderedAccessView* empty[2]{};
        ctx->CSSetUnorderedAccessViews(0,2,empty,nullptr);
        D3D11_BOX extent{0,0,0,4*outputWords,1,1};
        ctx->CopySubresourceRegion(readback.Get(),0,0,0,0,planes.Get(),0,&extent);
        if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&map)))return ready=false;
        auto pixels=static_cast<const uint32_t*>(map.pData);
        std::copy_n(pixels+1440*1080,9,hits);
        for(unsigned y=0;y<1080;++y)std::memcpy(dst+1920*y+240,pixels+1440*y,1440*4);
        ctx->Unmap(readback.Get(),0);
        return true;
    }
};
GridRenderer& gridDevice(){
    static thread_local GridRenderer renderer;
    return renderer;
}

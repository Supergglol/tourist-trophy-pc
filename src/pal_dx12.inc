// One compute queue shared by private GS samples, one for PAL resolve.
// Each pass owns its allocator and mapped buffers until its fence completes.
struct Pal12 {
    template<class T> using Ptr=ComPtr<T>;
    Ptr<ID3D12Device> dev;
    Ptr<ID3D12CommandQueue> queue;
    Ptr<ID3D12CommandAllocator> alloc;
    Ptr<ID3D12GraphicsCommandList> list;
    Ptr<ID3D12RootSignature> root;
    Ptr<ID3D12DescriptorHeap> heap;
    Ptr<ID3D12Fence> fence;
    Ptr<ID3D12Resource> input,a,b,read,commands;
    Ptr<ID3D12PipelineState> rows,scale,contrast,road;
    uint8_t* src=nullptr;
    uint8_t* result=nullptr;
    HANDLE event=nullptr;
    UINT64 serial=0;
    bool ok=false;
    static constexpr unsigned screen=1440*1080, grid=640*512*9;
    static constexpr auto uav=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    static void check(HRESULT hr){if(FAILED(hr))throw hr;}
    void buffer(Ptr<ID3D12Resource>& r,unsigned words,D3D12_HEAP_TYPE type,D3D12_RESOURCE_STATES state){
        D3D12_HEAP_PROPERTIES h{};h.Type=type;h.CreationNodeMask=h.VisibleNodeMask=1;
        D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;
        d.Width=UINT64(words)*4;d.Height=d.DepthOrArraySize=d.MipLevels=d.SampleDesc.Count=1;
        d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if(state==uav)d.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        check(dev->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,state,nullptr,IID_PPV_ARGS(&r)));
    }
    void shader(const char* code,const char* entry,Ptr<ID3D12PipelineState>& p){
        Ptr<ID3DBlob> bin,err;
        D3D_SHADER_MACRO defs[]={{"GRID12","1"},{nullptr,nullptr}};
        auto hr=D3DCompile(code,std::strlen(code),nullptr,defs,nullptr,entry,"cs_5_0",
            D3DCOMPILE_IEEE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bin,&err);
        if(FAILED(hr)&&err)std::fprintf(stderr,"%s\n",(char*)err->GetBufferPointer());
        check(hr);
        D3D12_COMPUTE_PIPELINE_STATE_DESC d{};
        d.pRootSignature=root.Get();d.CS={bin->GetBufferPointer(),bin->GetBufferSize()};
        check(dev->CreateComputePipelineState(&d,IID_PPV_ARGS(&p)));
    }
    Pal12(bool geometry){
        try{
            check(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev)));
            D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_COMPUTE;
            check(dev->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)));
            check(dev->CreateCommandAllocator(q.Type,IID_PPV_ARGS(&alloc)));
            check(dev->CreateCommandList(0,q.Type,alloc.Get(),nullptr,IID_PPV_ARGS(&list)));
            check(list->Close());
            check(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));
            event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            if(!event)return;
            D3D12_DESCRIPTOR_RANGE ranges[]={{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,1,0,0,0},
                {D3D12_DESCRIPTOR_RANGE_TYPE_UAV,2,0,0,1}};
            D3D12_ROOT_PARAMETER param{};param.ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            param.DescriptorTable={2,ranges};
            D3D12_ROOT_SIGNATURE_DESC signature{1,&param};
            Ptr<ID3DBlob> blob;
            check(D3D12SerializeRootSignature(&signature,D3D_ROOT_SIGNATURE_VERSION_1,&blob,nullptr));
            check(dev->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&root)));
            D3D12_DESCRIPTOR_HEAP_DESC hd{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,3,D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE};
            check(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&heap)));
            unsigned step=dev->GetDescriptorHandleIncrementSize(hd.Type);
            unsigned words=geometry?9*2097152:9*planeWords+2520+9;
            unsigned capacity=geometry?9*1048576:grid;
            buffer(input,words,D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ);
            buffer(a,capacity,D3D12_HEAP_TYPE_DEFAULT,uav);
            buffer(b,geometry?1:screen+9,D3D12_HEAP_TYPE_DEFAULT,uav);
            buffer(read,geometry?9*1048576:screen+9,D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
            D3D12_RANGE empty{};
            check(input->Map(0,&empty,(void**)&src));check(read->Map(0,nullptr,(void**)&result));
            auto h=heap->GetCPUDescriptorHandleForHeapStart();
            D3D12_SHADER_RESOURCE_VIEW_DESC s{};s.Format=DXGI_FORMAT_R32_UINT;
            s.ViewDimension=D3D12_SRV_DIMENSION_BUFFER;s.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            if(geometry)buffer(commands,9*1048576,D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            s.Buffer.NumElements=geometry?9*1048576:words;dev->CreateShaderResourceView(geometry?commands.Get():input.Get(),&s,h);
            D3D12_UNORDERED_ACCESS_VIEW_DESC u{};u.Format=DXGI_FORMAT_R32_UINT;
            u.ViewDimension=D3D12_UAV_DIMENSION_BUFFER;u.Buffer.NumElements=capacity;
            h.ptr+=step;dev->CreateUnorderedAccessView(a.Get(),nullptr,&u,h);
            u.Buffer.NumElements=geometry?1:screen+9;h.ptr+=step;dev->CreateUnorderedAccessView(b.Get(),nullptr,&u,h);
            if(geometry){
#include "pal_road_dxil.h"
                D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};
                desc.pRootSignature=root.Get();desc.CS={roadDX,sizeof roadDX};
                check(dev->CreateComputePipelineState(&desc,IID_PPV_ARGS(&road)));
            }else{
                constexpr char code[]=
#include "pal_grid.hlsl.inc"
                ;
                shader(code,"rows",rows);shader(code,"scale",scale);shader(code,"contrast",contrast);
                float xy[2520];
                for(int i=0;i<1440;i++)xy[i]=(i+.5f)*1920/1440-.5f;
                for(int i=0;i<1080;i++)xy[1440+i]=(i+.5f)*1536/1080-.5f;
                std::memcpy(src+9*planeWords*4,xy,sizeof xy);
                std::memset(src+(words-9)*4,0,36);
            }
            ok=true;
            std::fprintf(stderr,"D3D12 PAL %s ready\n",geometry?"geometry":"grid");
        }catch(HRESULT hr){std::fprintf(stderr,"D3D12 initialization %08x\n",unsigned(hr));}
    }
    ~Pal12(){if(event)CloseHandle(event);}
    void start(){
        check(alloc->Reset());check(list->Reset(alloc.Get(),nullptr));
        auto h=heap.Get();list->SetDescriptorHeaps(1,&h);
        list->SetComputeRootSignature(root.Get());
        list->SetComputeRootDescriptorTable(0,heap->GetGPUDescriptorHandleForHeapStart());
    }
    void transition(ID3D12Resource* resource,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after){
        D3D12_RESOURCE_BARRIER bar{};
        bar.Transition={resource,0,before,after};list->ResourceBarrier(1,&bar);
    }
    void syncUav(){
        D3D12_RESOURCE_BARRIER bar{};bar.Type=D3D12_RESOURCE_BARRIER_TYPE_UAV;
        list->ResourceBarrier(1,&bar);
    }
    UINT64 submit(){
        check(list->Close());ID3D12CommandList* l=list.Get();queue->ExecuteCommandLists(1,&l);
        check(queue->Signal(fence.Get(),++serial));

        return serial;
    }
    void finish(){
        submit();
        if(fence->GetCompletedValue()<serial){
            check(fence->SetEventOnCompletion(serial,event));
            if(WaitForSingleObject(event,INFINITE)!=WAIT_OBJECT_0)throw HRESULT(E_FAIL);
        }
        check(dev->GetDeviceRemovedReason());
    }
    bool compose(uint32_t* dst,unsigned* hits){
        try{
            start();
            transition(b.Get(),uav,D3D12_RESOURCE_STATE_COPY_DEST);
            list->CopyBufferRegion(b.Get(),screen*4,input.Get(),(9*planeWords+2520)*4,36);
            transition(b.Get(),D3D12_RESOURCE_STATE_COPY_DEST,uav);
            list->SetPipelineState(rows.Get());list->Dispatch(40,16,9);syncUav();
            list->SetPipelineState(scale.Get());list->Dispatch(90,135,1);syncUav();
            list->SetPipelineState(contrast.Get());list->Dispatch(90,135,1);
            transition(a.Get(),uav,D3D12_RESOURCE_STATE_COPY_SOURCE);
            list->CopyBufferRegion(read.Get(),0,a.Get(),0,4*(screen+9));
            transition(a.Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,uav);finish();
            std::memcpy(hits,result+4*screen,36);
            for(unsigned y=0;y<1080;y++)std::memcpy(dst+1920*y+240,result+y*5760,5760);
            return true;
        }catch(HRESULT){return ok=false;}
    }
};
bool want12(){
    static const bool enabled=[]{
        auto e=std::getenv("TT_RENDERER");
        return !e || std::strcmp(e,"11")!=0;
    }();
    return enabled;
}
Pal12& dxGrid(){static thread_local Pal12 device(false);return device;}
Pal12& dxRoad(){static Pal12 device(true);return device;}

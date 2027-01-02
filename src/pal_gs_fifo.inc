// The EE keeps FINISH and IMAGE framing synchronous. One ordered consumer
// owns the draw registers, vertex history and GS surfaces until a barrier.
namespace {
thread_local const uint64_t* renderDisplay=nullptr;
struct PalGsFifo {
    using Bytes=GraphicsBus::Bytes;
    struct Control {
        unsigned& pending;
        bool& finishPending;
        unsigned packets=0,stripCount=0;
        bool paired=false;
        uint64_t gs[5]{};
        void vertex(uint64_t,bool){}
        void put(unsigned,uint64_t){}
        void upload(Bytes){}
    };
    struct Draw {
        GraphicsBus& bus;
        unsigned pending;
        unsigned& packets;
        unsigned& stripCount;
        bool& paired;
        uint64_t* gs;
        bool finishPending=false;
        void vertex(uint64_t xy,bool kick){bus.vertex(xy,kick);}
        void put(unsigned reg,uint64_t v){gs[reg]=v;}
        void upload(Bytes bytes){bus.upload(bytes);}
    };
    struct Packet {
        std::vector<uint8_t> bytes;
        uint64_t display[16];
        unsigned before,after;
        bool vif;
    };
    static constexpr unsigned capacity=16;
    Packet ring[capacity];
    GraphicsBus& bus;
    std::counting_semaphore<capacity+1> ready{0},freeSlots{capacity};
    std::atomic<unsigned> completed{0};
    unsigned sent=0;
    bool filling=false;
    std::atomic<bool> stop=false;
    std::exception_ptr error;
    palRaster::RasterPool* pool=palRaster::rasterPool;
    std::thread consumer;
    explicit PalGsFifo(GraphicsBus& owner):bus(owner),consumer([this]{loop();}){}
    void loop(){
        // A synchronous GS operation always waits before using this pool.
        palRaster::rasterPool=pool;
        for(unsigned n=0;;++n){
            ready.acquire();
            if(stop.load())break;
            auto& p=ring[n%capacity];
            if(!error)try{
                renderDisplay=p.display;
                PacketBands bands(bus,p.vif);
                Draw output{bus,p.before,bus.packets,bus.stripCount,bus.paired,bus.gs};
                GraphicsBus::decodeGif(p.bytes,output);
                GraphicsBus::check(output.pending==p.after);
            }catch(...){error=std::current_exception();}
            completed.store(n+1,std::memory_order_release);
            completed.notify_one();
            freeSlots.release();
        }
        palRaster::rasterPool=nullptr;
    }
    void append(Bytes b,bool vif=true){
        if(b.empty())return;
        auto& p=ring[sent%capacity];
        if(!filling){
            freeSlots.acquire();
            filling=true;
            p.bytes.clear();
            std::copy_n(bus.display,16,p.display);
            p.before=bus.pending;
            p.vif=vif;
        }
        Control control{bus.pending,bus.finishPending};
        GraphicsBus::decodeGif(b,control);
        if(vif)p.bytes.insert(p.bytes.end(),b.begin(),b.end());
        else {
            // palStagePath3 hands over a whole, unmasked DMA stream.
            // Recycle the empty slot on the producer after acquiring it.
            p.bytes.swap(bus.dmaStream);
        }
        p.after=bus.pending;
        if(p.bytes.size()>=256*1024)publish();
    }
    void publish(){
        if(!filling)return;
        filling=false;
        ++sent;
        ready.release();
    }
    void wait(){
        publish();
        for(unsigned n;(n=completed.load(std::memory_order_acquire))!=sent;)completed.wait(n);
        if(sent && error)std::rethrow_exception(error);
    }
    ~PalGsFifo(){
        try{wait();}catch(...){}
        stop.store(true);
        ready.release();
        consumer.join();
    }
};
thread_local PalGsFifo* fifo=nullptr;
void submitVifGif(GraphicsBus& bus,GraphicsBus::Bytes b){
    if(fifo && &fifo->bus==&bus)fifo->append(b);
    else bus.gif(b);
}
}
// recordFrame(2) is called with the complete staged DMA stream immediately
// before submitPath3. Only consume that stream when it is unmasked. A masked
// transfer still belongs to deferredPath3 until the guest unmasks the path.
bool palStagePath3(GraphicsBus& bus,GraphicsBus::Bytes packet){
    if(!fifo || &fifo->bus!=&bus || bus.path3Masked || packet.empty())return false;
    if(packet.data()!=bus.dmaStream.data() || packet.size()!=bus.dmaStream.size()){
        fifo->wait();
        return false;
    }
    fifo->publish();
    fifo->append(packet,false);
    fifo->publish();

    return true;
}

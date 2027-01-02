#include "../src/runtime/machine.hpp"
#include <memory>

extern void (*palDispatch[])(Machine&);
extern bool executeRace(Machine&),executeCatalog(Machine&);

// Private fixed-width fixtures emitted by DiffPal.py after decoding CORE.
// Bounded paths, with optional scheduler diagnostics inside coretest.
// Encode and roll back every
// changed global byte before dispatching the next independent vector.
struct Fixture {
    uint32_t pc, end;
    uint64_t lo[32], hi[32], special[4];
    uint32_t fp[32], sa, acc, control, condition;
    uint32_t status, flags, changed[256];
    uint32_t priorities, permits;
    uint32_t tagLo, tags[64][2], created, locks[16][2];
    uint8_t sif[96];
    uint8_t bytes[1024];
};
static_assert(sizeof(Fixture)==3504);
#ifdef PAL_FLOW_DIFF
static int runFlowDiff(int argc,char** argv){
#else
int main(int argc,char** argv){
#endif
    if(argc!=5 && argc!=6)return 2;
    std::ofstream linked(argv[3]);
    for(unsigned i=0;i<0x480000/4;++i)
        if(palDispatch[i])linked<<std::hex<<(0x100000+4*i)<<'\n';
    linked.close();
    std::ifstream input(argv[1],std::ios::binary);
    std::ofstream output(argv[2],std::ios::binary);
    auto machine=std::make_unique<Machine>();
    auto& m=*machine;
    std::ifstream core(argv[4],std::ios::binary);
    std::vector<uint8_t> globals(0xa2d7c);
    if(!core.seekg(4703980).read(reinterpret_cast<char*>(globals.data()),globals.size()))return 3;
    constexpr unsigned arena=0x1be0000, split=0xfc00;
    const unsigned local=argc==6?arena+split:0x1000000;
    std::vector<uint8_t> workspace,heap,top,page,extent;
    const std::vector<uint8_t> scratch(sizeof m.scratch,0);
    if(argc==6){
        std::ifstream snapshot(argv[5],std::ios::binary);
        globals.resize(0x960000-0x57c600);
        if(!snapshot.seekg(0x57c600).read(reinterpret_cast<char*>(globals.data()),globals.size()))return 7;
        workspace.resize(split);
        auto capture=[&](unsigned addr,unsigned size,auto& buf){
            buf.resize(size);
            if(!snapshot.seekg(addr).read(reinterpret_cast<char*>(buf.data()),size))return false;
            std::memcpy(&m.ram[addr],buf.data(),size);
            return true;
        };
        if(!capture(0x96d000,4096,page)||!capture(0x977000,12288,extent))return 7;
        heap.resize(arena-0x1900000);
        top.resize(0x2000000-0x1bf0000);
        if(!snapshot.seekg(0x1900000).read(reinterpret_cast<char*>(heap.data()),heap.size()) ||
           !snapshot.seekg(0x1bf0000).read(reinterpret_cast<char*>(top.data()),top.size()))return 7;
        std::memcpy(&m.ram[0x1900000],heap.data(),heap.size());
        std::memcpy(&m.ram[0x1bf0000],top.data(),top.size());
        std::fill_n(&m.ram[arena],split,0);
    }
    std::memcpy(&m.ram[0x57c600],globals.data(),globals.size());
    Fixture x;
    while(input.read(reinterpret_cast<char*>(&x),sizeof x)){
        if((x.flags&255)!=unsigned(argc==6))return 8;
        static_cast<State&>(m)=State{};
        m.pc=x.pc;
        auto transfer=[&](bool restore){
            auto copy=[&](auto& host,auto& fixture){
                if(restore)std::memcpy(&host,&fixture,sizeof fixture);
                else std::memcpy(&fixture,&host,sizeof fixture);
            };
            copy(m.lo,x.lo);copy(m.hi,x.hi);copy(m.special,x.special);
            copy(m.fp,x.fp);copy(m.sa,x.sa);copy(m.acc,x.acc);copy(m.control,x.control);
            copy(m.ram[local],x.bytes);
            copy(m.tagLo,x.tagLo);copy(m.indexedTags,x.tags);
        };
        transfer(true);
        m.cond=x.condition!=0;
        m.status=x.status;
#ifdef PAL_FLOW_DIFF
        // Schedule the input context alongside two other runnable contexts.
        // Flow chooses the active thread. No guest ID is injected into v0.
        const unsigned scenario=x.flags>>8;
        if(argc!=6 || scenario<1 || scenario>3)return 9;
        auto session=std::make_unique<Session>();
        auto& flow=*session;
        flow.argv=1;
        flow.mainPriority=scenario==1?10:50;
        flow.workers.resize(2);
        for(unsigned i=0;i<2;++i){
            auto& w=flow.workers[i];
            w.running=true;
            w.priority=scenario==i+2?10:60+i;
            if(scenario==i+2)w.state=static_cast<State&>(m);
        }
        if(scenario!=1)static_cast<State&>(m)=State{};
        if(!flow.schedule(m) || !flow.runnable(flow.current))return 10;
        const auto active=flow.current;
        flow.blocked.wake(active);
        flow.semas=31;
        flow.coreLocks[3]={0,255};
        for(unsigned id=4;id<=31;++id)flow.coreLocks[id]={unsigned(scenario!=3),1};
        unsigned traps=0;
#else
        if(x.flags>>8)return 9;
#endif
        for(unsigned n=0;n<(argc==6?6144:64) && m.pc!=x.end;++n){
#ifdef PAL_FLOW_DIFF
            if(m.pc==0x4fde54 || m.pc==0x4fddf4 || m.pc==0x4fde84 ||
               m.pc==0x4fdfa4 || m.pc==0x4fdfb4 || m.pc==0x4fdf84 || m.pc==0x4fdf64){
                auto resume=m.pc+4;
                auto result=m.lo[4];
                if(m.pc==0x4fdf64)result=flow.semas+1;
                if(m.pc==0x4fde54)result=active;
                if(m.pc==0x4fde84)result=0;
                if(m.pc==0x4fddf4)result=flow.priority(m.lo[4]);
                if(m.pc==0x4fdfb4 && m.lo[4]<256 && !flow.coreLocks[m.lo[4]].count)result=UINT64_MAX;
                if(flow.idleIRQ || !flow.advance(m) || m.pc!=resume ||
                   flow.current!=active || !flow.runnable(active) || m.lo[2]!=result)return 11;
                ++traps;
                continue;
            }
#endif
            const auto off=m.pc-0x100000u;
            if(off>=0x480000 || off%4)break;
            if(auto fn=palDispatch[off/4])fn(m);
            else if(!executeRace(m) && !executeCatalog(m))break;
        }
#ifdef PAL_FLOW_DIFF
        if(x.end==0x4fe324){
            // Compare submission bytes only. No RPC response or DMA completion.
            if(m.pc!=x.end || m.lo[3]!=119 || (m.lo[5]!=1 && m.lo[5]!=2))return 16;
            const unsigned last=m.lo[4]+16*(m.lo[5]-1);
            for(unsigned i=0;i<16*m.lo[5];++i)x.sif[i]=m.read(m.lo[4]+i,1);
            m.commandBuffer=Session::mailbox;
            auto packet=flow.receiveCommand(m,last);
            m.commandBuffer=0;
            if(packet.len!=64)return 17;
            std::memcpy(x.sif+32,flow.inbox.data(),64);
        }else if(!traps)return 12;
        // Expose the scheduler result even when a caller overwrites v0.
        x.flags|=(active<<4)|(traps<<16);
        if(flow.semas<31 || flow.semas>47)return 14;
        x.created=flow.semas-31;
        for(unsigned i=0;i<x.created;++i){
            x.locks[i][0]=flow.coreLocks[i+32].limit;
            x.locks[i][1]=flow.coreLocks[i+32].count;
            if(flow.blocked.hasWaiters(i+32))return 15;
        }
        x.priorities=flow.priority(1)|(flow.priority(3)<<8)|(flow.priority(4)<<16)|
                     (flow.blocked.cancel(active)<<24);
        for(unsigned id=4;id<=31;++id){
            if(flow.coreLocks[id].count>1 || flow.blocked.hasWaiters(id))return 13;
            x.permits|=unsigned(flow.coreLocks[id].count)<<id;
        }
#endif
        x.pc=m.pc;
        transfer(false);
        x.condition=m.cond;
        x.status=m.status;
        std::fill_n(x.changed,256,0u);
        unsigned count=0;
        auto compare=[&](uint8_t* current,const auto& original,size_t offset){
            if(!std::memcmp(current,original.data(),original.size()))return true;
            for(size_t p=0;p<original.size();p+=1024){
                auto n=std::min<size_t>(1024,original.size()-p);
                if(!std::memcmp(current+p,original.data()+p,n))continue;
                for(size_t i=p;i<p+n;++i)if(current[i]!=original[i]){
                    if(count==256)return false;
                    x.changed[count++]=uint32_t((offset+i+1)<<8)|current[i];
                    current[i]=original[i];
                }
            }
            return true;
        };
        const auto base=globals.size()+heap.size()+top.size();
        const auto packed=base+page.size()+extent.size();
        if(!compare(&m.ram[0x57c600],globals,0) ||
           (argc==6 && (!compare(&m.ram[0x1900000],heap,globals.size()) ||
                         !compare(&m.ram[0x1bf0000],top,globals.size()+heap.size()) ||
                         !compare(&m.ram[0x96d000],page,base) ||
                         !compare(&m.ram[0x977000],extent,base+page.size()) ||
                         !compare(&m.ram[arena],workspace,packed))) ||
           !compare(m.scratch,scratch,packed+workspace.size()))return 5;
        output.write(reinterpret_cast<const char*>(&x),sizeof x);
    }
    output.close();
    if(std::memcmp(&m.ram[0x57c600],globals.data(),globals.size()))return 4;
    // Detect stray writes surviving the batch, including into guest code.
    // DiffPal bisects failing batches and retains non-isolatable failures.
    auto pristine=[&](size_t begin,size_t end){
        return std::all_of(m.ram.begin()+begin,m.ram.begin()+end,
                           [](uint8_t v){return v==0xa5;});
    };
    if(!pristine(0,0x57c600) || !pristine(0x57c600+globals.size(),argc==6?0x96d000:local)
       || (argc==6 && (!pristine(0x96e000,0x977000)||!pristine(0x97a000,0x1900000)))
       || (argc==5 && !pristine(local+sizeof x.bytes,m.ram.size())))return 6;
    return !linked || !output || !input.eof() || input.gcount()!=0;
}

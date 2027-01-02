#include <optional>
#ifdef TT_DESKTOP
#include "../src/pal_diagnostics.hpp"
#endif
#include <unordered_map>
#include "../src/pal_disc.hpp"
#pragma once
#include <chrono>
#include <filesystem>
#include "../src/pad.hpp"
#include "../src/runtime/pal_card_rpc.hpp"
#include "../src/selector_audio.hpp"
#include "../src/spu_ram.hpp"
#include "../src/pss_audio.hpp"
#include "../src/runtime/wait_queue.hpp"
#include <fcntl.h>
#include <io.h>
#include <cstdio>
#ifdef CORE_PASS
#include "local_step.hpp"
#include "../src/field_bmp.hpp"
#endif
// Narrow PAL compatibility services. Unrecognized PCs stop the trace.
inline bool interactivePal=false;
inline bool immediatePadFrame=false;
inline bool padSequence=false;
struct Session {
#include "pal_tlb_state.inc"
    // Retail EUR disconnected DECI2 state. 8000f488 installs four protocols.
    struct DeciSlot { uint16_t protocol; uint32_t parameter,callback; };
    DeciSlot deci[17]={{},{1,0,0x8000f958},{0x201,0,0x80013e48},
                       {0x21f,0,0x80010638},{0x230,0,0x80012770}};
    uint32_t deciMailbox=0;
    int deciLastError=0;
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
    unsigned pauseField=0;
    std::string liveTaps;
    void pauseTest(Machine& s,unsigned field){
        if(!pauseField || field!=pauseField || interactivePal || !padSequence)return;
        auto base=std::string(std::getenv("TT_FIELD_PREFIX"))+"-step-"+std::to_string(field);
        writeFieldBmp(&s.bus,(base+".bmp").c_str());
        std::ofstream(base+".ready")<<steps<<" "<<GetTickCount64()<<"\n";
        const auto start=GetTickCount64();
        for(;;){
            std::ifstream command(base+".go");
            if(command){
                unsigned next=0;
                std::string taps;
                if(!(command>>next>>taps))throw std::runtime_error("Incomplete PAL step");
                if(next==field && taps=="stop"){
                    flipLimit=field;
                    std::cerr<<"PAL step stop "<<field<<"\n";
                    return;
                }
                if(next<=field || next>flipLimit ||
                    taps.find_first_not_of("0123456789=:,-")!=std::string::npos)
                    throw std::runtime_error("Invalid PAL step");
                pauseField=next;
                liveTaps=taps;
                std::cerr<<"PAL step "<<field<<" -> "<<next<<" "<<taps<<"\n";
                return;
            }
            if(GetTickCount64()-start>600000)throw std::runtime_error("PAL step timeout");
            Sleep(40);
        }
    }
#endif
#ifdef CORE_PASS
    LocalStep localStep;
#endif
    uint32_t noticeAddress=0;
    bool noticeOpen=false;
    uint32_t arena=0x1100000;
    uint32_t heapStart=0,heapEnd=0;
    // Test KSEG0 table backed by local RAM, not a console BIOS address.
    static constexpr uint32_t table=0x80010000;
    void writeService(Machine& s,unsigned id,uint32_t target){
        require(id<=300);
        s.store((table&0x1fffffff)+4*id,4,target);
        if(s.traceTransfers)
            std::fprintf(stderr,"PAL install %08x %u %08x\n",s.pc,id,target);
    }
    static constexpr unsigned temp=0x500000,output=0x800000;
    uint32_t compressed=0,bytes=0;
    uint32_t threadEntry=0,stack=0,gp=0,arg=0;
    bool held=false;
    uint32_t noticeEntry=0,noticeStack=0,noticeGp=0;
    bool noticeDeleted=false,noticeQueued=false,noticeLocked=false;
    bool started=false,waiting=false;
    unsigned intcMask=0,current=1,vblank=0;
    bool woke=false;
    bool dmaLock[3]{};
    uint32_t handler=0;
    bool enabled=false;
    unsigned copies=0,flushes=0;
    unsigned dates=0;
    uint32_t osd=0;
    uint32_t dmaHandlers[6]{};
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
    unsigned sifRearms=0,sifSignals=0,sifSignalId=0,normalSignals=0,normalId=0;
#endif
    uint32_t ipuAlarmOwner{};
    uint32_t ipuHandler{},ipuArg{},ipuDmaArg{};
    unsigned installed=0;
    unsigned semas=0;
    uint64_t steps=0;
    uint64_t raceHits=0,catalogHits=0;
    bool indexedDispatch=std::getenv("TT_LEGACY_DISPATCH")==nullptr;
    unsigned traceField=[]{
        auto p=std::getenv("TT_TRACE_EE_FIELD");
        return p?unsigned(std::strtoul(p,nullptr,10)):0u;
    }();
    bool profileDispatch=std::getenv("TT_PROFILE_DISPATCH")!=nullptr;
    // Sparse PC samples count transitions, not elapsed time. Vary the
    // distance between observations so short loops do not phase lock.
    bool sampleDispatch=profileDispatch || std::getenv("TT_SAMPLE_PC")!=nullptr;
    uint64_t nextSample=sampleDispatch?4096:~uint64_t{};
    uint32_t sampleState=1;
    std::unordered_map<unsigned,unsigned> samples;
    [[clang::noinline]] void samplePc(unsigned pc){
        ++samples[pc];
        sampleState=sampleState*1664525u+1013904223u;
        nextSample+=2048+(sampleState>>20);
    }
    void flushPc(unsigned flip){
        std::vector<std::pair<unsigned,unsigned>> ranked;
        for(auto [pc,n]:samples)ranked.emplace_back(n,pc);
        std::sort(ranked.rbegin(),ranked.rend());
        std::ofstream out("pal-pc.log",std::ios::app);
        out<<flip<<" steps "<<steps<<" unique "<<ranked.size();
        for(size_t i=0;i<std::min<size_t>(16,ranked.size());++i)
            out<<" "<<std::hex<<ranked[i].second<<std::dec<<"="<<ranked[i].first;
        out<<"\n";
        samples.clear();
    }
    unsigned fieldsDelivered=0;
    // Retail EUR 2.20 kernel 80001588 registers two EE pointers.
    // INTC 2 (80001660) consumes them once, before the user callbacks.
    uint32_t syncFlag=0,syncCsr=0;
    void deliverField(Machine& s){
        s.video.idleUntilField();
        ++fieldsDelivered;
        if(!syncFlag)return;
        s.store(syncFlag,4,1);
        syncFlag=0;
        if(syncCsr){
            s.store(syncCsr,8,s.read(0x12001000,8));
            syncCsr=0;
        }
    }
    State mainContext{},noticeContext{};
    // Host mailbox token in a private IOP address space, not a BIOS address.
    static constexpr uint32_t mailbox=0x10000;
    std::array<uint8_t,112> inbox{};
    uint32_t eeBuffer=0,shared=0;
    bool ready=false,rpc=false,discService=false,signaled=false;
    static constexpr uint32_t serverToken=0x11000,requestBuffer=0x12000;
    unsigned sent=0,resetStage=0,priorPackets=0;
    bool rebooted=false,discLocked=false,secondService=false,readyService=false,readyLock=false,dvdMode=false;
    State cardThread{};
    std::unique_ptr<Session> child;
    unsigned initialUpload[2]{};
    unsigned initialSprites=0,initialImages=0,initialFlips=0,initialPackets=0;
    bool checkedFrame=false;
    struct Semaphore {unsigned count,limit;};
    Semaphore coreLocks[256]{};
    struct CoreThread {State state{}; unsigned base,size,priority; bool running=false;};
    std::vector<CoreThread> workers;
    unsigned mainPriority=0;
    // Power-of-two indexing on every transition, still report the last 96 PCs.
    std::array<unsigned,128> history{};
    void logHistory(Machine& s){
#ifdef TT_DESKTOP
        try{GraphicsBus::sceneBarrier();}catch(...){}
#endif
        std::cerr<<"CORE thread "<<current<<" fields "<<fieldsDelivered<<" flips "<<s.bus.flips<<" history "<<std::hex;
        for(unsigned i=96;i;--i)std::cerr<<history[(steps+1-i)%history.size()]<<" ";
        if(s.pc==0x4d40f8 || s.pc==0x4d3e80 || s.pc==0x4d3e40){
            if(GetEnvironmentVariableA("TT_DUMP_VU1",nullptr,0)>1){
                std::ofstream dump("vu1-local.bin",std::ios::binary);
                dump.write(reinterpret_cast<const char*>(s.bus.vu1.data()),s.bus.vu1.size());
            }
            std::cerr<<"\nGS pending "<<s.bus.pending;
            for(unsigned id:{0u,1u,3u,5u,6u,8u,0x14u,0x42u,0x47u,0x4cu,0x50u,0x51u,0x52u,0x53u})
                std::cerr<<" "<<id<<"="<<s.bus.gs[id];
            auto p=s.lo[17];
            for(int i=0;i<100 && !(p&15) && p<=s.ram.size()-16;++i,p+=16)
                std::cerr<<"\nDMA "<<p<<" "<<s.read(p,8)<<" "<<s.read(p+8,8);
        }
        std::cerr<<"\nregs ";
        for(unsigned i=2;i<32;i++)std::cerr<<s.lo[i]<<" ";
        std::cerr<<std::dec<<"\n";
    }
    CoreThread serviceWorker{};
    unsigned& priority(unsigned id){
        return id==1?mainPriority:id==2?serviceWorker.priority:workers.at(id-3).priority;
    }
    State& context(unsigned id){
        return id==1?mainContext:id==2?serviceWorker.state:workers.at(id-3).state;
    }
    WaitQueue blocked;
    // Suspension is independent of sleep and semaphore waits. An IRQ can
    // satisfy the wait while the thread must still stay off the ready queue.
    std::array<bool,256> threadSuspended{};
    std::array<uint64_t,256> readyOrder{};
    std::array<bool,128> rotating{};
    uint64_t lastReady=0;
    bool threadRunning(unsigned id)const{
        if(id==1)return true;
        if(id==2)return serviceWorker.running;
        return id>=3 && id-3<workers.size() && workers[id-3].running;
    }
    bool runnable(unsigned id)const{
        return threadRunning(id) && !threadSuspended[id] && blocked.ready(id);
    }
    void rotateReady(unsigned p){
        // On first rotation preserve the scheduler's existing head and
        // stable tie order. Later arrivals join the tail at that priority.
        rotating.at(p)=true;
        unsigned head=0;
        auto consider=[&](unsigned id){
            if(!runnable(id) || priority(id)!=p)return;
            if(!readyOrder[id])readyOrder[id]=++lastReady;
            if(!head || readyOrder[id]<readyOrder[head])head=id;
        };
        consider(current);
        for(unsigned id=1;id<=workers.size()+2;++id)if(id!=current)consider(id);
        if(head)readyOrder[head]=++lastReady;
    }
    struct Interrupt {unsigned id,entry;};
    std::vector<Interrupt> fieldHandlers;
    unsigned nextInterrupt=16;
    bool idleIRQ=false;
    uint32_t vif1Handler=0,deliveredVif1=0,gsHandler=0;
    unsigned dispatches=0;
    unsigned nextThread(){
        unsigned next=0;
        auto consider=[&](unsigned id){
            if(!runnable(id)){readyOrder[id]=0;return;}
            const auto p=priority(id);
            if(rotating.at(p) && !readyOrder[id])readyOrder[id]=++lastReady;
            if(!next || p<priority(next) ||
               (p==priority(next) && readyOrder[id]<readyOrder[next]))next=id;
        };
        consider(current);
        for(unsigned id=1;id<=workers.size()+2;++id)if(id!=current)consider(id);
        return next;
    }
    unsigned fieldTicks=0,timerIRQs=0;
    bool schedule(Machine& s){
        unsigned next=nextThread();
        while(!next){
            if(!vblank || !(intcMask&4))return false;
            const State suspended=s;
            // PAL, timer 2 on BUSCLK/256. At 576000 ticks/s a field is 11520 ticks.
            if(enabled && (s.mode&0x83)==0x82 && fieldTicks<11520){
                unsigned delta=11520-fieldTicks;
                unsigned match=(s.compare-s.count)&65535;
                if(!match)match=65536;
                unsigned wrap=65536-s.count;
                if(s.mode&0x100)delta=std::min(delta,match);
                if(s.mode&0x200)delta=std::min(delta,wrap);
                fieldTicks+=delta;s.count=(s.count+delta)&65535;
                if(delta==match)s.mode|=0x400;
                if(delta==wrap)s.mode|=0x800;
                if((delta==match && (s.mode&0x100)) || (delta==wrap && (s.mode&0x200))){
                    idleIRQ=true;++timerIRQs;
                    s.pc=handler;s.lo[31]=0;s.lo[4]=11;
                    while(s.pc && advance(s)){}
                    if(s.pc)return false;
                    idleIRQ=false;
                    static_cast<State&>(s)=suspended;
                    next=nextThread();
                    continue;
                }
            }
            fieldTicks=0;
            auto before=s.read(0x70002050,8);
            deliverField(s);
            if(dbcChannels[0].first && !modules[6].empty()){
                if(fieldsDelivered==45)std::cerr<<"CORE field 45 SMODE2 "<<std::hex<<s.bus.display[2]
                    <<" DISPFB2 "<<s.bus.display[9]<<" DISPLAY2 "<<s.bus.display[10]
                    <<" FRAME "<<s.bus.gs[0x4c]<<" SCISSOR "<<s.bus.gs[0x40]<<" XYOFFSET "<<s.bus.gs[0x18]
                    <<" vertices "<<s.bus.first<<" "<<s.bus.gs[5]<<std::dec<<std::endl;
                XINPUT_STATE input{};
                unsigned port=0;
                auto applyTaps=[&](const char* taps){
                        input.Gamepad={};
                        unsigned at,mask,duration;
                        while(*taps){
                            int steer=0;
                            int fields=sscanf(taps,"%u=%u:%u:%d",&at,&mask,&duration,&steer);
                            if(fields<2)break;
                            if(fields==2)duration=4;
                            if(s.bus.flips>=at && s.bus.flips-at<duration){
                                input.Gamepad.wButtons=WORD(mask);
                                input.Gamepad.sThumbLX=short(std::clamp(steer,-32768,32767));
                            }
                            auto comma=strchr(taps,',');
                            if(!comma)break;
                            taps=comma+1;
                        }
                };
                for(unsigned i=0;i<XUSER_MAX_COUNT && port<2;++i){
                    bool keyboard=false;
                    // Optional live shortcut plays the normal input sequence.
                    // Release to XInput at the course selector or after the
                    // last scripted confirmation for the Tsukuba test.
                    static const bool autoMenu=std::getenv("TT_AUTO_MENU")!=nullptr;
                    static const bool autoArcade=autoMenu || std::getenv("TT_AUTO_ARCADE")!=nullptr;
                    static const bool autoFuji=std::getenv("TT_AUTO_FUJI")!=nullptr;
                    static const bool autoMotegi=interactivePal && autoArcade && std::getenv("TT_AUTO_MOTEGI");
                    static const bool autoRoute=interactivePal && autoArcade && std::getenv("TT_AUTO_ROUTE");
                    auto steps=[](const char* name){
                        auto v=std::getenv(name);
                        return v?unsigned(std::min(1000ul,std::strtoul(v,nullptr,10))):0u;
                    };
                    static const unsigned courses=autoMotegi?4u:steps(autoRoute?"TT_ROUTE_COURSE":"TT_TEST_COURSE_STEPS");
                    static const unsigned bikes=autoMotegi?4u:steps(autoRoute?"TT_ROUTE_BIKE":"TT_TEST_BIKE_STEPS");
                    static const unsigned handoff=autoMenu?1000u:(autoMotegi || autoRoute)?1940u+courses*45+bikes*75:
                        (autoFuji || std::getenv("TT_AUTO_TSUKUBA"))?1940u:1400u;
                    static const unsigned liveField=[]{
#ifdef TT_DESKTOP
                        if(auto value=std::getenv("TT_LIVE_FIELD"))return unsigned(std::strtoul(value,nullptr,10));
#endif
                        return 0u;
                    }();
                    const bool manual=liveField && s.bus.flips>=liveField;
                    const bool scripted=!manual && (padSequence || liveField || (interactivePal && autoArcade && s.bus.flips<handoff));
                    // Keep the sampler warm and consume menu edges before the first live report.
                    if(liveField && scripted){
                        XINPUT_GAMEPAD discarded{};
                        bool keys=false;
                        pad::readLive(i,discarded,keys);
                        if(i)continue;
                    }
                    if(i && scripted && padSequence && !interactivePal && std::getenv("TT_MENU_TAPS_P2")){
                        if(i!=1)break;
                        applyTaps(std::getenv("TT_MENU_TAPS_P2"));
                    }else if(!i && scripted){
                        input={};
                        unsigned frame=s.bus.flips;
                        // Only the scripted menu schedule waits for selector animations.
                        // The guest clock, DMA and physical controller are untouched.
                        if((padSequence && !interactivePal) || autoMotegi || autoRoute){
                            auto navigate=[&](unsigned at,unsigned count,unsigned delay){
                                if(!count || frame<at)return false;
                                if(frame>=at+count*delay){frame-=count*delay;return false;}
                                auto phase=(frame-at)%delay;
                                if(!phase)std::cerr<<"Selector tap "<<at<<" flip "<<s.bus.flips<<"\n";
                                frame=phase<4?at:at+5;
                                if(phase<4)input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;
                                return true;
                            };
                            if(!navigate(1390,courses,45))navigate(1620,bikes,75);
                        }
                        static const unsigned language=[]{
                            auto value=std::getenv("TT_LANGUAGE");
                            if(value){
                                const char* names[]={"en","fr","de","it","es"};
                                for(unsigned n=0;n<5;++n)if(!strcmp(value,names[n]))return n;
                            }
                            return 4u;
                        }();
                        if(frame>=420 && frame<420+15*language && (frame-420)%15<3)
                            input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
                        if(!std::getenv("TT_AUDIO_TEST")){
                            if((frame>=490 && frame<494)||(frame>=620 && frame<624)||(frame>=820 && frame<824))
                                input.Gamepad.wButtons=XINPUT_GAMEPAD_A;
                            if(frame>=800 && frame<804)input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;
                            if(frame>=910 && frame<914 && !std::getenv("TT_KEEP_OPENING"))
                                input.Gamepad.wButtons=XINPUT_GAMEPAD_START;
                            if(frame>=1150 && frame<1154)input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
                            if(frame>=1175 && frame<1179)input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_UP;
                            if((frame>=1200 && frame<1204)||(frame>=1300 && frame<1304))input.Gamepad.wButtons=XINPUT_GAMEPAD_A;
                            if((frame>=1430 && frame<1434)||(frame>=1570 && frame<1574)||
                               (frame>=1660 && frame<1664)||(frame>=1760 && frame<1764)||(frame>=1840 && frame<1844)||(frame>=1930 && frame<1934))input.Gamepad.wButtons=XINPUT_GAMEPAD_A;
                            if((padSequence?std::getenv("TT_TEST_ALTERNATE")!=nullptr:autoFuji) &&
                               ((frame>=1390 && frame<1394)||(frame>=1620 && frame<1624)))
                                input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;
                            if(padSequence && frame>=2120 && frame<2124)input.Gamepad.wButtons=XINPUT_GAMEPAD_A;
                            // Optional driving test through the same DS2 reports.
                            // Never inject throttle after handing control to XInput.
                            if(padSequence && frame>=2150 && std::getenv("TT_TEST_THROTTLE"))
                                input.Gamepad.wButtons=XINPUT_GAMEPAD_A;
                            if(padSequence && frame>=2404 && frame<2496 && std::getenv("TT_TEST_BRAKE"))
                                input.Gamepad.wButtons=XINPUT_GAMEPAD_X;
                            static const unsigned steerAt=[]{
                                auto at=std::getenv("TT_TEST_STEER_AT");
                                return at?unsigned(std::atoi(at)):2496u;
                            }();
                            if(padSequence && !interactivePal && frame>=steerAt && frame-steerAt<40){
                                if(auto steer=std::getenv("TT_TEST_STEER")){
                                    input.Gamepad.sThumbLX=short(std::clamp(std::atoi(steer),-32768,32767));
                                    if(frame==steerAt)std::cerr<<"Test steer "<<input.Gamepad.sThumbLX<<"\n";
                                }
                            }
                            if(padSequence && frame>=1660 && std::getenv("TT_BIKE_SWEEP"))
                                input.Gamepad.wButtons=(frame-1660)%75<4?XINPUT_GAMEPAD_DPAD_RIGHT:0;
                        }else if(frame>=490 && frame<494)input.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_UP;
                        if(frame>=510 && frame<700 && std::getenv("TT_AUDIO_TEST") && (frame-510)%10<3)
                            input.Gamepad.wButtons=((frame-510)/10)%2?XINPUT_GAMEPAD_DPAD_UP:XINPUT_GAMEPAD_DPAD_DOWN;
                        // Diagnostic input only. After the title, use explicit DS2 taps
                        // instead of the Arcade script. No menu state is written.
                        if((liveField || (padSequence && !interactivePal)) && s.bus.flips>=(std::getenv("TT_CARD")?
                                (std::getenv("TT_RESUME_TEST")?550u:700u):1150u)){
                            const char* taps=std::getenv("TT_MENU_TAPS");
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
                            if(!liveTaps.empty())taps=liveTaps.c_str();
#endif
                            if(taps)applyTaps(taps);
                        }
                        if((frame>=420 && frame<=494) || (frame>=909 && frame<=915) || (frame>=2120 && frame<=2124) ||
                           (frame>=1150 && frame<=1935 && (frame==1934 || frame==1844 || frame%25<=5 || input.Gamepad.wButtons)))
                            std::cerr<<"Test pad "<<frame<<" "<<input.Gamepad.wButtons<<"\n";
                        if(padSequence && (frame==2150 || frame==2250 || frame==2400 || frame==2404 || frame==2500))
                            std::cerr<<"Test pad "<<frame<<" "<<input.Gamepad.wButtons<<"\n";
                    }else if(interactivePal || manual){
                        if(!pad::readLive(i,input.Gamepad,keyboard))continue;
                    }else if(XInputGetState(i,&input)!=ERROR_SUCCESS)continue;
                    if((interactivePal || manual) && !port && !scripted && dbcChannels[port].first){
                        static int previous=-1,previousStick=0,previousSlot=-1,previousTriggers=-1;
                        auto ds=pad::encode(input.Gamepad);
                        int triggers=ds[3]&3;
                        int slot=keyboard?-2:int(i);
                        int stick=input.Gamepad.sThumbLX/2048;
                        if(previous!=input.Gamepad.wButtons || previousStick!=stick || previousSlot!=slot || previousTriggers!=triggers){
                            previousTriggers=triggers;
                            previousStick=stick;
                            previousSlot=slot;
                            if(input.Gamepad.wButtons)immediatePadFrame=true;
                            previous=input.Gamepad.wButtons;
                            std::cerr<<(keyboard?"Keyboard slot ":"XInput slot ")<<i<<" directions "<<previous<<" flip "<<s.bus.flips<<" LX "<<input.Gamepad.sThumbLX<<" DS2 "<<unsigned(ds[2])<<" "<<unsigned(ds[3])<<" "<<unsigned(ds[6])<<std::endl;
                        }
                    }
                    auto& c=dbcChannels[port++];
                    if(!c.first)continue;
                    c.linked=true;
                    ++c.seq;
                    auto dest=(c.seq&1)?c.second:c.first;
                    pad::publishDbc(s,dest,c.seq,&input.Gamepad);
                    if(scripted && !interactivePal && std::getenv("TT_MENU_TAPS_P2")){
                        static unsigned last[2]{};
                        unsigned value=s.ram[dest+28]|(s.ram[dest+29]<<8)|(s.ram[dest+32]<<16);
                        if(value!=last[port-1]){
                            last[port-1]=value;
                            std::cerr<<"Test DBC J"<<port<<" flip "<<s.bus.flips<<" buttons "<<(value&65535)
                                     <<" LX "<<(value>>16)<<"\n";
                        }
                    }
                }
                for(;port<2;++port){
                    auto& c=dbcChannels[port];
                    if(!c.linked)continue;
                    c.linked=false;
                    ++c.seq;
                    pad::publishDbc(s,(c.seq&1)?c.second:c.first,c.seq,nullptr);
                }
            }
            idleIRQ=true;
            for(auto irq:fieldHandlers){
                if(fieldsDelivered<=10)std::cerr<<"VBlank "<<fieldsDelivered<<" entry "<<std::hex<<irq.entry<<" counter "<<s.read(0x70002050,8)<<std::dec<<" thread "<<current<<"\n";
                static_cast<State&>(s)=suspended;
                s.pc=irq.entry;s.lo[31]=0;s.lo[4]=2;
                while(s.pc && advance(s)){}
                if(s.pc)return false;
                if(int32_t(s.lo[2])<0)break;
            }
            idleIRQ=false;
            if(fieldsDelivered<=10)std::cerr<<"VBlank return "<<fieldsDelivered<<" counter "<<s.read(0x70002050,8)<<" expected "<<before+1<<"\n";
            require(s.read(0x70002050,8)==before+1);
            static_cast<State&>(s)=suspended;
            next=nextThread();
            if(!next)return false;
        }
        if(next!=current){
            if(dispatches++<10)std::cerr<<"CORE switch "<<current<<" -> "<<next<<" at "<<std::hex<<context(next).pc<<std::dec<<"\n";
            context(current)=s;
            static_cast<State&>(s)=context(next);
            current=next;
        }
        return true;
    }
    void signal(unsigned id){
        auto& lock=coreLocks[id];
        require(lock.limit);
        if(!blocked.grant(id)){
            require(lock.count<lock.limit);++lock.count;
        }
    }
    unsigned constructors=0;
    unsigned argv=0,initialReads=0;
    unsigned deletedMask=0;
    bool cardStarted=false,cardLock=false,cardInitialized=false;
    PalCard card;
    bool cardSeen=false;
    unsigned moduleCount=0,padServices=0,padBuffer=0;
    bool padInitialized=false;
    std::array<std::vector<uint8_t>,16> modules;
    // Local HLE module handles. Map the PAL load segments without executing IOP code.
    struct DbcChannel { unsigned first=0,second=0,seq=0;bool linked=false;std::array<uint32_t,9> settings{}; };
    std::array<DbcChannel,16> dbcChannels{};
    struct UsbDriver {std::vector<uint8_t> data;uint32_t descriptor=0,sid=0;};
    std::array<UsbDriver,4> usbDrivers;
    std::vector<unsigned> pendingBgm;
    uint64_t spuPackets{};
    std::array<uint8_t,960> lastSpu2Frame{};
    selectorAudio::Registers hostSpu;
    uint32_t selectorEnd=0;
    std::array<unsigned,24> selectorRemaining{};
    selectorAudio::SpuRam soundRam;
    struct DiscStream {
        uint64_t start;
        uint32_t length;
        std::vector<uint8_t> buffer;
        uint32_t cursor=0,base=0;
        bool closed=false;
    };
    std::vector<DiscStream> streams;
    // The startup checks refer to the first ten opens, even after handle reuse.
    struct ClosedStream { uint32_t length,cursor; bool closed; };
    std::array<ClosedStream,10> startupStreams{};
    std::optional<DiscStream> movie;
    pssAudio::Stream movieAudio;
    std::vector<uint8_t> privatePes;
    struct MovieClock {uint64_t time=0,duration=~0ull;unsigned field=0;bool active=false;} movieClock;
    void readMoviePackets(Machine& s,unsigned dst,unsigned capacity){
        // PDISTR 2304 -> 25a8: E0 payloads in fixed 0x1400-byte slots.
        require(movie && capacity && !(capacity%0x1400) && capacity<=s.ram.size() && dst<=s.ram.size()-capacity);
        auto& m=*movie;
        auto take=[&](uint8_t* out,unsigned n){
            require(n<=m.length-m.cursor);
            while(n){
                if(m.cursor-m.base==m.buffer.size()){
                    m.base=m.cursor;m.buffer.resize(std::min<size_t>(m.buffer.size(),m.length-m.cursor));
                    iso.seekg(m.start+m.cursor);
                    require(bool(iso.read((char*)m.buffer.data(),m.buffer.size())));
                }
                unsigned i=m.cursor-m.base,k=std::min<unsigned>(n,m.buffer.size()-i);
                if(out){memcpy(out,m.buffer.data()+i,k);out+=k;}
                m.cursor+=k;n-=k;
            }
        };
        while(capacity){
            uint8_t h[14];
            take(h,4);require(!h[0] && !h[1] && h[2]==1);
            if(h[3]==0xba){take(h+4,10);take(nullptr,h[13]&7);continue;}
            if(h[3]==0xb9){movie->closed=true;break;}
            take(h+4,2);
            unsigned bytes=h[4]*256+h[5];
            if(h[3]==0xe0){
                // 1ee0..1f90: one SIF descriptor per contiguous ring span,
                // then its aligned bytes and a zero terminator.
                unsigned left=bytes,pos=dst;
                while(left){
                    unsigned skip=m.cursor&3,span=std::min(left,0x40000-(m.cursor&0x3ffff));
                    unsigned aligned=(skip+span+15)&~15u;
                    require(pos+32+aligned<=dst+0x1400);
                    s.store(pos,4,span);s.store(pos+4,4,skip);
                    s.store(pos+8,4,left);s.store(pos+12,4,0);
                    pos+=16;
                    take(s.ram.data()+pos+skip,span);
                    pos+=aligned;left-=span;
                }
                memset(s.ram.data()+pos,0,16);
                dst+=0x1400;capacity-=0x1400;
            }else if(h[3]==0xbd){
                privatePes.resize(bytes);
                take(privatePes.data(),bytes);
                const auto before=movieAudio.frames();
                static const bool testOutput=std::getenv("TT_TEST_PSS_OUTPUT")!=nullptr;
                movieAudio.push(privatePes.data(),bytes,presentFrame!=nullptr || testOutput);
                if(!before && movieAudio.frames())
                    std::cerr<<"PSS stereo 48000 frames "<<movieAudio.frames()<<" submitted "<<movieAudio.submitted()<<"\n";
            }else{
                require(h[3]==0xbb || h[3]==0xbe);
                take(nullptr,bytes);
            }
        }
    }
    uint64_t streamed=0;
    void transferStream(Machine& s,unsigned handle,unsigned dst,unsigned n,bool sound=false){
        require(handle>=0x30000 && !(handle&255));
        auto& stream=streams.at((handle-0x30000)>>8);
        if(dst>=0x20000000 && dst<0x22000000)dst-=0x20000000;
        require(!stream.closed && n && stream.cursor<=stream.length);
        if(stream.cursor==stream.length)return;
        n=std::min(n,stream.length-stream.cursor);
        auto* output=s.ram.data();
        if(sound){
            // PDISTR.IRX 2bbc queues a separate destination, not EE RAM.
            require(n<=0x200000 && dst<=0x200000-n);
            output=soundRam.write(dst,n);
            selectorAudio::invalidate(output,n);
            std::cerr<<"PDISTR audio queued "<<n<<" bytes at "<<std::hex<<dst<<std::dec<<"\n";
            dst=0;
        }else require(n<=s.ram.size() && dst<=s.ram.size()-n);
        while(n){
            if(stream.cursor-stream.base==stream.buffer.size()){
                stream.base=stream.cursor;
                stream.buffer.resize(std::min<size_t>(stream.buffer.size(),stream.length-stream.cursor));
                iso.seekg(stream.start+stream.cursor);
                require(bool(iso.read(reinterpret_cast<char*>(stream.buffer.data()),stream.buffer.size())));
            }
            auto offset=stream.cursor-stream.base;
            unsigned chunk=std::min<size_t>(n,stream.buffer.size()-offset);
            require(chunk>0);
            memcpy(output+dst,stream.buffer.data()+offset,chunk);
            dst+=chunk;n-=chunk;stream.cursor+=chunk;streamed+=chunk;
        }
    }
    unsigned usbServer=0,cdStatusBuffer=0;
    unsigned dbcBuffer=0;
    unsigned coreService(uint32_t sid)const{
        // Map only registered PAL module endpoints, using the loaded module's own bind instructions.
        struct Binding {unsigned id,slot,offset;};
        static constexpr Binding endpoints[]={
            {0x53545250,12,0x2d60},{0x564f4943,12,0x31cc},{0x5042474d,12,0x10f8},
            {0x62737550,13,0x1d8},{0x42535550,13,0x23c},{0x50555354,15,0x1724},
            {0x4d504731,12,0x1874},{0x4d504732,12,0x1858}
        };
        for(unsigned i=0;i<std::size(endpoints);++i){
            auto [id,slot,pos]=endpoints[i];
            if(sid!=id || modules[slot].empty())continue;
            PalFile file(slot==12?"PDISTR.IRX":slot==13?"PDIUSB.IRX":"USTORAGE.IRX",std::ios::binary);
            uint32_t base;
            file.seekg(0x58);require(bool(file.read(reinterpret_cast<char*>(&base),4)));
            require(pos>=base && pos-base+8<=modules[slot].size());
            uint32_t pair[2];memcpy(pair,modules[slot].data()+pos-base,8);
            require(pair[0]==(0x3c050000u|(sid>>16)) && pair[1]==(0x34a50000u|(sid&65535)));
            return 16+i;
        }
        for(unsigned i=0;i<usbDrivers.size();i++)if(sid && usbDrivers[i].sid==sid)return 26+i;
        switch(sid){
        case 0x80000592:return discService?0:~0u;
        case 0x80000593:return secondService?2:~0u;
        case 0x53505550: case 0x53505554:{
            unsigned index=sid==0x53505554;
            if(modules[11].size()<0x361c)return ~0u;
            uint32_t word;memcpy(&word,modules[11].data()+0x3614+4*index,4);
            return word==sid?24+index:~0u;
        }
        case 0x50636476:return !modules[10].empty()?15:~0u;
        case 0x50434456:return !modules[10].empty()?14:~0u;
        case 0x80000400:return !modules[2].empty() && !modules[3].empty()?13:~0u;
        case 0x80000006:return loadfileReply?8:~0u;
        }
        if(!modules[7].empty()){
            if(sid==0x80001300)return 9;
            if(sid==0x8000131c)return 10;
            if(sid==0x8000131e || sid==0x8000131f)return 11+(sid&1);
        }
        return ~0u;
    }
    unsigned mapModule(const char* path){
        static const char* names[]={"SIO2MAN.IRX","MTAPMAN.IRX","MCMAN.IRX","MCSERV.IRX","PADMAN.IRX","SIO2D.IRX","DS2U_D.IRX","DBCMAN.IRX","LIBPDI.IRX","LIBSD.IRX","PDICDVD.IRX","PDISPU2.IRX","PDISTR.IRX","PDIUSB.IRX","USBD.IRX","USTORAGE.IRX"};
        static const char* ids[]={"sio2man","multitap_manager","mcman","mcserv","padman","sio2d","ds2u_d","Dbc_Manager","PDI_Library","Sound_Device_Library","PDI_CDVD_Manager","PDI_SPU2_Manager","PDI_Streaming_service","PDIUSB","USB_driver","PDI_USBSTORAGE"};
        require(moduleCount<modules.size() && rebooted && dvdMode);
        unsigned slot=0;
        while(slot<modules.size() && std::string("cdrom0:\\IRX\\")+names[slot]+";1"!=path)++slot;
        if(slot==modules.size())return 0;
        auto name=names[slot];
        require(std::string("cdrom0:\\IRX\\")+name+";1"==path);
        PalFile file(name,std::ios::binary);
        uint32_t h[29];
        require(bool(file.read(reinterpret_cast<char*>(h),sizeof h)));
        require(h[0]==0x464c457f && h[4]==0x8ff80 && h[7]==52 && h[13]==0x70000080 && h[21]==1);
        require(h[25]<=h[26] && h[26]<=0x200000 && h[6]<h[25]);
        file.seekg(uint64_t(h[14])+26);
        char id[24]{};
        require(bool(file.read(id,23)) && !strcmp(id,ids[slot]));
        auto& mem=modules[slot];
        mem.resize(h[26]);file.seekg(h[22]);
        require(bool(file.read(reinterpret_cast<char*>(mem.data()),h[25])));
        if(slot==10){
            uint32_t bind[2];require(mem.size()>=0x12c4);
            memcpy(bind,mem.data()+0x12bc,8);
            require(bind[0]==0x3c055043 && bind[1]==0x34a54456);
        }
        if(slot==7){
            uint32_t bind[2];require(mem.size()>=0x1df4);
            memcpy(bind,mem.data()+0x1dec,8);
            require(bind[0]==0x3c058000 && bind[1]==0x34a51300);
        }
        if(slot==4){
            for(unsigned i=0;i+8<=h[25];i+=4){
                uint32_t pair[2];memcpy(pair,mem.data()+i,8);
                if(pair[0]==0x3c058000 && (pair[1]&~1u)==0x34a50100)padServices|=1u<<(pair[1]&1);
            }
            require(padServices==3);
        }
        return ++moduleCount;
    }
    std::ifstream iso;
    uint64_t extent=0;
    uint32_t fileBytes=0,cursor=0,opens=0;
    bool fileOpen=false;
    uint64_t volumeStart=0,volumeEnd=0,volumeReadBytes=0;
    unsigned volumeReads=0,cdReads=0;
    uint32_t rootSector=0,pvdSum=0;

    uint64_t cdBytes=0;
    void readSectors(Machine& s,uint32_t sector,uint32_t size,uint32_t dst){
        if(!iso.is_open()){
            iso.open(discPath(),std::ios::binary);
        }
        if(dst>=0x20000000 && dst<0x22000000)dst-=0x20000000;
        const uint64_t pos=uint64_t(sector)*2048;
        require(dvdMode && size && size<=s.ram.size() && dst<=s.ram.size()-size);
        iso.seekg(0,std::ios::end);
        require(iso.good() && iso.tellg()>=std::streamoff(pos+size));
        iso.seekg(pos);
        require(bool(iso.read(reinterpret_cast<char*>(s.ram.data()+dst),size)));
        if(!cdReads)require(sector==16 && size==2048 && !memcmp(s.ram.data()+dst,"\1CD001\1",7));
        if(sector==16 && size>=2048){
            memcpy(&rootSector,s.ram.data()+dst+158,4);
            pvdSum=0;
            for(unsigned i=0;i<2048;i++)pvdSum+=(i+1)*s.ram[dst+i];
        }else if(sector==rootSector && size>=2048){
            for(unsigned off=0;off<2048 && s.ram[dst+off];){
                auto entry=s.ram.data()+dst+off;
                require(*entry>=34 && off+*entry<=2048 && 33+entry[32]<=*entry);
                if(entry[32]==8 && !memcmp(entry+33,"TT.VOL;1",8)){
                    uint32_t start,length;
                    memcpy(&start,entry+2,4);memcpy(&length,entry+10,4);
                    volumeStart=uint64_t(start)*2048;volumeEnd=volumeStart+length;
                }
                off+=*entry;
            }
        }
        if(volumeStart && pos>=volumeStart && pos+size<=volumeEnd){
            ++volumeReads;volumeReadBytes+=size;
        }
        if(++cdReads<=20)std::cerr<<"CORE disc sector "<<sector<<" size "<<size<<" dst "<<std::hex<<dst<<std::dec<<"\n";
        cdBytes+=size;
    }
    void openCore(){
        require(!fileOpen && dvdMode && cardInitialized);
        if(!iso.is_open()){
            iso.open(discPath(),std::ios::binary);
        }
        auto word=[](const uint8_t* p){uint32_t x;memcpy(&x,p,4);return x;};
        std::array<uint8_t,2048> block{};
        auto readBlock=[&](uint64_t sector){
            iso.seekg(sector*2048);
            require(bool(iso.read((char*)block.data(),2048)));
        };
        readBlock(16);
        require(!memcmp(block.data(),"\1CD001\1",7) && block[156]>=34);
        auto root=word(&block[158]),length=word(&block[166]),sectors=word(&block[80]);
        require(length && length<=1048576 && uint64_t(root)*2048+length<=uint64_t(sectors)*2048);
        for(unsigned i=0;i<length;i+=2048){
            readBlock(root+i/2048);
            for(unsigned pos=0;pos<2048 && block[pos];pos+=block[pos]){
                auto e=block.data()+pos;
                require(*e>=34 && pos+*e<=2048 && i+pos+*e<=length && e[32]+33<=*e);
                if(e[32]!=9 || memcmp(e+33,"CORE.TT;1",9))continue;
                extent=uint64_t(word(e+2))*2048;fileBytes=word(e+10);
                require(!(e[25]&0x82) && fileBytes==1855359 && extent+fileBytes<=uint64_t(sectors)*2048);
                fileOpen=true;cursor=0;++opens;return;
            }
        }
        throw std::runtime_error("CORE.TT missing in PAL root");
    }
    static std::filesystem::path discPath(){
        if(auto selected=_wgetenv(L"TT_DISC"); selected && *selected)return selected;
        std::string path;std::ifstream cfg("disc-path.txt");
        std::getline(cfg,path);
        return std::filesystem::path(std::u8string(path.begin(),path.end()));
    }
    bool discReadable(){
        std::ifstream disc(discPath(),std::ios::binary);
        char pvd[2048];
        disc.seekg(32768);
        if(!disc.read(pvd,sizeof pvd) || memcmp(pvd,"\1CD001\1",7) || memcmp(pvd+40,"TOURISTTROPHY",13))return false;
        uint32_t sectors;memcpy(&sectors,pvd+80,4);
        disc.seekg(0,std::ios::end);
        return sectors && disc.tellg()>=std::streamoff(sectors)*2048;
    }
    uint16_t cdVersion=0,fsVersion=0;
    uint32_t loadfileReply=0;
    void startReceiver(){
        PalFile img("IOPRP300.IMG",std::ios::binary);
        uint64_t off=0;
        unsigned seen=0;
        for(unsigned i=0;i<64;i++){
            char name[11]{};uint32_t size;
            img.seekg(i*16);
            require(bool(img.read(name,10)));
            if(!name[0])break;
            img.seekg(i*16+12);
            require(bool(img.read(reinterpret_cast<char*>(&size),4)));
            if(!strcmp(name,"SIFCMD") || !strcmp(name,"SIFMAN")){
                char header[20];img.seekg(off);
                require(size>=20 && bool(img.read(header,20)) && !memcmp(header,"\x7f" "ELF",4) && header[4]==1 && header[5]==1 && header[18]==8);
                seen|=!strcmp(name,"SIFCMD")?1:2;
            }
            if(!strcmp(name,"LOADFILE")){
                auto word=[&](unsigned pos){
                    uint32_t value;
                    require(pos+4<=size);
                    img.seekg(off+pos);require(bool(img.read(reinterpret_cast<char*>(&value),4)));
                    return value;
                };
                require(word(0x58)==0xa0 && word(0x1ac)==0x3c058000 && word(0x1b0)==0x34a50006);
                require(word(0x650)==0x240200ff && word(0x660)==0x8c631c9c && word(0x66c)==0xac430000);
                loadfileReply=word(0xa0+0x1c9c);
            }
            if(!strcmp(name,"CDVDFSV") || !strcmp(name,"CDVDMAN")){
                uint32_t meta;
                img.seekg(off+0x38);require(bool(img.read(reinterpret_cast<char*>(&meta),4)));
                require(uint64_t(meta)+26<=size);
                img.seekg(off+meta+24);
                auto& version=!strcmp(name,"CDVDFSV")?fsVersion:cdVersion;
                require(bool(img.read(reinterpret_cast<char*>(&version),2)) && version);
            }
            if(!strcmp(name,"CDVDFSV")){
                require(size>=8 && size<=0x100000);
                std::vector<uint32_t> code(size/4);img.seekg(off);
                require(bool(img.read(reinterpret_cast<char*>(code.data()),code.size()*4)));
                for(size_t j=1;j<code.size();j++)
                    if(code[j-1]==0x3c058000){
                        if(code[j]==0x34a50592)discService=true;
                        if(code[j]==0x34a50593)secondService=true;
                        if(code[j]==0x34a5059c)readyService=true;
                    }
            }
            off+=(uint64_t(size)+15)&~15ull;
        }
        require(seen==3);
        ready=true;
    }
    bool scheduled=false,mainPaused=false,padDetected=false;
    unsigned flipLimit=0;
    uint64_t videoProgress=0;
    bool loadedSave=false;
    void dispatch(Machine& s,unsigned id){
        (current==1?mainContext:noticeContext)=s;
        static_cast<State&>(s)=id==1?mainContext:noticeContext;
        current=id;
    }
    void preparePalExec(Machine& s){
        const auto& r=s.lo;
        // Only the known CORE entry and the two-argument PAL handoff are supported.
        require(!child && r[4]==0x100008 && !r[5] && r[6]==2 && s.wired==31);
        const auto args=uint32_t(r[7])&0x1fffffffu;
        require(args && !(args&3) && args<0x100000-8);
        for(unsigned i=0;i<2;++i)require((s.read(args+4*i,4)&0x1fffffff)<0x100000);
        child=std::make_unique<Session>();
#ifdef CORE_PASS
        child->localStep.start();
#ifndef TT_DESKTOP
        if(auto pause=std::getenv("TT_PAUSE_FIELD");pause && std::getenv("TT_FIELD_PREFIX"))
            child->pauseField=std::strtoul(pause,nullptr,10);
#endif
#endif
        child->argv=args;
        child->initialReads=s.timerReads;
        child->initialSprites=s.bus.sprites;
        child->initialImages=s.bus.images;
        child->initialFlips=s.bus.flips;
        if(!interactivePal)child->flipLimit=padSequence?1000:420;
        if(padSequence && !interactivePal){
            if(auto limit=std::getenv("TT_TEST_FLIPS")){
                auto n=std::strtoul(limit,nullptr,10);
                require(n>=420 && n<=100000);
                child->flipLimit=unsigned(n);
            }
        }
        child->initialPackets=s.bus.packets;
        for(unsigned ch=0;ch<2;ch++)child->initialUpload[ch]=s.bus.uploaded[ch];
        // ExecPS2 replaces the EE program while the IOP remains active.
        child->fsVersion=fsVersion;child->cdVersion=cdVersion;
        child->secondService=secondService;child->readyService=readyService;
        child->discService=discService;child->ready=ready;child->rpc=rpc;child->shared=shared;
        child->eeBuffer=eeBuffer;child->rebooted=rebooted;
        child->dvdMode=dvdMode;child->modules=modules;child->moduleCount=moduleCount;
        State entry{};
        entry.pc=r[4];entry.lo[28]=r[5];
        static_cast<State&>(s)=entry;
    }
    // Validate the entire EE command source before changing the IOP mailbox.
    // Payload descriptors precede the command and have their own RPC checks.
    struct SifCommand { uint32_t src,len,cmd; };
    SifCommand receiveCommand(Machine& s,uint32_t descriptor){
        const uint32_t raw=s.read(descriptor,4);
        const uint32_t src=raw>=0x20000000 && raw<0x22000000?raw-0x20000000:raw;
        const uint32_t dest=s.read(descriptor+4,4),len=s.read(descriptor+8,4);
        require(dest==mailbox && s.commandBuffer==dest &&
                (len==20 || len==16 || len==64 || len==104) &&
                s.read(descriptor+12,4)==0x44 && src<=s.ram.size()-len);
        uint32_t cmd;
        memcpy(&cmd,s.ram.data()+src+8,4);
        if(cmd==0x80000009 || cmd==0x8000000a)require(len==64);
        memcpy(inbox.data(),s.ram.data()+src,len);
        return {src,len,cmd};
    }
#ifdef CORE_PASS
    [[clang::noinline]] void observeEntry(Machine& s){
        if(argv && (s.pc==0x1f2030 || s.pc==0x1f18a0 || s.pc==0x1f1fc4 || s.pc==0x1f1fb8)
           && std::getenv("TT_TRACE_LICENSE")){
            auto a=uint32_t(s.lo[5]);
            std::cerr<<"License "<<std::hex<<s.pc<<" dst "<<s.lo[4]<<" src "<<a<<" ra "<<s.lo[31];
            if(!(a&3) && a<=s.ram.size()-32)for(int j=0;j<8;++j)std::cerr<<" "<<s.read(a+4*j,4);
            std::cerr<<std::dec<<"\n";
        }
        if(argv && s.pc==0x43a0d8 && (s.lo[17]==1 || !(s.lo[17]&255)) && s.lo[29]<=s.ram.size()-20)
            std::cerr<<"ADC record "<<s.lo[17]<<"/"<<s.read(s.lo[29]+16,4)
                     <<" source "<<std::hex<<s.lo[21]<<std::dec<<" step "<<steps<<"\n";
        if(argv && s.pc==0x501f48 && s.lo[5]==0x42535550){
            require(s.lo[6]==0x475138 && s.lo[7]==0x777c00);
            usbServer=s.lo[4];
        }
        if(argv && s.pc==0x42b1c0 && s.lo[7]<s.ram.size()-128){
            auto path=reinterpret_cast<const char*>(s.ram.data()+s.lo[7]);
            if(*path && memchr(path,0,128))std::cerr<<"CORE lookup "<<path<<"\n";
        }
        if(s.pc==0x4ecbb0){
            auto frame=s.lo[29];
            require(s.lo[31]==s.pc && frame<=s.ram.size()-80 && s.lo[2]==frame);
            for(unsigned i=0;i<80;i++)require(!s.ram[frame+i]);
            require(dates==2 && !s.read(0x596520,8) && enabled && s.mode==0x382 && s.compare==65535 && installed==18 && semas==3);
            checkedFrame=true;
        }
        if(s.pc==0x477f80 && constructors==308){
            auto record=s.lo[4];
            require(record<=s.ram.size()-40);
            std::cerr<<"CORE callbacks "<<std::hex<<s.read(record,4)<<" "<<s.read(record+8,4)<<" "<<s.read(record+16,4)<<std::dec<<std::endl;
        }
        if(s.pc==0x50c82c){
            require(constructors==308);
        require(s.read(0x779cc0,4)==0x7aa800 && s.read(0x779cc4,4)==heapEnd);
        require(s.timerReads==initialReads+1 && flushes==5 && copies==3);
        require(!std::memcmp(&s.ram[0x76000],&s.ram[0x5a72d8],0x740));
        require(s.read(0x5a6af0,4)==Session::table);
        require(s.read(0x5a6b08,4)==1 && s.read(0x5a6b0c,4)==2);
        require(heapStart==0x7aa7fc && s.lo[28]==0x627370);

        }
        if(s.pc==0x50c824){
            require(constructors<308 && s.lo[16]==307-constructors);
            ++constructors;
        }
    }
#endif
    // Nested callers own PC stop conditions. Only run() may chain, and only
    // through ordinary indexed blocks before its next video boundary.
    bool advance(Machine& s,const unsigned* boundary=nullptr) try {
    nextBlock:

        s.routeBreak=palCommonVector[9]!=0;
        ++steps;
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
        // Local same-build checkpoint, only at the return from the licence
        // resource read. Preserve the unmodified buffers for regression tests.
        if(argv && s.pc==0x1081bc && s.bus.flips){
            if(auto path=std::getenv("TT_LESSON_SNAPSHOT")){
                static_assert(std::is_trivially_copyable_v<State>);
                std::ofstream out(path,std::ios::binary);
                out.exceptions(std::ios::badbit|std::ios::failbit);
                out.write("TTN1",4);
                out.write(reinterpret_cast<const char*>(&argv),sizeof argv);
                out.write(reinterpret_cast<const char*>(static_cast<State*>(&s)),sizeof(State));
                out.write(reinterpret_cast<const char*>(s.scratch),sizeof s.scratch);
                out.write(reinterpret_cast<const char*>(s.ram.data()),s.ram.size());
            }
        }
#endif
        if(argv)history[steps%history.size()]=s.pc;
        if(steps==nextSample) [[unlikely]] samplePc(s.pc);
#ifdef CORE_PASS
        // Sample only guest RAM at entry to the relevant compiled blocks.
        // Keep observations separate from JALR edges: a pointer is not a call.
        if(s.traceTransfers && argv){
            auto report=[&](unsigned site,unsigned address,unsigned value){
                std::fprintf(stderr,"PAL guard %08x %08x %08x %08x\n",
                    site,unsigned(s.pc),address,value);
            };
            auto sample=[&](unsigned site,unsigned addr){
                if(!(addr&3) && addr<=s.ram.size()-4){
                    uint32_t v;
                    std::memcpy(&v,s.ram.data()+addr,4);
                    report(site,addr,v);
                }
            };
            switch(s.pc){
            case 0x2cbef8:report(0x2cbf60,0,unsigned(s.lo[5]));break;
            case 0x32ca98:sample(0x32cac4,unsigned(s.lo[16]));break;
            case 0x33c364:sample(0x33c390,unsigned(s.lo[17]));break;
            case 0x337a8c:report(0x337b10,unsigned(s.lo[29])+0x60,unsigned(s.lo[2])+8);break;
            case 0x48911c:
                for(unsigned i=0;i<7;++i)sample(0x489138,unsigned(s.lo[16])+84+12*i);
                break;
            case 0x50d350:sample(0x50d368,unsigned(s.lo[16])+12);break;
            case 0x511788:sample(0x5117d8,0x5a81b8);break;
            case 0x53ef08:sample(0x53ef68,0x57c60c);break;
            }
        }
        if(s.traceTransfers && argv && s.pc==0x42d250){
            const auto receiver=uint32_t(s.lo[4]);
            if(receiver<=s.ram.size()-0x34 && !(receiver&3)){
                const auto tableAddr=uint32_t(s.read(receiver+0x30,4));
                std::fprintf(stderr,"PAL stream %08x %08x %08x\n",
                             uint32_t(s.lo[31])-8,receiver,tableAddr);
            }
        }
        if(traceField && s.bus.flips+1==traceField){
            static std::ofstream trace("ee-field-local.bin",std::ios::binary);
            uint32_t row[64];
            row[0]=s.pc;
            for(unsigned i=1;i<32;++i)row[i]=uint32_t(s.lo[i]);
            std::memcpy(row+32,s.fp,sizeof(s.fp));
            trace.write(reinterpret_cast<const char*>(row),sizeof(row));
        }
#endif
        // 10M in bounded teardown (28def8), 20M during the 38th read
        // of jp_menu.kf (47c8e8). Allow extra work only as PDISTR advances.
        // boot.adc is still decoding distinct methods at 35M (139 observed).
        // ttmode.adc is still decoding at 85M between two fields.
        // This host watchdog never advances the guest clock.
        // A resumed licence can load TT mode directly before the usual menu reads.
        // Use the existing maximum once the card has supplied a full save.
        // All budgets are at least 10M. Avoid touching the card and stream
        // state in ordinary fields, retaining the exact threshold for loads.
        if(steps>=10000000ull+videoProgress) [[unlikely]] {
            const auto limit=argv ? 40000000ull+(loadedSave?12ull:std::min<uint64_t>(streamed/524288,12))*20000000ull
                                  : 10000000ull;
            if(steps>=limit+videoProgress)throw std::runtime_error("transition budget");
        }
        #ifdef CORE_PASS
        // A pending source is necessary but not sufficient. The slow path
        // checks enables and acknowledges all sources in the original order.
        if(argv && !idleIRQ && ((s.dmaStat&((s.dmaStat>>16))&14u) ||
           (gsHandler && s.bus.finishPending) || s.bus.vif1IRQ)){
            if(!deliverPending(s))return false;
        }
        // A single lookup for rare observation points on every EE transition.
        // Match the full PC. Reject hash collisions when adding new entries.
        struct Watch {unsigned pc;bool event;};
        static constexpr auto watch=[]{
            std::array<Watch,128> result{};
            auto add=[&](unsigned pc,bool event){
                auto& slot=result[(pc>>2)&127];
                if(slot.pc)throw "EE observation collision";
                slot={pc,event};
            };
            for(unsigned pc:{0x1f2030,0x1f18a0,0x1f1fc4,0x1f1fb8,0x43a0d8,0x501f48,
                             0x42b1c0,0x4ecbb0,0x477f80,0x50c82c,0x50c824})add(pc,false);
#ifdef TT_DESKTOP
            for(unsigned pc:{0x2fa450,0x302860,0x302898,0x2fdee0,0x2639e0,0x304410,
                             0x3044c0,0x111614})add(pc,true);
#endif
            return result;
        }();
        const auto& point=watch[(s.pc>>2)&127];
        if(point.pc==s.pc && s.pc) [[unlikely]] {
#ifdef TT_DESKTOP
            if(point.event){if(argv)palLog::event(s.pc,unsigned(s.lo[5]));}
            else
#endif
            observeEntry(s);
        }
        extern bool executeExtra(Machine&),executeLive(Machine&),executeMenu(Machine&),executeRace(Machine&);
#ifndef TT_DESKTOP
        // Test-only canTryLastLicense. Use the actual PAL predicate and
        // restore the single grade byte before any further guest dispatch.
        if(argv && padSequence && s.pc==0x2fa620 && s.lo[31]==0x2fac2c &&
           s.lo[17]==9 && s.lo[5]==11 && std::getenv("TT_DEBUG_EXAM")){
            const auto directory=_wgetenv(L"TT_TEST_CARD_DIR");
            require(directory && std::filesystem::path(directory).filename().wstring().starts_with(L"debug-exam-"));
            const unsigned addr=unsigned(s.lo[4]),base=unsigned(s.lo[21]);
            require(base && base<=s.ram.size()-0xc08 && addr>base && addr<=base+0xc00 &&
                    (addr-base)%4==0 && s.lo[16]>=2 && s.lo[16]<=10);
            auto& grade=s.ram[addr];
            const auto saved=grade;
            std::cerr<<"DEBUG exam flip "<<s.bus.flips<<" lesson "<<s.lo[16]-1
                     <<" original "<<unsigned(saved)<<" record "<<(addr-base)/4-1<<"\n";
            if((grade>>4)>11)grade=0xb1;
            try{require(executeRace(s));}
            catch(...){grade=saved;throw;}
            grade=saved;
            return true;
        }
#endif
        if(argv && indexedDispatch){
            extern void (*palDispatch[])(Machine&);
            const auto offset=s.pc-0x100000u;
            if(offset<0x480000 && !(offset&3)){
                if(auto fn=palDispatch[offset/4]){
                    fn(s);
                    if(boundary && s.bus.flips==*boundary)goto nextBlock;
                    return true;
                }
            }
            if(executeRace(s)){if(profileDispatch)++raceHits;return true;}
        }else if(executeCore(s) || (argv && (executePaths(s) || executeExtra(s) || executeLive(s) || executeMenu(s) || executeRace(s))))return true;
#endif

        return serviceBlock(s);
    }
    catch(const Machine::BreakDelivery&){
        // EUR 80000180 indexes the common table with Cause.ExcCode.
        // k0 receives the vector, t9 is saved and restored by the veneer.
        require(palCommonVector[9] && (s.cause&0x7c)==36 && (s.status&2));
        s.pc=palCommonVector[9];
        s.lo[26]=sx(s.pc);
        return true;
    }
#ifdef CORE_PASS
    [[clang::noinline]] bool deliverPending(Machine& s){
        // GIF source-chain tag interrupts synchronize the two paths. Let
        // the EE handler acknowledge its semaphore and resume a stalled VIF1.
        if(argv && !idleIRQ && (s.dmaStat&0x80008)==0x80008 && dmaHandlers[3]){
            const State suspended=s;
            idleIRQ=true;
            // A chained IDEC transfer can complete during the handler.
            do {
            const auto sent=s.ipuSent;
            static_cast<State&>(s)=suspended;
            s.pc=dmaHandlers[3];s.lo[31]=0;s.lo[4]=3;s.lo[5]=ipuDmaArg;
            while(s.pc && advance(s)){}
            if(s.pc)return false;
            require(!(s.dmaStat&8) || s.ipuSent>sent);
            } while((s.dmaStat&0x80008)==0x80008);
            // CSC completed synchronously. CORE waits for both output DMA
            // and the IPU completion notification before releasing the frame.
            if((intcMask&256) && ipuHandler && !(s.ipuCtrl&0x80000000)){
                static_cast<State&>(s)=suspended;
                s.pc=ipuHandler;s.lo[31]=0;s.lo[4]=8;s.lo[5]=ipuArg;
                while(s.pc && advance(s)){}
                if(s.pc)return false;
            }
            idleIRQ=false;
            static_cast<State&>(s)=suspended;
        }
        if(argv && !idleIRQ && gsHandler && (intcMask&1) && s.bus.finishPending && !(s.video.mask&0x200)){
            const State suspended=s;
            if(!interactivePal)std::cerr<<"GS FINISH handler "<<std::hex<<gsHandler<<" sync "<<unsigned(s.scratch[0x2065])<<std::dec<<"\n";
            idleIRQ=true;
            s.pc=gsHandler;s.lo[31]=0;s.lo[4]=0;
            while(s.pc && advance(s)){}
            if(s.pc)return false;
            idleIRQ=false;
            static_cast<State&>(s)=suspended;
        }
        if(argv && !idleIRQ && (s.dmaStat&0x20002)==0x20002 && dmaHandlers[1] &&
           ((s.channel[1][0]&0x184)==0x84 ||
            (s.busDir && s.vifDirection && !(s.channel[1][0]&0x10d))) && !s.bus.vif1IRQ){
            const State suspended=s;
            s.dmaStat&=~2u;
            if(!interactivePal)std::cerr<<"VIF1 DMA IRQ "<<std::hex<<s.channel[1][0]<<" at "<<s.channel[1][3]<<" handler "<<dmaHandlers[1]<<std::dec<<"\n";
            idleIRQ=true;
            s.pc=dmaHandlers[1];s.lo[31]=0;s.lo[4]=1;
            while(s.pc && advance(s)){}
            if(s.pc)return false;
            idleIRQ=false;
            static_cast<State&>(s)=suspended;
        }
        if(argv && !idleIRQ && (s.dmaStat&0x40004)==0x40004 &&
           (s.channel[2][0]&0x84)==0x84 && dmaHandlers[2]){
            const State suspended=s;
            s.dmaStat&=~4u;
            if(!interactivePal)std::cerr<<"GIF DMA IRQ "<<std::hex<<s.channel[2][0]<<" at "<<s.channel[2][3]
                     <<" handler "<<dmaHandlers[2]<<std::dec<<"\n";
            idleIRQ=true;
            s.pc=dmaHandlers[2];s.lo[31]=0;s.lo[4]=2;
            while(s.pc && advance(s)){}
            if(s.pc)return false;
            idleIRQ=false;
            static_cast<State&>(s)=suspended;
        }
        if(argv && !idleIRQ && s.bus.vif1IRQ && deliveredVif1!=s.bus.vif1Serial){
            const State suspended=s;
            while(s.bus.vif1IRQ && deliveredVif1!=s.bus.vif1Serial){
                // FBRST may immediately expose another identical FLUSH instruction.
                deliveredVif1=s.bus.vif1Serial;
                auto code=s.bus.vif1IRQ;
                if(!interactivePal)std::cerr<<"VIF1 IRQ "<<std::hex<<code<<" handler "<<vif1Handler<<" GIF "<<s.channel[2][0]<<" D_STAT "<<s.dmaStat<<" sync "<<s.read(0x70002066,2)<<std::dec<<"\n";
                require(vif1Handler && (intcMask&32));
                idleIRQ=true;
                s.pc=vif1Handler;s.lo[31]=0;s.lo[4]=5;
                while(s.pc && advance(s)){}
                if(s.pc)return false;
                idleIRQ=false;
                static_cast<State&>(s)=suspended;
            }
        }
        return true;
    }
#endif
    // Keep service temporaries and exception cleanup off the indexed path.
    [[clang::noinline]] bool serviceBlock(Machine& s){
        if(executeBlock(s))return true;
        auto& r=s.lo;
        switch(s.pc){
#include "pal_tlb_cases.inc"
#include "pal_deci_cases.inc"
        case 0x4fe344: case 0x1021184: // Arm SIF0 reception. No completion until a packet arrives.
            require(current==1 && r[3]==120 && !s.sifArmed);
            startReceiver();s.sifArmed=true;break;
        case 0x4fe354: case 0x1021194:
            require(int32_t(r[3])==-120 && !s.sifArmed);
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
            ++sifRearms;
#endif
            s.sifArmed=true;break;
        case 0x4fe234: case 0x1021074:
            require(!dmaHandlers[5] && sent==(argv?5:4) && r[3]==107);
            s.sifArmed=false;resetStage=1;break;
        case 0x4fe374: case 0x10211b4:
            if(resetStage){
                if(r[4]==sx(0x80000000)){r[2]=s.commandBuffer;break;}
                require(r[4]==4 && resetStage==7 && sent==(argv?6:5) && ready);
                priorPackets+=sent;rebooted=true;resetStage=0;sent=0;shared=0;eeBuffer=0;
                modules={};moduleCount=padServices=0;
                r[2]=0x40000;break;
            }
            if(r[4]==sx(0x80000002)){r[2]=rpc;break;}
            require(r[3]==122 && s.sifArmed && dmaHandlers[5] && (s.dmaStat&(1u<<21)));
            if(r[4]==sx(0x80000000)){r[2]=s.commandBuffer;break;}
            if(r[4]==4 && ready){r[2]=0x20000;break;}
            if(r[4]==2 && ready){r[2]=mailbox;break;}
            return false;
        case 0x4fe364: case 0x10211a4:
            require(r[3]==121 && ready);
            if(resetStage){
                constexpr uint32_t flags[]={0,0x40000,0,0x10000,0x20000};
                if(resetStage<=4){require(r[4]==4 && r[5]==flags[resetStage]);}
                else if(resetStage==5){require(r[4]==sx(0x80000002) && !r[5]);rpc=false;}
                else {require(resetStage==6 && r[4]==sx(0x80000000) && !r[5]);s.commandBuffer=0;}
                ++resetStage;r[2]=0;break;
            }
            if(r[4]==sx(0x80000000)){r[2]=s.commandBuffer;s.commandBuffer=r[5];}
            else if(r[4]==sx(0x80000002)){require(r[5]==1 && s.read(argv?0x790200:0x104f240,4)==1);rpc=true;r[2]=0;}
            else {require(r[4]==sx(0x80000001));r[2]=shared;shared=r[5];}
            break;
        case 0x4fe334: case 0x4fe324: case 0x1021164:{
            // 501024 selects the IRQ-safe entry for the same DMA descriptors.
            if(s.pc==0x4fe334)require(idleIRQ && int32_t(r[3])==-119);
            else require(r[3]==119);
            require(ready && (r[5]==1 || r[5]==2));
            unsigned arg=0;
            if(r[5]==2){

                if(argv && sent>=7){require(!s.read(r[4]+12,4));if(sent<512)std::cerr<<"CORE payload "<<s.read(r[4]+8,4)<<" addr "<<std::hex<<s.read(r[4],4)<<" dst "<<s.read(r[4]+4,4)<<std::dec<<"\n";}
                else require(s.read(r[4]+8,4)==(sent==14?48:((sent>=10 && sent<=12) || (sent>=16 && sent<=18))?128:4) && !s.read(r[4]+12,4));
                arg=s.read(s.read(r[4],4),4);
            }
            auto descriptor=r[4]+16*(r[5]-1);
            auto [src,len,cmd]=receiveCommand(s,descriptor);
            if(argv){
                if(sent<512 || (s.bus.flips>=850 && cmd==0x80000009))std::cerr<<"CORE SIF "<<sent<<" cmd "<<std::hex<<cmd<<" arg "<<(len>=36?s.read(src+32,4):0)<<" handler "<<dmaHandlers[5]<<std::dec<<std::endl;
                if(cmd==0x80000009 && coreService(s.read(src+32,4))==~0u)return false;
                if(cmd==0x8000000a && s.read(src+52,4)==serverToken+0x400 && !s.read(src+32,4)){
                    auto data=s.read(r[4],4);
                    require(r[5]==2 && s.read(r[4]+8,4)==512 && data<=s.ram.size()-512 && memchr(&s.ram[data+8],0,252));
                    std::cerr<<"CORE LOADFILE "<<reinterpret_cast<const char*>(&s.ram[data+8])<<" args "<<s.read(data,4)<<"\n";
                }
                if((sent<512 || (s.bus.flips>=850 && s.read(src+52,4)!=serverToken+24*128)) && cmd==0x8000000a && s.read(src+52,4)>=serverToken+14*128){
#ifdef TT_DESKTOP
                    static const bool detailRpc=std::getenv("TT_TRACE_RPC")!=nullptr;
                    if(detailRpc || sent<512){
#endif
                    std::cerr<<"Module RPC "<<(s.read(src+52,4)-serverToken)/128<<" op "<<std::hex<<s.read(src+32,4)<<" out "<<s.read(src+40,4)<<" bytes "<<s.read(src+44,4)<<" args ";
                    if(r[5]==2)for(unsigned i=0;i<std::min(64u,unsigned(s.read(r[4]+8,4)));i+=4)std::cerr<<s.read(s.read(r[4],4)+i,4)<<" ";
                    std::cerr<<std::dec<<"\n";
#ifdef TT_DESKTOP
                    }
#endif
                }
                if(cmd==0x8000000a && s.read(src+52,4)!=serverToken &&
                   !(s.read(src+52,4)==serverToken+11*128 && s.read(src+32,4)==0) &&
                   !(s.read(src+52,4)==serverToken+12*128 && s.read(src+32,4)==1) &&
                   !(s.read(src+52,4)==serverToken+23*128 && (s.read(src+32,4)==3 || s.read(src+32,4)==4)) &&
                   !(s.read(src+52,4)==serverToken+22*128 && (s.read(src+32,4)==1 || s.read(src+32,4)==2)) &&
                   !(s.read(src+52,4)==serverToken+24*128 && (s.read(src+32,4)==4 || s.read(src+32,4)==5)) &&
                   !(s.read(src+52,4)==serverToken+16*128 && s.read(src+32,4)>=2 && s.read(src+32,4)<=5) &&
                   !(s.read(src+52,4)==serverToken+18*128 && s.read(src+32,4)>=1 && s.read(src+32,4)<=9) &&
                   !(s.read(src+52,4)==serverToken+21*128 && s.read(src+32,4)<=1) &&
                   !((s.read(src+52,4)==serverToken+26*128 || s.read(src+52,4)==serverToken+27*128) && !s.read(src+32,4)) &&
                   !(s.read(src+52,4)==serverToken+19*128 && (s.read(src+32,4)<=2 || s.read(src+32,4)==4 || s.read(src+32,4)==5)) &&
                   !(s.read(src+52,4)==serverToken+15*128 && s.read(src+32,4)<=1) &&
                   !(s.read(src+52,4)==serverToken+14*128 && s.read(src+32,4)<=3) &&
                   s.read(src+52,4)!=serverToken+13*128 && // MCSERV checks mount after decoding the size.
                   !(s.read(src+52,4)==serverToken+9*128 && (s.read(src+32,4)==0x80001363 || s.read(src+32,4)==0x80001304 || s.read(src+32,4)==0x80001301 || s.read(src+32,4)==0x80001303 || s.read(src+32,4)==0x8000131a)) &&
                   !(s.read(src+52,4)==serverToken+0x400 && (s.read(src+32,4)==255 || !s.read(src+32,4))) &&
                   !(s.read(src+52,4)==serverToken+0x100 && s.read(src+32,4)==34)){
                    std::cerr<<"Unsupported SIF RPC server offset "<<std::hex<<(s.read(src+52,4)-serverToken)
                             <<" function "<<s.read(src+32,4)<<" send "<<s.read(src+36,4)
                             <<" receive "<<s.read(src+44,4)<<std::dec<<" flip "<<s.bus.flips<<std::endl;
                    throw std::runtime_error("Unhandled SIF RPC");
                }
            }
            if(cmd==0x80000000 && argv){
                require(!sent && ready && rpc && len==20 && inbox[0]==20 && r[5]==1);
                unsigned next=s.read(src+16,4);
                require(next && !(next&63) && next<=s.ram.size()-128);
                eeBuffer=next;r[2]=++sent;break;
            }
            if(resetStage==2){
                constexpr char image[]="rom0:UDNL cdrom0:\\IOPRP300.IMG;1";
                require(len==104 && cmd==0x80000003 && inbox[0]==len && s.read(src+16,4)==sizeof(image)-1 && !memcmp(inbox.data()+24,image,sizeof(image)-1));
                ready=false;startReceiver();++resetStage;r[2]=++sent;break;
            }
            require(inbox[0]==len && (cmd==0x80000002 || cmd==0x80000009 || cmd==0x8000000a));
            if(!sent){
                require(len==20 && !inbox[12]);
                memcpy(&eeBuffer,inbox.data()+16,4);
                require((eeBuffer|0x20000000u)==s.read(shared,4) && eeBuffer<=s.ram.size()-128);
            }else{
                require(s.sifArmed);
                // HLE RPC init response: SIF_CMD_SET_SREG(0,1) delivered via guest DMA interrupt.
                uint32_t reply[16]={24,0,0x80000001,0,0,1};
                if(cmd==0x8000000a){
                    if(argv && s.read(src+52,4)==serverToken+24*128 && s.read(src+32,4)==4){
                        // PDISPU2 0x1188 -> 0x10d0: two 52-byte status records,
                        // each with ENDX and 24 ENVX. Track selector sample ends
                        // on the PAL clock independently of Windows playback.
                        auto& spu=modules[11];
                        auto data=s.read(r[4],4),out=s.read(src+40,4);
                        require(coreService(0x53505550)==24 && r[5]==2 && spu.size()>=0x36f0);
                        require(s.read(r[4]+4,4)==requestBuffer+24*2048 && s.read(r[4]+8,4)==960);
                        require(data<=s.ram.size()-960 && out && out<=s.ram.size()-128 && s.read(src+44,4)==128);
                        memcpy(lastSpu2Frame.data(),s.ram.data()+data,lastSpu2Frame.size());
                        {
                            for(unsigned v=0;v<24;++v)if(selectorRemaining[v]){
                                if(selectorRemaining[v]<=1920){
                                    selectorRemaining[v]=0;selectorEnd|=1u<<v;
                                }else selectorRemaining[v]-=1920;
                            }
                            auto keys=s.read(data+4,4);
                            static const bool testTrack=std::getenv("TT_TEST_TRACK_OUTPUT")!=nullptr;
                            const bool audio=presentFrame || testTrack;
                            if(audio)hostSpu.apply(lastSpu2Frame,[&](unsigned id,const auto& c,bool restart){
                                auto& t=selectorAudio::tracks[id];
                                if(restart || !c.active)t.stop();
                                if(!c.active)return;
                                const auto* sample=(c.playing&15)?nullptr:soundRam.read(c.playing);
                                selectorAudio::track(id,sample,soundRam.available(c.playing),c.pitch,c.left,c.right);
                                static const bool trace=std::getenv("TT_TRACE_SPU_KEYS")!=nullptr;
                                if(trace && restart)std::cerr<<"SPU KON "<<s.bus.flips<<" voice "<<id
                                    <<" address "<<std::hex<<c.playing<<std::dec<<" pitch "<<c.pitch
                                    <<" started "<<bool(t.sample)<<"\n";
                            });
                            // Guest ENDX timing is independent of host audio.
                            for(unsigned v=0;v<24;++v)if(keys&(1u<<v)){
                                auto record=data+8+16*v;
                                auto address=s.read(record+8,4);
                                static const bool traceKeys=std::getenv("TT_TRACE_SPU_KEYS")!=nullptr;
                                if(traceKeys)std::cerr<<"SPU key "<<s.bus.flips<<" voice "<<v<<" address "
                                    <<std::hex<<address<<std::dec<<" pitch "<<s.read(record+2,2)<<"\n";
                                if(address-0x1e0000u<soundRam.selectorLength){
                                    const auto* sample=soundRam.read(address);
                                    const size_t size=soundRam.selectorLength-(address-0x1e0000u);
                                    unsigned pitch=s.read(record+2,2);
                                    if(!pitch)continue;
                                    size_t end=0;
                                    while(end+16<=size){
                                        end+=16;
                                        if(sample[end-15]&1)break;
                                    }
                                    selectorRemaining[v]=unsigned((end/16*28*4096+pitch-1)/pitch);
                                    selectorEnd&=~(1u<<v);
                                }
                            }
                        }
                        memcpy(s.ram.data()+out,spu.data()+0x3670,128);
                        s.store(out,4,selectorEnd);
                        for(unsigned v=0;v<24;++v)if(selectorRemaining[v])s.store(out+4+2*v,2,0x7fff);
                    }else if(argv && s.read(src+52,4)==serverToken+24*128){
                        // PDISPU2 PUPS op 5: retain the DMA payload before the EE
                        // reuses the buffer. No receive buffer or audio mixer yet.
                        auto data=s.read(r[4],4);
                        if(coreService(0x53505550)!=24 || r[5]!=2 || s.read(src+32,4)!=5 ||
                           s.read(r[4]+4,4)!=requestBuffer+24*2048 || s.read(r[4]+8,4)!=960 ||
                           s.read(src+40,4) || s.read(src+44,4) || data>s.ram.size()-960)return false;
                        std::array<uint8_t,960> packet;
                        memcpy(packet.data(),s.ram.data()+data,packet.size());
                        // 0x30b4 dispatches the three setters at 0x1b90.
                        memcpy(modules[11].data()+0x35c0,packet.data(),12);
                        if(++spuPackets==1)std::cerr<<"PDISPU2 queued "<<packet.size()<<" bytes\n";
                    }else if(argv && s.read(src+52,4)==serverToken+23*128 && s.read(src+32,4)==4){
                        // PDISTR 16c8 -> 1230 releases the shared MPG1/2 stream.
                        require(movie && !s.read(src+44,4));
                        std::cerr<<"MPG2 close at "<<movie->cursor<<" bytes\n";
                        std::cerr<<"PSS audio frames "<<movieAudio.frames()<<" submitted "<<movieAudio.submitted()
                                 <<" dropped "<<movieAudio.dropped()<<" waiting "<<movieAudio.waiting()<<"\n";
                        movieAudio.reset();
                        movie.reset();movieClock={};
                    }else if(argv && s.read(src+52,4)==serverToken+23*128){
                        // PDISTR 163c calls PDISPU2 export 44 (237c) for the active track.
                        auto data=s.read(r[4],4);
                        require(r[5]==2 && !s.read(src+44,4) && s.read(r[4]+8,4)>=16);
                        // PDISTR 166c branches to unlock for a late clock update after close.
                        if(movie)movieClock={s.read(data,8),s.read(data+8,8),fieldsDelivered,true};
                    }else if(argv && s.read(src+52,4)==serverToken+22*128 && s.read(src+32,4)==2){
                        require(r[5]==2 && !s.read(src+44,4));
                        readMoviePackets(s,arg,s.read(s.read(r[4],4)+4,4));
                    }else if(argv && s.read(src+52,4)==serverToken+22*128){
                        // PDISTR 1344, MPG1 open. The disc variant takes sector
                        // units and allocates a streaming buffer in 4 KiB units.
                        auto data=s.read(r[4],4);
                        require(r[5]==2 && !s.read(src+44,4) && (arg==0x40 || arg==0x10) && !s.read(data+12,1) && !movie);
                        uint64_t start=s.read(data+4,4)*2048ull,length=s.read(data+8,4)*2048ull;
                        require(volumeStart && start>=volumeStart && length && length<=UINT32_MAX && start+length<=volumeEnd);
                        movie.emplace(DiscStream{start,uint32_t(length),std::vector<uint8_t>(std::min(length,arg*4096ull))});
                        iso.seekg(start);
                        require(bool(iso.read(reinterpret_cast<char*>(movie->buffer.data()),movie->buffer.size())));
                        require(movie->buffer.size()>=4 && !memcmp(movie->buffer.data(),"\x00\x00\x01\xba",4));
                        std::cerr<<"MPG1 opened "<<length<<" bytes\n";
                    }else if(argv && s.read(src+52,4)==serverToken+16*128 && s.read(src+32,4)!=3){
                        auto data=s.read(r[4],4);
                        require(r[5]==2 && s.read(r[4]+8,4)==128 && s.read(r[4]+4,4)==requestBuffer+16*2048);
                        require(!s.read(src+44,4) && arg>=0x30000 && !(arg&255));
                        if(s.read(src+32,4)==4 || s.read(src+32,4)==5)
                            transferStream(s,arg,s.read(data+4,4),s.read(data+8,4),s.read(src+32,4)==5);
                        else{
                            auto& stream=streams.at((arg-0x30000)>>8);
                            require(!stream.closed);stream.closed=true;stream.buffer.clear();
                        }
                    }else if(argv && s.read(src+52,4)==serverToken+16*128){
                        auto data=s.read(r[4],4),out=s.read(src+40,4);
                        require(r[5]==2 && s.read(r[4]+8,4)==128 && s.read(r[4]+4,4)==requestBuffer+16*2048);
                        require(s.read(src+44,4)==64 && out<=s.ram.size()-64 && data<=s.ram.size()-128);
                        if(s.read(data+20,1))return false;
                        uint32_t length=s.read(data+4,4),capacity=s.read(data+8,4);
                        uint64_t pos=uint64_t(arg)*2048;
                        require(volumeStart && pos>=volumeStart && length && pos+length<=volumeEnd);
                        require(capacity && capacity<=0x200000);
                        // Preserve the original handle sequence until the PDISTR pool fills.
                        // A close releases its slot, never recycle an active transfer.
                        auto slot=streams.size();
                        if(slot==256){
                            slot=0;
                            while(slot<streams.size() && !streams[slot].closed)++slot;
                            require(slot<streams.size());
                        }
                        DiscStream stream{pos,length,std::vector<uint8_t>(std::min(length,capacity))};
                        iso.seekg(pos);
                        require(bool(iso.read(reinterpret_cast<char*>(stream.buffer.data()),stream.buffer.size())));
                        auto handle=0x30000u+unsigned(slot)*0x100u;
                        std::cerr<<"PDISTR sector "<<arg<<" length "<<length<<" buffered "<<stream.buffer.size()<<"\n";
                        if(slot==streams.size())streams.push_back(std::move(stream));
                        else{
                            std::cerr<<"PDISTR reuse "<<slot<<" flip "<<s.bus.flips<<"\n";
                            if(slot<startupStreams.size() && !startupStreams[slot].closed){
                                const auto& file=streams[slot];
                                startupStreams[slot]={file.length,file.cursor,file.closed};
                            }
                            streams[slot]=std::move(stream);
                        }
                        auto& mod=modules[12];
                        require(mod.size()>=0x3920);
                        memcpy(mod.data()+0x38e0,&handle,4);
                        memcpy(s.ram.data()+out,mod.data()+0x38e0,64);
                    }else if(argv && s.read(src+52,4)==serverToken+18*128 && s.read(src+32,4)==8){
                        // PBGM 0xe7c clears six status words and returns the
                        // module buffer unchanged beyond them when inactive.
                        auto& stream=modules[12];
                        auto out=s.read(src+40,4);
                        require(r[5]==2 && s.read(r[4]+8,4)==128 && s.read(r[4]+4,4)==requestBuffer+18*2048);
                        require(s.read(src+44,4)==64 && out && out<=s.ram.size()-64 && stream.size()>=0x3d40);
                        if(stream[0x3ccd])return false;
                        memset(stream.data()+0x3d00,0,24);
                        memcpy(s.ram.data()+out,stream.data()+0x3d00,64);
                    }else if(argv && s.read(src+52,4)==serverToken+18*128){
                        require(r[5]==2 && s.read(r[4]+8,4)==128 && s.read(r[4]+4,4)==requestBuffer+18*2048 && !s.read(src+44,4));
                        auto& stream=modules[12];
                        // PDISTR PBGM jump table at 3608. Stop (e04) posts
                        // event 7 without overwriting the volume parameters.
                        constexpr unsigned events[]={0,3,7,6,1,2,4,5,0,0};
                        unsigned op=s.read(src+32,4);
                        require(op>=1 && op<=9 && op!=8 && stream.size()>=0x397c);
                        unsigned event=events[op];
                        if(op==1){
                            auto data=s.read(r[4],4);
                            require(data<=s.ram.size()-128);
                            std::memcpy(stream.data()+0x38ec,s.ram.data()+data,128);
                        }else if(event<=2 || event==6){
                            unsigned slot=event==6?0x3978:0x396c+4*event;
                            std::memcpy(stream.data()+slot,&arg,4);
                        }
                        pendingBgm.push_back(event);
                    }else if(argv && s.read(src+52,4)==serverToken+21*128){
                        auto data=s.read(src+40,4);
                        require(r[5]==2 && s.read(r[4]+8,4)==64 && data==s.read(r[4],4) && s.read(src+44,4)==64);
                        require(s.read(r[4]+4,4)==requestBuffer+21*2048 && modules[15].size()>=0x1a86);
                        unsigned version=modules[15][0x1a84]|modules[15][0x1a85]<<8;
                        if(s.read(src+32,4))s.store(data+12,4,0);
                        s.store(data+8,4,s.read(src+32,4)?0:version); // version or number of external USB storage devices
                    }else if(argv && (s.read(src+52,4)==serverToken+26*128 || s.read(src+52,4)==serverToken+27*128)){
                        const unsigned index=(s.read(src+52,4)-serverToken)/128-26;
                        auto& usb=modules[13];
                        require(usbDrivers[index].sid && usb.size()>=0x4c4c && r[5]==2 && !s.read(src+44,4));
                        require(s.read(r[4]+8,4)==12 && s.read(r[4]+4,4)==requestBuffer+(26+index)*2048);
                        usb[0x4c48]=1; // start the shared USB event worker, no external devices attached
                    }else if(argv && s.read(src+52,4)==serverToken+19*128){
                        require(usbServer && s.read(usbServer,4)==0x42535550 && s.read(usbServer+4,4)==0x475138);
                        require(s.read(usbServer+8,4)==0x777c00 && !s.read(src+44,4) && r[5]==1);
                        auto& usb=modules[13];
                        require(usb.size()>=0x4c48);
                        unsigned op=s.read(src+32,4);
                        if(!op)memcpy(usb.data()+0x4c44,&usbServer,4);
                        else{
                            // Register the requested USB driver without attaching a peripheral.
                            unsigned index=op<=2?op-1:op-2;
                            auto& driver=usbDrivers.at(index);
                            uint32_t descriptor,size;
                            memcpy(&descriptor,usb.data()+0x49e8+8*index,4);
                            require(descriptor<=usb.size()-28);
                            memcpy(&size,usb.data()+descriptor+12,4);
                            require(size && size<=0x10000);
                            uint32_t init,pair[2];memcpy(&init,usb.data()+descriptor+16,4);
                            require(init<=usb.size()-20);
                            memcpy(pair,usb.data()+init,8);
                            require((pair[0]>>16)==0x3c02 && pair[1]==0x34425550);
                            driver.sid=(pair[0]<<16)|0x5550;
                            driver.descriptor=descriptor;
                            driver.data.assign(size,0);
                        }
                    }else if(argv && s.read(src+52,4)==serverToken+15*128){
                        auto& cd=modules[10];
                        require(cd.size()>=0x1b00 && !s.read(src+44,4));
                        if(s.read(src+32,4)==0){
                            require(r[5]==2 && s.read(r[4]+8,4)==64 && arg && arg<=s.ram.size()-64);
                            cdStatusBuffer=arg;
                            std::cerr<<"Pcdv monitor "<<std::hex<<arg<<std::dec<<"\n";
                            cd[0x1854]=1;
                            // The module publishes a 64-byte status record, initially idle.
                            memcpy(s.ram.data()+arg,cd.data()+0x1ac0,64);
                        }else{
                            cd[0x1854]=0;cdStatusBuffer=0;
                        }
                    }else if(argv && s.read(src+52,4)==serverToken+14*128){
                        auto& cd=modules[10];
                        auto op=s.read(src+32,4);
                        require(cd.size()>=0x18bc);
                        if(op==3){
                            auto in=s.read(r[4],4),out=s.read(src+40,4);
                            require(r[5]==2 && s.read(r[4]+8,4)==64 && s.read(src+44,4)==64);
                            require(s.read(r[4]+4,4)==requestBuffer+14*2048 && out<=s.ram.size()-64);
                            readSectors(s,s.read(in,4),s.read(in+4,4),s.read(in+8,4));
                            s.store(out,4,0); // no media error
                            memcpy(s.ram.data()+out+4,cd.data()+0x19d4,60);
                        }else if(op==0){
                            auto n=s.read(src+44,4),out=s.read(src+40,4);
                            require(n && n<=16 && out<=s.ram.size()-n);
                            memcpy(s.ram.data()+out,cd.data()+0x1850,n);
                        }else if(op==1){
                            require(!s.read(src+44,4));memset(cd.data()+0x187c,0,4);
                        }else{
                            auto p=s.read(r[4],4);
                            require(r[5]==2 && s.read(r[4]+8,4)==64 && p<=s.ram.size()-64 && !s.read(src+44,4));
                            if(s.read(p,4)==16)require(pvdSum && s.read(p+4,4)==pvdSum);
                            memcpy(cd.data()+0x187c,s.ram.data()+p,64);
                        }
                    }else if(argv && (s.read(src+52,4)==serverToken+9*128 ||
                                      s.read(src+52,4)==serverToken+11*128 || s.read(src+52,4)==serverToken+12*128)){
                        // DBCMAN 0x1b70 (SIDs 8000131e/f) and 0x1b14 both dispatch
                        // the device command through 0x7d0, result at +0x8c.
                        const auto slot=(s.read(src+52,4)-serverToken)/128;
                        const bool direct=slot!=9;
                        auto out=s.read(src+40,4);
                        require(r[5]==2 && s.read(r[4]+4,4)==requestBuffer+slot*2048 && out==s.read(r[4],4));
                        require(s.read(src+44,4)==144 && s.read(r[4]+8,4)==144 && modules[7].size()>=0x2716);
                        uint16_t version;
                        memcpy(&version,modules[7].data()+0x2714,2);
                        if(s.read(src+32,4)==0x80001363)s.store(out,4,version);
                        else if(s.read(src+32,4)==0x80001303){
                            // DBCMAN reports -12 when the socket has no linked device.
                            require(arg<dbcChannels.size() && dbcChannels[arg].first);
                            s.store(out+4,4,dbcChannels[arg].linked?uint32_t(arg):uint32_t(-12));
                        }else if(direct || s.read(src+32,4)==0x8000131a){
                            auto cmd=s.read(out+4,4)&0xffff3fff;
                            require(arg<dbcChannels.size() && dbcChannels[arg].first);
                            if(!dbcChannels[arg].linked)s.store(out+140,4,uint32_t(-23));
                            else if(cmd==0x0103000b){
                                // DS2U_D 0x203c -> 0x1868: no actuators (+0x49 == 0).
                                // Leave the request intact and return -1 at +0x8c.
                                s.store(out+140,4,uint32_t(-1));
                            }
                            else if(cmd==0x0101000c || cmd==0x01030002){
                                // DS2U_D 0x1674 / 0x17a0: ready, no actuators exposed.
                                s.store(out+8,4,1);
                                s.store(out+12,1,cmd==0x0101000c?1:0);
                                s.store(out+140,4,1);
                            }else if(cmd==0x01010002 || cmd==0x01020002){
                                // Mode and input mask, DS2U_D 0x163c / 0x16ac.
                                s.store(out+8,4,4);
                                s.store(out+12,4,cmd==0x01010002?0x73:0xfffff);
                                s.store(out+140,4,1);
                            }else{
                                std::cerr<<"DS2U_D unsupported command "<<std::hex<<cmd<<std::dec<<std::endl;
                                throw std::runtime_error("Unhandled DS2U_D command");
                            }
                        }else if(s.read(src+32,4)==0x80001301){
                            require(dbcBuffer);
                            unsigned i=0;
                            while(i<dbcChannels.size() && dbcChannels[i].first)++i;
                            if(i==dbcChannels.size()){s.store(out+36,4,-21);}
                            else{
                                auto& chan=dbcChannels[i];
                                chan.first=s.read(out+40,4);chan.second=s.read(out+44,4);
                                require(chan.first && chan.second && chan.first<=s.ram.size()-128 && chan.second<=s.ram.size()-128);
                                memcpy(chan.settings.data(),s.ram.data()+out,36);
                                s.store(dbcBuffer+i*4,4,1);
                                s.store(out+36,4,i);
                            }
                        }else{
                            dbcBuffer=s.read(out+4,4);
                            require(dbcBuffer && !(dbcBuffer&15) && dbcBuffer<=s.ram.size()-128);
                            memcpy(s.ram.data()+dbcBuffer,modules[7].data()+0x2778,128);
                            s.store(out,4,1);
                        }
                    }else if(argv && s.read(src+52,4)==serverToken+0x400){
                        auto out=s.read(src+40,4);
                        if(s.read(src+32,4)==255){
                            require(loadfileReply && r[5]==1 && s.read(src+44,4)==4);
                            s.store(out,4,loadfileReply);
                        }else{
                            if(arg)return false;
                            require(s.read(r[4]+4,4)==requestBuffer+0x4000 && s.read(src+44,4)==8);
                            if(moduleCount>=modules.size())return false;
                            auto id=mapModule(reinterpret_cast<const char*>(&s.ram[s.read(r[4],4)+8]));
                            if(!id)return false;
                            s.store(out,4,id);s.store(out+4,4,0);
                        }
                    }else if(argv && s.read(src+52,4)==serverToken+0x100){
                        require(secondService && rebooted && r[5]==2 && s.read(r[4]+4,4)==requestBuffer+0x1000);
                        require(s.read(src+32,4)==34 && arg==2 && s.read(src+44,4)==4);
                        dvdMode=discReadable();
                        s.store(s.read(src+40,4),4,dvdMode);
                    }else if(argv && s.read(src+52,4)==serverToken+13*128 && s.read(src+32,4)==1){
                        require(cardInitialized && r[5]==2 && s.read(r[4]+8,4)==48 && s.read(src+44,4)==4);
                        auto data=s.read(r[4],4);
                        auto result=s.read(data+28,4);
                        require(s.read(data+4,4)<2 && !s.read(data+8,4) && result && result<=s.ram.size()-192);
                        bool present=!s.read(data+4,4) && card.mount();
                        if(present && std::getenv("TT_TRACE_CARD")){
                            std::cerr<<"Card info "<<s.bus.flips<<" at "<<std::hex<<result<<" client "<<s.read(src+28,4)<<" inputs";
                            for(int j=0;j<8;++j)std::cerr<<" "<<s.read(data+4*j,4);
                            std::cerr<<std::dec<<"\n";
                        }
                        s.store(result,4,present?2:0);s.store(result+4,4,present?card.available():0);s.store(result+144,4,present);
                        // MCMAN export 21 reports a newly inserted card once.
                        s.store(s.read(src+40,4),4,present?(cardSeen?0:uint32_t(-1)):uint32_t(-12));
                        cardSeen|=present;
                    }else if(argv && s.read(src+52,4)==serverToken+13*128 && s.read(src+32,4)!=254 && s.read(src+32,4)!=21){
                        require(cardInitialized && r[5]==2 && s.read(src+44,4)==4);
                        unsigned op=s.read(src+32,4),data=s.read(r[4],4),bytes=s.read(r[4]+8,4);
                        require(bytes>=32 && bytes<=2048 && data<=s.ram.size()-bytes);
                        auto word=[&](unsigned n){return unsigned(s.read(data+4*n,4));};
                        if(palCardNeedsMount(op,word(3),word(5)))require(card.mount());
                        auto ptr=[&](unsigned addr,unsigned size){
                            require(size<=s.ram.size() && addr<=s.ram.size()-size && (addr || !size));
                            return s.ram.data()+addr;
                        };
                        int rc=-5;
                        std::cerr<<"Card op "<<op<<" bytes "<<bytes<<" flip "<<s.bus.flips;
                        for(unsigned i=0;i<8;i++)std::cerr<<" "<<std::hex<<word(i)<<std::dec;
                        if(op==2 || op==12 || op==13 || op==14 || op==15 || op==18){
                            std::string key;
                            if(op!=13 || word(3)){
                                auto name=reinterpret_cast<const char*>(ptr(data+20,bytes-20));
                                require(memchr(name,0,bytes-20));
                                key=name;
                                std::cerr<<" path "<<key;
                            }
                            if(op==18)rc=palCardEntrySpaceRpc(card,word(0),word(1),key);
                            else if(op==12)rc=palCardChangeDirRpc(card,word(0),word(1),key,ptr(word(4),1024));
                            else if(op==14)rc=palCardSetInfoRpc(card,word(0),word(1),key,word(2),ptr(word(4),64));
                            else if(op==15)rc=palCardDeleteRpc(card,word(0),word(1),key,word(2));
                            else if(op==2)rc=(word(0) || word(1))?-12:card.open(key,word(2));
                            else{
                                const unsigned base=word(4);
                                rc=palCardListRpc(card,key,word(2),int(word(3)),[&](unsigned offset){
                                    require(base<=s.ram.size() && offset<=s.ram.size()-base);
                                    return ptr(base+offset,64);
                                },word(0),word(1));
                            }
                        }else if(op==3)rc=card.close(word(0));
                        else if(op==4)rc=card.seek(word(0),int(word(4)),word(5));
                        else if(op==10)rc=card.flush(word(0));
                        else if(op==6){
                            unsigned head=word(5),n=word(3);
                            require(head<=bytes-32 && n<=s.ram.size());
                            auto base=word(6);
                            rc=palCardWriteDmaRpc(card,int(word(0)),ptr(data+32,head),head,
                                [&](unsigned offset,unsigned chunk){
                                    require(base<=s.ram.size() && offset<=s.ram.size()-base);
                                    return ptr(base+offset,chunk);
                                },n);
                        }else if(op==5){
                            auto base=word(6),size=word(3);
                            require(size<=s.ram.size());
                            auto end=ptr(word(7),192);
                            rc=palCardReadDmaRpc(card,int(word(0)),base,size,[&](unsigned addr,unsigned n){
                                require(addr>=base);
                                return ptr(addr,n);
                            },end);
                            if(rc>=0x25700)loadedSave=true;
                        }else throw std::runtime_error("Unhandled MCSERV request");
                        std::cerr<<" result "<<rc<<"\n";
                        s.store(s.read(src+40,4),4,uint32_t(rc));
                    }else if(argv && s.read(src+52,4)==serverToken+13*128 && s.read(src+32,4)==21){
                        // MCSERV 0x15 -> MCMAN export 26 -> SIO2MAN export 59. One slot without a multitap.
                        require(cardInitialized && r[5]==2 && s.read(r[4]+8,4)==48 && s.read(src+44,4)==4);
                        require(s.read(r[4]+4,4)==requestBuffer+13*2048);
                        require(s.read(s.read(r[4],4)+4,4)<2 && modules[1].empty());
                        s.store(s.read(src+40,4),4,1);
                    }else if((!argv && sent==14) || (argv && s.read(src+52,4)==serverToken+13*128)){
                        require((argv || (cardLock && cardStarted)) && r[5]==2 && s.read(r[4]+4,4)==requestBuffer+(argv?13:11)*2048);
                        require(s.read(src+52,4)==serverToken+(argv?13:11)*128 && s.read(src+32,4)==254 && s.read(src+44,4)==12);
                        auto out=s.read(src+40,4);
                        require((argv?out<=s.ram.size()-12:out==0x104b880) && modules[3].size()>0x1375 && modules[2].size()>0x136b5);
                        s.store(out,4,0);
                        s.store(out+4,4,modules[3][0x1374]|modules[3][0x1375]<<8);
                        s.store(out+8,4,modules[2][0x136b4]|modules[2][0x136b5]<<8);
                        cardInitialized=true;
                    }else if(((sent>=10 && sent<=12) || (sent>=16 && sent<=18))){
                        require(r[5]==2 && s.read(r[4]+4,4)==requestBuffer+0x3000 && s.read(src+52,4)==serverToken+0x300);
                        auto data=s.read(r[4],4);
                        require(data==s.read(src+40,4) && data<=s.ram.size()-128 && s.read(src+32,4)==1 && s.read(src+44,4)==128);
                        if(sent>=16){
                            require(padInitialized && arg==(sent==16?14:sent==17?24:15));
                            if(arg==14)padBuffer=0;
                            if(arg==15)padInitialized=false;
                            s.store(data+12,4,1);
                        }else if(arg==18){
                            require(modules[4].size()>0x82f5);
                            s.store(data+12,4,modules[4][0x82f4]|modules[4][0x82f5]<<8);
                        }else if(arg==16){
                            require(!padInitialized && !s.read(data+16,4));
                            padInitialized=true;s.store(data+12,4,1);
                        }else{
                            require(arg==1 && padInitialized && !s.read(data+4,4) && !s.read(data+8,4));
                            padBuffer=s.read(data+16,4);
                            padDetected=pad::poll(s,padBuffer,1);
                            require(padBuffer && !(padBuffer&63) && padBuffer<=s.ram.size()-256);
                            s.store(data+12,4,1);s.store(data+20,4,0x17000);
                        }
                    }else if(sent==7 || (sent==15 && cmd==0x8000000a)){
                        require(readyLock && dvdMode && r[5]==2 && arg<=1 && s.read(src+32,4)==0 && s.read(src+44,4)==4 && s.read(src+52,4)==serverToken+0x200 && s.read(r[4]+4,4)==requestBuffer+0x2000);
                        s.store(s.read(src+40,4),4,discReadable()?2:6);
                    }else if(sent==5){
                        require(discLocked && rebooted && r[5]==2 && s.read(r[4]+4,4)==requestBuffer+0x1000 && s.read(src+52,4)==serverToken+0x100);
                        require(s.read(src+32,4)==34 && arg==2 && s.read(src+44,4)==4);
                        dvdMode=discReadable();
                        s.store(s.read(src+40,4),4,dvdMode);
                    }else{
                    require(s.read(r[4]+4,4)==requestBuffer && (argv || sent==3) && r[5]==2 && !arg && len==64 && s.read(src+32,4)==0 && s.read(src+36,4)==4 && s.read(src+44,4)==16 && s.read(src+52,4)==serverToken);
                    auto out=s.read(src+40,4);
                    require(out<=s.ram.size()-16 && fsVersion && cdVersion);
                    s.store(out,4,1);s.store(out+4,4,fsVersion);s.store(out+8,4,cdVersion);s.store(out+12,4,0);
                    }
                    reply[0]=64;reply[2]=0x80000008;
                    memcpy(reply+4,inbox.data()+16,16);reply[8]=cmd;
                }else if(cmd==0x80000009){
                    require(rpc && len==64);
                    if(argv)require(coreService(s.read(src+32,4))!=~0u);
                    else if(sent==13)require(moduleCount==5 && s.read(src+32,4)==0x80000400);
                    else if(sent==8 || sent==9)require(padServices==3 && s.read(src+32,4)==0x80000100+sent-8);
                    else if(sent==2)require(discService && s.read(src+32,4)==0x80000592);
                    else if(sent==6)require(readyService && readyLock && s.read(src+32,4)==0x8000059c);
                    else require(sent==4 && secondService && discLocked && s.read(src+32,4)==0x80000593);
                    reply[0]=64;reply[2]=0x80000008;
                    memcpy(reply+4,inbox.data()+16,16);
                    unsigned service=argv?coreService(s.read(src+32,4)):sent-2;
                    reply[8]=cmd;reply[9]=serverToken+service*128;reply[10]=requestBuffer+service*2048;
                }else require(sent==1 && len==16 && inbox[12]==1);
                const auto replyBytes=(reply[0]+15)&~15u;
                require(dmaHandlers[5] && eeBuffer && replyBytes<=sizeof(reply) &&
                        eeBuffer<=s.ram.size()-replyBytes);
                memcpy(&s.ram.at(eeBuffer),reply,replyBytes);
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
                // Snapshot both sides before running the guest IRQ. The guest
                // clears the size byte and may reuse the request during delivery.
                static const bool traceRpc=std::getenv("TT_VERIFY_RPC")!=nullptr;
                uint32_t event[72]{};
                if(traceRpc && argv && len==64){
                    event[0]=dmaHandlers[5];event[1]=eeBuffer;event[2]=sifRearms;
                    event[3]=current;event[4]=s.pc;event[5]=s.sifArmed;
                    memcpy(event+8,inbox.data(),64);
                    memcpy(event+24,&s.ram[eeBuffer],64);
                    event[40]=s.read(event[15],4);
                    event[41]=s.read(event[15]+8,4);
                    event[42]=sifSignals;
                    event[43]=s.read(event[13]+16,4);
                    event[52]=s.status;event[53]=normalSignals;
                    event[54]=s.read(event[15]+28,4);
                    event[55]=s.read(event[15]+32,4);
                    if(event[54]==0x478c08){
                        auto obj=event[55];
                        event[56]=s.read(obj,4);
                        event[57]=s.read(obj+52,4);
                        event[58]=s.read(obj+56,4);
                        event[59]=s.read(obj+60,4);
                        event[60]=s.read(obj+64,4);
                        event[61]=s.read(obj+0x3f8,4);
                        event[62]=s.read(0x779d18+4*(event[56]&255),4);
                        event[63]=s.read(0x779d18+4*(event[60]&255),4);
                    }
                }
#endif
                s.sifArmed=false;
                State interrupted=s;
                s.pc=dmaHandlers[5];r[31]=0;r[4]=5;
                while(s.pc && advance(s)){}
                if(s.pc && argv)return false;
                require(!s.pc && s.sifArmed && s.read(eeBuffer,1)==0);
                static_cast<State&>(s)=interrupted;
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
                if(event[0]){
                    static std::ofstream trace("rpc-irq37.bin",std::ios::binary);
                    event[6]=sifRearms-event[2];
                    event[7]=(s.sifArmed?1u:0u)|(s.read(event[1],1)<<8)|
                             (current==event[3]?2u:0u)|(s.pc==event[4]?4u:0u)|
                             (eeBuffer==event[1]?8u:0u);
                    event[44]=s.read(event[15],4);
                    event[45]=s.read(event[15]+0x24,4);
                    event[46]=s.read(event[15]+0x14,4);
                    event[47]=sifSignals-event[42];
                    event[48]=sifSignalId;
                    event[49]=s.read(event[13]+16,4);
                    event[50]=s.read(event[13]+24,4);
                    event[51]=s.dmaStat;
                    event[64]=normalSignals-event[53];event[65]=normalId;
                    if(event[54]==0x478c08){
                        event[66]=s.read(event[55]+52,4);
                        event[67]=s.read(event[55]+60,4);
                        event[68]=s.read(event[55]+0x3f8,4);
                    }
                    require(bool(trace.write(reinterpret_cast<const char*>(event),sizeof(event))));
                }
#endif
            }
            r[2]=++sent;break;
        }
        case 0x4fdfb4:{
            require(r[3]==69 && r[4]>3 && r[4]<=semas);
            auto& lock=coreLocks[r[4]];
            require(lock.limit);
            if(!lock.count){r[2]=UINT64_MAX;break;}
            --lock.count;r[2]=r[4];break;
        }
        case 0x4fdf94:{
            require(int32_t(r[3])==-67 && r[4]>=3 && r[4]<=semas);
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
            ++sifSignals;sifSignalId=r[4];
#endif
            signal(r[4]);r[2]=r[4];break;
        }
        case 0x4fdf74:
            require(r[3]==65 && r[4]>3 && r[4]<=semas && coreLocks[r[4]].limit);
            // DeleteSema releases all waiters with failure, never a permit.
            while(unsigned id=blocked.grant(r[4]))context(id).lo[2]=uint64_t(-1);
            coreLocks[r[4]]={};r[2]=r[4];
            while(semas>3 && !coreLocks[semas].limit)--semas;
            break;
        case 0x1020dd4:
            require(int32_t(r[3])==-67 && r[4]==semas && (semas==9 || semas==13 || semas==15) && !signaled);
            signaled=true;r[2]=semas;break;
        case 0x1020db4:
            if(scheduled && noticeDeleted && (r[4]==13 || r[4]==14)){
                require(r[3]==65 && !cardStarted && !cardThread.pc && !(deletedMask&(1u<<r[4])));
                deletedMask|=1u<<r[4];r[2]=r[4];break;
            }
            if(scheduled && r[4]>=4 && r[4]<=7 && noticeDeleted){
                require(!(deletedMask&(1u<<r[4])) && (r[4]==4 || !dmaLock[r[4]-5]));
                deletedMask|=1u<<r[4];r[2]=r[4];break;
            }
            if(r[4]==8 && scheduled){
                require(r[3]==65 && current==1 && !noticeLocked && !noticeDeleted);
                noticeDeleted=true;r[2]=8;break;
            }
            require(r[3]==65 && r[4]==semas && !signaled && (semas==9 || semas==13 || semas==15));
            r[2]=semas;--semas;break;
        case 0x4fdcd4: case 0x1020b14:
            if(r[4]<3){require(r[3]==23 && dmaHandlers[r[4]]);s.dmaStat&=~(1u<<(16+r[4]));r[2]=1;break;}
            require(r[3]==23 && r[4]==5 && (s.dmaStat&0x200000));
            s.dmaStat&=~0x200000u;r[2]=1;break;
        case 0x4fdc94: case 0x1020ad4:
            require(r[3]==19 && r[4]<6 && r[5]==r[4]+1 && dmaHandlers[r[4]]);
            dmaHandlers[r[4]]=0;r[2]=0;break;
        case 0x1020df4:
            if(r[4]==11){require(!readyLock);readyLock=true;r[2]=11;break;}
            require(r[3]==69 && r[4]==10 && !discLocked && semas==12);
            discLocked=true;r[2]=10;break;
        // CORE arms and cancels this watchdog around SleepThread.
        // Only handle the already completed synchronous IDEC path.
        case 0x4fdce4:
            require(r[3]==252 && r[4]==1000 && r[5]==0x46db20 && r[6]==current &&
                    current && !ipuAlarmOwner && (s.ipuCtrl&0x8000) &&
                    s.ipuSent==s.ipuOutput.size());
            ipuAlarmOwner=current;r[2]=1;break;
        case 0x4fdcf4:
            require(r[3]==253 && r[4]==1 && current && ipuAlarmOwner==current);
            ipuAlarmOwner=0;r[2]=0;break;
        case 0x4fde84:{
            require(argv && r[3]==50);
            if(r[31]==0x4ca6e8)
                require(s.read(0x70002090,4)==r[29] && s.read(r[29]+4,4)==current);
            blocked.sleep(current);
            r[2]=0;s.pc+=4;return schedule(s);
        }
        case 0x4fef50: case 0x4fee38:require(int32_t(r[3])==-47);r[2]=idleIRQ?0:current;break;
        case 0x4fde94:
            require(r[3]==51 && (r[4]==1 || (r[4]>=3 && r[4]<=workers.size()+2)));
            blocked.wake(r[4]);r[2]=0;s.pc+=4;return idleIRQ || schedule(s);
        case 0x4fdea4:require(int32_t(r[3])==-52);blocked.wake(r[4]);r[2]=0;break;
        case 0x4fdeb4:require(r[3]==53);r[2]=blocked.cancel(r[4]);break;
        case 0x1020cc4: {
            if(!scheduled){
                scheduled=true;dispatch(s,1);return true;
            }
            if(flipLimit && s.bus.flips>=flipLimit)return false;
            require(current==3 && r[3]==50 && !woke && vblank && (intcMask&4));
            require(s.read(0x70002090,4)==r[29] && s.read(r[29]+4,4)==current);
            State suspended=s;
            deliverField(s);
            if(padBuffer)padDetected|=pad::poll(s,padBuffer,fieldsDelivered);
            current=1;s.pc=vblank;r[31]=0;r[4]=2;
            while(s.pc && advance(s)){}
            require(!s.pc && woke);
            static_cast<State&>(s)=suspended;
            current=3;r[2]=0;break;
        }

        case 0x4fdf24: case 0x1001c8: case 0x10001c8: // Initial thread arguments from ExecPS2.
            require(r[3]==60 && r[5]+r[6]==s.ram.size());
            s.store(r[7],4,argv?2:0);
            for(unsigned i=0;i<2 && argv;i++){
                auto ptr=s.read(argv+4*i,4)&0x1fffffff;
                require(ptr<0x100000);
                s.store(r[7]+4+i*4,4,ptr);
            }
            s.store(r[7]+(argv?12:4),4,0);
            r[2]=r[5]+r[6]-0x100;
            break;
        case 0x4fdf34: case 0x1001e4: case 0x10001e4:
            require(r[3]==61 && r[5]==UINT64_MAX);
            heapStart=r[4]; heapEnd=0x1ff8000;
            break;
        case 0x4fdf44: // EndOfHeap, checked by the allocator at 4fe6b0
            require(r[3]==62 && heapEnd && heapEnd<=s.ram.size());
            r[2]=heapEnd;break;
        case 0x4fe2d4: // SetVSyncFlag leaves v0 unchanged.
            require(r[3]==115);
            syncFlag=uint32_t(r[4]);
            syncCsr=uint32_t(r[5]);
            break;
        case 0x4fe3d4: { // _InitTLB. EUR 2.20 80005c30, distinct from PAL 509db0.
            require(r[3]==130);
            // ROM tables at 80015c88/5d58/5e78 are identical to the
            // three contiguous CORE tables. Reject altered copies first.
            constexpr unsigned base=0x5a7e70;
            uint64_t hash=14695981039346656037ull;
            for(unsigned i=0;i<39*16;++i)
                hash=(hash^s.ram[base+i])*1099511628211ull;
            require(hash==0x4396d915b2702866ull);
            auto write=[&](unsigned slot,unsigned mask,unsigned hi,unsigned lo0,unsigned lo1){
                s.palCp0[0]=slot;
                s.palCp0[5]=mask;
                s.palCp0[10]=hi;
                s.palCp0[2]=lo0;
                s.palCp0[3]=lo1;
                s.palTlbOperation(2);
            };
            s.wired=0;
            for(unsigned i=1;i<48;++i)write(i,0,0xe0000000+(i-1)*0x2000,0,0);
            for(unsigned i=1;i<39;++i){
                const unsigned p=base+16*i;
                write(i,s.read(p,4),s.read(p+4,4),s.read(p+8,4),s.read(p+12,4));
                if(i==30)s.wired=i+1; // 13 fixed + 18 kernel mappings.
            }
            r[2]=39;
            break;
        }
        case 0x4fe3b4: // MachineType, retail EUR 2.20, no debug board.
            // 80000bc0 LWU from 80017400, initialized at 8000101c
            // from ROM0 + 1f8 (zero on SCPH-77004). No PAL SetMachineType.
            require(r[3]==126);
            r[2]=0;
            break;
        case 0x4fe3c4: // GetMemorySize, distinct from the user heap limit
            require(r[3]==127);
            r[2]=s.ram.size();break;
        case 0x4fdf64: case 0x1020da4:
            if(argv && semas>=2){
                unsigned limit=s.read(r[4]+4,4),count=s.read(r[4]+8,4);
                unsigned id=3;
                while(id<=semas && coreLocks[id].limit)++id;
                require(r[3]==64 && limit && count<=limit && id<256);
                semas=std::max(semas,id);
                coreLocks[id]={count,limit};r[2]=id;break;
            }
            require(r[3]==64 && semas<15);
            require(s.read(r[4]+4,4)==(semas==2?255:1) && s.read(r[4]+8,4)==(semas==2 || (semas==8 && sent<4) || semas==11 || (semas==12 && sent<13) || semas>=13?0:1));
            r[2]=++semas;
            break;
        case 0x4fe264: case 0x4fe274: {
            // PAL SDK ConfigParam2 handlers. Their original JR returns to the
            // caller of the thin syscall wrapper. Preserve the guest RA.
            const bool get=s.pc==0x4fe274;
            require(r[3]==(get?111u:110u));
            const unsigned target=get?0x800742a8u:0x80074350u;
            const auto installedTarget=s.read((table&0x1fffffffu)+4*r[3],4);
            require(installedTarget==target);
            s.pc=target;
            return true;
        }
        case 0x4fe014: case 0x1020e54:
            require(r[3]==75);s.store(r[4],4,osd);break;
        case 0x4fe004: case 0x1020e44:
            require(r[3]==74);osd=s.read(r[4],4);break;
        case 0x4fddb4: case 0x4fdd74: { // TerminateThread / DeleteThread
            unsigned id=uint32_t(r[4]);
            require(argv && id>=3 && id!=current && id-3<workers.size());
            auto& t=workers[id-3];
            if(s.pc==0x4fddb4){
                require(r[3]==37 && t.running);
                t.running=false;blocked.terminate(id);
                threadSuspended[id]=false;readyOrder[id]=0;
            }else{
                require(r[3]==33 && !t.running && t.size);
                t={};
            }
            r[2]=0;break;
        }
        case 0x4fdda4: { // ExitDeleteThread
            require(argv && r[3]==36 && current>=3 && !idleIRQ && blocked.ready(current));
            auto& t=workers.at(current-3);
            require(t.running);
            t.running=false;
            blocked.cancel(current);
            std::cerr<<"CORE ExitDeleteThread "<<current<<std::endl;
            return schedule(s);
        }
        case 0x4fdd64: case 0x1020ba4:
            if(argv && threadEntry){
                auto p=r[4];
                CoreThread t{};
                t.state.pc=s.read(p+4,4);t.state.lo[28]=s.read(p+16,4);
                t.base=s.read(p+8,4);t.size=s.read(p+12,4);t.priority=s.read(p+20,4);
                require(r[3]==32 && (t.state.pc==0x478f48 || t.state.pc==0x4e0c00 || t.state.pc==0x470528) && t.size>=0x2a0 &&
                    t.size<=s.ram.size() && t.base<=s.ram.size()-t.size && workers.size()<253);
                t.state.lo[29]=t.base+t.size-0x2a0;
                workers.push_back(t);r[2]=workers.size()+2;break;
            }
            if(noticeEntry){
                require(r[3]==32 && s.read(r[4]+4,4)==0x1019758 && s.read(r[4]+12,4)==2048);
                cardThread.pc=s.read(r[4]+4,4);cardThread.lo[28]=s.read(r[4]+16,4);
                cardThread.lo[29]=s.read(r[4]+8,4)+2048-0x2a0;
                r[2]=4;break;
            }
            if(threadEntry){
                require(r[3]==32 && !noticeEntry && s.read(r[4]+12,4)==0x4000);
                noticeEntry=s.read(r[4]+4,4);noticeStack=s.read(r[4]+8,4);noticeGp=s.read(r[4]+16,4);
                require(noticeEntry==0x1000bc8 && noticeStack==0x1043c00 && noticeGp==r[28]);
                r[2]=3;break;
            }
            require(r[3]==32 && !threadEntry && s.read(r[4]+12,4)==1024);
            threadEntry=s.read(r[4]+4,4);
            if(argv)serviceWorker.priority=s.read(r[4]+20,4);
            stack=s.read(r[4]+8,4);
            gp=s.read(r[4]+16,4);
            require(gp==r[28] && stack%16==0 && stack+1024<=s.ram.size());
            r[2]=2;break;
        case 0x4fde64: case 0x1020ca4:
            if(argv && r[4]>=3){
                auto& t=workers.at(r[4]-3);
                require(r[3]==48 && !t.running);
                s.store(r[5],4,16);s.store(r[5]+8,4,t.base);s.store(r[5]+12,4,t.size);
                r[2]=r[4];break;
            }
            if(r[4]==4){
                require(r[3]==48 && cardThread.pc && !cardStarted);
                s.store(r[5],4,16);s.store(r[5]+8,4,cardThread.lo[29]+0x2a0-2048);s.store(r[5]+12,4,2048);
                r[2]=4;break;
            }
            if(r[4]==3){
                require(r[3]==48 && noticeEntry && !noticeQueued);
                s.store(r[5],4,16);s.store(r[5]+8,4,noticeStack);s.store(r[5]+12,4,0x4000);
                r[2]=3;break;
            }
            require(r[3]==48 && r[4]==2 && !started);
            s.store(r[5],4,16);
            s.store(r[5]+8,4,stack);
            s.store(r[5]+12,4,1024);
            r[2]=2;break;
        case 0x4fdd84: case 0x1020bc4:
            if(argv && r[4]>=3){
                auto& t=workers.at(r[4]-3);
                require(r[3]==34 && !t.running);
                t.running=true;t.state.lo[4]=r[5];
                auto id=r[4];
                r[2]=0;s.pc+=4;
                if(!schedule(s))return false;
                std::cerr<<"CORE thread "<<id<<" priority "<<t.priority<<" current "<<current<<std::endl;
                return true;
            }
            if(r[4]==4){
                require(r[3]==34 && !cardStarted && !r[5]);
                cardStarted=true;State parent=s;static_cast<State&>(s)=cardThread;current=4;
                while(s.pc!=0x1020cc4 && advance(s)){}
                if(s.pc!=0x1020cc4)return false;
                cardThread=s;static_cast<State&>(s)=parent;current=1;r[2]=0;break;
            }
            if(r[4]==3){
                require(r[3]==34 && noticeEntry && !noticeQueued && !r[5]);
                noticeQueued=true;r[2]=0;s.pc+=4;
                noticeContext.pc=noticeEntry;noticeContext.lo[28]=noticeGp;
                noticeContext.lo[29]=noticeStack+0x4000-0x2a0;
                dispatch(s,3);return true;
            }
            require(r[3]==34 && r[4]==2 && !started && threadEntry);
            arg=r[5];started=true;r[2]=0;
            if(argv){
                auto& w=serviceWorker.state;
                w.pc=threadEntry;w.lo[4]=arg;w.lo[28]=gp;w.lo[29]=stack+1024-0x2a0;
                serviceWorker.running=true;
            }
            break;
        case 0x4fde54: case 0x1020c94:
            require(r[3]==47);r[2]=current;break;
        case 0x4fde14: { // RotateThreadReadyQueue, PAL 4fed08
            require(argv && r[3]==43 && !idleIRQ && r[4]<=127);
            rotateReady(r[4]?unsigned(r[4]):priority(current));
            r[2]=0;s.pc+=4;return schedule(s);
        }
        case 0x4fded4: case 0x4fdee4: // SuspendThread / iSuspendThread
        case 0x4fdef4: case 0x4fdf04: { // ResumeThread / iResumeThread
            const bool irq=s.pc==0x4fdee4 || s.pc==0x4fdf04;
            const bool suspend=s.pc==0x4fded4 || s.pc==0x4fdee4;
            const int number=suspend?(irq?-56:55):(irq?-58:57);
            const unsigned id=uint32_t(r[4]);
            // PAL 4fef40 queues suspension of the caller for a helper thread.
            require(argv && int32_t(r[3])==number && threadRunning(id) &&
                    id!=current && threadSuspended[id]!=suspend);
            threadSuspended[id]=suspend;
            readyOrder[id]=0;
            r[2]=id;s.pc+=4;
            return irq || schedule(s);
        }
        case 0x1021c78: require(int32_t(r[3])==-47);r[2]=current;break;
        case 0x1020ce4: require(int32_t(r[3])==-52 && r[4]==3 && !woke);woke=true;r[2]=0;break;
        case 0x1020cf4: require(r[3]==53 && r[4]==3 && woke);woke=false;r[2]=0;break;
        case 0x4fddf4: case 0x1020c34:
            require(r[3]==41 && r[5]>=1 && r[5]<=127);
            if(argv){
                auto& p=priority(r[4]);
                if(p!=r[5])readyOrder.at(r[4])=0;
                r[2]=p;p=r[5];s.pc+=4;return schedule(s);
            }
            require(r[4]==1);mainPriority=r[5];r[2]=0;break;
        case 0x1029818:
            require(!r[5] && !r[6] && r[4]<s.ram.size()-64 && memchr(&s.ram[r[4]],0,64));
            r[2]=mapModule(reinterpret_cast<const char*>(&s.ram[r[4]]));s.pc=r[31];return true;
        case 0x1021698:
            require(r[4]==padBuffer && r[5]==padBuffer+255);
            std::atomic_thread_fence(std::memory_order_seq_cst);s.pc=r[31];return true;
        case 0x1009fe8: // No card inserted on either port.
            require(r[4]<2 && !r[5] && cardInitialized);
            s.store(r[6],4,0);s.store(r[8],4,0);r[2]=0;s.pc=r[31];return true;
        case 0x5030b0:
            // No console ROM mounted. Let the original caller handle open failure.
            if(r[31]!=0x4dec44 || r[5]!=1 || r[4]>s.ram.size()-12 ||
               std::memcmp(&s.ram[r[4]],"rom0:ROMVER",12))return false;
            r[2]=UINT64_MAX;s.pc=r[31];return true;
        case 0x1025ef0:
            if(r[31]!=0x10050b4 && r[31]!=0x1004ee0)return false;
            require(r[5]==1 && !memcmp(&s.ram.at(r[4]),"cdrom0:\\CORE.TT;1",17));
            openCore();r[2]=3;s.pc=r[31];return true;
        case 0x1026538:{
            require(r[4]==3 && (r[6]==64 || r[6]==1855359) && r[5]<=s.ram.size()-r[6]);
            require(fileOpen && r[6]<=fileBytes-cursor);
            iso.seekg(extent+cursor);
            require(bool(iso.read((char*)&s.ram[r[5]],r[6])));
            cursor+=r[6];
            r[2]=r[6];s.pc=r[31];return true;
        }
        case 0x10262f8:{
            require(r[4]==3 && !r[5] && (r[6]==0 || r[6]==2));
            require(fileOpen);cursor=r[6]?fileBytes:0;r[2]=cursor;
            s.pc=r[31];return true;
        }
        case 0x1026180:
            require(r[4]==3 && fileOpen);fileOpen=false;r[2]=0;s.pc=r[31];return true;
        case 0x101eee8: case 0x101ef08:
            require(!r[4] || (r[4]>=0x1100000 && r[4]<arena));s.pc=r[31];return true;
        case 0x102069c:{
            require(r[31]==0x10005e8 && r[4]<=s.ram.size()-128 && r[5]<=s.ram.size()-128);
            auto first=&s.ram.at(r[5]);auto last=std::find(first,first+128,0);require(last!=first+128);
            std::memmove(&s.ram[r[4]],first,last-first+1);r[2]=r[4];s.pc=r[31];return true;
        }
        case 0x100cc88:
            if(!scheduled)return false;
            require(current==1 && !mainPaused);
            mainPaused=true;dispatch(s,3);return true;
        case 0x1020bf0:
            require(current==1 && r[4]==4 && cardStarted && !cardLock);
            cardStarted=false;r[2]=0;s.pc=r[31];return true;
        case 0x1020bb0:
            require(current==1 && r[4]==4 && !cardStarted && cardThread.pc);
            cardThread={};r[2]=0;s.pc=r[31];return true;
        case 0x4fdd04: // iEnableIntc inside the IPU handler
            require(idleIRQ && int32_t(r[3])==-26 && r[4]==8 && ipuHandler);
            r[2]=!(intcMask&256u);intcMask|=256u;break;
        case 0x4fdd24: case 0x4fdd34: { // iEnableDmac / iDisableDmac
            bool enable=s.pc==0x4fdd24;
            require(idleIRQ && int32_t(r[3])==(enable?-28:-29) &&
                    r[4]<6 && dmaHandlers[r[4]]);
            unsigned mask=1u<<(16+r[4]);
            r[2]=bool(s.dmaStat&mask)!=enable;
            if(enable)s.dmaStat|=mask;
            else s.dmaStat&=~mask;
            break;
        }
        case 0x4fdd14: // iDisableIntc inside the IPU handler
            require(idleIRQ && int32_t(r[3])==-27 && r[4]==8);
            r[2]=(intcMask>>8)&1;intcMask&=~256u;break;
        case 0x4fdcb4: // DisableIntc, IPU interrupt during movie startup
            require(r[3]==21 && r[4]==8);
            r[2]=(intcMask>>8)&1;intcMask&=~(1u<<8);break;
        case 0x1020af0:
            require(r[4]<6);r[2]=(intcMask>>r[4])&1;intcMask&=~(1u<<r[4]);s.pc=r[31];return true;
        case 0x1020aa0:
            require(r[4]<6 && !(intcMask&(1<<r[4])) && r[5]==2+r[4]);
            if(r[4]==2)vblank=0;
            r[2]=0;s.pc=r[31];return true;
        case 0x4fdbb4: case 0x10209f0:{ // ExecPS2, retain RAM and machine devices.
            if(s.pc==0x10209f0)require(noticeDeleted && s.bus.flips==126);
            else require(argv && r[3]==7 && !idleIRQ &&
                         s.read(0x100008,8)==0x7000142870000c28ull);
            preparePalExec(s);
            child->run(s);
            return false;
        }
        case 0x1020a30:
            require(r[4]<16 && r[31]==0x1019e98);
            // No SBus callbacks are registered in this session.
            r[2]=0;s.pc=r[31];return true;
        case 0x102a328:
            require(r[4]<=300);writeService(s,unsigned(r[4]),uint32_t(r[5]));
            s.pc=r[31];return true;
        case 0x102a2e8:{
            auto dst=r[4]&0x1fffffff;
            require(dst<0x100000 && r[6]<=256 && r[5]<=s.ram.size()-r[6]);
            std::memmove(&s.ram[dst],&s.ram[r[5]],r[6]);
            r[2]=0;s.pc=r[31];return true;
        }
        case 0x1021200:
            r[2]=s.ram.size();s.pc=r[31];return true;
        case 0x10238d0:
            require(r[4]==0x1042198);r[2]=0;s.pc=r[31];return true;
        case 0x102c4f8: // SCES ADDIU v1,zero,86. Enter the shared syscall veneer.
            r[3]=86;s.pc+=4;return true;
        case 0x102c500: // SCES JR ra, NOP after SetTLBEntry.
            s.pc=uint32_t(r[31]);return true;
        case 0x1020be0:
            require(current==3 && !noticeLocked && mainContext.pc==0x1020de4);
            dispatch(s,1);return true;
        case 0x4fdf84: case 0x1020dc4:
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
            ++normalSignals;normalId=r[4];
#endif
            if(argv && r[4]>3 && r[4]<=semas){
                // Finish the interrupt chain before dispatching a woken worker.
                signal(r[4]);r[2]=r[4];s.pc+=4;return idleIRQ || schedule(s);
            }
            if(r[4]==8 && (current==3 || current==1)){require(noticeLocked);noticeLocked=false;r[2]=8;break;}
            if(r[4]==13){require(cardLock);cardLock=false;r[2]=13;break;}
            if(r[4]==11 || r[4]==10){auto& lock=r[4]==10?discLocked:readyLock;require(lock);lock=false;r[2]=r[4];break;}
            if(r[4]>=5 && r[4]<=7){require(dmaLock[r[4]-5]);dmaLock[r[4]-5]=false;r[2]=r[4];break;}
            require(r[3]==66 && r[4]==2 && held);
            held=false;r[2]=2;break;
        case 0x4fdfa4: case 0x1020de4:
            if(argv && r[4]>=3 && r[4]<=semas){
                if(current==2 && r[4]==3)waiting=true;
                auto& lock=coreLocks[r[4]];
                require(lock.limit);
                if(!lock.count){
                    blocked.wait(current,r[4]);
                    r[2]=r[4];s.pc+=4;return schedule(s);
                }
                --lock.count;r[2]=r[4];break;
            }
            if(r[4]==semas && signaled){signaled=false;r[2]=semas;break;}
            if(r[4]==13 && semas==14){require(!cardLock);cardLock=true;r[2]=13;break;}
            if(r[4]==8)require(!noticeDeleted);
            if(r[4]==8 && noticeLocked && current==1 && mainPaused){
                flipLimit=0;dispatch(s,3);return true;
            }
            if(r[4]==8){require(semas>=8 && !noticeLocked);noticeLocked=true;r[2]=8;break;}
            if(r[4]>=5 && r[4]<=7){require(!dmaLock[r[4]-5]);dmaLock[r[4]-5]=true;r[2]=r[4];break;}
            if(r[4]==2){
                require(r[3]==68 && !held);
                held=true;r[2]=2;break;
            }
            require(r[3]==68 && r[4]==3 && started && semas>=3);
            waiting=true;return false;
        case 0x4fdc44: case 0x1020a84: case 0x4fdc54: case 0x1020a94:
            if(argv && r[4]==8){
                require(r[3]==16 && r[5] && !r[6] && !ipuHandler);
                ipuHandler=r[5];ipuArg=r[7];r[2]=10;break;
            }
            if(argv && r[4]==2){
                require(r[3]==16 && r[5] && (!r[6] || int32_t(r[6])==-1));
                Interrupt irq{nextInterrupt++,uint32_t(r[5])};
                fieldHandlers.insert(r[6]?fieldHandlers.end():fieldHandlers.begin(),irq);
                vblank=fieldHandlers.front().entry;intcMask|=4;r[2]=irq.id;break;
            }
            if(r[4]<6){require(r[3]==16 && r[5] && !r[6]);if(!r[4])gsHandler=r[5];if(r[4]==2)vblank=r[5];if(r[4]==5)vif1Handler=r[5];intcMask|=1<<r[4];r[2]=2+r[4];break;}
            require(r[3]==16 && r[4]==11 && r[5] && !r[6] && !handler);
            handler=r[5];r[2]=1;break;
        case 0x4fdc64:{
            if(r[4]==8){
                require(r[3]==17 && ipuHandler && r[5]==10);
                ipuArg=ipuHandler=0;r[2]=0;break;
            }
            require(r[3]==17 && r[4]==2);
            require(std::erase_if(fieldHandlers,[&](auto x){return x.id==r[5];})==1);
            vblank=fieldHandlers.empty()?0:fieldHandlers.front().entry;
            r[2]=0;break;
        }
        case 0x4fdca4: case 0x1020ae4:
            if(r[4]==8){require(r[3]==20 && ipuHandler);r[2]=!(intcMask&256);intcMask|=256;break;}
            if(r[4]<6){require(r[3]==20 && (intcMask&(1<<r[4])));r[2]=1;break;}
            require(r[3]==20 && handler && r[4]==11 && !enabled);
            enabled=true;r[2]=1;break;
        case 0x509bcc: case 0x102c3f4:
            require(r[3]==91 && s.read((table&0x1fffffff)+4*91,4)==0x80075000);
            require(!std::memcmp(&s.ram[0x75000],&s.ram[0x1037e00],0x38));
            s.pc=0x80075000;return true;
        case 0x509b84: case 0x102c3ac:
            require(r[3]==90 && r[4]==sx(0x80075000) && r[6]==0x330);
            ++copies;s.pc=s.read((table&0x1fffffff)+4*90,4);return true;
        case 0x5077a4: case 0x102a5e4:
            require(r[3]==91 && s.read((table&0x1fffffff)+4*91,4)==0x80076000);
            require(!std::memcmp(&s.ram[0x76000],&s.ram[0x1037630],0x68));
            s.pc=0x80076000;return true;
        // Other PAL copies of the kernel install and dispatch wrappers.
        // Only transfer to an actual aligned entry installed in guest RAM.
        case 0x5070f4: case 0x50733c: case 0x5074ac:
        case 0x507384: case 0x4fe114:{
            const unsigned id=(s.pc==0x507384 || s.pc==0x4fe114)?91:90;
            require(r[3]==id);
            uint32_t target=s.read((table&0x1fffffff)+4*id,4);
            require(target && !(target&3) && (target&0x1fffffffu)<s.ram.size());
            s.pc=target;return true;
        }
        case 0x50732c: case 0x5074ec: case 0x4fe2e4:
        case 0x509bdc: case 0x102c404:
        case 0x50774c: case 0x102a58c:
            require(r[3]==116 && r[4]<=300);
            writeService(s,unsigned(r[4]),uint32_t(r[5]));
            ++installed;break;
        case 0x50775c: case 0x102a59c:
            require(r[3]==90 && installed==3);
            require((r[4]==sx(0x80076000) && r[6]==0x740) || (r[4]==0x82000 && r[6]==40));
            ++copies;
            s.pc=s.read((table&0x1fffffff)+4*90,4);
            return true;
        case 0x4fe1e4: case 0x1021024:
            require(r[3]==100 && r[4]==(flushes<5?(flushes%2)*2:0));
            std::atomic_thread_fence(std::memory_order_seq_cst);
            ++flushes;break;
        case 0x5072c4: case 0x102a104: {
            require(r[3]==116 && (r[4]==131 || r[4]==90));
            require((r[5]&3)==0 && r[5]<s.ram.size());
            writeService(s,unsigned(r[4]),uint32_t(r[5]));
            ++installed;
            break;
        }
        case 0x50717c: case 0x1029fbc: {
            require(r[3]==131 && installed==2);
            uint32_t begin=r[4],end=r[5];
            require(begin==0x80000000 && end==0x80080000);
            r[2]=0;
            for(unsigned n:{90u,131u}){
                uint32_t ptr=table+4*n;
                if(ptr>=begin && ptr<end && s.read(ptr&0x1fffffff,4)==r[6]){
                    r[2]=sx(ptr);
                    break;
                }
            }
            break;
        }
        // Scoped allocator and stream adapters for the one PAL loader invocation.
        case 0x100a5a0:
            if(r[4]!=1855347){
                require(r[4] && r[4]<=65536 && arena+65536<heapEnd);
                r[2]=arena;arena+=(r[4]+15)&~15u;s.pc=r[31];return true;
            }
            require(r[4]==1855347);
            r[2]=temp;s.pc=r[31];return true;
        case 0x100e1d0: case 0x483a48: {
            // The caller subtracts two timestamps, so the common epoch cancels.
            using namespace std::chrono;
            auto a=r[4];
            year_month_day date{year(int(s.read(a,2))),month(unsigned(s.read(a+2,1))),day(unsigned(s.read(a+3,1)))};
            require(date.ok() && int(date.year())==2001);
            auto value=sys_days(date)+hours(s.read(a+4,1))+minutes(s.read(a+5,1))+seconds(s.read(a+6,1));
            r[2]=value.time_since_epoch().count();
            ++dates;s.pc=r[31];return true;
        }
        case 0x101a718: case 0x4df2b8:
            // No adjustment for the default OSD fallback (UTC+9, no DST).
            require(osd==0 && (dates==1 || (argv && dates==3)));
            s.pc=r[31];return true;
        case 0x4fdc84:
            require(r[3]==18 && r[4]==3 && r[5] && !r[6] && !dmaHandlers[3]);
            dmaHandlers[3]=r[5];ipuDmaArg=r[7];r[2]=4;break;
        case 0x4fdc74: case 0x1020ab4:
            require(r[3]==18 && (r[4]<3 || (r[4]==5 && s.sifArmed)) && r[5] && !r[6]);
            dmaHandlers[r[4]]=r[5];r[2]=r[4]+1;break;
        case 0x4fdcc4: case 0x1020b04:
            require(r[3]==22 && r[4]<6 && dmaHandlers[r[4]]);
            s.dmaStat|=1u<<(16+r[4]);r[2]=1;break;
        case 0x4fe2a4: case 0x10210e4:
            require(r[3]==113);r[2]=s.video.mask;s.video.mask=r[4];break;
        case 0x4fdb64:
            require(r[3]==2 && r[4]<=1 && r[5]==3 && r[6]<=1);
            s.video.frameMode=r[6];s.video.configured=true;s.video.interlaced=r[4];
            std::cerr<<"CORE SetGsCrt PAL interlaced "<<r[4]<<" frame mode "<<r[6]<<std::endl;
            break;
        case 0x10209a4:
            require(r[3]==2 && r[4]==1 && r[5]==3 && (r[6]==1 || (current==3 && !r[6])));
            s.video.frameMode=r[6];s.video.configured=true;s.video.interlaced=true;break;
        case 0x1001000:
            if(r[5]==1855359){
                require(!s.read(r[4],4));s.store(r[4],4,0x200000);s.store(r[4]+4,4,r[5]);s.pc=r[31];return true;
            }
            require(r[5]==5370984 && !s.read(r[4],4));
            s.store(r[4],4,output);
            s.store(r[4]+4,4,r[5]);
            s.pc=r[31];return true;
        case 0x100a578:
            require(r[4]==output || r[4]==0x200000 || r[4]==temp || !r[4] || (r[4]>=0x1100000 && r[4]<arena));s.pc=r[31];return true;
        case 0x100bf60:
            compressed=bytes=0;s.pc=r[31];return true;
        case 0x100be90:
            require(r[5]==temp+6 && r[6]==1855341);
            compressed=r[5];bytes=r[6];s.pc=r[31];return true;
        case 0x100a638:
            require(r[4]==64 && r[5]==0x80000 && !noticeAddress);
            noticeAddress=(arena+63)&~63u;
            arena=noticeAddress+0x80000;
            require(arena<=heapEnd);
            r[2]=noticeAddress;s.pc=r[31];return true;
        case 0x100bf98: {
            require(noticeAddress && r[5]==noticeAddress && r[6]==0x1038880 && r[7]==1);
            PalFile file("notice.tex",std::ios::binary);
            require(bool(file.read(reinterpret_cast<char*>(&s.ram[noticeAddress]),118160)));
            noticeOpen=true;s.pc=r[31];return true;
        }
        case 0x100c020:
            if(noticeOpen){
                require(r[5]==2);
                noticeOpen=false;s.pc=r[31];return true;
            }
            require(r[5]==2 && bytes);
            compressed=bytes=0;s.pc=r[31];return true;
        case 0x467df8:{ // First matching byte or terminating NUL, whichever occurs first.
            require(r[4]<s.ram.size());
            auto pos=r[4];
            uint8_t target=uint8_t(r[5]);
            while(pos<s.ram.size() && s.ram[pos] && s.ram[pos]!=target)++pos;
            require(pos<s.ram.size());
            r[2]=pos;s.pc=r[31];return true;
        }
        case 0x467d68: // CORE vector zero-byte scan, scalar length equivalent
        case 0x1009e18:{
            require(r[4]<s.ram.size());
            auto first=s.ram.begin()+s.lo[4];
            auto end=std::find(first,s.ram.end(),0);
            require(end!=s.ram.end());
            r[2]=end-first;s.pc=r[31];return true;
        }
        case 0x101ed58: case 0x101ee70:
            require(r[4]>0 && r[4]<4096 && arena+4096<heapEnd);
            r[2]=arena;arena+=(r[4]+15)&~15u;s.pc=r[31];return true;
        case 0x4f9bec: case 0x10203ac: case 0x4f9da0: case 0x10204b0: case 0x10202fc: {
            auto dst=r[4],src=r[5],n=r[6];
            if(dst>=0x20000000 && dst<0x22000000)dst-=0x20000000;
            if(src>=0x20000000 && src<0x22000000)src-=0x20000000;
            auto spanAt=[&](uint64_t address)->uint8_t*{
                if(address>=0x70000000 && address<0x70004000){
                    require(n<=0x70004000-address);
                    return s.scratch+(address-0x70000000);
                }
                require(n<=s.ram.size() && address<=s.ram.size()-n);
                return s.ram.data()+address;
            };
            if(s.pc==0x10204b0 || s.pc==0x4f9da0)std::memset(spanAt(dst),int(src&255),n);
            else std::memmove(spanAt(dst),spanAt(src),n);
            r[2]=r[4];s.pc=r[31];return true;
        }
        default:
            if(argv && r[31]==0x351b28 && s.pc==r[2]){
                // 351b18 reads the function at +4 and 351b28 follows +12.
                auto head=uint32_t(r[16]),node=head;
                for(unsigned i=0;i<256 && node && !(node&3) && node<=s.ram.size()-16;++i){
                    std::cerr<<"PAL registry "<<std::hex<<node<<" "<<s.read(node+4,4)<<std::dec<<"\n";
                    node=s.read(node+12,4);
                    if(node==head)break;
                }
            }
            if(argv && (r[31]==0x4340d0 || r[31]==0x4340f8)){
                // Both PAL loops walk next at +16, invoking +4 then +8.
                auto head=uint32_t(r[17]),node=head;
                for(unsigned i=0;i<256 && node && !(node&3) && node<=s.ram.size()-20;++i){
                    std::cerr<<"PAL callbacks "<<std::hex<<node<<" "<<s.read(node+4,4)<<" "<<s.read(node+8,4)<<std::dec<<"\n";
                    node=s.read(node+16,4);
                    if(node==head)break;
                }
            }
#ifdef CORE_PASS
            // Only dispatch additional static code after explicit host services.
            extern bool executeCatalog(Machine&);
            if(argv && executeCatalog(s)){if(profileDispatch)++catalogHits;return true;}
            if(argv && localStep.run(s))return true;
#endif
            if(argv)std::cerr<<"untranslated PC "<<std::hex<<s.pc<<" from "<<r[31]<<" args "<<r[4]<<" "<<r[5]<<" "<<r[6]<<" "<<r[7]<<std::dec<<std::endl;
#ifdef TT_DESKTOP
            if(argv)throw std::runtime_error("Untranslated CORE block");
#endif
            return false;
        }
        s.pc+=4;
        return true;
    }
    // Cooperative test: run the newly started worker to its first blocking wait.
    void checkWorker(Machine& s){
        require(started && !waiting);
        State parent=s;
        static_cast<State&>(s)=State{};
        s.pc=threadEntry;s.lo[4]=arg;s.lo[28]=gp;s.lo[29]=stack+1024-0x2a0;
        run(s);
        require(waiting);
        static_cast<State&>(s)=parent;
    }
    void run(Machine& s){
        try{
            auto last=s.bus.flips;
            const bool chain=argv && std::getenv("TT_CHAIN_EE");
            const bool snapshot=argv && std::getenv("TT_PROFILE_STATE");
            while(advance(s,chain?&last:nullptr)){
                if(argv && s.bus.flips!=last){
                    last=s.bus.flips;
#ifdef TT_DESKTOP
                    palLog::checkpoint(last,s.pc,unsigned(s.lo[31]),steps);
#endif
                    if(movieAudio.waiting())movieAudio.pump();
                    if(last%50==0 && std::getenv("TT_TIMINGS")){
                        std::ofstream timing("pal-timing.log",std::ios::app);
                        timing<<GetTickCount64()<<" ms flip "<<last<<" steps "<<steps<<"\n";
                        if(snapshot && last==400){
                            std::ofstream out("pal-profile-state.bin",std::ios::binary);
                            out.exceptions(std::ios::badbit|std::ios::failbit);
                            auto save=[&](auto& v){out.write(reinterpret_cast<const char*>(&v),sizeof v);};
                            save(s.pc);save(s.lo);save(s.hi);save(s.fp);save(s.acc);save(s.sa);
                            save(s.cond);save(s.control);save(s.special);save(s.vf);save(s.vi);save(s.scratch);
                            save(s.bus.vu0);save(s.bus.vu1);save(s.bus.vuData);save(s.bus.gs);
                            auto buffer=[&](const auto& v){
                                out.write(reinterpret_cast<const char*>(v.data()),v.size()*sizeof(v[0]));
                            };
                            buffer(s.ram);buffer(s.bus.vram);buffer(s.bus.rgb);
                        }
                        if(sampleDispatch)flushPc(last);
                        if(profileDispatch)
                            std::ofstream("pal-dispatch.log",std::ios::app)<<last<<" steps "<<steps
                                <<" race "<<raceHits<<" catalog "<<catalogHits<<" fields "<<s.video.fields
                                <<" delivered "<<fieldsDelivered<<"\n";
                        if(std::getenv("TT_TRACE_CADENCE"))
                            std::ofstream("pal-cadence.log",std::ios::app)<<last<<" "<<s.video.fields<<" "<<fieldsDelivered<<"\n";
                    }
                    // Loading saved data can exceed the old cumulative boot budget.
                    // Count transitions since the last completed field, including boot.
                    videoProgress=steps;
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
                    if(last<flipLimit && last==pauseField)pauseTest(s,last);
#endif
                    if(flipLimit && last>=flipLimit){
                        if(movieAudio.frames())
                            std::cerr<<"PSS at limit frames "<<movieAudio.frames()<<" submitted "<<movieAudio.submitted()
                                     <<" dropped "<<movieAudio.dropped()<<" waiting "<<movieAudio.waiting()<<"\n";
                        if(s.traceTransfers)
                            std::fprintf(stderr,"PAL slot124 %08x\n",uint32_t(s.read((table&0x1fffffff)+4*124,4)));
                        std::cerr<<"CORE capture limit "<<last<<std::endl;
#if defined(CORE_PASS) && !defined(TT_DESKTOP)
                        if(std::getenv("TT_CHECK_HEAP")){
                            extern int checkPalHeap(Machine&,Session&);
                            require(!checkPalHeap(s,*this));
                        }
#endif
                        break;
                    }
                }
            }
        }
        catch(const std::exception& e){
#ifdef TT_DESKTOP
            if(argv || !palLog::frame.load())palLog::checkpoint(s.bus.flips,s.pc,unsigned(s.lo[31]),steps);
#endif
            if(argv)logHistory(s);
            std::cerr<<"fault "<<std::hex<<s.pc<<" a0 "<<s.lo[4]<<" ra "<<s.lo[31]<<" steps "<<std::dec<<steps<<" "<<e.what()<<std::endl;throw;}
        std::cerr<<"stopped at "<<std::hex<<s.pc<<std::dec<<" after "<<steps-1<<" transitions\n";
    }
};
void loadSegments(Machine& s){
    PalFile elf("SCES_533.72",std::ios::binary);
    for(unsigned p:{0x54u,0x74u}){
        uint32_t h[8];
        elf.seekg(p);
        require(bool(elf.read(reinterpret_cast<char*>(h),sizeof h)));
        require(h[0]==1 && h[4]<=h[5] && uint64_t(h[2])+h[5]<=s.ram.size());
        elf.seekg(h[1]);
        require(bool(elf.read(reinterpret_cast<char*>(&s.ram[h[2]]),h[4])));
        std::fill_n(s.ram.begin()+h[2]+h[4],h[5]-h[4],0);
    }
}
void testFlow(bool stream=false){
    Machine boot;
    GraphicsBus::SceneWindow sceneWindow(boot.bus);
    loadSegments(boot);
    boot.pc=0x1000008;
    Session startup;
    startup.flipLimit=14;
    startup.run(boot);
    std::cerr<<"main "<<std::hex<<startup.mainContext.pc<<" return "<<startup.mainContext.lo[31]<<" packed "<<startup.compressed<<std::dec<<" sent "<<startup.sent<<std::endl;
    require(startup.mainPaused && startup.current==3 && boot.pc==0x1020cc4);
    startup.dispatch(boot,1);
    require(boot.pc==0x100cc88 && boot.read(0x1049c0c,4)==startup.noticeAddress && boot.read(startup.noticeAddress,4)==0x31786554 && !startup.noticeOpen && boot.dmaStat==0x270007 && boot.dmaCtrl==1 && boot.gifMode==4 && boot.vuReset==0x202 && boot.read(0x700020e4,2)==640 && boot.read(0x70002268,4)==512 && boot.video.configured && boot.video.fields==30 && startup.fieldsDelivered==29 && boot.read(0x700020b0,8)==1 && boot.read(0x70002110,4)==4 && !startup.held && boot.read(0x104e368,4)==0x104e1d0 && startup.dates==2 && !boot.read(0x102f738,8) && startup.enabled && boot.mode==0x382 && boot.compare==65535 && startup.installed==18 && startup.semas==14);
    require(startup.opens==2 && !startup.fileOpen && startup.cursor==startup.fileBytes);
    require(startup.rpc && startup.compressed==Session::temp+6 && startup.sent==16 && startup.cardInitialized && !startup.cardLock && startup.padBuffer==0x1043b00 && startup.moduleCount==5 && startup.dvdMode && startup.rebooted && startup.intcMask==37);
    require(startup.noticeQueued && startup.noticeLocked && boot.bus.images==4 && boot.bus.imageBytes==118016 && !boot.bus.pending);
    require(boot.read(startup.noticeAddress+16,2)==0x2800 && (boot.read(startup.noticeAddress+48,8)&16383)==0x2800);
    // Independent calculation of the PSMCT32 word placement, compared to the unrelocated Tex1.
    PalFile original("notice.tex",std::ios::binary);
    for(unsigned i=0;i<4;i++){
        unsigned desc=startup.noticeAddress+88+12*i;
        unsigned data=boot.read(desc,4),base=boot.read(desc+4,2);
        unsigned w=boot.read(desc+8,2),h=boot.read(desc+10,2);
        require(data>=startup.noticeAddress && base>=0x2800 && w && h);
        original.seekg(data-startup.noticeAddress);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned q=(x&1)|((y&1)<<1)|((x&6)<<1)|((y&6)<<3)|((x&8)<<3)|
                ((y&8)<<4)|((x&16)<<4)|((y&16)<<5)|((x&32)<<5)|((y>>5)<<11);
            uint32_t expected,actual;
            require(bool(original.read(reinterpret_cast<char*>(&expected),4)));
            std::memcpy(&actual,&boot.bus.vram.at(base*256+4*q),4);
            require(expected==actual);
        }
    }
    startup.checkWorker(boot);
    require(startup.scheduled && startup.noticeContext.pc==0x1020cc4 && boot.bus.flips==14);


    std::cerr<<"sprites "<<boot.bus.sprites<<" flips "<<boot.bus.flips<<" fields "<<startup.fieldsDelivered<<" flushes "<<startup.flushes<<" display "<<std::hex<<boot.bus.display[9]<<" rgba "<<boot.bus.gs[1]<<std::dec<<std::endl;
    auto page=boot.bus.display[9]&511;
    require(page==0 || page==160);
    if(!stream){
    std::ofstream frame("pal-frame.bmp",std::ios::binary);
    frame.write("BM",2);
    for(uint32_t n:{1310774u,0u,54u,40u,640u,0u-512,0x200001u,0u,1310720u,0u,0u,0u,0u})frame.write((char*)&n,4);
    frame.write(reinterpret_cast<char*>(&boot.bus.rgb[page/160*640*512]),1310720);
    frame.close();require(frame.good());
    }
    require(boot.pc==0x100cc88);
    require(startup.eeBuffer && startup.dmaHandlers[5] && boot.sifArmed);
    std::cerr<<"XInput connected: "<<startup.padDetected<<", IRX mapped: "<<startup.moduleCount<<", SIF packets after reset: "<<startup.sent<<std::endl;
    if(stream){
        require(startup.bytes==1855341 && boot.read(Session::temp,2)==257 && boot.lo[31]==0x1004430);
        auto loader=boot.lo[20];
        require(boot.read(loader+4,4)==Session::output && boot.read(loader+8,4)==5370984);
        _setmode(_fileno(stdout),_O_BINARY);
        require(std::fwrite(&boot.ram[Session::temp],1,6+startup.bytes,stdout)==6+startup.bytes);
        require(std::fflush(stdout)==0);
#ifndef CORE_PASS
        return;
#else
#ifdef TT_DESKTOP
        constexpr unsigned out=Session::output;
        paldisc::unpack({{&boot.ram[Session::temp+6],1855341}},{&boot.ram[out],5370984});
#else
        _setmode(_fileno(stdin),_O_BINARY);
        constexpr unsigned out=Session::output;
        require(bool(std::cin.read((char*)&boot.ram[out],5370984)));
#endif
        boot.pc=boot.lo[31];
        while(boot.pc!=0x10045c4 && startup.advance(boot)){}
        require(boot.pc==0x10045c4 && boot.lo[2]==1 && boot.lo[19]==loader);
        require(boot.read(loader+16,4)==128 && boot.read(loader+24,4)==128);
        auto image=boot.read(loader+28,4);
        require(image==out+260 && boot.read(loader+32,4)==5370984-260);
        require(boot.read(image+4,4)==0x100008);
        std::cerr<<"Live ELF loader: ISO -> CORE.TT -> 5370984 bytes, returned to "<<std::hex<<boot.pc<<std::dec<<std::endl;
        while(boot.pc!=0x1000604 && startup.advance(boot)){}
        require(boot.pc==0x1000604);
        require(boot.lo[2]==0x100008);
        require(!std::memcmp(&boot.ram[0x100000],&boot.ram[image+48],0x47c5b0));
        require(!std::memcmp(&boot.ram[0x57c600],&boot.ram[image+56+0x47c5b0],0xa2d7c));
        startup.run(boot);
        std::cerr<<"constructors "<<(startup.child?startup.child->constructors:0)<<" loader state "<<std::hex<<boot.pc<<" ra "<<boot.lo[31]<<" a0 "<<boot.lo[4]<<" v0 "<<boot.lo[2]<<std::dec<<std::endl;
        require(startup.current==1 && startup.noticeDeleted && boot.bus.flips>=126);
        std::cerr<<"Live ELF verified both CORE segments and notice thread exit, flips "<<boot.bus.flips<<std::endl;
        require(startup.child && startup.child->checkedFrame && startup.child->constructors==308 && startup.child->priorPackets==6 && startup.child->sent>=6 && startup.child->workers.size()>=2 && startup.child->workers.front().running && startup.child->workers[1].running && startup.child->rpc && startup.child->dvdMode);
        auto& core=boot;
        auto& game=*startup.child;
#ifdef TT_DESKTOP
        if(game.flipLimit && boot.bus.flips<game.flipLimit)
            throw std::runtime_error("Desktop test ended before the requested field");
#endif
        std::cerr<<"CORE SMODE2 "<<std::hex<<core.bus.display[2]<<" DISPFB2 "<<core.bus.display[9]
                 <<" DISPLAY2 "<<core.bus.display[10]<<std::dec<<std::endl;
        std::cerr<<"CORE GIF packets "<<core.bus.packets-game.initialPackets
                 <<" images "<<core.bus.images-game.initialImages
                 <<" sprites "<<core.bus.sprites-game.initialSprites
                 <<" flips "<<core.bus.flips-game.initialFlips<<std::endl;
        std::cerr<<"CORE triangles "<<core.bus.triangles<<" degenerate "<<core.bus.degenerate<<std::endl;
        require(game.volumeReads>=2 && game.volumeReadBytes>=154880 && game.pvdSum==0xe1beb7);
        constexpr unsigned lengths[]={46353,12860,1017,172524,589,2270,745,6784,212,5744};
        static_assert(std::size(lengths)==std::tuple_size_v<decltype(game.startupStreams)>);
        require(game.streams.size()>=72 && game.streamed>=1019176);
        for(unsigned i=0;i<std::size(lengths);i++){
            const auto& current=game.streams[i];
            const auto& saved=game.startupStreams[i];
            auto file=saved.closed?saved:Session::ClosedStream{current.length,current.cursor,current.closed};
            require(file.length==lengths[i] && file.cursor==file.length && file.closed);
        }
        std::cerr<<"PDISTR transferred "<<game.streamed<<" bytes\n";
        std::cerr<<"CORE TT.VOL reads "<<game.volumeReads<<" bytes "<<game.volumeReadBytes<<"\n";
        require(game.fieldsDelivered>=2 && game.cardInitialized && game.moduleCount>=14 && game.sent>=380);
        require(game.spuPackets>0 && game.soundRam.transfers>=5);
        require(game.soundRam.firstAddress==0xa7040 && game.soundRam.firstLength==4976);
        require(game.pendingBgm.size()>=2 && game.pendingBgm[0]==0 && game.pendingBgm[1]==1);
        require(game.dbcBuffer && game.dbcChannels[0].first && game.dbcChannels[1].first && game.cdStatusBuffer);
        require(game.workers.size()>=10 && game.workers[9].running);
        std::cerr<<"CORE mapped "<<game.moduleCount<<" modules, SIF "<<game.sent<<" packets, GS clear strips "<<core.bus.clearStrips<<std::endl;
        std::cerr<<"CORE video fields "<<game.fieldsDelivered<<" timer interrupts "<<game.timerIRQs<<std::endl;
        std::cerr<<"CORE DS2U_D reports "<<game.dbcChannels[0].seq<<" linked "<<game.dbcChannels[0].linked<<std::endl;
        for(unsigned ch=0;ch<2;ch++){
            unsigned bytes=core.bus.uploaded[ch]-game.initialUpload[ch];
            unsigned src=ch?0x59f290:0x61c300;
            require(bytes==(ch?0x3ff0u:0x920u));
            require(!std::memcmp(ch?core.bus.vu1.data():core.bus.vu0.data(),&core.ram[src],bytes));
            std::cerr<<"CORE VIF"<<ch<<" verified "<<bytes<<" bytes\n";
        }
        require(game.serviceWorker.running && game.waiting);
        // Isolated input probe after the live run. Never resume this machine.
        if(std::getenv("TT_TEST_DBC")){
            auto& c=game.dbcChannels[0];
            require(c.linked && core.read(0x78abd4,4)==1);
            auto checkRead=[&](WORD buttons,unsigned expected){
                XINPUT_GAMEPAD sample{};
                sample.wButtons=buttons;
                ++c.seq;
                pad::publishDbc(core,(c.seq&1)?c.second:c.first,c.seq,&sample);
                core.pc=0x4e1518;
                core.lo[4]=0;core.lo[5]=0x1fff000;core.lo[31]=0;
                core.lo[29]=0x1ffe000;
                core.store(0x1fff000,4,0);
                for(unsigned n=0;core.pc && n<4096;++n)require(game.advance(core));
                require(!core.pc && core.lo[2]==6 && core.read(0x1fff000,2)==expected);
                std::cerr<<"CORE pad read "<<std::hex<<expected<<std::dec<<std::endl;
            };
            checkRead(0,0xffff);
            checkRead(XINPUT_GAMEPAD_DPAD_DOWN,0xffbf);
            checkRead(0,0xffff);
            checkRead(XINPUT_GAMEPAD_A,0xbfff);
            checkRead(0,0xffff);
        }
        return;
#endif
    }
    if(presentFrame)return;
    // Independent padRead test on the guest port opened by the boot sequence.
    State savedPad=boot;
    XINPUT_GAMEPAD samplePad{};
    pad::Sample sampled;
    XINPUT_GAMEPAD tap{},report{};
    tap.wButtons=XINPUT_GAMEPAD_A;
    sampled.update(&tap);
    tap.wButtons=0;
    sampled.update(&tap);
    require(sampled.take(report) && report.wButtons==XINPUT_GAMEPAD_A);
    require(sampled.take(report) && !report.wButtons);
    sampled.update(nullptr);
    require(!sampled.take(report));
    pad::publishDbc(boot,0x300000,1,&samplePad);
    require(boot.read(0x30001c,2)==0xffff);
    samplePad.wButtons=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_DPAD_UP;
    pad::publishDbc(boot,0x300080,2,&samplePad);
    require(boot.read(0x30009c,2)==0xbfef && boot.read(0x3000fc,4)==2);
    XINPUT_GAMEPAD released{};
    pad::publishDbc(boot,0x300000,3,&released);
    require(boot.read(0x30001c,2)==0xffff && boot.read(0x30007c,4)==3);
    pad::publish(boot,startup.padBuffer,30,&samplePad);
    boot.pc=0x1016fd0;boot.lo[4]=boot.lo[5]=boot.lo[31]=0;boot.lo[6]=0x300000;
    startup.run(boot);
    require(!boot.pc && boot.lo[2]==8 && boot.read(0x300002,2)==0xbfef);
    static_cast<State&>(boot)=savedPad;
    pad::publish(boot,startup.padBuffer,31,nullptr);
    boot.pc=0x1017048;boot.lo[4]=boot.lo[5]=boot.lo[31]=0;
    startup.run(boot);
    require(!boot.pc && !boot.lo[2]);
    static_cast<State&>(boot)=savedPad;
    // Independent ROM version probe, entered explicitly after the startup test.
    boot.pc=0x101a070;
    boot.lo[31]=0;
    auto savedStack=boot.lo[29];
    startup.run(boot);
    require(boot.pc==0x1025ef0 && boot.lo[5]==1);
    require(!std::memcmp(&boot.ram.at(boot.lo[4]),"rom0:ROMVER",12));
    boot.lo[2]=UINT64_MAX; // File unavailable
    boot.pc=boot.lo[31];
    startup.run(boot);
    require(!boot.pc && boot.lo[29]==savedStack && boot.lo[2]==0x10369a8 && !boot.read(boot.lo[2],1));
    require(boot.read(0x1049c80,4)==0x10563f0 && boot.read(0x1049c84,4)==startup.heapEnd);
    require(boot.timerReads==1 && startup.flushes==13+boot.bus.sprites && startup.copies==3);
    require(!std::memcmp(&boot.ram[0x76000],&boot.ram[0x1037630],0x740));
    require(boot.read(0x1036e48,4)==Session::table);
    require(boot.read(0x1036e60,4)==1 && boot.read(0x1036e64,4)==2);
    require(startup.heapStart==0x10563ec && startup.heapEnd>startup.heapStart);

    for(unsigned ch:{0u,1u}){
        unsigned size=ch?0x3ff0:0x920,src=ch?0x102f980:0x1042480;
        require(boot.bus.uploaded[ch]==size && !startup.dmaLock[ch]);
        require(!std::memcmp(ch?boot.bus.vu1.data():boot.bus.vu0.data(),&boot.ram[src],size));
        std::cerr<<"VIF"<<ch<<" verified "<<size<<" bytes\n";
    }
    Machine core;
    loadSegments(core);
    PalFile input("CORE.TT",std::ios::binary);
    require(bool(input.read(reinterpret_cast<char*>(&core.ram[0x1049c40]),64)));
    core.lo[4]=0x1049c40;
    core.lo[5]=64;
    core.lo[29]=0x1ff7000;
    core.lo[31]=0x1005580;
    core.pc=0x1005848;
    Session prefix;
    prefix.run(core);
    require(core.pc==0x1005580 && core.lo[29]==0x1ff7000);
    require(core.lo[2]==core.read(0x1ff6fd0,2));
    std::cerr<<"Header return (u16): "<<core.lo[2]<<"\n";

    constexpr unsigned size=1855359,source=0x200000,dest=0x500000,desc=0x180000;
    input.seekg(0);
    require(bool(input.read(reinterpret_cast<char*>(&core.ram[source]),size)));
    core.store(desc,4,source);
    core.store(desc+4,4,size);
    constexpr unsigned obj=desc+0x100;
    core.store(obj,4,desc);
    core.store(obj+4,4,0);
    core.store(obj+8,4,0);
    core.lo[4]=obj;
    core.lo[31]=0;
    core.pc=0x1004338;
    Session payload;
    payload.run(core);
    require(core.pc==0x100cc88 && payload.compressed==dest+6);
    require(core.read(dest,2)==257 && core.ram[dest+size-12]==0xa5);
    require(core.read(obj+4,4)==Session::output && core.read(obj+8,4)==5370984);
    {
        core.ram[source+64]^=1;
        core.lo[4]=desc;
        core.lo[31]=0;
        core.pc=0x10056a0;
        Session damaged;
        damaged.run(core);
        require(core.pc==0 && core.lo[2]==0);
        return;
    }
}

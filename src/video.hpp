#pragma once
#include <chrono>
#include <cstdint>
#include <stdexcept>
struct PalVideo {
    using ns=std::chrono::nanoseconds;
    static constexpr ns period=std::chrono::milliseconds(20);
    // A scanout may span more than one PAL field. Rebase at a machine
    // transition instead of waiting for an unsigned counter to wrap.
    static constexpr ns scanoutInterval(uint64_t previous,uint64_t current){
        return current>previous && current-previous<=50
            ? period*static_cast<int64_t>(current-previous) : ns::zero();
    }
    ns phase{};
    uint64_t fields=0,mask=0;
    bool frameMode=false,pending=false,interlaced=true,configured=false;
    void advance(ns dt){
        if(dt.count()<0)throw std::invalid_argument("negative interval");
        auto events=dt/period;
        phase+=dt%period;
        if(phase>=period){phase-=period;++events;}
        fields+=events;
        if(events)pending=true;
    }
    void idleUntilField(){advance(period-phase);}
    uint64_t csr()const{
        return (pending?8ull:0ull)|((interlaced && (fields&1))?0x2000ull:0ull);
    }
    void write(uint64_t bits){
        if(bits&0x200){pending=false;configured=false;mask=0;}
        if(bits&8)pending=false;
    }
    bool irq()const{return pending && !(mask&0x800);}
};


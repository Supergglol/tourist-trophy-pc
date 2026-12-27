#pragma once
#include <array>
#include <cstdint>
#include <utility>

// Thread IDs and semaphore IDs are separate namespaces. A wakeup is consumed
// only by SleepThread. It never grants a semaphore owned by another thread.
class WaitQueue {
    struct Entry {
        unsigned semaphore=0, pending=0;
        bool sleeping=false;
        uint64_t order=0;
    };
    std::array<Entry,256> entries{};
    uint64_t next=0;
public:
    bool hasWaiters(unsigned sema)const{
        for(const auto& e:entries)if(e.semaphore==sema)return true;
        return false;
    }
    bool ready(unsigned id)const{
        const auto& e=entries.at(id);
        return !e.sleeping && !e.semaphore;
    }
    void sleep(unsigned id){
        auto& e=entries.at(id);
        if(e.pending)--e.pending;
        else e.sleeping=true;
    }
    void wake(unsigned id){
        auto& e=entries.at(id);
        if(e.sleeping)e.sleeping=false;
        else ++e.pending;
    }
    unsigned cancel(unsigned id){return std::exchange(entries.at(id).pending,0u);}
    void terminate(unsigned id){entries.at(id)={};}
    void wait(unsigned id,unsigned sema){
        auto& e=entries.at(id);
        e.semaphore=sema;e.order=++next;
    }
    unsigned grant(unsigned sema){
        unsigned first=0;
        for(unsigned i=1;i<entries.size();i++)
            if(entries[i].semaphore==sema && (!first || entries[i].order<entries[first].order))first=i;
        if(first)entries[first].semaphore=0;
        return first;
    }
};

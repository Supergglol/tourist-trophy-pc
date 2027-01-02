#pragma once
#include "pal_card.hpp"

// File RPCs only. MCSERV 0x848/0x898/0x974 still publishes the completion
// packet for an empty read. 0xa54/0xa90 and 0xba8 skip MCMAN altogether.
inline bool palCardNeedsMount(unsigned op,unsigned size,unsigned head){
    if(op==5 || op==13)return size!=0;
    if(op==6)return size!=0 || head!=0;
    return true;
}

// MCSERV 0xf64 fetches a 64-byte EE record into IOP scratch at 0x1390
// before invoking MCMAN export 16 with the full flags word on the stack.
inline int palCardSetInfoRpc(PalCard& card,unsigned port,unsigned slot,
                             const std::string& path,unsigned flags,const unsigned char* info){
    memcpy(card.rpcScratch.data(),info,64);
    if(port || slot)return -12;
    return card.setInfo(path,card.rpcScratch.data(),flags);
}

// 0xc94 calls MCMAN with the unmodified path, then 0xcec transfers
// 0x400 bytes regardless of the return code.
inline int palCardChangeDirRpc(PalCard& card,unsigned port,unsigned slot,
                              const std::string& path,unsigned char* destination){
    int rc=port || slot?-12:card.changeDirectory(path);
    memcpy(destination,card.rpcScratch.data(),1024);
    return rc;
}

// MCSERV 0xf10 -> MCMAN export 13. The path at +0x14 is normalized
// by the same decoder as Open and GetDir. Only port 0 slot 0 is mounted.
inline int palCardDeleteRpc(PalCard& card,unsigned port,unsigned slot,
                            const std::string& path,unsigned flags){
    if(port || slot)return -12;
    return card.erase(path,flags);
}

// MCSERV 0xee4 passes port, slot and the unmodified path at +0x14.
inline int palCardEntrySpaceRpc(const PalCard& card,unsigned port,unsigned slot,
                                const std::string& path){
    if(port || slot)return -12;
    return card.entrySpace(path);
}

// MCSERV 0xb3c. A zero request never calls MCMAN. Count-only queries do
// not reference EE memory. Validate only the records actually sent by DMA.
template<class Destination>
int palCardListRpc(PalCard& card,const std::string& path,unsigned mode,int count,
                   Destination destination,unsigned port=0,unsigned slot=0){
    // 0xba8 branches directly to 0xc44 before inspecting the card or path.
    if(!count)return 0;
    if(port || slot)return -12;
    mode&=0xffffu;
    if(count<0)return card.list(path,mode,-1,nullptr);
    auto& record=card.rpcScratch;
    for(int i=0;i<count;++i){
        int rc=card.list(path,mode,1,record.data());
        if(rc<=0)return rc<0?rc:i;
        memcpy(destination(unsigned(i)*64),record.data(),64);
        mode=1;
    }
    return count;
}

// MCSERV 0x7ac. The EE callback copies both unaligned spans from the
// completion packet. Only complete cache lines reach the destination by DMA.
template<class Destination>
int palCardReadDmaRpc(PalCard& card,int fd,unsigned address,unsigned size,
                      Destination destination,unsigned char* completion){
    std::array<unsigned char,192> packet{};
    const unsigned head=size<=64?size:(-address&63u);
    const unsigned body=(size-head)&~63u;
    const unsigned tail=size-head-body;
    unsigned first=0,last=0,firstAddr=0,lastAddr=tail?address+head+body:0;
    auto finish=[&](int result){
        const unsigned header[]={first,last,firstAddr,lastAddr};
        static_assert(sizeof header==16);
        memcpy(packet.data(),header,sizeof header);
        memcpy(completion,packet.data(),packet.size());
        return result;
    };
    if(head){
        int rc=card.transfer(fd,packet.data()+16,head,false);
        if(rc<0)return finish(rc);
        firstAddr=address;
        first=unsigned(rc);
        if(first<head)return finish(rc);
    }
    auto& scratch=card.rpcScratch;
    for(unsigned done=0;done<body;){
        unsigned chunk=std::min(body-done,8192u);
        int rc=card.transfer(fd,scratch.data(),chunk,false);
        if(rc<0)return finish(rc);
        unsigned aligned=unsigned(rc)&~63u;
        // 0x934 submits the aligned part of the actual read, including at EOF.
        // A short read can leave the entire requested EE span untouched.
        if(aligned)memcpy(destination(address+head+done,aligned),scratch.data(),aligned);
        if(unsigned(rc)<chunk){
            last=unsigned(rc)-aligned;
            if(last){
                lastAddr=address+head+done+aligned;
                memcpy(packet.data()+80,scratch.data()+aligned,last);
            }
            return finish(int(head+done)+rc);
        }
        done+=chunk;
    }
    if(tail){
        int rc=card.transfer(fd,packet.data()+80,tail,false);
        if(rc<0)return finish(rc);
        last=unsigned(rc);
    }
    return finish(int(head+body+last));
}

inline int palCardReadRpc(PalCard& card,int fd,unsigned address,unsigned size,
                          unsigned char* dst,unsigned char* completion){
    return palCardReadDmaRpc(card,fd,address,size,[&](unsigned target,unsigned){
        return dst+(target-address);
    },completion);
}

// MCSERV 0xa30 writes the inline prefix first, then pulls up to 8 KiB per
// transfer. A later error does not rewind successful MCMAN writes.
template<class Source>
int palCardWriteDmaRpc(PalCard& card,int fd,unsigned char* prefix,unsigned head,
                       Source source,unsigned size){
    if(head){
        int rc=card.transfer(fd,prefix,head,true);
        if(rc!=int(head))return rc;
    }
    for(unsigned done=0;done<size;){
        unsigned chunk=std::min(size-done,8192u);
        // 0xac8 fetches just this chunk, only after 0xa70 accepted the prefix.
        memcpy(card.rpcScratch.data(),source(done,chunk),chunk);
        int rc=card.transfer(fd,card.rpcScratch.data(),chunk,true);
        if(rc<0)return rc;
        if(unsigned(rc)!=chunk)return int(head+done)+rc;
        done+=chunk;
    }
    return int(head+size);
}

inline int palCardWriteRpc(PalCard& card,int fd,unsigned char* prefix,unsigned head,
                           unsigned char* src,unsigned size){
    return palCardWriteDmaRpc(card,fd,prefix,head,[&](unsigned offset,unsigned){
        return src+offset;
    },size);
}

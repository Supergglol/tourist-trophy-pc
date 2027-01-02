#pragma once
#include <cstdint>
#include <array>
#include <span>
namespace gsCompute {
enum Pass : unsigned { AlphaZ=1, Shade, CopyZ, Output, Light, BothFields };
struct Strip { unsigned u,du,v,dv; };
struct Batch {
    unsigned pass,page,offset,z;
    Strip strips[20];
};
bool dispatch(const Batch&,uint8_t* vram,uint32_t* rgb);
using Road=std::array<unsigned,32>;
bool roads(std::span<const Road>,unsigned pitch,unsigned pages,uint8_t* vram,bool late=false);
// Each private GS lane owns a 4 MiB slice of the joint dispatch.
inline thread_local unsigned sampleIndex=0;
inline thread_local int gridX=0,gridY=0;
bool parallelGeometry();
void beginRoadGroup(unsigned workers);
void leaveRoadGroup();
inline thread_local bool sampleGeometry=false;
bool prepareGeometry();
// Only the private sample may defer reads. All page intervals are half-open.
inline thread_local bool pending=false;
struct RetrySample {};
struct SyncStats { unsigned submissions=0,reads=0,pages=0; double waitMs=0; };
inline thread_local SyncStats sync;
void resolvePages();
void resolveDepth(unsigned first,unsigned last);
void discardPages();
bool conflicts(unsigned first,unsigned last);
bool maskPage(unsigned page,unsigned keep,unsigned bits);
void alphaToDepth(unsigned depth,unsigned z);
void shadeScene(const Batch&);
struct Counters { unsigned completed=0,failed=0,triangles=0; };
inline thread_local Counters counters;
}

namespace gsCompute {
inline constexpr unsigned planeWords=640*512+640*256+192+4;
struct GridSession;
bool prepareGrid();
GridSession* beginGrid();
uint32_t* mappedGrid(GridSession*);
void sendPlane(GridSession*,const uint32_t*);
bool combineGrid(GridSession*,uint32_t* pixels,unsigned* hits);
}

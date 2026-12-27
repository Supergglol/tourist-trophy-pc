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
bool roads(std::span<const Road>,unsigned pitch,unsigned pages,uint8_t* vram);
struct Counters { unsigned completed=0,failed=0,triangles=0; };
inline thread_local Counters counters;
}

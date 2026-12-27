#pragma once
#include "graphics_bus.hpp"
#include <fstream>

namespace frameCapture {
// Local, same-build snapshots only. No pointers or container metadata.
constexpr uint32_t magic=0x31524654;
template<class IO> void initial(GraphicsBus& g,IO io){
    io(g.flips);io(g.gs);io(g.display);io(g.first);io(g.uv0);io(g.paired);
    io(g.light);io(g.stripCount);io(g.strip);io(g.pending);
    io(g.vu1);io(g.vuData);io(g.vifRow);io(g.vifItop);io(g.vuTransform);
    io(g.vuTransformReady);io(g.vifBase);io(g.vifOffset);io(g.vifTop);
    io(g.vifMask);io(g.vifCycle);io(g.secondBuffer);io(g.path3Masked);
    io(g.vram);io(g.rgb);
}
template<class T> auto bytes(T& v){
    if constexpr(requires { v.data();v.size(); })return std::as_writable_bytes(std::span(v));
    else return std::as_writable_bytes(std::span(&v,1));
}
}

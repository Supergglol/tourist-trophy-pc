#pragma once
#include "graphics_bus.hpp"
#include <fstream>
inline void writeFieldBmp(GraphicsBus* g,const char* path){
    unsigned page=g->display[9]&511;
    GraphicsBus::check(page==0 || page==160);
    std::ofstream out(path,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    uint16_t signature=0x4d42;
    uint32_t header[]={54+640*512*4,0,54,40,640,512,0x200001,0,640*512*4,0,0,0,0};
    out.write(reinterpret_cast<char*>(&signature),2);
    out.write(reinterpret_cast<char*>(header),sizeof(header));
    bool field=(g->display[2]&3)==3 && ((g->display[10]>>44)&2047)==511 && (g->gs[0x40]>>48&2047)==255;
    std::vector<uint32_t> scratch;
    auto pixels=g->scanoutPixels(scratch);
    for(int y=511;y>=0;--y){
        auto line=pixels+640*(field?y/2:y);
        out.write(reinterpret_cast<const char*>(line),640*4);
    }
    out.close();
}

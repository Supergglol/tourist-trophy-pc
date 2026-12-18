#include "../src/graphics_bus.hpp"
#include <iostream>
int main(){
    GraphicsBus bus;
    std::array<uint8_t,96> ram{};
    auto put=[&](unsigned p,uint64_t v){std::memcpy(&ram.at(p),&v,8);};
    put(16,0x1000000000008001ull);put(24,14);
    put(32,0x12345678);put(40,0x4c);
    uint32_t gif[]={0x101,16,2,0};
    bus.transfer(2,gif,ram,{});
    GraphicsBus::check(bus.gs[0x4c]==0x12345678 && bus.packets==1 && gif[0]==1 && gif[1]==48 && !gif[2]);
    put(0,0x70000002);put(8,0x5000000200000000ull);
    put(32,99);
    uint32_t chain[]={0x145,0,0,0};
    bus.transfer(1,chain,ram,{});
    GraphicsBus::check(bus.gs[0x4c]==99 && bus.packets==2 && chain[3]==48);
    uint32_t bad[]={0x101,80,2,0};
    try{bus.transfer(2,bad,ram,{});return 1;}catch(const std::runtime_error&){}
    std::cout<<"GIF PACKED A+D, VIF1 DIRECT and invalid range passed\n";
}

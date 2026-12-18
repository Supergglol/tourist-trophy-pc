#include "../src/video.hpp"
#include <iostream>
using namespace std::chrono_literals;
int main(){
    PalVideo v;
    v.advance(20ms-1ns);
    if(v.fields || v.csr())return 1;
    v.advance(1ns);
    if(v.fields!=1 || v.csr()!=0x2008 || !v.irq())return 2;
    v.mask=0x800;
    if(v.irq() || !v.pending)return 3;
    v.write(8);
    if(v.csr()!=0x2000)return 4;
    v.advance(7ms);
    v.idleUntilField();
    if(v.fields!=2 || v.csr()!=8 || v.phase!=0ns)return 5;
    for(int i=0;i<100000;i++)v.advance(600us);
    if(v.fields!=3002 || v.phase!=0ns)return 6;
    v.write(0x200);
    if(v.pending || v.mask)return 7;
    std::cout<<"PAL field cadence, phase, mask, acknowledgement and reset passed\n";
}

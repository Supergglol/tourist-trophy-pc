#include "../src/runtime/machine.hpp"
int main(){
    Machine m;
    for(unsigned width:{4u,8u})for(unsigned off=0;off<width;off++){
        unsigned dest=width*256+off*32+off;
        uint64_t reg=0xfedcba9887654321ull;
        m.merge(dest+width-1,reg,width==4?42:44);
        m.merge(dest,reg,width==4?46:45);
        require(m.read(dest-1,1)==0xa5 && m.read(dest+width,1)==0xa5);
        for(unsigned j=0;j<width;j++)require(m.read(dest+j,1)==((reg>>(8*j))&255));
        uint64_t result=0;
        m.merge(0x20000000+dest+width-1,result,width==4?34:26);
        m.merge(0x20000000+dest,result,width==4?38:27);
        require(result==(width==4?0xffffffff87654321ull:reg));
    }
}

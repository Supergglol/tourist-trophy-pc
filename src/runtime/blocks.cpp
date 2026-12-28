#include "machine.hpp"
// Private storage following the copied text and lookup tables. The guest
// addresses are KSEG0 aliases of RAM, not bytes in the original executable.
static uint32_t palKernelData(uint32_t addr){
    // EUR syscall frame and the 48-byte frame below it used by 800751a8.
    if(addr>=0x80019400u && addr<0x80019440u)return addr-0x80000000u;
    if((addr>=0x800747a8u && addr<0x80074830u) ||
       (addr>=0x80076740u && addr<0x80076c60u))return addr-0x80000000u;
    return addr;
}
#include "blocks.inc"

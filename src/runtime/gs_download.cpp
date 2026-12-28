#include "gs_download.hpp"

// Local-to-host PSMCT32/24/16 and PSMZ32/24. Coordinates address pixels, while
// MADR and QWC describe the linear DMA destination in EE memory.
void downloadGs32(const GraphicsBus& bus,std::span<uint32_t> regs,
                         std::span<uint8_t> ram,std::span<uint8_t> scratch){
    GraphicsBus::sceneBarrier();
    auto check=[](bool ok){if(!ok)throw std::runtime_error("invalid GS readback");};
    check(regs.size()>=3 && (regs[0]&0x10d)==0x100 && bus.gs[0x53]==1);
    auto bitblt=bus.gs[0x50],pos=bus.gs[0x51],size=bus.gs[0x52];
    unsigned base=bitblt&16383,pitch=bitblt>>16&63,fmt=bitblt>>24&63;
    unsigned x=pos&2047,y=pos>>16&2047,w=size&4095,h=size>>32&4095;
    check((fmt<=2 || fmt==48 || fmt==49) && !(pos>>59&3) && pitch && w && h && x+w<=pitch*64 && y+h<=2048);
    unsigned pixelBytes=fmt==2?2:4-(fmt&1);
    auto out=regs[1]>>31?scratch:ram;
    unsigned offset=regs[1]&0x7fffffff,bytes=(regs[2]&65535)*16;
    check(!(offset&15) && bytes==w*h*pixelBytes && offset<=out.size() && bytes<=out.size()-offset);
    // Verify the surface fits before modifying the destination.
    check(base+32*((y+h-1)/(fmt==2?64:32)*pitch+(x+w-1)/64+1)<=16384);
    auto dst=out.data()+offset;
    for(unsigned row=0;row<h;++row)for(unsigned col=0;col<w;++col){
        auto src=(fmt==2?GraphicsBus::byte16:GraphicsBus::byte32)(base,pitch,x+col,y+row);
        if(fmt>=48)src^=6144;
        std::memcpy(dst,bus.vram.data()+src,pixelBytes);
        dst+=pixelBytes;
    }
    regs[1]+=bytes;regs[2]=0;regs[0]&=~256u;
}

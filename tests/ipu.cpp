#include "../src/runtime/machine.hpp"
#include "../src/runtime/mpeg_coeff.hpp"
#include "../src/runtime/vu_skin.hpp"

int main(){
    static_assert(eeOrder(0x7fffffff)>eeOrder(0x7f800000));
    static_assert(eeOrder(0xffffffff)<eeOrder(0xff7fffff));
    static_assert(eeOrder(0x807fffff)==eeOrder(0x00000007));
    static_assert(eeOrder(0x80000000)==eeOrder(0));
    static_assert(eeOrder(0xbf800000)<eeOrder(0x00800000));
    Machine m;
    auto vectorWord=[&](unsigned q,unsigned lane,uint32_t value){
        m.store(0x11004000+q*16+lane*4,4,value);
    };
    for(unsigned i=0;i<4;++i)vectorWord(i,i,0x3f800000);
    vectorWord(3,0,0x3f800000);
    // The VIF weight stream can occupy slot 242. It must not scale vertices.
    vectorWord(242,0,80);
    m.vf[4][0]=std::bit_cast<uint32_t>(0.5f);
    vectorWord(128,0,4);vectorWord(129,1,127);
    vectorWord(131,1,255);
    skinVertex(m,true);
    require(m.vf[2][0]==0x40400000 && m.vf[3][1]==0x3f800000 && m.vi[8]==132);
    vectorWord(132,0,8);vectorWord(135,1,255);
    skinVertex(m,false);
    require(m.vf[2][0]==0x40a00000 && m.vi[8]==136);
    m.vf[4][0]=std::bit_cast<uint32_t>(0.25f);
    skinVertex(m,true);
    require(m.vf[2][0]==std::bit_cast<uint32_t>(2.f) && m.vi[8]==132);
    // Two batches separated by a VIF0 interrupt and EE acknowledgement.
    uint32_t upload[]={0x01000104,0x6a020080,0x027f00ff,0x00000403,
                       0x80000000,0x01000101,0x6201c080,0x11};
    std::memcpy(m.ram.data()+0x1800,upload,sizeof upload);
    m.dmaCtrl=1;
    m.store(0x10008010,4,0x1800);
    m.store(0x10008020,4,2);
    m.store(0x10008000,4,0x100);
    require(m.read(0x10003800,4)==0xc00 && m.read(0x11004800,4)==0xffffffff);
    require(m.read(0x11004840,4)==2 && m.read(0x11004848,4)==4);
    m.store(0x10003810,4,8);
    require(!m.read(0x10003800,4) && m.read(0x11004800,4)==17 && (m.dmaStat&1));
    uint32_t weightsVif[]={0x01000104,0x6f020082,0x0010002f,0xea024083,0x04ffff00,0x0000ff08};
    m.bus.vif(0,{reinterpret_cast<const uint8_t*>(weightsVif),sizeof weightsVif});
    require(m.read(0x11004820,4)==120 && m.read(0x11004824,4)==8);
    require(m.read(0x11004860,4)==128 && m.read(0x11004834,4)==255 && m.bus.vif0IRQ);
    m.store(0x10003810,4,8);
    auto enable=m.read(0x1000f520,4);
    m.store(0x1000f590,4,enable|0x10000);
    require(m.read(0x1000f520,4)==(enable|0x10000));
    for(unsigned channel:{0x1000b000u,0x1000b400u}){
        m.store(channel+16,4,channel);
        m.store(channel+32,4,8);
        require(m.read(channel+16,4)==channel && m.read(channel+32,4)==8);
        m.store(channel,4,0);
    }
    m.store(0x1000f590,4,enable);
    m.store(0x10002010,4,0x40000000);
    m.store(0x10002000,4,0);
    m.store(0x10002000,4,0xffffffff90000000ull);
    require(!m.read(0x10002010,4));
    unsigned offset=0;
    for(unsigned cmd:{0x50000000u,0x58000000u,0x60000000u}){
        unsigned size=cmd==0x60000000?32:64;
        for(unsigned j=0;j<size;j+=8)
            m.store(0x10007010+(j&8),8,0x0101010101010101ull*(offset+j));
        require((m.read(0x10002010,4)&15)==size/16);
        m.store(0x10002000,4,cmd);
        require(!m.read(0x10002010,4));
        offset+=size;
    }
    for(unsigned i=0;i<offset;++i)require(m.ipuTables[i]==(i&~7u));
    static_assert(mpeg::matrixSlot[8]==2 && mpeg::matrixSlot[16]==3 &&
                  mpeg::matrixSlot[2]==5 && mpeg::matrixSlot[63]==63);
    // SETIQ must retain the trailing partial quadword for the next command.
    for(unsigned bit:{3u,96u,127u}){
        m.store(0x10002000,4,bit);
        for(unsigned j=0;j<80;j+=8)
            m.store(0x10007010+(j&8),8,0x0706050403020100ull+0x0101010101010101ull*j);
        m.store(0x10002000,4,0x58000000);
        for(unsigned i=0;i<64;i++){
            unsigned p=i+bit/8;
            require(m.ipuTables[64+i]==uint8_t(((p<<8)|(p+1))>>(8-bit%8)));
        }
        require(m.ipuBytes==16 && m.ipuBit==bit && m.ipuInput[0]==64);
    }
    m.store(0x10002000,4,0);
    for(unsigned i=0;i<160;i++)m.ram[0x1000+i]=uint8_t(i);
    m.store(0x10002000,4,0x40000000);
    require(m.read(0x10002010,4)&0x80000000u);
    m.store(0x1000b410,4,0x1000);
    m.store(0x1000b420,4,10);
    m.store(0x1000b400,4,0x101);
    require(m.read(0x10002000,4)==0x00010203 && m.read(0x1000b420,4)==2);
    for(unsigned i=1;i<=32;++i){
        m.store(0x10002000,4,0x40000008);
        require(m.read(0x10002000,4)==0x00010203+i*0x01010101);
    }
    require((m.dmaStat&16) && !(m.read(0x1000b400,4)&256));
    m.store(0x10002000,4,0x40000004);
    require(m.read(0x10002000,4)==0x02122232);
    // Split a constant intra macroblock in the second luma DC code.
    m.store(0x10002000,4,121);
    const char* stream="10010" "10010" "10010" "10010" "0010" "0010";
    std::fill_n(m.ram.data()+0x2000,32,0);
    for(unsigned i=0;stream[i];++i)
        m.ram[0x2000+(121+i)/8]|=(stream[i]-'0')<<(7-(121+i)%8);
    auto feed=[&](unsigned addr){
        m.store(0x1000b410,4,addr);
        m.store(0x1000b420,4,1);
        m.store(0x1000b400,4,0x101);
    };
    feed(0x2000);
    m.store(0x1000b010,4,0x80000000);
    m.store(0x1000b020,4,48);
    m.store(0x1000f590,4,enable|0x10000);
    m.store(0x1000b000,4,0x100);
    m.store(0x1000f590,4,enable);
    m.store(0x10002000,4,0x2c010000);
    require(m.pendingBdec && m.ipuBlocks==0 && (m.read(0x10002010,4)>>31));
    feed(0x2010);
    require(!m.pendingBdec && m.ipuBlocks==1 && m.ipuBit==21 && (m.dmaStat&8));
    for(unsigned i=0;i<384;++i)require(m.read(0x70000000+i*2,2)==128);
    // At a DMA boundary VDEC must return the decoded motion vector, not TOP.
    m.store(0x10002000,4,96);
    m.ram[0x200c]=0x60; // 01 + negative sign
    feed(0x2000);
    m.store(0x10002000,4,0x38000000);
    require(m.read(0x10002000,8)>>63);
    feed(0x2010);
    require(m.read(0x10002000,8)==0x3ffff && m.ipuBit==99);
    uint8_t weights[64];std::fill_n(weights,64,16);
    int16_t block[64]{};
    for(unsigned mode=0;mode<2;++mode){
        unsigned word=mode?0x60000000:0x80000000;
        auto bits=[&](unsigned n){unsigned b=word>>(32-n);word<<=n;return b;};
        mpeg::decode(bits,block,8,1024,true,mode<<21,1,weights);
        for(auto x:block)require(x==128);
        for(auto a:mpeg::vlc[mode]){
            auto c=mpeg::byLength[mode][a.length][a.prefix];
            require(c.run==a.run && c.level==a.level);
        }
        for(auto a:mpeg::vlc[mode])for(auto b:mpeg::vlc[mode])
            if(a.length<b.length)require((b.prefix>>(b.length-a.length))!=a.prefix);
    }
    // Inter: first coefficient +1, end of block, linear scale 16.
    unsigned word=0xa0000000;
    auto bits=[&](unsigned n){unsigned b=word>>(32-n);word<<=n;return b;};
    mpeg::decode(bits,block,8,0,false,0,8,weights);
    for(auto x:block)require(x==3);
}

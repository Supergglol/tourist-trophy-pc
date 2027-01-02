#include "../src/runtime/machine.hpp"

static void checkWindow(Machine& m,unsigned begin,unsigned end){
    constexpr uint64_t original=0x9a583127bed4effcull, source=0x1234567887654321ull;
    for(unsigned width:{4u,8u})for(unsigned address:{begin,end-width}){
        const unsigned backing=address&0x7fffffffu;
        const uint64_t mask=width==4?UINT32_MAX:UINT64_MAX;
        for(unsigned offset=0;offset<width;++offset)for(bool left:{false,true}){
            const unsigned shift=8*(left?width-offset-1:offset);
            const uint64_t high=(mask<<shift)&mask,low=mask>>shift;
            m.store(backing,width,original);
            uint64_t value=source;
            m.merge(address+offset,value,width==4?(left?34:38):(left?26:27));
            const auto loaded=left?((source&~high)|(original<<shift)):
                                   ((source&~low)|((original&mask)>>shift));
            require((value&mask)==(loaded&mask) && m.read(backing,width)==(original&mask));
            value=source;
            m.merge(address+offset,value,width==4?(left?42:46):(left?44:45));
            const auto stored=left?((original&~low)|((source&mask)>>shift)):
                                   ((original&~high)|(source<<shift));
            require(value==source && m.read(backing,width)==(stored&mask));
        }
    }
    for(unsigned address:{begin-1,end})for(unsigned op:{26u,27u,34u,38u,42u,44u,45u,46u}){
        uint64_t value=source;
        bool rejected=false;
        try { m.merge(address,value,op); }
        catch(const std::runtime_error&){ rejected=true; }
        require(rejected && value==source);
    }
}

int main(){
    Machine m;
    checkWindow(m,0x80074000,0x800747a8);
    checkWindow(m,0x80075000,0x80075330);
    checkWindow(m,0x80076000,0x80076740);
    checkWindow(m,0x11004000,0x11005000);
    uint64_t discard=0;
    bool rejected=false;
    try { m.merge(0x12001000,discard,27); }
    catch(const std::runtime_error&){ rejected=true; }
    require(rejected && !m.csrReads);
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

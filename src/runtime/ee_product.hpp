#pragma once
#include <cstdint>

// R5900 MUL.S discards low columns before the final carry propagation.
// The operand order matters. Hardware examples: ps2autotests/ee_fpu/muldiv.
// Reduction layout reference: PCSX2 research PR 12001 (PS2Float).
inline bool eeLostProductCarry(uint32_t a,uint32_t b,uint32_t product){
    // Only column 15 is needed. A negative radix-4 digit contributes a
    // complemented row; the correction bits enter separate compressor lanes.
    constexpr int digits[]={0,1,1,2,-2,-1,-1,0};
    uint32_t rows[8]{},correction=0;
    for(unsigned shift=0;shift<16;shift+=2){
        int digit=digits[((b<<1)>>shift)&7];
        unsigned value=a*unsigned(digit<0?-digit:digit);
        if(digit<0){
            value=~value;
            correction|=1u<<shift;
        }
        rows[shift/2]=value<<shift;
    }
    struct Pair {uint32_t bits,carry;};
    auto compress=[](unsigned x,unsigned y,unsigned z){
        unsigned bits=x^y^z;
        return Pair{bits,x+y+z-bits};
    };
    auto low=compress(rows[1],rows[2],rows[3]);
    auto high=compress(rows[4]&0xf800,rows[5]&0xf000,rows[6]);
    auto first=compress(rows[0],low.bits,low.carry);
    auto second=compress(rows[7]|((rows[5]&1024)+(correction&1024)),
                         high.bits,high.carry|(correction&4096)|(rows[5]&2048));
    auto middle=compress(first.carry,second.bits,second.carry);
    auto last=compress(first.bits,middle.bits,middle.carry);
    return ((last.bits^(last.carry+(correction&16384))^product)&32768)!=0;
}

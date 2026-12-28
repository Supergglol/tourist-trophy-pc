#pragma once
#include <cstdint>

// R5900 scalar DIV.S uses signed radix-2 quotient digits. Keeping
// redundant remainder lanes matters at the last digit (ps2autotests
// cpu/ee_fpu/muldiv, CF_ONE / CF_MAX_MANTISSA). Selection thresholds
// checked against the hardware research in PCSX2 PR 12001.
constexpr uint32_t eeQuotient(uint32_t numerator,uint32_t denominator){
    uint32_t remainder=numerator*4, pending=0, quotient=0;
    const uint32_t divisor=denominator*4;
    int digit=1;
    for(unsigned bit=0;bit!=25;++bit){
        quotient=quotient*2+uint32_t(digit);
        const uint32_t adjust=digit<0?divisor:digit>0?~divisor:0u;
        const uint32_t prior=pending+unsigned(digit>0);
        const uint32_t parity=remainder^prior^adjust;
        const uint32_t carries=(remainder+prior+adjust)-parity;
        // The estimate observes the previous lanes on a zero digit.
        // Bits below column 24 do not propagate carry into the sign estimate.
        const auto low=digit?parity:remainder;
        const auto high=digit?carries:pending;
        const int32_t estimate=int32_t(((low&0xff000000u)+high)|(low&0xffffffu));
        digit=int(estimate>=0x800000)-int(estimate< -0x1000000);
        remainder=parity*2;
        pending=carries*2;
    }
    return quotient;
}
static_assert(eeQuotient(0x800000,0xffffff)==0x800001);
static_assert(eeQuotient(0x800000,0x800000)==0x1000000);

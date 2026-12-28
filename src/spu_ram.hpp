#pragma once
#include <map>
#include <vector>
#include <cstdint>
#include <stdexcept>

namespace selectorAudio {
// PDISTR reuses addresses between races. Keep one current byte image and
// merge adjacent DMA ranges so a sample can span several transfers.
class SpuRam {
    std::vector<uint8_t> ram;
    std::map<unsigned,unsigned> ranges;
public:
    static constexpr unsigned capacity=0x200000;
    unsigned transfers{},firstAddress{},firstLength{};
    unsigned selectorLength{};
    uint8_t* write(unsigned dst,unsigned size){
        if(!size || size>capacity || dst>capacity-size)throw std::out_of_range("SPU DMA");
        if(ram.empty())ram.resize(capacity);
        if(!transfers++){firstAddress=dst;firstLength=size;}
        if(dst==0x1e0000)selectorLength=size;
        auto it=ranges.lower_bound(dst);
        unsigned begin=dst,end=dst+size;
        if(it!=ranges.begin() && std::prev(it)->second>=begin)--it;
        while(it!=ranges.end() && it->first<=end){
            if(it->first<begin)begin=it->first;
            if(it->second>end)end=it->second;
            it=ranges.erase(it);
        }
        ranges.emplace_hint(it,begin,end);
        return ram.data()+dst;
    }
    unsigned available(unsigned address) const{
        auto it=ranges.upper_bound(address);
        if(it==ranges.begin())return 0;
        const auto end=std::prev(it)->second;
        return end>address?end-address:0;
    }
    const uint8_t* read(unsigned address) const{
        return available(address)?ram.data()+address:nullptr;
    }
};
}

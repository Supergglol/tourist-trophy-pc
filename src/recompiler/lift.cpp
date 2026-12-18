#include <fstream>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <cstdint>
using namespace std;
void check(bool ok) {
    if (!ok) throw runtime_error("Unexpected ELF or unsupported block");
}
#include "ranges.hpp"
int main(int argc,char** argv) try {
    check(argc==3);
    if(string(argv[1])=="--core"){
        _setmode(_fileno(stdin),_O_BINARY);
        vector<unsigned char> data(0x410000);
        check(bool(cin.read((char*)data.data(),data.size())));
        auto code=[&](unsigned pc){
            size_t i=pc-0x100000;
            uint32_t v=0;
            for(unsigned j=0;j<4;j++) v|=uint32_t(data.at(i+j))<<(8*j);
            return v;
        };
        ofstream out(argv[2]);
        const pair<unsigned,unsigned> parts[]={
            {0x100008,0x1001c8},{0x1001cc,0x1001e4},{0x1001e8,0x1001ec},
            {0x5072d0,0x5072dc},{0x507080,0x5070b8},{0x4fdf60,0x4fdf64},
            {0x4fdf68,0x4fdf6c},{0x5070bc,0x5070c8},{0x5070cc,0x5070dc},
            {0x5072e0,0x5072e4},{0x5071c0,0x5071fc},{0x5072c0,0x5072c4}
        };
        for(auto [start,end]:parts)emitRange(out,code,start,end);
        out<<"bool executeCore(Machine& s){switch(s.pc){\n";
        for(auto [start,end]:parts)
            out<<"case "<<dec<<start<<":run_"<<hex<<start<<"(s);return true;\n";
        out<<"default:return false;}}\n";
        out.close();check(bool(out));return 0;
    }
    ifstream f(argv[1],ios::binary);
    vector<unsigned char> b(istreambuf_iterator<char>{f},{});
    auto word=[&](size_t p){
        uint32_t v=0;
        for(unsigned j=0;j<4;j++) v|=uint32_t(b.at(p+j))<<(8*j);
        return v;
    };
    check(word(0)==0x464c457f && b.at(4)==1 && b.at(5)==1 &&
          word(16)==0x80002 && word(24)==0x1000008 && word(40)>>16==32);
    ostringstream out;
    for(unsigned pc:{0x1000230u,0x1000240u}){
        size_t pos=0;
        for(unsigned i=0;i<(word(44)&65535);i++){
            size_t p=size_t(word(28))+32*i;
            if(word(p)!=1 || !(word(p+24)&1)) continue;
            unsigned base=word(p+8);
            if(pc>=base && uint64_t(pc-base)+12<=word(p+16))
                pos=size_t(word(p+4))+pc-base;
        }
        check(pos!=0);
        cout<<hex<<"PC "<<pc<<" offset "<<pos<<endl;
        out<<"extern \"C\" __declspec(dllexport) __declspec(noinline) void block_"<<hex<<pc<<dec<<"(State& s){\n";
        for(unsigned j=0;j<3;j++){
            unsigned ins=word(pos+4*j),op=ins>>26,rs=ins>>21&31,rt=ins>>16&31;
            if(j==1){
                check(ins==0x03e00008);
                out<<"  auto target=uint32_t(s.lo[31]);\n";
                continue;
            }
            check(rt!=0);
            out<<"  s.lo["<<rt<<"]=sx(";
            if(!j && op==15 && !rs) out<<(ins<<16)<<"u";
            else {
                check(j==2 && (op==9 || op==35));
                if(op==35) out<<"s.load(";
                out<<"uint32_t(s.lo["<<rs<<"])+("<<int16_t(ins)<<")";
                if(op==35) out<<")";
            }
            out<<");\n";
        }
        out<<"  s.pc=target;\n}\n";
    }
    check(word(0x54)==1 && word(0x58)==4096 && word(0x5c)==0x1000000);
    auto code=[&](unsigned pc){return word(pc-0xfff000);};
    const pair<unsigned,unsigned> ranges[]={
        {0x10056a0,0x10056c8},
        {0x1005610,0x1005664},
        {0x10056cc,0x1005720},
        {0x1005728,0x10057b0},
        {0x10057b4,0x10057c4},
        {0x10057c8,0x10057d0},
        {0x10057d4,0x10057f4},
        {0x10057f8,0x1005814},
        {0x102a100,0x102a104},
        {0x1009c68,0x1009c70},
        {0x1000008,0x10001c8},
        {0x100011c,0x10001c8},
        {0x10001cc,0x10001e4},
        {0x10001e8,0x10001ec},
        {0x102a110,0x102a11c},
        {0x1029ec0,0x1029ef8},
        {0x1020da0,0x1020da4},
        {0x1020da8,0x1020dac},
        {0x1029efc,0x1029f08},
        {0x1029f0c,0x1029f1c},
        {0x102a120,0x102a124},
        {0x102a000,0x102a03c},
        {0x100032c,0x100035c},
        {0x1005848,0x10058bc},
        {0x1005668,0x100569c},
        {0x10058c0,0x10058d0},
        {0x10093f8,0x1009448},
        {0x100944c,0x100945c},
        {0x1009460,0x1009740},
        {0x10058d4,0x10058dc},
        {0x1009748,0x1009764},
        {0x10058e0,0x10058f0},
        {0x1009c40,0x1009c70},
        {0x1009848,0x1009c38},
        {0x1009c74,0x1009c78},
        {0x1009798,0x10097b8},
        {0x1009c7c,0x1009d0c},
        {0x10058f4,0x1005918},
    };
    for(auto [start,end]:ranges){
        cout<<hex<<start<<".."<<end<<endl;
        emitRange(out,code,start,end);
    }
    out<<"bool executeBlock(Machine& s){switch(s.pc){\n";
    for(auto [start,end]:ranges)
        out<<"case "<<dec<<start<<":run_"<<hex<<start<<"(s);return true;\n";
    out<<"default:return false;}}\n";
    ofstream dest(argv[2]);
    dest<<out.str();
    dest.close();
    check(bool(dest));
} catch(const exception& e){ cerr<<e.what()<<endl; return 1; }

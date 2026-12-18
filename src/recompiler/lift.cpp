#include <fstream>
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
    emitRange(out,code,0x100011c,0x10001c8);
    emitRange(out,code,0x10001cc,0x10001e4);
    emitRange(out,code,0x100032c,0x100035c);
    emitRange(out,code,0x1005848,0x10058bc);
    emitRange(out,code,0x1005668,0x100569c);
    ofstream dest(argv[2]);
    dest<<out.str();
    dest.close();
    check(bool(dest));
} catch(const exception& e){ cerr<<e.what()<<endl; return 1; }

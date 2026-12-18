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
        {0x5072c8,0x5072cc},
        {0x507200,0x507208},
        {0x50720c,0x507218},
        {0x50721c,0x50722c},
        {0x507178,0x50717c},
        {0x507180,0x507184},
        {0x507230,0x507258},
        {0x507244,0x507258},
        {0x50725c,0x507274},
        {0x507268,0x507274},
        {0x507278,0x5072b8},
        {0x507288,0x5072b8},
        {0x507290,0x5072b8},
        {0x5072e8,0x5072ec},
        {0x5077b0,0x5077f4},
        {0x507748,0x50774c},
        {0x507750,0x507754},
        {0x5077f8,0x50780c},
        {0x507758,0x50775c},
        {0x507760,0x507764},
        {0x507768,0x50779c},
        {0x507810,0x507824},
        {0x507828,0x50782c},
        {0x507830,0x507834},
        {0x507838,0x507840},
        {0x507844,0x50784c},
        {0x5077a0,0x5077a4},
        {0x5077a8,0x5077ac},
        {0x507850,0x50785c},
        {0x507860,0x507880},
        {0x507848,0x50784c},
        {0x507870,0x507880},
        {0x5072f0,0x5072f4},
        {0x507928,0x507980},
        {0x507984,0x5079bc},
        {0x5079c0,0x5079d4},
        {0x508bf8,0x508c40},
            {0x4fe1e0,0x4fe1e4},{0x4fe1e8,0x4fe1ec},
            {0x4fdc50,0x4fdc54},
        {0x4fdc58,0x4fdc5c},
        {0x5079d8,0x5079ec},
        {0x5079f0,0x5079f4},
        {0x507018,0x507064},
        {0x5079f8,0x507a2c},
        {0x507a30,0x507a34},
        {0x507a38,0x507a3c},
        {0x507a40,0x507a44},
        {0x5078f8,0x507904},
        {0x507908,0x507914},
        {0x507918,0x507924},
        {0x507888,0x5078ec},
        {0x4feaa8,0x4fead4},
        {0x4fead8,0x4feadc},
        {0x4fdca0,0x4fdca4},
        {0x4fdca8,0x4fdcac},
        {0x4feae0,0x4feaf4},
        {0x4feaf8,0x4feb0c},
        {0x4feafc,0x4feb0c},
        {0x507a48,0x507a54},
        {0x507068,0x50707c},
        {0x507a58,0x507a78},
        {0x507a5c,0x507a78},
        {0x5072f8,0x5072fc},
        {0x507b68,0x507b78},
        {0x507b7c,0x507ba4},
        {0x507ba8,0x507bac},
        {0x507be8,0x507bf4},
        {0x507300,0x507304},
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
        {0x102a108,0x102a10c},
        {0x102a040,0x102a048},
        {0x102a04c,0x102a058},
        {0x102a05c,0x102a06c},
        {0x1029fb8,0x1029fbc},
        {0x1029fc0,0x1029fc4},
        {0x102a070,0x102a098},
        {0x102a084,0x102a098},
        {0x102a09c,0x102a0b4},
        {0x102a0a8,0x102a0b4},
        {0x102a0b8,0x102a0f8},
        {0x102a0c8,0x102a0f8},
        {0x102a0d0,0x102a0f8},
        {0x102a128,0x102a12c},
        {0x102a5f0,0x102a634},
        {0x102a588,0x102a58c},
        {0x102a590,0x102a594},
        {0x102a638,0x102a64c},
        {0x102a598,0x102a59c},
        {0x102a5a0,0x102a5a4},
        {0x102a5a8,0x102a5dc},
        {0x102a650,0x102a664},
        {0x102a668,0x102a66c},
        {0x102a670,0x102a674},
        {0x102a678,0x102a680},
        {0x102a684,0x102a68c},
        {0x102a5e0,0x102a5e4},
        {0x102a5e8,0x102a5ec},
        {0x102a690,0x102a69c},
        {0x102a6a0,0x102a6c0},
        {0x102a688,0x102a68c},
        {0x102a6b0,0x102a6c0},
        {0x102a130,0x102a134},
        {0x102a768,0x102a7c0},
        {0x102a7c4,0x102a7fc},
        {0x102a800,0x102a814},
        {0x102ba38,0x102ba80},
        {0x1021020,0x1021024},{0x1021028,0x102102c},
        {0x1020a90,0x1020a94},
        {0x1020a98,0x1020a9c},
        {0x102a818,0x102a82c},
        {0x102a830,0x102a834},
        {0x1029e58,0x1029ea4},
        {0x102a838,0x102a86c},
        {0x102a870,0x102a874},
        {0x102a878,0x102a87c},
        {0x102a880,0x102a884},
        {0x102a738,0x102a744},
        {0x102a748,0x102a754},
        {0x102a758,0x102a764},
        {0x102a6c8,0x102a72c},
        {0x10218e8,0x1021914},
        {0x1021918,0x102191c},
        {0x1020ae0,0x1020ae4},
        {0x1020ae8,0x1020aec},
        {0x1021920,0x1021934},
        {0x1021938,0x102194c},
        {0x102193c,0x102194c},
        {0x102a888,0x102a894},
        {0x1029ea8,0x1029ebc},
        {0x102a898,0x102a8b8},
        {0x102a89c,0x102a8b8},
        {0x102a138,0x102a13c},
        {0x102a9a8,0x102a9b8},
        {0x102a9bc,0x102a9e4},
        {0x102a9e8,0x102a9ec},
        {0x102aa28,0x102aa34},
        {0x102a140,0x102a144},
        {0x1004338,0x1004380},{0x1004384,0x1004390},
        {0x1005920,0x1005928},{0x1004394,0x10043a0},
        {0x1000eb0,0x1000ecc},{0x1000ed0,0x1000ee0},
        {0x10043a4,0x10043b0},{0x10043b4,0x10043e8},
        {0x10043ec,0x10043f4},{0x10043f8,0x1004414},
        {0x1004418,0x100442c},{0x1004430,0x1004438},
        {0x100443c,0x1004444},{0x1004448,0x10044e0},
        {0x10044c4,0x10044e0},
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
    // The guest copies this handler from the ELF data segment to KSEG0.
    emitRange(out,[&](unsigned pc){return code(pc-0x80076000+0x1037630);},0x80076000,0x80076034);
    for(auto [start,end]:ranges){
        cout<<hex<<start<<".."<<end<<endl;
        emitRange(out,code,start,end);
    }
    out<<"bool executeBlock(Machine& s){switch(s.pc){case 0x80076000:run_80076000(s);return true;\n";
    for(auto [start,end]:ranges)
        out<<"case "<<dec<<start<<":run_"<<hex<<start<<"(s);return true;\n";
    out<<"default:return false;}}\n";
    ofstream dest(argv[2]);
    dest<<out.str();
    dest.close();
    check(bool(dest));
} catch(const exception& e){ cerr<<e.what()<<endl; return 1; }

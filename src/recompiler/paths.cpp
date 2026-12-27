// Extend the PAL code graph without recompiling the existing startup translation.
// Only registered entry points and statically resolved successors are admitted.
#include <charconv>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>
using namespace std;
static void check(bool valid) {
    if (!valid) throw runtime_error("invalid input or unsupported instruction");
}
#define TT_CORE_EXTENSIONS
static bool emitVuProduct(ostream& o,unsigned w){
    unsigned sub=w&0x7fc,func=w&60;
    bool toAcc=sub==0x1bc || sub==0xbc;
    if(!toAcc && func!=8 && func!=24)return false;
    o<<"s.vuProduct("<<(w>>11&31)<<","<<(w>>16&31)<<","<<(w&3)<<","<<(w>>6&31)
     <<","<<(w>>21&15)<<","<<(toAcc?sub==0xbc:func==8)<<","<<toAcc<<");\n";
    return true;
}
#include "ranges.hpp"

static void writeChanged(const string& path,string_view text){
    ifstream previous(path);
    ostringstream old;
    if(previous)old<<previous.rdbuf();
    previous.close();
    if(old.view()==text)return;
    ofstream changed(path);
    changed<<text;
    changed.close();
    check(bool(changed));
}

int main(int argc, char** argv) try {
    if(argc==4 && string_view(argv[1])=="--instruction-test"){
        ifstream test(argv[2]);
        vector<unsigned> words;
        unsigned value;
        while(test>>hex>>value)words.push_back(value);
        check(test.eof() && words.size()>=2 && words.size()<128);
        ostringstream block;
        emitRange(block,[&](unsigned pc){return words.at(pc/4);},0,4*(words.size()-1),true);
        writeChanged(argv[3],block.view());
        return 0;
    }
    check(argc>=5 && argc<=10);
    const bool catalog=argc==10;
    ifstream input(argv[1], ios::binary);
    vector<unsigned char> data(5370984);
    check(bool(input.read(reinterpret_cast<char*>(data.data()), data.size())));
    check(input.peek()==EOF);
    auto word=[&](size_t i){
        uint32_t v;
        check(i<=data.size()-4);
        memcpy(&v,&data[i],4);
        return v;
    };
    check(word(264)==0x100008 && word(300)==0x100000 && word(304)==0x47c5b0);
    constexpr unsigned base=0x100000, limit=0x57bf6c;
    auto code=[&](unsigned pc){
        check(pc>=base && !(pc&3) && pc<limit);
        return word(pc-base+308);
    };
    // Keep host services distinct from generated guest entry points.
    set<unsigned> known{0x467d68,0x467df8,0x483a48,0x4df2b8,0x4f9bec,0x4f9da0,0x5030b0,0x4fe7b0,0x4fe8f0};
    // The cold catalog is dispatched after the explicit session services.
    // Compile originals there for direct comparison, never in the hot index.
    if(catalog)for(unsigned pc:{0x467d68u,0x467df8u,0x483a48u,0x4df2b8u,0x4f9becu,0x4f9da0u,0x5030b0u})
        known.erase(pc);
    string line;
    auto loadExisting=[&](const char* path){

    ifstream existing(path);
    while(getline(existing,line)){
        if(!line.starts_with("case "))continue;
        unsigned value;
        auto [p,err]=from_chars(line.data()+5,line.data()+line.size(),value);
        check(err==errc{} && p<line.data()+line.size() && *p==':');
        known.insert(value);
    }
    check(existing.eof() && known.contains(0x100008));
    };
    loadExisting(argv[2]);
    for(int i=5;i<argc;++i)loadExisting(argv[i]);
    ifstream roots(argv[3]);
    vector<pair<unsigned,unsigned>> queue;
    while(getline(roots,line)){
        istringstream row(line.substr(0,line.find('#')));
        row>>ws;
        if(row.eof())continue;
        unsigned pc;
        check(bool(row>>hex>>pc) && !(pc&3) && pc>=base && pc<limit);
        queue.emplace_back(pc,0);
    }
    check(roots.eof());
    ostringstream output;
    // Translate verified VU0 pairs through the E delay slot.
    auto micro=[&](const char* name,unsigned start,unsigned end){
    output<<"[[maybe_unused]] static void "<<name<<"(Machine& s){\n"
            "auto read=[&](unsigned r,unsigned l){return std::bit_cast<float>(s.vf[r][l]);};"
            "uint32_t pendingQ=s.vi[22];\n";
    for(unsigned i=start;i<=end;i++){
        auto off=4703980+0x61c300-0x57c600+i*8;
        auto lower=word(off),upper=word(off+4);
        check(upper>>25==(i+1==end?32u:0u));
        output<<"{uint64_t pair;std::memcpy(&pair,s.bus.vu0.data()+"<<i*8
              <<",8);require(pair=="<<((uint64_t(upper)<<32)|lower)<<"ull);}\n";
        if((lower&0xffe0ffff)==0x81e003bc){
            // The paired upper MULq still reads the previously completed Q.
            unsigned reg=lower>>16&31;
            output<<"{float w=read("<<reg<<",3);pendingQ=w==0?(0x7fffffffu|(s.vf["<<reg
                  <<"][3]&0x80000000u)):std::bit_cast<uint32_t>(1.0f/w);}\n";
        }else if(lower==0x800003bf)output<<"s.vi[22]=pendingQ;\n";
        else check(lower==0x80000035);
        upper&=0x1ffffff;
        if(upper==0x2ff || emitVuProduct(output,upper))continue;
        unsigned fs=upper>>11&31,ft=upper>>16&31,fd=upper>>6&31;
        output<<"for(unsigned l=0;l<4;++l)if("<<(upper>>21&15)<<"&(8u>>l)){";
        if((upper&2047)==0x17c || (upper&2047)==0x17d){
            output<<"double v=double(read("<<fs<<",l))*"<<((upper&1)?16:1)<<";"
                    "s.vf["<<ft<<"][l]=uint32_t(int32_t(std::clamp(v,-2147483648.,2147483647.)));";
        }else{
            output<<"s.vf["<<fd<<"][l]=std::bit_cast<uint32_t>(";
            switch(upper){
            case 0x01e018d0:output<<"std::max(read(3,l),0.f)";break;
            case 0x00400083:output<<"float(l==3)+1.f";break;
            case 0x01e018d7:output<<"std::min(read(3,l),1.f)";break;
            case 0x01f6086f:case 0x01f610af:case 0x01f618ef:case 0x01f6212f:
                output<<"std::min(read("<<fs<<",l),read(22,l))";break;
            case 0x01ef18ea:output<<"read(3,l)*read(15,l)";break;
            case 0x01e0085c:case 0x01e0109c:case 0x01e018dc:case 0x01e0211c:
                output<<"read("<<fs<<",l)*std::bit_cast<float>(s.vi[22])";break;
            case 0x01f40869:case 0x01f410a9:case 0x01f418e9:case 0x01f42129:
                output<<"s.vuAcc[l]+read("<<fs<<",l)*read(20,l)";break;
            default:check(false);
            }
            output<<");";
        }
        output<<"}\n";
    }
    output<<"}\n";
    };
    micro("vu0_f4",0xf4,0x108);
    micro("vu0_b8",0xb8,0xc8);
    micro("vu0_c9",0xc9,0xf3);
    // VCALLMS 92 computes the reduced angle. DIV runs alongside the
    // upper pipeline, and each immediate becomes visible on the next pair.
    for(unsigned start:{0x92u,0x109u}){
    unsigned end=start==0x92?0xaa:0x123;
    output<<"[[maybe_unused]] static void "<<(start==0x92?"vu0_92":"vu0_109")<<"(Machine& s){"
            "auto read=[&](unsigned r,unsigned l){return r?std::bit_cast<float>(s.vf[r][l]):float(l==3);};"
            "uint32_t q=0;\n";
    for(unsigned i=start;i<=end;++i){
        unsigned off=4703980+0x61c300-0x57c600+i*8;
        unsigned lo=word(off),hi=word(off+4),w=hi&0x1ffffff;
        check(bool(hi&0x40000000)==(i+1==end));
        output<<"{uint64_t pair;std::memcpy(&pair,s.bus.vu0.data()+"<<8*i
              <<",8);require(pair=="<<((uint64_t(hi)<<32)|lo)<<"ull);}\n";
        if(lo==0x800533bc)output<<"{uint32_t flags=0;q=eeDivide(s.vf[6][0],s.vf[5][0],flags);}\n";
        else if((lo&0xfe7fffff)==0x806b03bc)
            output<<"{uint32_t flags=0;q=eeDivide(0x3f800000u,s.vf[11]["<<((lo>>23)&3)<<"],flags);}\n";
        else if(lo==0x800003bf)output<<"s.vi[22]=q;\n";
        else check((hi>>31)||lo==0x80000035);
        if(w!=0x2ff){
            unsigned fs=w>>11&31,ft=w>>16&31,fd=w>>6&31;
            output<<"for(unsigned l=0;l<4;++l)if("<<(w>>21)<<"&(8u>>l)){float a=read("<<fs<<",l),b=read("<<ft
                  <<",l),k=std::bit_cast<float>(s.vi[21]);";
            if((w&2047)==0x1fe)output<<"s.vuAcc[l]=a*k;";
            else if((w&2047)==0x2bd)output<<"s.vuAcc[l]+=a*b;";
            else if((w&2047)==0x17c)output<<"s.vf["<<ft<<"][l]=uint32_t(int32_t(std::clamp(double(a),-2147483648.,2147483647.)));";
            else if((w&2047)==0x23f)output<<"s.vuAcc[l]+=a*k;";
            else{
                check(fd);
                output<<"s.vf["<<fd<<"][l]=std::bit_cast<uint32_t>(";
                switch(w&63){
                case 3:output<<"a+read("<<ft<<",3)";break;
                case 16:output<<"std::max(a,read("<<ft<<",0))";break;
                case 20:output<<"std::min(a,read("<<ft<<",0))";break;
                case 24:output<<"a*read("<<ft<<",0)";break;
                case 28:output<<"a*std::bit_cast<float>(s.vi[22])";break;
                case 40:output<<"a+b";break;
                case 44:output<<"a-b";break;
                case 42:output<<"a*b";break;
                case 34:output<<"a+k";break;
                case 32:output<<"a+std::bit_cast<float>(s.vi[22])";break;
                case 35:output<<"s.vuAcc[l]+a*k";break;
                default:check(false);
                }
                output<<");";
            }
            output<<"}\n";
        }
        if(hi>>31)output<<"s.vi[21]="<<lo<<"u;\n";
    }
    output<<"}\n";
    }
    // Rotation entries share a BAL/JR polynomial. Expand both delay slots,
    // keeping I writes after the paired upper instruction.
    for(unsigned entry:{11u,15u,23u,31u}){
        output<<"[[maybe_unused]] static void vuRot"<<entry<<"(Machine& s){\n";
        vector<unsigned> order{entry,entry+1};
        for(unsigned i=2;i<=10;i++)order.push_back(i);
        for(unsigned i=entry+2;i<=(entry==11?14:entry+7);i++)order.push_back(i);
        for(unsigned i:order){
            auto off=4703980+0x61c300-0x57c600+i*8;
            unsigned lo=word(off),hi=word(off+4),w=hi&0x1ffffff;
            output<<"{uint64_t pair;std::memcpy(&pair,s.bus.vu0.data()+"<<8*i
                  <<",8);require(pair=="<<((uint64_t(hi)<<32)|lo)<<"ull);}\n";
            if(w!=0x2ff && !emitVuProduct(output,w)){
                unsigned fs=w>>11&31,ft=w>>16&31,fd=w>>6&31;
                output<<"for(unsigned l=0;l<4;++l){float v=std::bit_cast<float>(s.vf["<<fs
                      <<"][l]),k=std::bit_cast<float>(s.vi[21]);";
                if((w&63)==42)output<<"s.vf["<<fd<<"][l]=std::bit_cast<uint32_t>(v*std::bit_cast<float>(s.vf["<<ft<<"][l]));";
                else if(w==0x1e019fe)output<<"s.vuAcc[l]=v*k;";
                else if((w&2047)==0x23f)output<<"s.vuAcc[l]+=v*k;";
                else if(w==0x1e02063)output<<"s.vf[1][l]=std::bit_cast<uint32_t>(s.vuAcc[l]+v*k);";
                else if((w&60)==12)output<<"s.vf["<<fd<<"][l]=std::bit_cast<uint32_t>(s.vuAcc[l]-v*std::bit_cast<float>(s.vf["<<ft<<"]["<<(w&3)<<"]));";
                else check(false);
                output<<"}\n";
            }
            if(hi>>31)output<<"s.vi[21]="<<lo<<"u;\n";
            else if(i==entry){
                check(lo==(0x420f0000u|((1-entry)&2047)));
                output<<"s.vi[15]="<<entry+2<<";\n";
            }else if((lo&0xffe007ff)==0x81e0033c)
                output<<"s.vf["<<(lo>>16&31)<<"]=s.vf["<<(lo>>11&31)<<"];\n";
            else check(lo==0x80000035 || (i==9 && lo==0x48007800));
        }
        output<<"}\n";
    }
    // Split the cold graph by guest address. Stable partitions let Ninja
    // retain unaffected objects when additional roots are discovered.
    constexpr unsigned parts=12;
    ostringstream chunks[parts];
    if(catalog){
        for(auto& chunk:chunks)chunk<<"#include \"machine.hpp\"\n"<<output.view();
        output.str("");
    }
    ofstream gaps(string(argv[4])+".gaps");
    set<unsigned> emitted;
    for(size_t i=0;i<queue.size();++i){
        auto [start,depth]=queue[i];
        if(start<base || start>=limit || !known.insert(start).second)continue;
        unsigned pc=start,lastRead=start;
        try {
            for(;;pc+=4){
                check(pc-start<4096);
                unsigned w=code(pc), op=w>>26;
                bool fpBranch=(w>>18)==0x1140;
                bool branch=fpBranch || w>>16==0x4100 || (op==1 && (w>>16&30)!=24) || (op>=4 && op<=7) || (op>=20 && op<=23);
                bool indirect=!op && ((w&63)==8 || (w&63)==9);
                if(w==12 && pc==start){gaps<<hex<<start<<".."<<pc<<" syscall\n";break;}
                const bool eret=w==0x42000018;
                const bool trap=(w&0xfc00003f)==13;
                if(!branch && !indirect && op!=2 && op!=3 && w!=12 && !eret && !trap)continue;
                ostringstream block;
                emitRange(block,[&](unsigned addr){lastRead=addr;return code(addr);},start,(w==12 || eret || trap)?pc:pc+4,true);
                if(catalog){
                    chunks[(start>>4)%parts]<<block.view();
                    output<<"void run_"<<hex<<start<<dec<<"(Machine&);\n";
                }else output<<block.view();
                emitted.insert(start);
                if(eret || trap)break; // neither has a delay slot
                // PAL switch: sltiu guard, beqz, delay, sll, lui, addu, lw, jr.
                // Keep the original JR and delay slot. Only enqueue verified targets.
                if(indirect && w==0x00600008 && pc>=base+28 &&
                   code(pc-4)>>16==0x8c63 && code(pc-8)==0x00621821 &&
                   code(pc-12)>>16==0x3c03 && code(pc-16)==0x00051080 &&
                   code(pc-24)>>16==0x1040 && code(pc-28)>>16==0x2ca2){
                    unsigned count=code(pc-28)&65535;
                    unsigned table=(code(pc-12)<<16)+int16_t(code(pc-4));
                    if(count && count<=256 && table>=0x57c600 && !(table&3) &&
                       table<=0x57c600+0xa2d7c-count*4){
                        for(unsigned k=0;k<count;++k){
                            unsigned dest=word(4703980+(table-0x57c600)+4*k);
                            if(dest>=base && dest<limit && !(dest&3))queue.emplace_back(dest,depth);
                        }
                    }
                }
                if(w==12){queue.emplace_back(pc+4,depth);break;}
                if(branch)queue.emplace_back(pc+4+4*int16_t(w),depth);
                // PAL resource fixups chain short helpers via direct JAL.
                const unsigned target=(w&0x3ffffff)*4;
                const bool fixup=target>=0x530000 && target<0x540000;
                const bool deep=(start>=0x200000 && start<0x330000) ||
                                (start>=0x430000 && start<0x450000);
                if(op==2 || (op==3 && (fixup || depth<(argc>=6?6u:deep?4u:2u))))
                    queue.emplace_back(target,depth+(op==3));
                if(op==3 || (branch && w>>16!=0x1000) || (indirect && (w&63)==9))
                    queue.emplace_back(pc+8,depth);
                break;
            }
        }catch(const runtime_error& e){
            gaps<<hex<<start<<".."<<lastRead<<" "<<e.what()<<"\n";
        }
    }
    if(catalog){
        for(unsigned i=0;i<parts;++i)
            writeChanged(string(argv[4])+"."+to_string(i)+".cpp",chunks[i].view());
    }
    constexpr const char* names[]={"executePaths","executeExtra","executeLive","executeMenu","executeRace","executeCatalog"};
    // At -O0 Clang lowers this sparse switch to a linear chain. Keep the
    // case list for the incremental graph reader, but index large PAL units.
    bool indexed=argc>=8 && emitted.size()>256;
    if(indexed){
        output<<"bool "<<names[argc-5]<<"(Machine& s){\n"
                "using Fn=void(*)(Machine&);struct Entry{unsigned pc;Fn fn;};\n"
                "static constexpr Entry entries[]={\n";
        for(unsigned pc:emitted){
            check(pc>=0x100000 && pc<0x580000 && !(pc&3));
            output<<"{0x"<<hex<<pc<<",run_"<<pc<<"},\n";
        }
        output<<"};static Fn table[0x480000/4];\n"
                "static const bool ready=[](){for(auto e:entries)table[(e.pc-0x100000)/4]=e.fn;return true;}();\n"
                "(void)ready;unsigned offset=s.pc-0x100000;\n"
                "if(offset>=0x480000 || (offset&3))return false;\n"
                "auto fn=table[offset/4];if(!fn)return false;fn(s);return true;}\n#if 0\n";
    }
    output<<"bool "<<names[argc-5]<<"(Machine& s){switch(s.pc){\n";
    for(unsigned pc:emitted)output<<"case "<<dec<<pc<<":run_"<<hex<<pc<<"(s);return true;\n";
    output<<"default:return false;}}\n";
    if(indexed)output<<"#endif\n";
    check(bool(output));
    // Let Ninja retain object files for earlier graphs when only a later
    // graph uses a new instruction. Compare in text mode for Windows CRLF.
    writeChanged(argv[4],output.view());
    cout<<emitted.size()<<" additional PAL blocks\n";
}catch(const exception& e){
    cerr<<e.what()<<'\n';
    return 1;
}

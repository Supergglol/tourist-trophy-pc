// PAL-only straight-line and branch lowering. Unknown instructions stop the build.
template<class Read>
void emitRange(ostream& o, Read read, unsigned start, unsigned end) {
    auto reg=[](unsigned i){return "s.lo["+to_string(i)+"]";};
    auto emit=[&](unsigned w){
        unsigned op=w>>26, a=w>>21&31,b=w>>16&31,d=w>>11&31,k=w&65535;
        string x=reg(a), y=reg(b), z=reg(d), u=to_string(k);
        string addr="uint32_t("+x+")+("+to_string(int16_t(k))+")";
        if(!w) return;
        check(b || op==0 || op==40 || op==31 || op==43 || op==63);
        switch(op){
        case 15: o<<y<<"=sx("<<(w<<16)<<"u)"; break;
        case 9: o<<y<<"=sx("<<addr<<")"; break;
        case 11: o<<y<<"=("<<x<<"<uint64_t(int64_t("<<int16_t(k)<<")))";break;
        case 12: o<<y<<"="<<x<<"&"<<u;break;
        case 13: o<<y<<"="<<x<<"|"<<u;break;
        case 14: o<<y<<"="<<x<<"^"<<u;break;
        case 35: o<<y<<"=sx(s.read("<<addr<<",4))";break;
        case 36: o<<y<<"=s.read("<<addr<<",1)";break;
        case 31: check(!b); o<<"s.store("<<addr<<",16,0)";break;
        case 40: case 43: case 63:
            o<<"s.store("<<addr<<","<<(op==40?1:op==43?4:8)<<","<<y<<")";break;
        case 0:
            check(d!=0);
            o<<z<<"=";
            switch(w&63){
            case 33:o<<"sx(uint32_t("<<x<<"+"<<y<<"))";break;
            case 36:o<<x<<"&"<<y;break;
            case 37:o<<x<<"|"<<y;break;
            case 45:o<<x<<"+"<<y;break;
            case 56: case 60:check(!a);o<<y<<"<<"<<((w>>6&31)+(w&4?32:0));break;
            default:check(false);
            } break;
        default:check(false);
        }
        o<<";\n";
    };
    o<<"__declspec(noinline) void run_"<<hex<<start<<dec<<"(Machine& s){\n";
    for(unsigned pc=start;pc<=end;pc+=4){
        unsigned w=read(pc), op=w>>26;
        o<<"L"<<pc<<": {\n";
        if(w==12){
            check(pc==end);
            o<<"s.pc="<<pc<<";return;\n";
        } else if(op==2 || op==3 || op==4 || op==5 || w==0x03e00008){
            check(pc+4<=end);
            unsigned dest=(w&0x3ffffff)<<2;
            if(op==4 || op==5){
                dest=pc+4+4*int16_t(w);
                o<<"bool take="<<reg(w>>21&31)<<(op==4?"==":"!=")<<reg(w>>16&31)<<";\n";
            }
            if(op==3) o<<"s.lo[31]="<<pc+8<<";\n";
            if(!op) o<<"auto target=uint32_t(s.lo[31]);\n";
            emit(read(pc+4));
            if(!op || op==3){
                check(pc+4==end);
                o<<"s.pc="<<(op?to_string(dest):"target")<<";return;\n";
            } else {
                check(dest>=start && dest<=end);
                if(op!=2)o<<"if(take) ";
                o<<"goto L"<<dest<<";\n";
            }
            pc+=4;
        } else emit(w);
        o<<"}\n";
    }
    o<<"throw std::runtime_error(\"unexpected exit\");}\n";
}

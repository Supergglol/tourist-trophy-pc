// PAL-only straight-line and branch lowering. Unknown instructions stop the build.
template<class Read>
void emitRange(ostream& o, Read read, unsigned start, unsigned end) {
    auto reg=[](unsigned i){return "s.lo["+to_string(i)+"]";};
    auto emit=[&](unsigned w){
        unsigned op=w>>26, a=w>>21&31,b=w>>16&31,d=w>>11&31,k=w&65535;
        string x=reg(a), y=reg(b), z=reg(d), u=to_string(k);
        string addr="uint32_t("+x+")+("+to_string(int16_t(k))+")";
        if(!w) return;
        if(w==0x4be0076c || w==0x4be0072c){o<<"s.vf["<<d<<"]={};\n";return;}
        if(w==0x4bff033c){o<<"s.vf[31]={0,0,0,0x3f800000};\n";return;}
        if(w==0x4bfe033d){o<<"s.vf[30]={0,0,0x3f800000,0};\n";return;}
        if(w==0x4a800743 || w==0x4b000703){o<<"s.vf[28]["<<(w==0x4a800743?1:0)<<"]=0x3f800000;\n";return;}
        if(op==62){o<<"s.putVector("<<addr<<",s.vf["<<b<<"]);\n";return;}
        if(op==49){o<<"s.fp["<<b<<"]=s.read("<<addr<<",4);\n";return;}
        if(w==0x4600ab06){o<<"s.fp[12]=s.fp[21];\n";return;}
        if(w==0x460c0036){o<<"s.cond=s.real(0)<=s.real(12);\n";return;}
        if(w==0x46006301){o<<"s.fp[12]=std::bit_cast<uint32_t>(s.real(12)-s.real(0));\n";return;}
        if(w==0x46010002){o<<"s.fp[0]=std::bit_cast<uint32_t>(s.real(0)*s.real(1));\n";return;}
        if(w==0x48c26801 || w==0x48c27001){o<<"s.vi["<<d<<"]=s.lo[2];\n";return;}
        if((w&0xffe0fffc)==0x4080c800){o<<"s.perf["<<(w&3)<<"]=s.lo["<<b<<"];\n";return;}
        if(!op && (w&63)==25){
            o<<"{uint64_t prod=uint64_t(uint32_t("<<x<<"))*uint32_t("<<y<<");s.special[0]=sx(prod>>32);s.special[1]=sx(prod);}\n";return;
        }
        if(!op && (w&63)==16){o<<z<<"=s.special[0];\n";return;}
        if((w>>21)==0x224){o<<"s.fp["<<d<<"]=uint32_t("<<y<<");\n";return;}
        if(op==57){o<<"s.store("<<addr<<",4,s.fp["<<b<<"]);\n";return;}
        if(w==0x4844e000){o<<"s.lo[4]=s.vuReset;\n";return;}
        if(w==0x48c4e000){o<<"s.vuReset=s.lo[4];\n";return;}
        if(w==0x1cd){o<<"throw std::runtime_error(\"EE break\");\n";return;}
        if(!op && (w&63)==26){
            o<<"{int64_t a=int32_t("<<x<<"),b=int32_t("<<y<<");require(b!=0);s.special[0]=sx(a%b);s.special[1]=sx(a/b);}\n";return;
        }
        if(!op && (w&63)==24){
            o<<"{uint64_t prod=int64_t(int32_t("<<x<<"))*int32_t("<<y<<");s.special[0]=sx(prod>>32);s.special[1]=sx(prod);";
            if(d)o<<z<<"=s.special[1];";
            o<<"}\n";return;
        }
        if(op==26 || op==27 || op==44 || op==45){
            o<<"s.merge("<<addr<<","<<y<<","<<op<<");\n";return;
        }
        if(w==0x70a02804){o<<"s.lo[5]=leadingSignBits(s.lo[5]);\n";return;}
        // Only the zero-source initialization forms used by both PAL entries.
        if((w&~0xf800u)==0x70000428 && d){
            o<<"s.hi["<<d<<"]=s.lo["<<d<<"]=0;\n";return;
        }
        if((w&~0xf800u)==0x44800000){o<<"s.fp["<<d<<"]=0;\n";return;}
        if(w==0x11 || w==0x13 || w==0x70000011 || w==0x70000013){
            o<<"s.special["<<((w>>28?2:0)+(w==0x13||w==0x70000013))<<"]=0;\n";return;
        }
        if(w==0x04190000){o<<"s.sa=0;\n";return;}
        if(w==0x46010018){o<<"require(!s.fp[0] && !s.fp[1]);s.acc=0;\n";return;}
        if((w&0xffe0ffff)==0x40006000 && b){o<<y<<"=sx(s.status);\n";return;}
        if(w==0x40826000){o<<"s.status=s.lo[2];\n";return;}
        if(w==0x409ff000){o<<"s.errorPC=s.lo[31];\n";return;}
        if(w==0x42000039){o<<"s.status&=~0x10000u;\n";return;}
        if(w==0x42000038){o<<"s.status|=0x10000u;\n";return;}
        if(w==0xf || w==0x40f){o<<"std::atomic_thread_fence(std::memory_order_seq_cst);\n";return;}
        if(w==0x44c0f800){o<<"s.control=0;\n";return;}
        check(b || op==41 || op==0 || op==40 || op==31 || op==43 || op==63);
        switch(op){
        case 32:o<<y<<"=int8_t(s.read("<<addr<<",1))";break;
        case 41:o<<"s.store("<<addr<<",2,"<<y<<")";break;
        case 25:o<<y<<"="<<x<<"+uint64_t(int64_t("<<int16_t(k)<<"))";break;
        case 33:o<<y<<"=int16_t(s.read("<<addr<<",2))";break;
        case 37:o<<y<<"=s.read("<<addr<<",2)";break;
        case 55: o<<y<<"=s.read("<<addr<<",8)";break;
        case 15: o<<y<<"=sx("<<(w<<16)<<"u)"; break;
        case 9: o<<y<<"=sx("<<addr<<")"; break;
        case 10:o<<y<<"=(int64_t("<<x<<")<"<<int16_t(k)<<")";break;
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
            if((w&63)==11) o<<"if("<<y<<") ";
            if((w&63)==10) o<<"if(!"<<y<<") ";
            o<<z<<"=";
            switch(w&63){
            case 0:o<<"sx(uint32_t("<<y<<")<<"<<(w>>6&31)<<")";break;
            case 3:o<<"sx(int32_t("<<y<<")>>"<<(w>>6&31)<<")";break;
            case 2:o<<"sx(uint32_t("<<y<<")>>"<<(w>>6&31)<<")";break;
            case 6:o<<"sx(uint32_t("<<y<<")>>("<<x<<"&31))";break;
            case 39:o<<"~("<<x<<"|"<<y<<")";break;
            case 11:case 10:o<<x;break;
            case 38:o<<x<<"^"<<y;break;
            case 43:o<<"("<<x<<"<"<<y<<")";break;
            case 63:o<<"uint64_t(int64_t("<<y<<")>>"<<(32+(w>>6&31))<<")";break;
            case 33:o<<"sx(uint32_t("<<x<<"+"<<y<<"))";break;
            case 35:o<<"sx(uint32_t("<<x<<"-"<<y<<"))";break;
            case 36:o<<x<<"&"<<y;break;
            case 37:o<<x<<"|"<<y;break;
            case 47:o<<x<<"-"<<y;break;
            case 62:o<<y<<">>"<<(32+(w>>6&31));break;
            case 58:o<<y<<">>"<<(w>>6&31);break;
            case 18:o<<"s.special[1]";break;
            case 42:o<<"(int64_t("<<x<<")<int64_t("<<y<<"))";break;
            case 7:o<<"sx(int32_t("<<y<<")>>("<<x<<"&31))";break;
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
        if(w==0x42000018){
            check(pc==end);
            o<<"require(s.status&4);s.status&=~4u;s.pc=s.errorPC;return;\n";
        } else if(w==0x04190000)emit(w);
        else if((w&0xfc1fffff)==0x0000f809){
            check(pc+4==end);
            o<<"auto dest=uint32_t("<<reg(w>>21&31)<<"); s.lo[31]="<<pc+8<<";\n";
            emit(read(pc+4));
            o<<"s.pc=dest;return;\n";pc+=4;
        } else if(w==0x45000005){
            emit(read(pc+4));o<<"if(!s.cond)goto L"<<pc+24<<";\n";pc+=4;
        }else if(w==12){
            check(pc==end);
            o<<"s.pc="<<pc<<";return;\n";
        } else if(op==2 || op==3 || op==4 || op==5 || op==20 || op==21 || op==6 || op==7 || op==1 || w==0x03e00008){
            check(pc+4<=end);
            unsigned dest=(w&0x3ffffff)<<2;
            if(op==4 || op==5 || op==20 || op==21 || op==6 || op==7 || op==1){
                dest=pc+4+4*int16_t(w);
                if(op==6){check(!(w>>16&31));o<<"bool take=int64_t("<<reg(w>>21&31)<<")<=0;\n";}else if(op==7){
                    check(!(w>>16&31));o<<"bool take=int64_t("<<reg(w>>21&31)<<")>0;\n";
                } else if(op==1){
                    check((w>>16&31)<=1 || (w>>16&31)==3);
                    o<<"bool take=int64_t("<<reg(w>>21&31)<<")"<<((w>>16&31)?">=0":"<0")<<";\n";
                } else if((w>>21&31)==(w>>16&31)) o<<"bool take="<<(op==4 || op==20)<<";\n";
                else o<<"bool take="<<reg(w>>21&31)<<(op!=5 && op!=21?"==":"!=")<<reg(w>>16&31)<<";\n";
            }
            if(op==3) o<<"s.lo[31]="<<pc+8<<";\n";
            if(!op) o<<"auto target=uint32_t(s.lo[31]);\n";
            if((op==20 || op==21 || (op==1 && (w>>16&31)==3)) && read(pc+4))o<<"if(take) ";
            emit(read(pc+4));
            if(!op || op==3){
                check(!op || pc+4==end);
                o<<"s.pc="<<(op?to_string(dest):"target")<<";return;\n";
            } else {

                if(pc==0x1010a94 && dest==0x1010a78)o<<"if(take)s.video.idleUntilField();\n";
                if(op!=2)o<<"if(take) ";
                if(dest<start || dest>end)o<<"{s.pc="<<dest<<";return;}\n";
                else o<<"goto L"<<dest<<";\n";
            }
            pc+=4;
        } else emit(w);
        o<<"}\n";
    }
    o<<"throw std::runtime_error(\"unexpected exit\");}\n";
}

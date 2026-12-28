// PAL-only straight-line and branch lowering. Unknown instructions stop the build.
template<class Read>
void emitRange(ostream& o, Read read, unsigned start, unsigned end, bool fallthrough=false) {
    auto reg=[](unsigned i){return "s.lo["+to_string(i)+"]";};
    unsigned branchPC=0;
    auto emit=[&](unsigned w){
        unsigned op=w>>26, a=w>>21&31,b=w>>16&31,d=w>>11&31,k=w&65535;
        string x=reg(a), y=reg(b), z=reg(d), u=to_string(k);
        string addr="uint32_t("+x+")+("+to_string(int16_t(k))+")";
        // ADDIU computes a guest register value. Only effective memory accesses
        // can map private kernel storage to physical RAM.
        if(op!=9 && start>=0x80074000u && start<0x80077000u)addr="palKernelData("+addr+")";
        if(start>=0x80075000 && start<0x80075300 && op==16){
            if(a==4 && (d==0 || d==2 || d==3 || d==5 || d==10)){
                o<<"s.palCp0["<<d<<"]=uint32_t("<<y<<");\n";return;
            }
            if(!a && b && (d==0 || d==2 || d==3 || d==5 || d==6 || d==10)){
                if(d==6)o<<y<<"=sx(s.wired);\n";
                else o<<y<<"=sx(s.palCp0["<<d<<"]);\n";
                return;
            }
            if(w==0x42000001 || w==0x42000002 || w==0x42000006 || w==0x42000008){
                o<<"s.palTlbOperation("<<(w&63)<<");\n";return;
            }
        }
        if(op==17 && a==16 && (w&63)==6 && !b){o<<"s.fp["<<(w>>6&31)<<"]=s.fp["<<d<<"];\n";return;}
        if(op==17 && a==16 && ((w&63)==40 || (w&63)==41)){
            o<<"s.fp["<<(w>>6&31)<<"]=(eeOrder(s.fp["<<d<<"])"<<((w&1)?"<":">")<<"eeOrder(s.fp["<<b<<"]))?s.fp["<<d<<"]:s.fp["<<b<<"];\n";return;
        }

        if((w&0xfc0007ff)==0x70000688 && d){ // PEXTLB
            o<<"{auto l="<<y<<",r="<<x<<";"<<z<<"=s.hi["<<d<<"]=0;"
              "for(unsigned i=0;i<8;i++)(i<4?"<<z<<":s.hi["<<d<<"])|="
              "(((l>>(8*i))&255)|(((r>>(8*i))&255)<<8))<<((i%4)*16);}\n";return;
        }
        if(w==0x70022ec8){
            o<<"{s.lo[5]=s.hi[5]=0;for(unsigned i=0;i<8;i++)s.lo[5]|=(((i<4?s.lo[2]:s.hi[2])>>((i%4)*16))&255)<<(8*i);}\n";return;
        }
        if((w&0xfc0007ff)==0x70000588 && d){
            o<<"{auto l="<<y<<",r="<<x<<";"<<z<<"=s.hi["<<d<<"]=0;for(unsigned i=0;i<4;i++)(i<2?"<<z<<":s.hi["<<d<<"])|=(((l>>(16*i))&65535)|(((r>>(16*i))&65535)<<16))<<(32*(i%2));}\n";return;
        }
        if(op==30 && b){o<<"{auto q=("<<addr<<")&~15u;"<<y<<"=s.read(q,8);s.hi["<<b<<"]=s.read(q+8,8);}\n";return;}
        if((w&0xffff0000)==0xbd180000){o<<"std::atomic_thread_fence(std::memory_order_seq_cst);\n";return;}
        if(!w || op==51) return; // PREF hint
        unsigned fd=w>>6&31,func=w&63;
        if(op==17 && a==16 && func==7 && !b){
            o<<"s.fp["<<fd<<"]=s.fp["<<d<<"]^0x80000000u;\n";return;
        }
        if(op==17 && a==16 && func==3){
            o<<"s.fp["<<fd<<"]=eeDivide(s.fp["<<d<<"],s.fp["<<b<<"],s.control);\n";return;
        }
        if(op==17 && a==16 && func==2){
            o<<"s.fp["<<fd<<"]=eeMultiply(s.fp["<<d<<"],s.fp["<<b<<"]);\n";return;
        }
        if(op==17 && a==16 && func<=1){
            o<<"s.fp["<<fd<<"]=std::bit_cast<uint32_t>(s.real("<<d<<")"<<(func==1?"-":"+")<<"s.real("<<b<<"));\n";return;
        }
        if(op==17 && a==20 && func==32 && !b){
            o<<"s.fp["<<fd<<"]=std::bit_cast<uint32_t>(float(int32_t(s.fp["<<d<<"])));\n";return;
        }
        if(op==17 && a==16 && func==36 && !b){
            // CVT.W.S truncates toward zero and saturates on overflow.
            // Inspect the exponent before casting, including EE exponent 255.
            o<<"{uint32_t bits=s.fp["<<d<<"];s.fp["<<fd<<"]=(bits&0x7fffffffu)>=0x4f000000u?"
              "((bits>>31)?0x80000000u:0x7fffffffu):uint32_t(int32_t(std::bit_cast<float>(bits)));}\n";return;
        }
        if(op==17 && !a && b && !(w&2047)){o<<y<<"=sx(s.fp["<<d<<"]);\n";return;}

        if(w==0x4003c801 || w==0x4005c803){o<<y<<"=sx(s.perf["<<(w&3)<<"]);\n";return;}
        if(w==0x4842e800){o<<"s.lo[2]=s.vi[29];\n";return;}
        if((w&0xfc0007ff)==0x70000488 && d){
            o<<"{auto l="<<y<<",r="<<x<<";s.hi["<<d<<"]=(l>>32)|(r&0xffffffff00000000ull);"<<z<<"=uint32_t(l)|(r<<32);}\n";return;
        }
        if((w&0xfc0007ff)==0x70000389 && d){
            o<<"s.hi["<<d<<"]="<<x<<";"<<z<<"="<<y<<";\n";return;
        }
        if(op==31 && b){
            o<<"{auto q=("<<addr<<")&~15u;s.store(q,8,"<<y<<");s.store(q+8,8,s.hi["<<b<<"]);}\n";return;
        }
        if(w==0x4be0076c || w==0x4be0072c){o<<"s.vf["<<fd<<"]={};\n";return;}
        if(w==0x4bff033c){o<<"s.vf[31]={0,0,0,0x3f800000};\n";return;}
        if(w==0x4bfe033d){o<<"s.vf[30]={0,0,0x3f800000,0};\n";return;}
        if(w==0x4a800743 || w==0x4b000703){o<<"s.vf["<<fd<<"]["<<(w==0x4a800743?1:0)<<"]=0x3f800000;\n";return;}
        if(op==62){o<<"s.putVector("<<addr<<",s.vf["<<b<<"]);\n";return;}
        if(op==49){o<<"s.fp["<<b<<"]=s.read("<<addr<<",4);\n";return;}
        if(w==0x46800020){o<<"s.fp[0]=std::bit_cast<uint32_t>(float(int32_t(s.fp[0])));\n";return;}
        if(w==0x46140303){o<<"require(s.real(20)==12.0f);s.fp[12]=std::bit_cast<uint32_t>(s.real(0)/s.real(20));\n";return;}
        if(w==0x46006506){o<<"s.fp[20]=s.fp[12];\n";return;}
        if(w==0x4600ab06){o<<"s.fp[12]=s.fp[21];\n";return;}
        if(w==0x460c0036){o<<"s.cond=eeOrder(s.fp[0])<=eeOrder(s.fp[12]);\n";return;}
        if(w==0x46006301){o<<"s.fp[12]=std::bit_cast<uint32_t>(s.real(12)-s.real(0));\n";return;}
        if(w==0x46010002){o<<"s.fp[0]=std::bit_cast<uint32_t>(s.real(0)*s.real(1));\n";return;}
        if(w==0x48c26801 || w==0x48c27001){o<<"s.vi["<<d<<"]=s.lo[2];\n";return;}
        if((w&0xffe0ffff)==0x40803000){o<<"s.wired=s.lo["<<b<<"];\n";return;}
        if((w&0xffe0fffc)==0x4080c800){o<<"s.perf["<<(w&3)<<"]=s.lo["<<b<<"];\n";return;}
        if(!op && (w&63)==25){
            o<<"{uint64_t prod=uint64_t(uint32_t("<<x<<"))*uint32_t("<<y<<");s.special[0]=sx(prod>>32);s.special[1]=sx(prod);}\n";return;
        }
        if(!op && (w&63)==27){
            o<<"{uint32_t dividend=uint32_t("<<x<<"),divisor=uint32_t("<<y<<");"
              "s.special[0]=sx(divisor?dividend%divisor:dividend);"
              "s.special[1]=sx(divisor?dividend/divisor:UINT32_MAX);}\n";
            return;
        }
        if(!op && (w&63)==16){o<<z<<"=s.special[0];\n";return;}
        if((w>>21)==0x224){o<<"s.fp["<<d<<"]=uint32_t("<<y<<");\n";return;}
        if(op==57){o<<"s.store("<<addr<<",4,s.fp["<<b<<"]);\n";return;}
        if(w==0x4844e000){o<<"s.lo[4]=s.vuReset;\n";return;}
        if(w==0x48c4e000){o<<"s.vuReset=s.lo[4];\n";return;}
        if((w&0xfc00003f)==13){
            o<<"{s.breakFault("<<branchPC+4<<",true);throw std::runtime_error(\"EE BREAK delay code="
             <<(w>>6)<<" pc=0x"<<hex<<branchPC+4<<dec<<"\");}\n";return;
        }
        if(!op && (w&63)==26){
            o<<"{int64_t a=int32_t("<<x<<"),b=int32_t("<<y<<");require(b!=0);s.special[0]=sx(a%b);s.special[1]=sx(a/b);}\n";return;
        }
        if(op==28 && (w&2047)==24 && d){
            o<<"{uint64_t prod=int64_t(int32_t("<<x<<"))*int32_t("<<y<<");s.special[2]=sx(prod>>32);s.special[3]=sx(prod);"<<z<<"=s.special[3];}\n";return;
        }
        if(!op && (w&63)==24){
            o<<"{uint64_t prod=int64_t(int32_t("<<x<<"))*int32_t("<<y<<");s.special[0]=sx(prod>>32);s.special[1]=sx(prod);";
            if(d)o<<z<<"=s.special[1];";
            o<<"}\n";return;
        }
        if(op==26 || op==27 || op==44 || op==45 || op==34 || op==38 || op==42 || op==46){
            if(b || op>=40)o<<"s.merge("<<addr<<","<<y<<","<<op<<");\n";
            else o<<"{uint64_t discard=0;s.merge("<<addr<<",discard,"<<op<<");}\n";
            return;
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
        if(op==1 && (b==24 || b==25)){ // MTSAB / MTSAH, store byte offset
            o<<"s.sa=(("<<x<<"^"<<k<<")&"<<(b==24?15:7)<<")*"<<(b==24?1:2)<<";\n";return;
        }
        if(w==0x46010018){o<<"require(!s.fp[0] && !s.fp[1]);s.acc=0;\n";return;}
        if((w&0xffe0ffff)==0x40006000 && b){o<<y<<"=sx(s.status);\n";return;}
        if((w&0xffe0ffff)==0x40806000){o<<"s.status=uint32_t("<<y<<");\n";return;}
        if((w&0xffe0ffff)==0x40807000){o<<"s.epc=uint32_t("<<y<<");\n";return;}
        if(op==16 && !a && b && !(w&2047) && (d==8 || d==13 || d==14 || d==23)){
            o<<y<<"=sx(s."<<(d==8?"badVAddr":d==13?"cause":d==14?"epc":"badPAddr")<<");\n";return;
        }
        if((w&0xffff07ff)==0x28 && d){o<<z<<"=s.sa;\n";return;}
        if((w&0xfc1fffff)==0x29){o<<"s.sa="<<x<<"&15u;\n";return;}
        if((w&0xfc1fffff)==0x11 || (w&0xfc1fffff)==0x70000011){
            o<<"s.special["<<(op?2:0)<<"]="<<x<<";\n";return;
        }
        if(w==0x409ff000){o<<"s.errorPC=s.lo[31];\n";return;}
        if(w==0x42000039){o<<"s.status&=~0x10000u;\n";return;}
        if(w==0x42000038){o<<"s.status|=0x10000u;\n";return;}
        if(w==0xf || w==0x40f){o<<"std::atomic_thread_fence(std::memory_order_seq_cst);\n";return;}
        if(w==0x44c0f800){o<<"s.control=0;\n";return;}
#ifdef TT_CORE_EXTENSIONS
#include "extra_ops.hpp"
#endif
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
        case 39:o<<y<<"=uint32_t(s.read("<<addr<<",4))";break;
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
            case 4:o<<"sx(uint32_t("<<y<<")<<("<<x<<"&31))";break;
            case 6:o<<"sx(uint32_t("<<y<<")>>("<<x<<"&31))";break;
            case 20:o<<y<<"<<("<<x<<"&63)";break;
            case 22:o<<y<<">>("<<x<<"&63)";break;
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
            case 59:check(!a);o<<"uint64_t(int64_t("<<y<<")>>"<<(w>>6&31)<<")";break;
            default:cerr<<"unsupported "<<hex<<w<<endl;check(false);
            } break;
        default:cerr<<"unsupported "<<hex<<w<<endl;check(false);
        }
        o<<";\n";
    };
    o<<"__declspec(noinline) void run_"<<hex<<start<<dec<<"(Machine& s){\n";
    for(unsigned pc=start;pc<=end;pc+=4){
        branchPC=pc;
        unsigned w=read(pc), op=w>>26;
        o<<"L"<<pc<<": {\n";
        if((w&0xfc00003f)==13){
            // No console exception handler is installed. Preserve the fault PC
            // and stop before the next word (often a library import ID).
            // A linked import replaces BREAK with J. Only accept that exact
            // form with the original ADDIU zero,zero,id delay instruction.
            if(w==0x4d && ((pc>=0x4de070 && pc<0x4de2f0) || (pc>=0x511fa0 && pc<0x512000))){
                const unsigned slot=read(pc+4);
                check(slot>>16==0x2400);
                o<<"auto link=uint32_t(s.read("<<pc<<",4));"
                   "if((link>>26)==2 && s.read("<<pc+4<<",4)=="<<slot<<"u){"
                   "s.pc=(link&0x3ffffffu)<<2;return;}\n";
            }
            o<<"s.breakFault("<<dec<<pc<<",false);throw std::runtime_error(\"EE BREAK code="<<(w>>6)
             <<" pc=0x"<<hex<<pc<<dec<<"\");\n";
        }else if(w==0x42000018){
            check(pc==end);
            o<<"if(s.status&4){s.status&=~4u;s.pc=s.errorPC;}"
               "else{s.status&=~2u;s.pc=s.epc;}return;\n";
        } else if(op==1 && (w>>16&30)==24)emit(w);
        else if(w==0x00600008 && !read(pc+4)){
            check(pc+4==end && !read(pc+4));o<<"s.pc=uint32_t(s.lo[3]);s.traceIndirect("<<pc<<"u,s.pc);return;\n";pc+=4;
        }else if((w&0xfc1fffff)==0x0000f809){
            check(pc+4==end);
            o<<"auto dest=uint32_t("<<reg(w>>21&31)<<"); s.lo[31]=";
            if(pc&0x80000000u)o<<"sx("<<pc+8<<"u);\n";
            else o<<pc+8<<";\n";
            emit(read(pc+4));
            o<<"s.pc=dest;s.traceIndirect("<<pc<<"u,dest);return;\n";pc+=4;
        }
#ifdef TT_CORE_EXTENSIONS
        else if((w>>18)==0x1140){
            check(pc+4==end);
            o<<"bool take="<<((w&65536)?"":"!")<<"s.cond;\n";
            if(w&0x20000)o<<"if(take){\n";
            emit(read(pc+4));
            if(w&0x20000)o<<"}\n";
            o<<"s.pc=take?"<<pc+4+4*int16_t(w)<<":"<<pc+8<<";return;\n";
            pc+=4;
        }else if((w&0xfc1fffff)==8){
            check(pc+4==end);
            o<<"auto dest=uint32_t("<<reg(w>>21&31)<<");\n";
            emit(read(pc+4));o<<"s.pc=dest;s.traceIndirect("<<pc<<"u,dest);return;\n";pc+=4;
        }
#endif
        else if(w>>16==0x4100){
            check(pc+4==end);
            unsigned dest=pc+4+4*int16_t(w);
            o<<"bool waitDma=(s.dmaPriority & ~s.dmaStat & 1023u)!=0;\n";
            emit(read(pc+4));
            o<<"s.pc=waitDma?"<<dest<<"u:"<<pc+8<<"u;return;\n";pc+=4;
        }
        else if(w==0x45000005){
            emit(read(pc+4));o<<"if(!s.cond)goto L"<<pc+24<<";\n";pc+=4;
        }else if(w==12){
            check(pc==end);
            o<<"s.pc="<<pc<<";return;\n";
        } else if(op==2 || op==3 || op==4 || op==5 || op==20 || op==21 || op==22 || op==23 || op==6 || op==7 || op==1 || w==0x03e00008){
            check(pc+4<=end);
            unsigned dest=((pc+4)&0xf0000000u)|((w&0x3ffffff)<<2);
            if(op==4 || op==5 || op==20 || op==21 || op==22 || op==23 || op==6 || op==7 || op==1){
                dest=pc+4+4*int16_t(w);
                if(op==6 || op==22){check(!(w>>16&31));o<<"bool take=int64_t("<<reg(w>>21&31)<<")<=0;\n";}else if(op==7 || op==23){
                    check(!(w>>16&31));o<<"bool take=int64_t("<<reg(w>>21&31)<<")>0;\n";
                } else if(op==1){
                    check((w>>16&31)<=3);
                    o<<"bool take=int64_t("<<reg(w>>21&31)<<")"<<((w>>16&1)?">=0":"<0")<<";\n";
                } else if((w>>21&31)==(w>>16&31)) o<<"bool take="<<(op==4 || op==20)<<";\n";
                else o<<"bool take="<<reg(w>>21&31)<<(op!=5 && op!=21?"==":"!=")<<reg(w>>16&31)<<";\n";
            }
            if(op==3 && (pc&0x80000000u))o<<"s.lo[31]=sx("<<pc+8<<"u);\n";
            else if(op==3)o<<"s.lo[31]="<<pc+8<<";\n";
            if(!op) o<<"auto target=uint32_t(s.lo[31]);\n";
            if((op==20 || op==21 || op==22 || op==23 || (op==1 && (w>>16&31)>=2)) && read(pc+4))o<<"if(take) ";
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
    if(fallthrough)o<<"s.pc="<<dec<<end+4<<";return;}\n";
    else o<<"throw std::runtime_error(\"unexpected exit\");}\n";
}

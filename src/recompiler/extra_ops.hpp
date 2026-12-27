// Additional lowering for the post-startup graph.
if(op==47 && (b==16 || b==20 || b==22)){
    o<<"s.indexedCache("<<addr<<","<<b<<");\n";return;
}
if((w&0xffe0ffff)==0x4000e000 && b){
    o<<y<<"=sx(s.tagLo);\n";return;
}
if(op==28 && !a && d && (w&2047)==0x7c8){ // PPAC5: RGBA8888 to A1B5G5R5
    o<<"{auto pack=[](uint64_t r){return ((r>>3)&0x0000001f0000001full)|"
       "((r>>6)&0x000003e0000003e0ull)|((r>>9)&0x00007c0000007c00ull)|"
       "((r>>16)&0x0000800000008000ull);};"
      <<z<<"=pack("<<y<<");s.hi["<<d<<"]=pack(s.hi["<<b<<"]);}\n";
    return;
}
if(op==28 && d && (w&2047)==0x4c9){ // PXOR
    o<<z<<"="<<x<<"^"<<y<<";s.hi["<<d<<"]=s.hi["<<a<<"]^s.hi["<<b<<"];\n";
    return;
}
if(op==28 && d && (w&2047)==0x2a8){ // PCEQB
    o<<"{auto equalBytes=[](uint64_t diff){uint64_t mask=0;"
        "for(unsigned i=0;i<64;i+=8)if(!uint8_t(diff>>i))mask|=255ull<<i;return mask;};"
      <<z<<"=equalBytes("<<x<<"^"<<y<<");s.hi["<<d<<"]=equalBytes(s.hi["<<a<<"]^s.hi["<<b<<"]);}\n";
    return;
}
if((w&0xfc1fffff)==0x70000013){ // MTLO1, second scalar LO
    o<<"s.special[3]="<<x<<";\n";return;
}
if((w&0xfc1fffff)==0x13){ // MTLO, scalar LO0 only
    o<<"s.special[1]="<<x<<";\n";return;
}
if(op==55 && !b){ // LD into zero still performs the memory access.
    o<<"(void)s.read("<<addr<<",8);\n";return;
}
if(op==28 && !a && d && (w&2047)==0x6e9){ // PCPYH, one broadcast per doubleword
    o<<"{auto broadcast=[](uint64_t r){return (r&65535ull)*0x0001000100010001ull;};"
      <<z<<"=broadcast("<<y<<");s.hi["<<d<<"]=broadcast(s.hi["<<b<<"]);}\n";
    return;
}
if(op==28 && !a && d && (w&63)==60){ // PSLLW, four independent 32-bit lanes
    o<<"{auto shift=[](uint64_t r){return (r<<"<<fd<<")&0x"<<hex
      <<(0x0000000100000001ull*(0xffffffffu<<fd))<<dec<<"ull;};"
      <<z<<"=shift("<<y<<");s.hi["<<d<<"]=shift(s.hi["<<b<<"]);}\n";
    return;
}
if(op==28 && !a && !b && (w&2047)==0xf0){ // PMFHL.LH
    if(d)o<<"{auto halves=[](uint64_t v){return (v&65535ull)|((v>>16)&0xffff0000ull);};"
        <<z<<"=halves(s.special[1])|(halves(s.special[0])<<32);"
        "s.hi["<<d<<"]=halves(s.special[3])|(halves(s.special[2])<<32);}\n";
    return;
}
if(op==28 && ((w&2047)==0x709 || (w&2047)==0x409)){
    o<<"s.multiplyHalf("<<d<<","<<a<<","<<b<<","<<((w&2047)==0x409)<<");\n";return;
}
if(op==28 && (w&2047)==0x1b){ // DIVU1: independent second HI/LO pair
    o<<"{uint32_t n=uint32_t("<<x<<"),den=uint32_t("<<y<<");"
        "s.special[2]=sx(den?n%den:n);s.special[3]=sx(den?n/den:UINT32_MAX);}\n";return;
}
if(op==28 && !a && !b && d && (w&0x7ff)==(d<<6|func) && (func==16 || func==18)){
    o<<z<<"=s.special["<<(func==16?2:3)<<"];\n";return;
}
if(op==28 && d && (w&2047)==0x4a8){ // PEXTUW: Rt2, Rs2, Rt3, Rs3
    o<<"{auto l=s.hi["<<b<<"],r=s.hi["<<a<<"];s.hi["<<d<<"]=(l>>32)|(r&0xffffffff00000000ull);"
      <<z<<"=uint32_t(l)|(r<<32);}\n";return;
}
if(op==28 && d && (w&2047)==0x6e8){ // QFSRV
    o<<"{uint64_t pair[4]={"<<y<<",s.hi["<<b<<"],"<<x<<",s.hi["<<a<<"]};"
      "require(s.sa<16);auto p=reinterpret_cast<unsigned char*>(pair)+s.sa;"
      "std::memcpy(&"<<z<<",p,8);std::memcpy(&s.hi["<<d<<"],p+8,8);}\n";return;
}
if(op==28 && d && (w&2047)==0x6c8){ // PPACB
    o<<"{auto pack=[](uint64_t l,uint64_t h){uint64_t r=0;"
      "for(unsigned i=0;i<4;i++){r|=((l>>(16*i))&255)<<(8*i);r|=((h>>(16*i))&255)<<(32+8*i);}return r;};"
      "auto lo=pack("<<y<<",s.hi["<<b<<"]),hi=pack("<<x<<",s.hi["<<a<<"]);"
      <<z<<"=lo;s.hi["<<d<<"]=hi;}\n";return;
}
if(op==28 && d){
    unsigned sub=w&2047;
    if(sub==0x688 || sub==0x6a8){ // PEXTLB / PEXTUB
        auto source=[&](unsigned reg){return sub==0x688?"s.lo["+to_string(reg)+"]":"s.hi["+to_string(reg)+"]";};
        o<<"{uint64_t l="<<source(a)<<",r="<<source(b)<<",v[2]={};"
           "for(unsigned i=0;i<8;i++)v[i/4]|=(((r>>(8*i))&255)|(((l>>(8*i))&255)<<8))<<(16*(i%4));"
           <<z<<"=v[0];s.hi["<<d<<"]=v[1];}\n";
        return;
    }
    if(sub==0x4a9 || sub==0x4e9 || sub==0x108 || sub==0x148 || sub==0x1c8 || sub==0x608 || sub==0x1e8 || sub==0x6c9 || func==52 || func==54 || func==62){
        o<<"{auto lanes=[](uint64_t l,uint64_t r)->uint64_t{uint64_t v=0;";
        if(sub==0x4a9)o<<"v=l|r;"; // POR
        if(sub==0x4e9)o<<"v=~(l|r);"; // PNOR
        if(sub==0x108)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t((l>>i)+(r>>i)))<<i;"; // PADDH
        if(sub==0x148)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t((l>>i)-(r>>i)))<<i;"; // PSUBH
        if(func==52)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t(uint32_t(r>>i)<<"<<(fd&15)<<"))<<i;"; // PSLLH
        if(sub==0x1c8)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t(std::max(int16_t(l>>i),int16_t(r>>i))))<<i;"; // PMAXH
        if(sub==0x608)o<<"for(unsigned i=0;i<64;i+=8)v|=uint64_t(uint8_t(std::clamp(int8_t(l>>i)+int8_t(r>>i),-128,127)))<<i;"; // PADDSB
        if(sub==0x1e8)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t(std::min(int16_t(l>>i),int16_t(r>>i))))<<i;"; // PMINH
        if(sub==0x6c9)o<<"for(unsigned i=0;i<64;i+=16)v|=((r>>(48-i))&65535)<<i;"; // PREVH
        if(func==54)o<<"for(unsigned i=0;i<64;i+=16)v|=uint64_t(uint16_t(r>>i)>>"<<(fd&15)<<")<<i;";
        if(func==62)o<<"for(unsigned i=0;i<64;i+=32)v|=uint64_t(uint32_t(r>>i)>>"<<fd<<")<<i;";
        o<<"return v;};"<<z<<"=lanes("<<x<<","<<y<<");s.hi["<<d<<"]=lanes(s.hi["<<a<<"],s.hi["<<b<<"]);}\n";
        return;
    }
}
if(w==0x4a0002ff)return; // VNOP
if(w==0x4a0024b8){o<<"vu0_92(s);\n";return;}
if(w==0x4a004278){o<<"vu0_109(s);\n";return;}
if(w==0x4a0012f8 || w==0x4a001378){
    o<<"skinVertex(s,"<<(w==0x4a0012f8)<<");\n";return;
}
if(w==0x4a003d38){o<<"vu0_f4(s);\n";return;}
if(w==0x4a002e38){o<<"vu0_b8(s);\n";return;}
if(w==0x4a003278){o<<"vu0_c9(s);\n";return;}
if(w==0x4a0002f8 || w==0x4a0003f8 || w==0x4a0005f8 || w==0x4a0007f8){
    o<<"vuRot"<<((w>>6)&0x7fff)<<"(s);\n";return;
}
if(op==28 && (w&2047)==0x5c8 && d){ // PPACH
    o<<"{auto pack=[](uint64_t l,uint64_t h){return (l&65535)|((l>>16)&0xffff0000ull)|"
       "((h&65535)<<32)|((h>>32)<<48);};"
       "auto low=pack("<<y<<",s.hi["<<b<<"]),high=pack("<<x<<",s.hi["<<a<<"]);"
       <<z<<"=low;s.hi["<<d<<"]=high;}\n";return;
}
if(w==0x4be00143){ // VADDw vf05,vf00,vf00w
    o<<"s.vf[5]={0x3f800000,0x3f800000,0x3f800000,0x40000000};\n";return;
}
if(op==18 && (a&16)){
    if(func>=16 && func<=23 && fd){ // VMAXbc / VMINIbc
        // Read the broadcast component before an aliased destination write.
        o<<"{auto v=[&](unsigned r,unsigned k){return r?std::bit_cast<float>(s.vf[r][k]):float(k==3);};"
           "const float rhs=v("<<b<<","<<(func&3)<<");";
        for(unsigned lane=0;lane<4;++lane)if(a&(8>>lane))
            o<<"s.vf["<<fd<<"]["<<lane<<"]=std::bit_cast<uint32_t>(std::"<<(func<20?"max":"min")
             <<"(v("<<d<<","<<lane<<"),rhs));";
        o<<"}\n";return;
    }
    if((w&2047)==0x2fe || func==0x2e){ // VOPMULA / VOPMSUB
        // The second instruction exchanges operands to finish the cross
        // product. Snapshot both inputs before any aliased destination write.
        o<<"{auto v=[&](unsigned r,unsigned k){return r?std::bit_cast<float>(s.vf[r][k]):0.f;};"
           "float product[3];for(unsigned k=0;k<3;++k)product[k]=v("<<d<<",(k+1)%3)*v("<<b<<",(k+2)%3);";
        for(unsigned k=0;k<3;++k)if(a&(8>>k)){
            if(func==0x2e){
                if(fd)o<<"s.vf["<<fd<<"]["<<k<<"]=std::bit_cast<uint32_t>(s.vuAcc["<<k<<"]-product["<<k<<"]);";
            }else o<<"s.vuAcc["<<k<<"]=product["<<k<<"];";
        }
        o<<"}\n";return;
    }
    if((w&2047)==0x43e && d){ // VRINIT R, VF[fs].fsf
        o<<"s.vi[20]=0x3f800000u|(s.vf["<<d<<"]["<<(a&3)<<"]&0x7fffffu);\n";return;
    }
    if((w&2047)==0x43c){ // VRNEXT advances R once for all enabled lanes.
        o<<"{auto r=s.vi[20];s.vi[20]=0x3f800000u|((r<<1)&0x7fffffu)|(((r>>4)^(r>>22))&1u);}\n";
        if(b)for(unsigned k=0;k<4;++k)if(a&(8>>k))
            o<<"s.vf["<<b<<"]["<<k<<"]=s.vi[20];\n";
        return;
    }
    if((w&2047)==0x33d && b){ // VMR32: Y,Z,W,X
        o<<"{auto v=s.vf["<<d<<"];";
        if(!d)o<<"v={0,0,0,0x3f800000};";
        o<<"for(unsigned k=0;k<4;++k)if("<<(a&15)<<"&(8u>>k))s.vf["<<b<<"][k]=v[(k+1)&3];}\n";
        return;
    }
    if(((w&2047)==0x2bd || (w&2047)==0x2fd) && d && b){ // VMADDA / VMSUBA
        o<<"for(unsigned k=0;k<4;++k)if("<<(a&15)<<"&(8u>>k))s.vuAcc[k]"<<((w&2047)==0x2bd?"+=":"-=")<<
           "std::bit_cast<float>(s.vf["<<d<<"][k])*std::bit_cast<float>(s.vf["<<b<<"][k]);\n";
        return;
    }
    if((w&2044)==0x3c){ // VADDA broadcast
        o<<"{auto v=[&](unsigned r,unsigned k){return r?std::bit_cast<float>(s.vf[r][k]):float(k==3);};"
           "for(unsigned k=0;k<4;++k)if("<<(a&15)<<"&(8u>>k))s.vuAcc[k]=v("<<d<<",k)+v("<<b<<","<<(w&3)<<");}\n";
        return;
    }
    if((func==43 || func==47) && fd && b && d){ // VMAX / VMINI
        for(unsigned k=0;k<4;++k)if(a&(8>>k))
            o<<"s.vf["<<fd<<"]["<<k<<"]=std::bit_cast<uint32_t>(std::"<<(func==43?"max":"min")
             <<"(std::bit_cast<float>(s.vf["<<d<<"]["<<k<<"]),std::bit_cast<float>(s.vf["<<b<<"]["<<k<<"])));\n";
        return;
    }
    if((w&2046)==0x17c && b && d){ // VFTOI0 / VFTOI4
        for(unsigned k=0;k<4;++k)if(a&(8>>k))
            o<<"s.vf["<<b<<"]["<<k<<"]=uint32_t(int32_t(std::clamp(double(std::bit_cast<float>(s.vf["<<d<<"]["<<k<<"]))*"<<((w&1)?16:1)<<",-2147483648.,2147483647.)));\n";
        return;
    }
    if((w&2047)==0x3bc || (w&2047)==0x3be){ // VDIV / VRSQRT
        o<<"{auto v=[&](unsigned r,unsigned k){return r?std::bit_cast<float>(s.vf[r][k]):float(k==3);};"
           "float num=v("<<d<<","<<(a&3)<<"),den=v("<<b<<","<<(a>>2&3)<<");";
        if(w&2)o<<"den=std::sqrt(std::fabs(den));";
        o<<"s.vi[22]=den==0?(0x7fffffffu|((std::bit_cast<uint32_t>(num)^std::bit_cast<uint32_t>(den))&0x80000000u)):"
           "std::bit_cast<uint32_t>(num/den);}\n";return;
    }
    if(w==0x4a0003bf)return; // VWAITQ: macro-mode quotient computed synchronously
    if(func==28 && fd && !b){ // VMULq
        for(unsigned k=0;k<4;++k)if(a&(8>>k))
            o<<"s.vf["<<fd<<"]["<<k<<"]=std::bit_cast<uint32_t>(std::bit_cast<float>(s.vf["<<d<<"]["<<k<<"])*std::bit_cast<float>(s.vi[22]));\n";
        return;
    }
    if((w&2047)==0x13c && b && d){ // VITOF0
        for(unsigned k=0;k<4;++k)if(a&(8>>k))
            o<<"s.vf["<<b<<"]["<<k<<"]=std::bit_cast<uint32_t>(float(int32_t(s.vf["<<d<<"]["<<k<<"])));\n";
        return;
    }
    if((w&2047)==0x33c && b){ // VMOVE, including constant VF00
        for(unsigned lane=0;lane<4;++lane)if(a&(8>>lane)){
            if(d)o<<"s.vf["<<b<<"]["<<lane<<"]=s.vf["<<d<<"]["<<lane<<"];\n";
            else o<<"s.vf["<<b<<"]["<<lane<<"]="<<(lane==3?0x3f800000:0)<<"u;\n";
        }
        return;
    }
    // VCLIPw compares XYZ against |W|. CORE also sets the W mask bit
    // at 4c3e84, but there are still only six comparison flags.
    if((w&2047)==0x1ff && (a&14)==14 && b && d){
        o<<"{float limit=std::fabs(std::bit_cast<float>(s.vf["<<b<<"][3]));"
           "unsigned flags=(s.vi[18]<<6)&0xffffffu;"
           "for(unsigned k=0;k<3;++k){float x=std::bit_cast<float>(s.vf["<<d<<"][k]);"
           "flags|=(x>limit?1u:x< -limit?2u:0u)<<(2*k);}s.vi[18]=flags;}\n";
        return;
    }
    if(fd && (func<8 || (func>=40 && func<=42) || func==44)){
        // VADD/VSUB broadcast and lane-wise VADD, VMADD, VMUL, VSUB.
        // Snapshot both operands before a write aliases the broadcast lane.
        o<<"{auto v=[&](unsigned r,unsigned k){return r?std::bit_cast<float>(s.vf[r][k]):float(k==3);};"
           "std::array<float,4> result{};for(unsigned k=0;k<4;++k){float l=v("<<d<<",k),r=v("<<b<<",";
        if(func<8)o<<(func&3);else o<<"k";
        o<<");result[k]="<<(func==41?"s.vuAcc[k]+l*r":func==42?"l*r":func==44||(func&4)?"l-r":"l+r")
         <<";}for(unsigned k=0;k<4;++k)if("<<(a&15)<<"&(8u>>k))s.vf["<<fd<<"][k]=std::bit_cast<uint32_t>(result[k]);}\n";
        return;
    }
    if(emitVuProduct(o,w))return;
}
// VU0 integer registers and aligned quadword loads during context switches.
if((w&0xffe007fe)==0x48a00000 && d){ // QMTC2
    o<<"s.vf["<<d<<"]={uint32_t("<<y<<"),uint32_t("<<y<<">>32),"
      "uint32_t(s.hi["<<b<<"]),uint32_t(s.hi["<<b<<"]>>32)};\n";return;
}
if((w&0xffe007fe)==0x48200000 && b && d){ // QMFC2
    o<<"{const auto& v=s.vf["<<d<<"];"<<y<<"=v[0]|(uint64_t(v[1])<<32);"
      "s.hi["<<b<<"]=v[2]|(uint64_t(v[3])<<32);}\n";return;
}
if((w&0xffe007fe)==0x48400000 && b && d==18){
    o<<y<<"=s.vi[18]&0xffffffu;\n";return;
}
if((w&0xffe007fe)==0x48400000 && b && d>0 && d<16){
    o<<y<<"=uint64_t(int64_t(int16_t(s.vi["<<d<<"])));\n";return;
}
if((w&0xffe007fe)==0x48c00000 && d>0 && d<16){
    o<<"s.vi["<<d<<"]=uint16_t("<<y<<");\n";return;
}
if(op==54 && b){
    o<<"{uint32_t q="<<addr<<";require(!(q&15));"
        "for(unsigned lane=0;lane<4;++lane)s.vf["<<b<<"][lane]=uint32_t(s.read(q+4*lane,4));}\n";
    return;
}
if(op==17 && a==16 && func==5 && !b){ // ABS.S fd, fs
    o<<"s.fp["<<fd<<"]=s.fp["<<d<<"]&0x7fffffffu;\n";
    return;
}
if(op==17 && a==16 && func==22){ // EE RSQRT.S fd, fs, ft
    o<<"{float lhs=s.real("<<d<<"),rhs=s.real("<<b<<");"
      "s.control&=~0x30000u;"
      "if(rhs==0.f){s.control|=lhs==0.f?0x20040u:0x10020u;"
      "s.fp["<<fd<<"]=0x7fffffffu|(s.fp["<<d<<"]&0x80000000u);}"
      "else{if(rhs<0.f)s.control|=0x20040u;"
      "s.fp["<<fd<<"]=std::bit_cast<uint32_t>(lhs/std::sqrt(std::fabs(rhs)));}}\n";
    return;
}
if(op==17 && a==16 && func==4 && !d){ // EE SQRT.S fd, ft
    o<<"s.fp["<<fd<<"]=std::bit_cast<uint32_t>(std::sqrt(std::fabs(s.real("<<b<<"))));\n";
    return;
}
if(op==28 && (w&2047)==0xc8 && d){ // PMAXW
    o<<"{auto maxw=[](uint64_t l,uint64_t r){uint64_t v=0;"
        "for(unsigned i=0;i<64;i+=32){auto a=int32_t(l>>i),b=int32_t(r>>i);"
        "v|=uint64_t(uint32_t(a>b?a:b))<<i;}return v;};"
      <<z<<"=maxw("<<x<<","<<y<<");s.hi["<<d<<"]=maxw(s.hi["<<a<<"],s.hi["<<b<<"]);}\n";
    return;
}
if(op==28 && (w&2047)==0x329){ // PMULTUW, word lanes 0 and 2
    o<<"{uint64_t p=uint64_t(uint32_t("<<x<<"))*uint32_t("<<y<<"),"
        "q=uint64_t(uint32_t(s.hi["<<a<<"]))*uint32_t(s.hi["<<b<<"]);"
        "s.special[0]=sx(p>>32);s.special[1]=sx(p);"
        "s.special[2]=sx(q>>32);s.special[3]=sx(q);";
    if(d)o<<z<<"=p;s.hi["<<d<<"]=q;";
    o<<"}\n";return;
}
// Signed ADD(I), SUB and their doubleword variants trap on overflow.
if(op==8 || op==24 || (!op && !fd && (func==32 || func==34 || func==44 || func==46))){
    const bool wide=op==24 || (!op && func>=44);
    const bool sub=!op && (func==34 || func==46);
    const char* type=wide?"uint64_t":"uint32_t";
    o<<"{using U="<<type<<";U lhs=U("<<x<<"),rhs=U("<<(op?to_string(int16_t(k)):y)
     <<"),res=lhs"<<(sub?"-":"+")<<"rhs;require((("<<(sub?"":"~")
     <<"(lhs^rhs)&(lhs^res))>>"<<(wide?63:31)<<")==0);";
    if(op?b:d)o<<(op?y:z)<<"="<<(wide?"res":"sx(res)")<<";";
    o<<"}\n";return;
}
// COP1 ADDA/SUBA/MULA and MADD/MSUB/MADDA/MSUBA. Read operands
// before writing fd, which may alias either source. ACC is raw binary32.
if(op==17 && a==16 && func>=24 && func<=31 && func!=27){
    const bool toAcc=func!=28 && func!=29;
    check(!toAcc || fd==0);
    o<<"{float lhs=s.real("<<d<<"),rhs=s.real("<<b<<");";
    if(func>=28)o<<"float product=lhs*rhs;";
    if(toAcc)o<<"s.acc";else o<<"s.fp["<<fd<<"]";
    o<<"=std::bit_cast<uint32_t>(";
    if(func>=28)o<<"std::bit_cast<float>(s.acc)"<<(func&1?"-":"+")<<"product";
    else o<<"lhs"<<(func==24?"+":func==25?"-":"*")<<"rhs";
    o<<");}\n";return;
}
if(op==28 && (w&2047)==4 && !b && d){
    o<<z<<"=leadingSignBits("<<x<<");\n";return;
}
if(op==28 && (w&0x7de)==0){ // MADD, MADDU, MADD1, MADDU1
    const int h=(w&32)?2:0;
    o<<"{uint64_t acc=(s.special["<<h<<"]<<32)|uint32_t(s.special["<<h+1<<"]);";
    if(w&1)o<<"acc+=uint64_t(uint32_t("<<x<<"))*uint32_t("<<y<<");";
    else o<<"acc+=uint64_t(int64_t(int32_t("<<x<<"))*int32_t("<<y<<"));";
    o<<"s.special["<<h<<"]=sx(acc>>32);s.special["<<h+1<<"]=sx(acc);";
    if(d)o<<z<<"=s.special["<<h+1<<"];";
    o<<"}\n";return;
}
if(op==17 && a==16 && (func==50 || func==52 || func==54)){
    o<<"s.cond=eeOrder(s.fp["<<d<<"])"<<(func==50?"==":func==52?"<":"<=")<<"eeOrder(s.fp["<<b<<"]);\n";return;
}
if(op==28 && (w&2047)==25){
    o<<"{uint64_t prod=uint64_t(uint32_t("<<x<<"))*uint32_t("<<y<<");s.special[2]=sx(prod>>32);s.special[3]=sx(prod);";
    if(d)o<<z<<"=s.special[3];";
    o<<"}\n";return;
}
if((w&0xffe0ffff)==0x48c0e000){o<<"s.vuReset=uint32_t("<<y<<");\n";return;}
if(op==28 && d && (k%2048==0x248 || k%2048==0x4e9 || k%2048==0x489 || k%2048==0x3a9)){
    o<<"{auto al="<<x<<",ah=s.hi["<<a<<"],bl="<<y<<",bh=s.hi["<<b<<"];";
    if((w&2047)==0x3a9)o<<z<<"=ah;s.hi["<<d<<"]=bh;";
    else {
        o<<"auto combine=[](uint64_t l,uint64_t r){";
        if((w&2047)==0x248)o<<"uint64_t v=0;for(unsigned i=0;i<64;i+=8)v|=(((l>>i)-(r>>i))&255)<<i;return v;";
        else o<<((w&2047)==0x489?"return l&r;":"return ~(l|r);");
        o<<"};"<<z<<"=combine(al,bl);s.hi["<<d<<"]=combine(ah,bh);";
    }
    o<<"}\n";return;
}
if((w&0xffe0ffff)==0x4840e000 && b){o<<y<<"=sx(s.vuReset);\n";return;}
if(op==28 && (w&2047)==26 && d==0){
    o<<"{int64_t a=int32_t("<<x<<"),b=int32_t("<<y<<");"
        "s.special[2]=sx(b?a%b:a);s.special[3]=sx(b?a/b:(a<0?1:-1));}\n";return;
}
if(op==28 && ((w&2047)==16 || (w&2047)==18) && d && !a && !b){
    o<<z<<"=s.special["<<((w&2)?3:2)<<"];\n";return;
}

R"(
Buffer<uint> jobs:register(t0);
RWBuffer<uint> ram:register(u0);
uint addr(uint x,uint y,uint stride){
    uint u=(x>>3)&7,v=(y>>3)&3;
    uint b=32*((y>>5)*stride+(x>>6))+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    return b*64+((y&7)>>1)*16+2*(y&1)+2*(x&6)+(x&1);
}
uint index4(uint x,uint y,uint base,uint stride){
    uint u=(y/16)%8,v=(x/32)%4;
    uint b=base+32*(y/128*(stride/2)+x/128)+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    uint p=128*(y%16/4)+16*(y&1)+((y&2)>>1)+2*(x%32/8)+8*(x&1)+16*(x&6);
    uint n=b*512+(p^((((y>>1)^(y>>2))&1)*64));
    return (ram[n>>3]>>((n&7)*4))&15;
}
#ifdef GRID12
uint index8(uint x,uint y,uint base,uint stride){
    uint u=(x>>4)&7,v=(y>>4)&3;
    uint b=base+32*(y/64*(stride/2)+x/128)+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    uint p=64*(y%16/4)+8*(y&1)+((y&2)>>1)+2*(x%16/8)+4*(x&1)+8*(x&6);
    uint n=b*256+(p^((((y>>1)^(y>>2))&1)*32));
    return (ram[n>>2]>>((n&3)*8))&255;
}
uint4 tex16(uint x,uint y,uint base,uint stride,uint flags){
    uint u=(y>>3)&7,v=(x>>4)&3;
    uint b=base+32*(y/64*stride+x/64)+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    uint p=32*(y%8/2)+4*(y&1)+(x%16/8)+2*(x&1)+4*(x&6);
    uint n=(ram[b*64+p/2]>>((p&1)*16))&65535;
    uint a=(!n && (flags&0x1000000))?0:(flags>>(n&32768?16:8))&255;
    return uint4((n&31)<<3,((n>>5)&31)<<3,((n>>10)&31)<<3,a);
}
#endif
int edge(int2 a,int2 b,int2 c){int2 d=b-a,e=c-a;return d.x*e.y-d.y*e.x;}
int bias(int2 a,int2 b){return int(b.y>a.y || (b.y==a.y && b.x<=a.x));}
uint4 channels(uint c){return (c>>uint4(0,8,16,24))&255;}
// Materialize each depth product before summing it. Canonicalizing signed
// zero through its bits blocks contraction on drivers that otherwise differ
// from the CPU by one Z unit at an integer boundary.
precise double rounded(double v){
    uint lo,hi;
    asuint(v,lo,hi);
    return asdouble(lo,(hi&0x7fffffffu)==0u && lo==0u ? 0u : hi);
}
precise double interp(double a,double b,double c,double wa,double wb,double wc){
    precise double v=a*wa+b*wb+c*wc;
    return v;
}
// D3D double division may differ at an integer or half-texel boundary.
// Recover the product residual before rounding the quotient.
precise double divide(double n,double d){
    precise double q=n/d;
    precise double x=q*134217729.0L,y=d*134217729.0L;
    precise double a=x-(x-q),b=y-(y-d);
    precise double lo=q-a,ld=d-b;
    precise double p=q*d;
    precise double err=(((a*b-p)+lo*b)+a*ld)+lo*ld;
    precise double result=q+((n-p)-err)/d;
    return result;
}
// An integer texture address only needs the containing interval. Verify
// both bounds in double precision before accepting a candidate. The
// margin exceeds rounding error even at the largest accepted index.
precise double texelQuotient(double n,double d){
#ifdef GRID12
    precise double k=double(floor(clamp(float(n)/float(d),-32768.0,32768.0)));
    precise double remainder=n-k*d;
    precise double guard=d*0.0000001L;
    [branch] if(d>0.0L && remainder>guard && remainder<d-guard)return k;
#endif
    return divide(n,d);
}
uint coord(uint j,uint delta,uint size,double wa,double wb,double wc,double divisor){
    uint region=jobs[j+(delta==2?11:18)];
    if(region!=0){
        precise double num=interp(double(asfloat(jobs[j]))*size,double(asfloat(jobs[j+8]))*size,
                                  double(asfloat(jobs[j+16]))*size,wa,wb,wc);
        precise double value=texelQuotient(num,divisor);
        return uint(min(max(value,double(region&1023)),double((region>>10)&1023)));
    }
    if((wa==0 || jobs[j]==jobs[j+delta]) && (wb==0 || jobs[j+8]==jobs[j+8+delta]) &&
       (wc==0 || jobs[j+16]==jobs[j+16+delta]))return 0;
    precise double numerator=interp(double(asfloat(jobs[j]))*size,double(asfloat(jobs[j+8]))*size,
                            double(asfloat(jobs[j+16]))*size,wa,wb,wc);
    if(numerator==divisor*double(size))return 0;
    precise double f=texelQuotient(numerator,divisor);
    int i=int(f);
    return uint(i-int(double(i)>f))&(size-1);
}
[numthreads(8,8,1)]
void main(uint3 group:SV_GroupID,uint3 tid:SV_GroupThreadID){
    // Packed command slices need not arrive in sample order.
    uint cmd=0,plane=0;
#ifdef GRID12
    cmd=group.z*1048576u;
    if(group.x>=jobs[cmd+2])return;
    plane=jobs[cmd+3]*1048576u;
    // A masked full-page clear visits each 32-bit word once, including
    // depth surfaces whose address XOR permutes words within a page.
    if(jobs[cmd]==0){
        if(jobs[cmd+1]==1){
            uint word=group.x*64+tid.y*8+tid.x;
            uint dst=plane+jobs[cmd+4]*2048+(word^1536);
            if(ram[plane+240*2048+word]>>24)
                ram[dst]=(ram[dst]&0xff000000)|jobs[cmd+5];
            return;
        }
        if(jobs[cmd+1]>=2){
            uint x=(group.x%80)*8+tid.x,y=(group.x/80)*8+tid.y;
            uint at=plane+240*2048+addr(x,y,10);
            uint4 dst=channels(ram[at]);
            uint3 rgb;
            uint alpha;
            if(jobs[cmd+1]==2){
                rgb=(dst.xyz*127)>>7;
                alpha=128;
            }else{
                uint s=cmd+6+4*(x>>5);
                uint tx=(jobs[s]+(2*(x&31)+1)*jobs[s+1]/64)/16;
                uint ty=(jobs[s+2]+(4*y+1+2*jobs[cmd+5])*jobs[s+3]/2048)/16;
                uint4 light=channels(ram[plane+jobs[cmd+4]*64+addr(min(tx,63u),min(ty,63u),1)]);
                rgb=min(255u,dst.xyz+(((light.xyz>>1)*dst.w)>>7));
                alpha=light.w;
            }
            ram[at]=rgb.x|(rgb.y<<8)|(rgb.z<<16)|(alpha<<24);
            return;
        }
        uint record=cmd+4+3*(group.x>>5);
        uint address=plane+jobs[record]*2048+(group.x&31)*64+tid.y*8+tid.x;
        ram[address]=(ram[address]&jobs[record+1])|jobs[record+2];
        return;
    }
#endif
    uint head=cmd+4+3*group.x;
    uint tile=jobs[head],x=(tile%80)*8+tid.x,y=(tile/80)*8+tid.y;
    uint at=addr(x,y,jobs[cmd]);
    uint za=plane+((jobs[cmd+1]*2048+at)^1536);
    uint ca=plane+240*2048+at;
    uint depth=ram[za],pixel=ram[ca];
    int2 pos=int2(x,y)*16;
    bool changed=false;
    for(uint k=jobs[head+1];k<jobs[head+2];++k){
        uint j=cmd+jobs[cmd+k];
        if(x<jobs[j+24] || x>jobs[j+25] || y<jobs[j+26] || y>jobs[j+27])continue;
        int2 a=int2(jobs[j],jobs[j+1]),b=int2(jobs[j+8],jobs[j+9]),c=int2(jobs[j+16],jobs[j+17]);
        int ea=edge(b,c,pos),eb=edge(c,a,pos);
        if(ea<bias(b,c) || eb<bias(c,a) || edge(a,b,pos)<bias(a,b))continue;
        uint3 zf=uint3(jobs[j+2],jobs[j+10],jobs[j+18]);
        uint pal=jobs[j+31],bank=(pal>>16)&15,mode=pal>>20;
#ifdef GRID12
        // Inside a triangle Z cannot exceed the largest vertex depth.
        // Strict comparison retains equal-depth fragments and their order.
        uint3 upper=zf&0xffffff;
        if(max(upper.x,max(upper.y,upper.z))<(depth&0xffffff))continue;
        if((mode&512) && ((pixel>>31)!=((mode>>10)&1)))continue;
#endif
#ifdef GRID12
        // Numerators and positive area are exact integers <= INT_MAX.
        // One fused residual correction rounds each ratio to binary64.
        // A non-dyadic ratio is >= 1/(2*area) ulp from a midpoint,
        // far beyond the O(2^-52) ulp error of the correction.
        precise double inv=asdouble(jobs[j+32],jobs[j+33]);
        precise double area=double(jobs[j+28]);
        precise double qa=double(ea)*inv,qb=double(eb)*inv;
        precise double wa=fma(fma(-qa,area,double(ea)),inv,qa);
        precise double wb=fma(fma(-qb,area,double(eb)),inv,qb);
        precise double wc=1.0L-wa-wb;
#else
        precise double wa=divide(ea,jobs[j+28]),wb=divide(eb,jobs[j+28]),wc=1.0L-wa-wb;
#endif
        precise double za0=rounded(double(zf.x&0xffffff)*wa);
        precise double zb0=rounded(double(zf.y&0xffffff)*wb);
        precise double zc0=rounded(double(zf.z&0xffffff)*wc);
        precise double zz=(za0+zb0)+zc0;
        uint z=uint(zz);
        if(z<(depth&0xffffff))continue;
        uint4 texel=0;
        uint flags=jobs[j+30];
#ifdef GRID12
        // The alpha-only GS state has no Z write or source alpha test.
        // With TCC off the texture cannot affect the only writable byte.
        bool alphaOnly=(mode&5)==5 && !(mode&(32|128));
        if(alphaOnly && !(flags&4)){
            uint a0=jobs[j+3]>>24,a1=jobs[j+11]>>24,a2=jobs[j+19]>>24;
            precise double av=interp(a0,a1,a2,wa,wb,wc);
            uint alpha=uint(av)+uint(av-double(uint(av))>=0.5L);
            pixel=(pixel&0xffffff)|(alpha<<24);
            changed=true;
            continue;
        }
#endif
        if(mode!=1 && !(mode&2048)){
        precise double d=interp(asfloat(jobs[j+6]),asfloat(jobs[j+14]),asfloat(jobs[j+22]),wa,wb,wc);
        uint t=jobs[j+29];
        uint u=coord(j+4,2,1u<<((t>>26)&15),wa,wb,wc,d);
        uint v=coord(j+5,1,1u<<(((t>>30)|(flags<<2))&15),wa,wb,wc,d);
#ifdef GRID12
        uint fmt=(t>>20)&63;
        if(fmt==0)texel=channels(ram[plane+(t&16383)*64+addr(u,v,(t>>14)&63)]);
        else if(fmt==2)texel=tex16(u,v,(plane>>6)+(t&16383),(t>>14)&63,flags);
        else if(fmt==19){
            uint n=index8(u,v,(plane>>6)+(t&16383),(t>>14)&63);
            texel=channels(ram[plane+(pal&16383)*64+addr((n&7)+((n&16)>>1),((n&8)>>3)+((n&224)>>4),1)]);
        }else
#endif
        {
        uint index=index4(u,v,(plane>>6)+(t&16383),(t>>14)&63);
        uint row=bank*2+index/8,col=index&7;
        if(pal&0x8000){
            index+=16*bank;
            col=(index&7)+((index&16)>>1);
            row=((index&8)>>3)+((index&224)>>4);
        }
        texel=channels(ram[plane+(pal&16383)*64+addr(col,row,1)]);
        }
        }
        uint packedA=jobs[j+3],packedB=jobs[j+11],packedC=jobs[j+19];
        uint4 l=channels(packedA),m=channels(packedB),n=channels(packedC);
        uint4 color=n;
        if(packedA!=packedC || packedB!=packedC){
            [unroll]for(int i=0;i<4;i++){
                precise double f=interp(l[i],m[i],n[i],wa,wb,wc);
                color[i]=uint(f)+uint(f-double(uint(f))>=0.5L);
            }
        }
        uint4 src=texel; if((flags&8)==0)src=min(uint4(255,255,255,255),(color*texel)>>7);
        if(!(flags&4))src.w=color.w;
        if(mode==1 || (mode&2048))src=color;
        if(mode<2 && src.w<=(jobs[j+7]>>24))continue;
#ifdef GRID12
        if(alphaOnly){
            pixel=(pixel&0xffffff)|(src.w<<24);
            changed=true;
            continue;
        }
        if((mode&132)==132 && !(mode&256) && src.w<=(jobs[j+7]>>24))continue;
#endif
        uint fog=uint(interp(zf.x>>24,zf.y>>24,zf.z>>24,wa,wb,wc));
        uint3 rgb=src.xyz; if(fog!=255)rgb=(src.xyz*fog+channels(jobs[j+7]).xyz*(255-fog))/255;
#ifdef GRID12
        if(mode&4){
            bool pass=!(mode&128) || src.w>(jobs[j+7]>>24);
            if(!pass && !(mode&256))continue;
            int3 old=int3(channels(pixel).xyz);
            if(mode&8)rgb=uint3(clamp(old+(((int3(rgb)-old)*int(src.w))>>7),0,255));
            if(mode&16)rgb=min(255,uint3(old)+((rgb*(pixel>>24))>>7));
            if(mode&1)pixel=(pixel&0xffffff)|(src.w<<24);
            else pixel=(rgb.x|(rgb.y<<8)|(rgb.z<<16))|((pass && (mode&64))?src.w<<24:pixel&0xff000000);
            if(pass && (mode&32))depth=(depth&0xff000000)|(z&0xffffff);
        }else
#endif
        if(mode==2){
            int3 old=int3(channels(pixel).xyz);
            rgb=uint3(clamp(old+(((int3(rgb)-old)*int(src.w))>>7),0,255));
            pixel=(pixel&0xff000000)|rgb.x|(rgb.y<<8)|(rgb.z<<16);
        }else if(mode==3){
            pixel=(pixel&0xffffff00)|rgb.x;
        }else{
            pixel=rgb.x|(rgb.y<<8)|(rgb.z<<16)|(src.w<<24);
            depth=(depth&0xff000000)|(z&0xffffff);
        }
        changed=true;
    }
    if(changed){ram[za]=depth;ram[ca]=pixel;}
}
)"

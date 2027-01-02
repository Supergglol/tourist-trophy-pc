R"GRID(
// One independent PAL frame. No state from the previous field is sampled.
Buffer<uint> sources:register(t0);
RWBuffer<uint> planes:register(u0);
RWBuffer<uint> image:register(u1);
static const uint field=640*256, stride=3*field+196;
static const uint stats=1440*1080;
uint3 rgb(uint c){return (c>>uint3(0,8,16))&255;}
uint encode(uint3 c){return c.x|(c.y<<8)|(c.z<<16);}
uint3 expand(uint base,uint x,uint y){
    y=min(511u,y);
    uint u=(x>>3)&7,v=(y>>3)&3;
    uint b=32*((y>>5)*10+(x>>6))+(u&1)+2*(v&1)+2*(u&2)+4*(v&2)+4*(u&4);
    uint word=b*64+((y&7)>>1)*16+2*(y&1)+2*(x&6)+(x&1);
    return min(255u,(rgb(sources[base+word]).zyx*255)>>7);
}
uint lut(uint base,uint n){return (sources[base+(n>>2)]>>((n&3)*8))&255;}
uint3 grade(uint base,uint3 c){
    return uint3(lut(base+128,c.x),lut(base+64,c.y),lut(base,c.z));
}
groupshared uint matches;
[numthreads(16,16,1)]
void rows(uint3 id:SV_DispatchThreadID,uint lane:SV_GroupIndex){
    if(!lane)matches=0;
    GroupMemoryBarrierWithGroupSync();
#ifdef GRID12
    uint x=id.x,y=id.y,i=id.z,base=i*stride;
#else
    uint x=id.x,y=id.y,i=sources[stride-1],base=0;
#endif
    uint p=base+3*field;
    uint flags=sources[p+192];
    uint3 a=expand(base,x,y*2),b=expand(base,x,y*2+1);
    uint3 mean=((flags&1)?b+expand(base,x,2*y+2):a+b)>>1;
    if(flags&2){mean=grade(p,mean);a=grade(p,a);b=grade(p,b);}
    uint at=base+2*field+y*640+x;
    uint pixel=sources[at];
    uint3 c=rgb(pixel);
    if(any(mean!=c)){
        uint lo=13-5*(i/3),hi=16-lo;
        a=(c*(32-lo)+rgb(sources[at-(y?640:0)])*lo+16)>>5;
        b=(c*(32-hi)+rgb(sources[at+(y<255?640:0)])*hi+16)>>5;
    }else InterlockedAdd(matches,1);
    uint dst=i*2*field+y*1280+x;
    planes[dst]=encode(a)|(pixel&0xff000000);
    planes[dst+640]=encode(b)|(pixel&0xff000000);
    GroupMemoryBarrierWithGroupSync();
    if(!lane)InterlockedAdd(image[stats+i],matches);
}
float4 fetch(uint x,uint y){
    uint plane=(y%3)*3+x%3;
    uint c=planes[plane*2*field+(y/3)*640+x/3];
    return float4((c>>uint4(0,8,16,24))&255);
}
[numthreads(16,8,1)]
void scale(uint3 id:SV_DispatchThreadID){
    // Use the CPU's precomputed coordinates to avoid division differences.
#ifdef GRID12
    uint weights=9*stride;
#else
    uint weights=stride;
#endif
    precise float x=asfloat(sources[weights+id.x]),y=asfloat(sources[weights+1440+id.y]);
    uint j=uint(y),k=uint(x);
    precise float4 a=fetch(k,j),b=fetch(k+1,j),c=fetch(k,j+1),d=fetch(k+1,j+1);
    precise float4 top=a+(b-a)*(x-k);
    precise float4 bottom=c+(d-c)*(x-k);
    precise float4 mixed=top+(bottom-top)*(y-j);
    uint4 v=uint4(round(mixed));
    image[id.y*1440+id.x]=encode(v.xyz)|(v.w<<24);
}
float4 unpack4(uint c){return float4((c>>uint4(0,8,16,24))&255);}
[numthreads(16,8,1)]
void contrast(uint3 id:SV_DispatchThreadID){
    uint i=id.y*1440+id.x;
    uint c=image[i];
    if(id.x>0 && id.x<1439 && id.y>0 && id.y<1079){
        precise float4 p=unpack4(c),a=unpack4(image[i-1]),b=unpack4(image[i+1]);
        precise float4 u=unpack4(image[i-1440]),v=unpack4(image[i+1440]);
        precise float4 delta=p*4-((a+b)+(u+v));
        precise float4 sharpened=p+delta*0.18f;
        float4 low=min(p,min(min(a,b),min(u,v))),high=max(p,max(max(a,b),max(u,v)));
        uint4 bytes=uint4(round(clamp(sharpened,low,high)));
        c=encode(bytes.xyz)|(bytes.w<<24);
    }
    // The sample buffer is free after the scale dispatch.
    planes[i]=c;
    if(i<9)planes[stats+i]=image[stats+i];
}
)GRID"

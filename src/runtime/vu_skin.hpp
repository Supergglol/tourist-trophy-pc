#pragma once
// VU0 4b/4d: one vertex per call, up to three bone matrices.
// The EE consumes VF02 (position) and VF03 (normal) after each call.
static inline void skinVertex(Machine& s,bool start){
    if(start){s.vi[8]=128;s.vi[9]=255;}
    auto& cursor=s.vi[8];
    auto lane=[&](unsigned q,unsigned k){
        uint32_t word;
        std::memcpy(&word,s.bus.vu0Data.data()+16*(q&255)+4*k,4);
        return word;
    };
    auto matrix=[&](unsigned q,unsigned k){return std::bit_cast<float>(lane(q,k));};
    float position[3],normal[3],weight[3];
    unsigned bone[3];
    // Both EE paths load VF04 from the stack before VCALLMS. Pair 55
    // scales the ITOF0 position with VF04.x, independently of VU memory.
    const float scale=std::bit_cast<float>(s.vf[4][0]);
    for(unsigned j=0;j<3;++j){
        position[j]=float(int32_t(lane(cursor,j)))*scale;
        normal[j]=float(int32_t(lane(cursor+1,j)))*std::bit_cast<float>(0x3c010204u);
        weight[j]=float(int32_t(lane(cursor+2,j)))*(1.f/128.f);
        bone[j]=lane(cursor+3,j)&65535;
    }
    unsigned count=bone[1]==255?1:bone[2]==255?2:3;
    for(unsigned k=0;k<4;++k){
        float p=0,n=0;
        for(unsigned j=0;j<count;++j){
            float w=count==1?1.f:weight[j];
            for(unsigned axis=0;axis<3;++axis){
                float m=matrix(bone[j]+axis,k);
                p+=m*(position[axis]*w);
                n+=m*(normal[axis]*w);
            }
            p+=matrix(bone[j]+3,k)*w;
        }
        s.vf[2][k]=std::bit_cast<uint32_t>(p);
        if(!s.vi[5])s.vf[3][k]=std::bit_cast<uint32_t>(n);
    }
    cursor=(cursor+4)&65535;
}

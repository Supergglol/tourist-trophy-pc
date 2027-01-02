#pragma once
#include "graphics_bus.hpp"

// Per-frame immutable commands. IMAGE spans point into the captured GIF
// stream, which remains alive until the last worker has returned.
struct GifPlan {
    using V=GraphicsBus::Vertex;
    using Bytes=GraphicsBus::Bytes;
    enum : unsigned { Triangle=128, Sprite, Transfer, Boundary };
    struct Op { unsigned code,index; uint64_t value; };
    // Sample offsets and XYOFFSET translate all three vertices together.
    // The winding, area, relative bounds and edge slopes are invariant.
    struct Tri {
        V a,b,c;
        GraphicsBus::Setup setup;
        Tri(V va,V vb,V vc):a(va),b(vb),c(vc){
            auto x=[](V v){return int(v.xy&65535);};
            auto y=[](V v){return int(v.xy>>16&65535);};
            int64_t area=int64_t(x(b)-x(a))*(y(c)-y(a))-int64_t(y(b)-y(a))*(x(c)-x(a));
            if(area<0){std::swap(a,b);area=-area;}
            setup.area=area;
            setup.left=uint16_t(std::min({x(a),x(b),x(c)}));
            setup.right=uint16_t(std::max({x(a),x(b),x(c)}));
            setup.top=uint16_t(std::min({y(a),y(b),y(c)}));
            setup.bottom=uint16_t(std::max({y(a),y(b),y(c)}));
            auto edge=[&](int i,V l,V h){
                setup.dx[i]=y(l)-y(h);
                setup.dy[i]=x(h)-x(l);
                setup.bias[i]=setup.dx[i]<0 || (!setup.dx[i] && setup.dy[i]<=0);
            };
            edge(0,a,b);edge(1,b,c);edge(2,c,a);
        }
    };
    std::vector<Op> ops;
    std::vector<Tri> draws;
    std::vector<Bytes> images;
    uint64_t gs[128]{};
    unsigned pending{},packets{},stripCount{};
    bool paired{},finishPending{};
    V strip[2]{};
    unsigned dirty{};
    void begin(const GraphicsBus& bus){
        ops.clear();draws.clear();images.clear();
        std::copy_n(bus.gs,128,gs);
        pending=bus.pending;packets=bus.packets;stripCount=bus.stripCount;
        std::copy_n(bus.strip,2,strip);
        paired=bus.paired;finishPending=bus.finishPending;dirty=0;
    }
    void put(unsigned reg,uint64_t v){
        if(reg && gs[reg]==v)return;
        gs[reg]=v;
        if(reg>=1 && reg<=5)dirty|=1u<<reg;
        else ops.push_back({reg,0,v});
    }
    void flush(){
        while(dirty){
            unsigned r=std::countr_zero(dirty);
            ops.push_back({r,0,gs[r]});dirty&=dirty-1;
        }
    }
    void vertex(uint64_t xy,bool kick){
        unsigned primitive=gs[0]&7;
        if(primitive<3 || primitive>5){
            flush();
            ops.push_back({Sprite,unsigned(kick),xy});
            return;
        }
        V v{xy,gs[(gs[0]&256)?3:2],gs[1]};
        if(stripCount<2){strip[stripCount++]=v;return;}
        if(kick){
            ops.push_back({Triangle,unsigned(draws.size()),0});
            draws.emplace_back(strip[0],strip[1],v);
        }
        if(primitive==3)stripCount=0;
        else{
            if(primitive==4)strip[0]=strip[1];
            strip[1]=v;
        }
    }
    void upload(Bytes bytes){
        ops.push_back({Transfer,unsigned(images.size()),0});
        images.push_back(bytes);
    }
    void packet(Bytes bytes){
        GraphicsBus::decodeGif(bytes,*this);
        ops.push_back({Boundary,0,0});
    }
    void run(GraphicsBus&) const;
};

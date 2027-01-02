#pragma once
#include <chrono>
#include <cstdio>
namespace phases {
enum Id {packet,vif0,vif1,vu1,gif,vertex,triangle,bands,strips,upload,selector,draw,post,count};
inline const char* names[]={"packet","vif0","vif1","vu1","gif","vertex","triangle","bands","strips","upload","selector","draw","post"};
struct Stat {long long total=0,self=0,n=0;};
inline thread_local Stat stats[count];
struct Scope {
    using Clock=std::chrono::steady_clock;
    static inline thread_local Scope* top=nullptr;
    Id id;
    Scope* parent=top;
    long long child=0;
    Clock::time_point start=Clock::now();
    explicit Scope(Id which):id(which){top=this;}
    ~Scope(){
        auto t=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
        top=parent;
        if(parent)parent->child+=t;
        auto& v=stats[id];v.total+=t;v.self+=t-child;++v.n;
    }
};
inline void report(){
    for(int i=0;i<count;++i){
        auto& v=stats[i];
        std::fprintf(stderr,"phase %s %lld %lld %lld\n",names[i],v.n,v.total,v.self);
        v={};
    }
}
}

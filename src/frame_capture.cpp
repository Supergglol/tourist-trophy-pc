#include "frame_capture.hpp"
#include "field_bmp.hpp"
#include <cstdlib>

void GraphicsBus::recordFrame(unsigned channel,Bytes data){
    if(channel==3){
        static const char* prefix=std::getenv("TT_FIELD_PREFIX");
        static const char* list=std::getenv("TT_FIELD_LIST");
        if(prefix && list){
            for(auto p=list;*p;){
                char* next=nullptr;
                auto n=std::strtoul(p,&next,10);
                if(next==p)break;
                if(n==flips+1){
                    auto path=std::string(prefix)+"-"+std::to_string(n)+".bmp";
                    writeFieldBmp(this,path.c_str());
                    break;
                }
                if(*next!=',')break;
                p=next+1;
            }
        }
    }
    static const char* target=std::getenv("TT_RECORD_FRAME");
    static const unsigned number=target?unsigned(std::atoi(target)):0;
    if(!number || flips+1!=number)return;
    static std::ofstream out;
    auto write=[](auto& v){
        auto b=frameCapture::bytes(v);
        out.write(reinterpret_cast<const char*>(b.data()),b.size());
    };
    if(!out.is_open()){
        auto path=std::getenv("TT_FRAME_PATH");
        check(path && deferredPath3.empty());
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(path,std::ios::binary);
        auto id=frameCapture::magic;
        write(id);frameCapture::initial(*this,write);
    }
    write(channel);
    if(channel==3){
        write(display);write(rgb);write(vram);out.close();
    }else{
        uint32_t n=uint32_t(data.size());
        write(n);
        if(n)out.write(reinterpret_cast<const char*>(data.data()),n);
    }
}

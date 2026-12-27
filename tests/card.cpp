#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include "runtime/pal_card.hpp"

int main(){
    namespace fs=std::filesystem;
    auto old=fs::current_path();
    auto dir=old/("card-test-"+std::to_string(GetCurrentProcessId()));
    if(!fs::create_directory(dir))return 1;
    fs::current_path(dir);
    _putenv_s("TT_CARD","1");
    _putenv_s("TT_CARD_PROFILE","");
    unsigned char payload[]={1,0,3,7,9};
    {
        PalCard card;
        if(!card.mount() || card.open("GAME",0x40)!=0)return 2;
        auto fd=card.open("GAME/DATA",0x203);
        if(fd<0 || card.transfer(fd,payload,5,true)!=5 || card.close(fd))return 3;
        if(card.available()!=7998)return 4;
    }
    {
        PalCard card;
        if(!card.mount())return 5;
        unsigned char buf[64]{};
        if(card.list("GAME/*",0,1,buf)!=1 || buf[16]!=5 || strcmp((char*)buf+32,"DATA"))return 6;
        auto fd=card.open("GAME/DATA",1);
        if(fd<0 || card.transfer(fd,buf,64,false)!=5 || memcmp(buf,payload,5))return 7;
        if(card.transfer(fd,buf,1,true)>=0 || card.seek(fd,-1,2)!=4 ||
           card.transfer(fd,buf,1,false)!=1 || buf[0]!=9)return 8;
        if(card.open("../DATA",0x203)>=0)return 9;
    }
    fs::current_path(old);
    if(fs::file_size(dir/"PAL-slot1.ttmc.bak")!=fs::file_size(dir/"PAL-slot1.ttmc"))return 10;
    fs::remove(dir/"PAL-slot1.ttmc.bak");
    fs::remove(dir/"PAL-slot1.ttmc");
    fs::remove(dir);
}

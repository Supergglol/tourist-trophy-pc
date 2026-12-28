#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include "runtime/pal_card_rpc.hpp"

int main(){
    namespace fs=std::filesystem;
    auto old=fs::current_path();
    auto dir=old/("card-test-"+std::to_string(GetCurrentProcessId()));
    if(!fs::create_directory(dir))return 1;
    fs::current_path(dir);
    _putenv_s("TT_CARD","1");
    _putenv_s("TT_CARD_PROFILE","");
    _wputenv_s(L"TT_TEST_CARD_DIR",L"");
    unsigned char payload[]={1,0,3,7,9};
    {
        PalCard card;
        if(!card.mount() || card.open("GAME",0x40)!=0)return 2;
        auto fd=card.open("GAME/DATA",0x200);
        if(fd<0 || card.transfer(fd,payload,1,false)!=-5 ||
           card.open("GAME/DATA",0x200)!=-5)return 56;
        if(card.seek(fd,0x7fffffff,0)!=0x7fffffff ||
           card.transfer(fd,nullptr,0,true)!=0 || card.seek(fd,0,1)!=0x7fffffff ||
           card.seek(fd,0,2)!=0)return 57;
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
        auto writer=card.open("GAME/DATA",2);
        if(writer<0 || card.open("GAME/DATA",0x203)!=-5 || card.seek(fd,0,2)!=5)return 11;
        auto reader=card.open("GAME/DATA",1);
        if(reader<0 || card.open("GAME/EXTRA",0x203)!=-7 || card.open("FULL",0x40)!=-7)return 12;
        if(card.close(reader) || card.close(writer) || card.close(fd))return 13;
        if(card.open("GAME/EXTRA",1)!=-4 || card.available()!=7998)return 14;
    }
    if(fs::file_size(dir/"PAL-slot1.ttmc.bak")!=fs::file_size(dir/"PAL-slot1.ttmc"))return 10;
    {
        PalCard card;
        if(!card.mount())return 15;
        auto fd=card.open("GAME/DATA",0x203);
        if(fd<0 || card.seek(fd,0,2)!=0 || card.transfer(fd,payload,2,true)!=2 || card.close(fd))return 16;
    }
    {
        PalCard card;
        unsigned char buf[5]{};
        if(!card.mount())return 17;
        auto fd=card.open("GAME/DATA",1);
        if(fd<0 || card.transfer(fd,buf,5,false)!=2 || memcmp(buf,payload,2))return 18;
        if(card.open("GAME/DATA",0x203)!=-43 || card.seek(fd,0,0)!=0 ||
           card.transfer(fd,buf,5,false)!=2 || memcmp(buf,payload,2) || card.close(fd))return 83;
        // Block only this fixture's temporary output, leaving reads available.
        auto blocked=dir/"PAL-slot1.ttmc.new";
        if(!fs::create_directory(blocked))return 19;
        try{card.open("GAME/FAILED",0x203);return 20;}catch(const std::runtime_error&){}
        try{card.open("GAME/DATA",0x203);return 21;}catch(const std::runtime_error&){}
        fd=card.open("GAME/DATA",1);
        if(fd<0 || card.seek(fd,0,2)!=2)return 84;
        auto writer=card.open("GAME/DATA",2);
        if(writer<0 || card.seek(writer,1,0)!=1)return 22;
        try{card.transfer(writer,payload,5,true);return 23;}catch(const std::runtime_error&){}
        if(card.seek(writer,0,1)!=1 || card.close(writer) || card.close(fd))return 24;
        try{palCardDeleteRpc(card,0,0,"GAME/DATA",0);return 58;}catch(const std::runtime_error&){}
        unsigned char renameInfo[64]{};
        memcpy(renameInfo+32,"NEW",4);
        try{palCardSetInfoRpc(card,0,0,"GAME",16,renameInfo);return 64;}catch(const std::runtime_error&){}
        if(card.open("NEW/DATA",1)!=-4)return 65;
        auto restored=card.open("GAME/DATA",1);
        if(restored<0 || card.transfer(restored,buf,5,false)!=2 ||
           memcmp(buf,payload,2) || card.close(restored))return 59;
        if(!fs::remove(blocked) || card.open("OTHER",0x40)!=0)return 25;
    }
    {
        PalCard card;
        unsigned char buf[5]{};
        if(!card.mount() || card.open("GAME/FAILED",1)!=-4)return 26;
        auto fd=card.open("GAME/DATA",1);
        if(fd<0 || card.transfer(fd,buf,5,false)!=2 || memcmp(buf,payload,2))return 27;
        unsigned char record[64]{};
        auto match=[&](const char* pattern){return card.list(pattern,0,1,record);};
        if(match("GAME/D?T?")!=1 || match("GAME/D?A")!=0 || match("GAME/DATA?X")!=1)return 28;
        if(match("GAME/*A*T*A")!=1 || match("GAME/D**??ATA")!=1 || match("GAME/DAT*TA")!=0)return 29;
        if(match("GAME/*A")!=1 || match("GAME/*A*D")!=0 || match("GAME/data")!=0)return 30;
        if(match("*")!=1 || card.list("*",1,-1,nullptr)!=1 || card.list("*",1,1,record)!=0)return 31;
        if(card.list("*",0,-1,nullptr)!=2 || card.list("*",1,-1,nullptr)!=0)return 32;
        std::array<unsigned char,128> records{};
        unsigned writes=0;
        auto output=[&](unsigned offset){
            if(offset!=64*writes || offset>=records.size())throw std::runtime_error("GetDir DMA");
            ++writes;
            return records.data()+offset;
        };
        if(palCardListRpc(card,"*",0x10000,1,output)!=1 || writes!=1)return 46;
        if(palCardListRpc(card,"missing/*",0,0,output)!=0 || writes!=1)return 47;
        if(palCardListRpc(card,"*",1,-7,output)!=1 || writes!=1)return 48;
        writes=0;
        if(palCardListRpc(card,"*",0,0x7fffffff,output)!=2 || writes!=2 ||
           strcmp((char*)records.data()+32,"GAME") || strcmp((char*)records.data()+96,"OTHER"))return 49;
        if(palCardListRpc(card,"missing/*",0,1,output)!=-4 || writes!=2)return 50;
        if(palCardListRpc(card,"*",0,0,output,1,0)!=0 ||
           palCardListRpc(card,"*",0,0,output,0,1)!=0 ||
           palCardListRpc(card,"*",0,-1,output,1,0)!=-12 ||
           palCardListRpc(card,"*",0,1,output,0,1)!=-12 || writes!=2)return 72;
        auto rpc=card.open("GAME/RPC",0x203);
        std::array<unsigned char,8301> src{};
        for(unsigned i=0;i<src.size();++i)src[i]=static_cast<unsigned char>(i%251);
        if(rpc<0 || card.transfer(rpc,src.data(),8301,true)!=8301)return 33;
        auto check=[&](unsigned addr,int size,int offset,int expected,unsigned head,unsigned tail){
            std::array<unsigned char,192> packet{};
            std::array<unsigned char,8500> dst;
            dst.fill(255);
            unsigned dma=head;
            auto destination=[&](unsigned address,unsigned bytes){
                if(address!=addr+dma || !bytes || ((address|bytes)&63u) ||
                   bytes>8192 || dma+bytes>dst.size())throw std::runtime_error("MCSERV read DMA");
                auto result=dst.data()+dma;
                dma+=bytes;
                return result;
            };
            if(card.seek(rpc,offset,0)!=offset ||
               palCardReadDmaRpc(card,rpc,addr,size,destination,packet.data())!=expected ||
               dma!=unsigned(expected)-tail ||
               card.seek(rpc,0,1)!=offset+expected)return false;
            unsigned meta[4];
            memcpy(meta,packet.data(),sizeof meta);
            if(meta[0]!=head || meta[1]!=tail || (head && meta[2]!=addr) ||
               (tail && meta[3]!=addr+expected-tail))return false;
            for(unsigned i=0;i<dst.size();++i){
                if(i>=head && i<unsigned(expected)-tail){
                    if(dst[i]!=src[offset+i])return false;
                }else if(dst[i]!=255)return false;
            }
            memcpy(dst.data(),packet.data()+16,head);
            memcpy(dst.data()+expected-tail,packet.data()+80,tail);
            return memcmp(dst.data(),src.data()+offset,expected)==0;
        };
        if(!check(0x1000,64,0,64,64,0) || !check(0x1000,65,0,65,0,1))return 34;
        if(!check(0x1003,150,0,150,61,25) || !check(0x1003,150,8299,2,2,0))return 35;
        if(!check(0x1000,8448,0,8301,0,45) || !check(0x1000,128,8200,101,0,37))return 36;
        if(!check(0x1000,0,0,0,0,0) || !check(0x1000,65,8237,64,0,0))return 37;
        std::array<unsigned char,192> error{};
        auto noDma=[](unsigned,unsigned)->unsigned char*{throw std::runtime_error("Unexpected DMA");};
        if(palCardReadDmaRpc(card,-1,0x1000,128,noDma,error.data())!=-4)return 77;
        if(palCardReadRpc(card,-1,0x1003,150,src.data(),error.data())!=-4 || error[0] || error[4])return 38;
        if(card.close(3)!=-4 || card.flush(-1)!=-4 || card.seek(3,0,1)!=-4 ||
           palCardWriteRpc(card,3,nullptr,0,payload,5)!=-4)return 51;
        if(card.seek(rpc,-8302,2)!=0 || card.seek(rpc,12,0)!=12 ||
           card.seek(rpc,-3,99)!=9 || card.seek(rpc,-10,1)!=0)return 52;
        if(card.seek(rpc,0x7fffffff,0)!=0x7fffffff ||
           card.transfer(rpc,payload,1,false)!=0 || card.seek(rpc,1,1)!=0)return 53;
        // Independent oracle: scan forward to a cache-line boundary, then
        // count complete lines in the bytes actually available before EOF.
        unsigned cases=0;
        for(unsigned addr=0x1000;addr<0x1040;++addr){
            for(int offset:{0,1,62,109,110,8172,8173,8174,8236,8237,8238,8300,8301}){
                auto compare=[&](int size){
                    int got=std::min(size,int(src.size())-offset);
                    int first=0;
                    while(first<got && (size<=64 || (addr+first)%64))++first;
                    int end=first;
                    while(end+64<=got)end+=64;
                    ++cases;
                    if(check(addr,size,offset,got,first,got-end))return true;
                    std::fprintf(stderr,"Read mismatch addr=%x size=%d offset=%d\n",addr,size,offset);
                    return false;
                };
                for(int size=0;size<=193;++size)if(!compare(size))return 39;
                for(int size:{8191,8192,8193,8255,8256,8257,8301,8448})if(!compare(size))return 40;
            }
        }
        std::printf("MCSERV read comparisons %u\n",cases);
        if(card.seek(rpc,8500,0)!=8500 || palCardWriteRpc(card,rpc,nullptr,0,nullptr,0)!=0 ||
           card.seek(rpc,0,2)!=8301)return 41;
        if(palCardWriteDmaRpc(card,-1,payload,5,noDma,8301)!=-4 ||
           palCardWriteDmaRpc(card,-1,nullptr,0,noDma,0)!=0)return 91;
        unsigned fetched=0;
        auto source=[&](unsigned offset,unsigned bytes){
            if(offset!=fetched || offset>=src.size() || bytes!=(offset?109u:8192u) ||
               card.seek(rpc,0,1)!=int(5+offset))throw std::runtime_error("MCSERV write DMA");
            fetched+=bytes;
            return src.data()+offset;
        };
        if(card.seek(rpc,0,0)!=0 || palCardWriteDmaRpc(card,rpc,payload,5,source,8301)!=8306 ||
           fetched!=8301)return 42;
        std::array<unsigned char,8306> saved{};
        if(card.seek(rpc,0,0)!=0 || card.transfer(rpc,saved.data(),8306,false)!=8306 ||
           memcmp(saved.data(),payload,5) || memcmp(saved.data()+5,src.data(),8301))return 43;
        // Leave exactly one full chunk available. The final short chunk fails.
        int start=int(card.available()+9)*1024-8192; // RPC file currently owns nine clusters.
        if(card.seek(rpc,start,0)!=start || palCardWriteRpc(card,rpc,nullptr,0,src.data(),8301)!=-3 ||
           card.seek(rpc,0,1)!=-4 || card.close(rpc)!=-4)return 44;
        rpc=card.open("GAME/RPC",1);
        if(rpc<0 || card.seek(rpc,0,2)!=start+8192)return 54;
        if(card.seek(rpc,start,0)!=start || card.transfer(rpc,saved.data(),8306,false)!=8192 ||
           memcmp(saved.data(),src.data(),8192))return 45;
        auto erase=[&](const char* path){return palCardDeleteRpc(card,0,0,path,0);};
        if(erase("")!=-4 || erase("GAME/.")!=-5 || erase("GAME/..")!=-5 ||
           erase("GAME")!=-6 || erase("GAME/RPC")!=-5 || card.close(rpc))return 60;
        if(palCardDeleteRpc(card,1,0,"GAME/RPC",0)!=-12 ||
           palCardDeleteRpc(card,0,1,"GAME/RPC",0)!=-12 ||
           palCardDeleteRpc(card,0,0,"GAME/RPC",1)!=-4)return 61;
        if(match("GAME/*")!=1 || erase("GAME/RPC") || erase("GAME/RPC")!=-4 ||
           card.list("GAME/*",1,1,record)!=0 || erase("OTHER") || card.available()!=7998)return 62;
    }
    {
        PalCard card;
        if(!card.mount() || card.open("GAME/RPC",1)!=-4 || card.available()!=7998 ||
           card.list("OTHER/*",0,-1,nullptr)!=-4)return 63;
        auto fd=card.open("GAME/DATA",1);
        unsigned char in[64]{},out[64]{};
        auto set=[&](const char* path,unsigned flags){return palCardSetInfoRpc(card,0,0,path,flags,in);};
        if(fd<0 || palCardSetInfoRpc(card,1,0,"GAME",1,in)!=-12 ||
           set("MISSING",1)!=-4 || set("GAME/..",1)!=-5)return 66;
        for(auto name:{"",".","..","A/B","A?","*","\x01","DATA"}){
            memcpy(in+32,name,strlen(name)+1);
            if(set("GAME/DATA",16)!=-4)return 67;
        }
        memset(in,0xff,64);
        if(set("GAME",16)!=-4 || set("GAME",4) || card.list("GAME",0,1,out)!=1 ||
           out[20]!=0x2f || out[21]!=0x9c)return 68;
        for(int i=0;i<16;++i)in[i]=static_cast<unsigned char>(i+1);
        memcpy(in+32,"DATA2",6);
        if(set("GAME/DATA",31) || card.list("GAME/DATA2",0,1,out)!=1 ||
           memcmp(in,out,16) || out[16]!=2 || out[20]!=0x17 ||
           memcmp(in+24,out+24,4) || out[63])return 69;
        memcpy(in+32,"NEW",4);
        if(set("GAME",16) || card.open("GAME/DATA2",1)!=-4 ||
           card.transfer(fd,out,5,false)!=2 || memcmp(out,payload,2))return 70;
    }
    {
        PalCard card;
        unsigned char out[64]{};
        if(!card.mount() || card.list("NEW/DATA2",0,1,out)!=1 ||
           out[0]!=1 || out[15]!=16 || out[24]!=255 || card.open("NEW/DATA2",1)<0)return 71;
        for(unsigned i=0;i<4;++i){
            auto path="ATTR"+std::to_string(i);
            unsigned bits=(i<<11)|0x2000;
            if(card.open(path,bits|0x40)!=0)return 73;
            auto fd=card.open(path+"/F",bits|0x203);
            if(fd<0 || card.transfer(fd,payload,5,true)!=5 || card.close(fd))return 74;
        }
    }
    {
        PalCard card;
        unsigned char out[64]{};
        if(!card.mount())return 75;
        for(unsigned i=0;i<4;++i){
            auto path="ATTR"+std::to_string(i);
            unsigned high=0x84|(i<<3);
            if(card.list(path,0,1,out)!=1 || out[20]!=0x27 || out[21]!=high ||
               card.list(path+"/F",0,1,out)!=1 || out[21]!=high || out[16]!=5)return 76;
        }
        for(auto path:{"ATTR0/?","ATTR0/*","ATTR0/\x1f","*"}){
            if(card.open(path,0x203)!=-4 || card.open(path,0x40)!=-4)return 78;
        }
        if(card.open("ATTR0/SUB",0x40) || card.list("ATTR0/*",0,-1,nullptr)!=2)return 79;
        unsigned char mode[64]{};
        for(unsigned bits:{1u,4u}){
            mode[20]=static_cast<unsigned char>(bits);
            if(card.setInfo("ATTR0",mode,4) || card.open("ATTR0/F",1)!=-5 ||
               card.open("ATTR0/SUB/BLOCKED",0x203)!=-5 ||
               card.setInfo("ATTR0/F",mode,1)!=-5 || card.erase("ATTR0/F",0)!=-5)return 80;
        }
    }
    {
        PalCard card;
        unsigned char mode[64]{},buf[5]{};
        mode[20]=7;
        if(!card.mount() || card.open("ATTR0/F",1)!=-5 ||
           card.setInfo("ATTR0",mode,4) || card.open("ATTR0/SUB/BLOCKED",1)!=-4)return 81;
        auto fd=card.open("ATTR0/F",1);
        if(fd<0 || card.transfer(fd,buf,5,false)!=5 || memcmp(buf,payload,5))return 82;
        auto writer=card.open("ATTR0/F",2);
        if(writer<0 || card.seek(writer,0,2)!=5 || card.transfer(writer,payload,5,true)!=5 ||
           card.seek(writer,0,2)!=10 || card.close(writer))return 85;
        if(card.transfer(fd,buf,5,false)!=0 || card.seek(fd,0,2)!=5 ||
           card.seek(fd,-1,2)!=4 || card.transfer(fd,buf,5,false)!=1 ||
           buf[0]!=payload[4] || card.close(fd))return 86;
        fd=card.open("ATTR0/F",1);
        if(fd<0 || card.seek(fd,-5,2)!=5 || card.transfer(fd,buf,5,false)!=5 ||
           memcmp(buf,payload,5) || card.close(fd))return 87;
    }
    fs::current_path(old);
    fs::remove(dir/"PAL-slot1.ttmc.bak");
    fs::remove(dir/"PAL-slot1.ttmc");
    fs::remove(dir);
}

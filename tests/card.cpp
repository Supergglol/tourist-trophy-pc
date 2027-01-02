#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include "runtime/pal_card_rpc.hpp"

// Exercise every subset of seven children in Gray order. Model physical
// two-slot clusters explicitly, independently of PalCard's retained length.
// The first two records (dot entries) already occupy the parent's cluster.
static bool checkSlotCycle(){
    PalCard card;
    if(!card.mount() || card.open("CYCLE",0x40))return false;
    const unsigned baseline=card.available();
    std::vector<int> slots;
    unsigned previous=0;
    for(unsigned step=1;step<=128;++step){
        const unsigned n=step%128,mask=n^(n>>1);
        const unsigned bit=previous^mask;
        const auto key="CYCLE/"+std::to_string(bit);
        auto fail=[&](const char* reason){
            std::fprintf(stderr,"MCSERV slot cycle step=%u mask=%02x key=%s %s\n",
                         step,mask,key.c_str(),reason);
            return false;
        };
        if(bit&mask){
            if(bit&0x55){
                if(card.open(key,0x40))return fail("mkdir");
            }else{
                const int fd=card.open(key,0x200);
                if(fd<0 || card.close(fd))return fail("create");
            }
            size_t i=0;
            while(i<slots.size() && slots[i])++i;
            if(i==slots.size())slots.resize(i+2);
            slots[i]=int(bit);
        }else{
            if(palCardDeleteRpc(card,0,0,key,0))return fail("delete");
            for(auto& child:slots)if(child==int(bit))child=0;
        }
        int holes=0,live=0;
        unsigned clusters=unsigned(slots.size()/2);
        for(int child:slots){
            if(!child)++holes;
            else{
                ++live;
                if(child&0x55)++clusters; // empty child directory
            }
        }
        auto matches=[&](){
            return palCardEntrySpaceRpc(card,0,0,"CYCLE")==holes &&
                   card.available()==baseline-clusters &&
                   card.list("CYCLE/*",0,-1,nullptr)==live;
        };
        if(!matches())return fail("live state");
        if(step%8==0){
            card=PalCard{};
            if(!card.mount() || !matches())return fail("remount");
        }
        previous=mask;
    }
    return true;
}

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
    for(unsigned size:{0u,1u})for(unsigned head:{0u,1u}){
        if(palCardNeedsMount(5,size,head)!=bool(size) ||
           palCardNeedsMount(13,size,head)!=bool(size) ||
           palCardNeedsMount(6,size,head)!=bool(size||head))return 107;
        for(unsigned op:{2u,3u,4u,10u,12u,14u,15u})
            if(!palCardNeedsMount(op,size,head))return 108;
    }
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
        if(card.available()!=7997)return 4; // Two GAME clusters and one data cluster.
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
        if(card.open("GAME/EXTRA",1)!=-4 || card.available()!=7997)return 14;
    }
    if(fs::file_size(dir/"PAL-slot1.ttmc.bak")!=fs::file_size(dir/"PAL-slot1.ttmc"))return 10;
    {
        // Only the private test fixture is truncated. Reject the partial
        // mount, then retry with the last good image on the same instance.
        const auto retry=dir/"retry";
        if(!fs::create_directory(retry))return 125;
        const auto image=retry/"PAL-slot1.ttmc",backup=retry/"PAL-slot1.ttmc.bak";
        const auto temporary=retry/"PAL-slot1.ttmc.new",staged=retry/"PAL-slot1.ttmc.bak.new";
        _wputenv_s(L"TT_TEST_CARD_DIR",L"retry");
        PalCard card;
        // Missing primary after interrupted replacement. Preserve each
        // recoverable side file instead of initializing an empty profile.
        auto contents=[](const fs::path& path){
            std::ifstream in(path,std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
        };
        const auto original=contents(dir/"PAL-slot1.ttmc");
        if(original.empty())return 153;
        for(const auto& side:{backup,temporary,staged}){
            fs::copy_file(dir/"PAL-slot1.ttmc",side);
            try{card.mount();return 154;}catch(const std::runtime_error&){}
            if(fs::exists(image) || contents(side)!=original || !fs::remove(side))return 155;
        }
        fs::copy_file(dir/"PAL-slot1.ttmc",image);
        fs::copy_file(dir/"PAL-slot1.ttmc.bak",backup);
        // Early TMC1 stores size at +8, a second date at +12, and
        // sometimes overwrites the last four date bytes with file size.
        {
            std::string legacy=original;
            constexpr size_t folder=8+4+4, data=folder+64+4+4+9;
            unsigned char date[]={0,11,58,19,26,12,0xea,7};
            for(size_t off:{folder,data}){
                auto d=legacy.data()+off;
                memcpy(d,date,8);
                memcpy(d+8,d+16,4);
                memcpy(d+12,date,8);
            }
            memcpy(legacy.data()+data+16,legacy.data()+data+8,4);
            auto replace=[&](const std::string& bytes){
                std::ofstream file(image,std::ios::binary|std::ios::trunc);
                file.write(bytes.data(),bytes.size());
            };
            auto bad=legacy;
            bad[folder+17]=bad[folder+5]=13;
            replace(bad);
            PalCard migrated;
            try{migrated.mount();return 175;}catch(const std::runtime_error&){}
            if(contents(backup)!=original)return 176;
            replace(legacy);
            unsigned char file[64]{},parent[64]{};
            if(!migrated.mount() || contents(image)!=legacy || contents(backup)!=legacy ||
               migrated.list("GAME/DATA",0,1,file)!=1 || file[16]!=5 ||
               memcmp(file+8,date,8) || migrated.list("GAME",0,1,parent)!=1 ||
               memcmp(parent+8,date,8) || migrated.available()!=7997)return 177;
            int fd=migrated.open("GAME/DATA",3);
            if(fd<0 || migrated.transfer(fd,payload,2,true)!=2 ||
               migrated.list("GAME/DATA",0,1,file)!=1 || file[20]!=0x17 ||
               memcmp(file,date,8) || migrated.list("GAME",0,1,parent)!=1 ||
               memcmp(file+8,parent+8,8))return 178;
            if(migrated.flush(fd) || migrated.list("GAME/DATA",0,1,file)!=1 ||
               file[20]!=0x97 || migrated.list("GAME",0,1,parent)!=1 ||
               memcmp(file+8,parent+8,8) || migrated.close(fd) || contents(backup)!=legacy)return 179;
            PalCard again;
            if(!again.mount() || again.list("GAME/DATA",0,1,parent)!=1 ||
               memcmp(file,parent,64) || again.transfer(again.open("GAME/DATA",1),file,5,false)!=5 ||
               memcmp(file,payload,5))return 180;
            replace(original);
            fs::copy_file(image,backup,fs::copy_options::overwrite_existing);
        }
        // A leftover hard link must not redirect either staging write.
        const bool hardLinks=CreateHardLinkW(staged.c_str(),backup.c_str(),nullptr)!=FALSE;
        if(hardLinks){
            try{card.mount();return 156;}catch(const std::runtime_error&){}
            if(contents(backup)!=original || !fs::remove(staged))return 157;
        }else if(GetLastError()!=ERROR_NOT_SUPPORTED && GetLastError()!=ERROR_INVALID_FUNCTION)return 158;
        const auto bytes=fs::file_size(backup);
        fs::resize_file(image,bytes-1);
        try{card.mount();return 121;}catch(const std::runtime_error&){}
        if(card.available()!=8000 || fs::file_size(backup)!=bytes)return 122;
        fs::copy_file(backup,image,fs::copy_options::overwrite_existing);
        // A complete image with an invalid retained directory length must
        // also fail before publishing entries or overwriting the backup.
        // The first entry in this fixture is GAME (four-byte key).
        constexpr std::streamoff retainedOffset=8+4+4+16;
        {
            std::fstream corrupt(image,std::ios::binary|std::ios::in|std::ios::out);
            uint32_t invalid=8195;
            corrupt.seekp(retainedOffset);
            corrupt.write(reinterpret_cast<const char*>(&invalid),4);
            corrupt.close();
            if(!corrupt)return 126;
        }
        try{card.mount();return 127;}catch(const std::runtime_error&){}
        if(card.available()!=8000 || fs::file_size(backup)!=bytes)return 128;
        {
            std::ifstream saved(backup,std::ios::binary);
            uint32_t retained=0;
            saved.seekg(retainedOffset);
            if(!saved.read(reinterpret_cast<char*>(&retained),4) || retained>8194)return 129;
        }
        // A flipped directory bit either strands GAME/DATA under a file
        // or hides its payload in a directory. Neither may replace .bak.
        constexpr std::streamoff gameType=8+4+4+20;
        constexpr std::streamoff dataType=8+4+4+64+4+4+9+20;
        // Flipping only the file bit leaves dir() unchanged but produces
        // two conflicting types for GAME or no type for GAME/DATA.
        // Flipping both bits keeps a valid type and exercises tree and
        // payload validation independently of the type-bit check.
        for(auto offset:{gameType,dataType})for(int mask:{0x10,0x20,0x30}){
            fs::copy_file(backup,image,fs::copy_options::overwrite_existing);
            std::fstream corrupt(image,std::ios::binary|std::ios::in|std::ios::out);
            corrupt.seekg(offset);
            const int type=corrupt.get();
            if(type!=(offset==gameType?0x27:0x97))return 130;
            corrupt.seekp(offset);
            corrupt.put(char(type^mask));
            corrupt.close();
            if(!corrupt)return 131;
            try{card.mount();return 132;}catch(const std::runtime_error&){}
            std::ifstream saved(backup,std::ios::binary);
            saved.seekg(offset);
            if(card.available()!=8000 || saved.get()!=type)return 133;
        }
        // GAME/DATA carries DATA both in its lookup key and its GetDir
        // record. Damage each separately, including the record terminator.
        constexpr std::streamoff leafOffset=dataType-20-4,recordOffset=dataType-20+32;
        for(auto offset:{leafOffset,recordOffset,recordOffset+4}){
            fs::copy_file(backup,image,fs::copy_options::overwrite_existing);
            std::fstream corrupt(image,std::ios::binary|std::ios::in|std::ios::out);
            corrupt.seekg(offset);
            const int original=corrupt.get();
            if(original!=(offset==recordOffset+4?0:'D'))return 140;
            corrupt.seekp(offset);
            corrupt.put('X');
            corrupt.close();
            if(!corrupt)return 141;
            try{card.mount();return 142;}catch(const std::runtime_error&){}
            std::ifstream saved(backup,std::ios::binary);
            saved.seekg(offset);
            if(card.available()!=8000 || saved.get()!=original)return 143;
        }
        fs::copy_file(backup,image,fs::copy_options::overwrite_existing);
        // Change just the last payload byte so that both versions are valid
        // and a premature replacement of the prior backup is detectable.
        {
            std::fstream changed(image,std::ios::binary|std::ios::in|std::ios::out);
            changed.seekp(-1,std::ios::end);
            changed.put(42);
            changed.close();
            if(!changed || !fs::create_directory(staged))return 134;
        }
        try{card.mount();return 135;}catch(const std::runtime_error&){}
        auto lastByte=[](const fs::path& path){
            std::ifstream saved(path,std::ios::binary);
            saved.seekg(-1,std::ios::end);
            return saved.get();
        };
        if(card.available()!=8000 || lastByte(backup)!=payload[4] || !fs::remove(staged))return 136;
        // Deny replacement, while allowing normal reads and writes. The
        // staged copy must remain distinct from the healthy backup.
        HANDLE lock=CreateFileW(backup.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(lock==INVALID_HANDLE_VALUE)return 137;
        bool failed=false;
        try{card.mount();}catch(const std::runtime_error&){failed=true;}
        CloseHandle(lock);
        if(!failed || card.available()!=8000 || lastByte(backup)!=payload[4] ||
           lastByte(staged)!=42 || lastByte(image)!=42)return 138;
        fs::copy_file(backup,image,fs::copy_options::overwrite_existing);
        if(!card.mount() || card.available()!=7997)return 123;
        if(fs::exists(staged) || lastByte(backup)!=payload[4])return 139;
        if(hardLinks){
            fs::create_hard_link(image,temporary);
            try{card.open("GAME/LINK",0x203);return 159;}catch(const std::runtime_error&){}
            if(card.open("GAME/LINK",1)!=-4 || contents(image)!=original ||
               contents(backup)!=original || !fs::remove(temporary))return 160;
        }
        fs::rename(image,temporary);
        try{card.open("GAME/STALE",0x203);return 161;}catch(const std::runtime_error&){}
        if(fs::exists(image) || contents(temporary)!=original ||
           contents(backup)!=original || card.open("GAME/STALE",1)!=-4)return 162;
        fs::rename(temporary,image);
        unsigned char received[5]{};
        auto fd=card.open("GAME/DATA",1);
        if(fd<0 || card.transfer(fd,received,5,false)!=5 ||
           memcmp(received,payload,5) || card.close(fd))return 124;
        // Keep the raw payload within budget. Legacy GAME needs two
        // clusters for '.', '..' and DATA. Five retained slots need three.
        // Each case exceeds the card by just one byte after allocation.
        constexpr std::streamoff dataLength=dataType-20+64;
        PalCard full;
        auto resizeData=[&](uint32_t retained,uint32_t length){
            std::fstream f(image,std::ios::binary|std::ios::in|std::ios::out);
            f.seekp(retainedOffset);
            f.write(reinterpret_cast<const char*>(&retained),4);
            f.seekp(dataLength);
            f.write(reinterpret_cast<const char*>(&length),4);
            f.close();
            if(!f)return false;
            fs::resize_file(image,dataLength+4+length);
            return true;
        };
        for(unsigned slots:{0u,5u}){
            if(!resizeData(slots,(slots?7997u:7998u)*1024+1))return 144;
            try{full.mount();return 145;}catch(const std::runtime_error&){}
            if(full.available()!=8000 || fs::file_size(backup)!=bytes ||
               lastByte(backup)!=payload[4] || fs::exists(staged))return 146;
        }
        // The exact boundary is valid on the same instance after both failures.
        if(!resizeData(5,7997u*1024) || !full.mount() || full.available()!=0 ||
           fs::file_size(backup)!=fs::file_size(image))return 147;
        // Two deleted records and one spare half-cluster. A directory
        // still needs its own cluster, but empty files fit into all three.
        if(palCardEntrySpaceRpc(full,0,0,"GAME")!=3 ||
           full.open("GAME/SUB",0x40)!=-3 || full.open("GAME/SUB",1)!=-4)return 163;
        for(int i=0;i<3;++i){
            const int child=full.open("GAME/EMPTY"+std::to_string(i),0x200);
            if(child<0 || full.close(child) || full.available()!=0 ||
               palCardEntrySpaceRpc(full,0,0,"GAME")!=2-i)return 164;
        }
        if(full.open("GAME/EXTRA",0x200)!=-3)return 165;
        PalCard reloaded;
        if(!reloaded.mount() || reloaded.available()!=0 ||
           palCardEntrySpaceRpc(reloaded,0,0,"GAME") ||
           reloaded.list("GAME/*",0,-1,nullptr)!=4)return 166;
        _wputenv_s(L"TT_TEST_CARD_DIR",L"");
        fs::remove(image);
        fs::remove(backup);
        fs::remove(retry);
    }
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
        error.fill(0xa5);
        if(palCardReadDmaRpc(card,-1,0x1003,0,noDma,error.data()))return 109;
        for(unsigned j=0;j<16;++j)if(error[j])return 110;
        if(palCardReadDmaRpc(card,-1,0x1003,150,noDma,error.data())!=-4)return 111;
        unsigned completion[4];
        memcpy(completion,error.data(),16);
        if(completion[0] || completion[1] || completion[2] || completion[3]!=0x1080)return 112;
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
        // MCSERV 0xa90 returns the inline byte count without fetching EE data.
        unsigned char inlineReadback[5]{};
        if(card.seek(rpc,0,0)!=0 || palCardWriteDmaRpc(card,rpc,payload,5,noDma,0)!=5 ||
           card.seek(rpc,0,1)!=5 || card.seek(rpc,0,0)!=0 ||
           card.transfer(rpc,inlineReadback,5,false)!=5 || memcmp(inlineReadback,payload,5))return 113;
        // MCSERV 0xaa8 uses one DMA through 8192 bytes and a second for byte
        // 8193. The next request must wait until the first write has advanced.
        for(unsigned size:{8191u,8192u,8193u}){
            unsigned requests=0;
            auto input=src;
            for(auto& value:input)value^=static_cast<unsigned char>(size-8190);
            auto fetch=[&](unsigned offset,unsigned bytes){
                if(offset!=requests*8192 || offset>=size ||
                   bytes!=(requests?1u:(size==8191?8191u:8192u)) ||
                   card.seek(rpc,0,1)!=int(offset))throw std::runtime_error("MCSERV DMA boundary");
                ++requests;
                return input.data()+offset;
            };
            std::array<unsigned char,8193> data{};
            if(card.seek(rpc,0,0)!=0 || palCardWriteDmaRpc(card,rpc,nullptr,0,fetch,size)!=int(size) ||
               requests!=(size>8192?2u:1u) || card.seek(rpc,0,1)!=int(size) ||
               card.seek(rpc,0,0)!=0 || card.transfer(rpc,data.data(),size,false)!=int(size) ||
               memcmp(data.data(),input.data(),size))return 119;
        }
        // Without a prefix, 0xac8 fetches one chunk before 0xad8 checks the
        // descriptor. A negative result at 0xae8 prevents a second fetch.
        unsigned failedRequests=0;
        auto failingSource=[&](unsigned offset,unsigned bytes){
            if(offset || bytes!=8192 || failedRequests)throw std::runtime_error("MCSERV DMA after error");
            ++failedRequests;
            return src.data();
        };
        if(palCardWriteDmaRpc(card,-1,nullptr,0,failingSource,8193)!=-4 || failedRequests!=1)return 120;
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
           card.list("GAME/*",1,1,record)!=0 || erase("OTHER") || card.available()!=7997)return 62;
    }
    {
        PalCard card;
        if(!card.mount() || card.open("GAME/RPC",1)!=-4 || card.available()!=7997 ||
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
           memcmp(in,out,16) || out[16]!=2 || out[20]!=0x97 ||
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
        auto d=card.open("ATTR0",3);
        if(d<0 || card.seek(d,0,2)!=4 || card.transfer(d,buf,5,false)!=-5 ||
           card.transfer(d,payload,5,true)!=-5 || card.close(d))return 100;
        d=card.open("ATTR0/SUB",1);
        if(d<0 || card.seek(d,0,2)!=2 || card.erase("ATTR0/SUB",0)!=-5 ||
           card.close(d) || card.erase("ATTR0/SUB",0))return 101;
    }
    {
        PalCard card;
        unsigned char record[64]{};
        if(!card.mount() || card.list("ATTR0",0,1,record)!=1 || record[16])return 102;
        auto d=card.open("ATTR0",1);
        if(d<0 || card.seek(d,0,2)!=4 || card.close(d) || card.open("ATTR0/REUSE",0x40))return 103;
        d=card.open("ATTR0",1);
        if(d<0 || card.seek(d,0,2)!=4 || card.close(d))return 104;
        record[20]=5;
        if(card.setInfo("ATTR0",record,4) || card.open("ATTR0",2)!=-5 ||
           (d=card.open("ATTR0",1))<0 || card.close(d))return 105;
        record[20]=3;
        if(card.setInfo("ATTR0",record,4) || card.open("ATTR0",1)!=-5)return 106;
    }
    unsigned freeAfterErase;
    {
        PalCard card;
        if(!card.mount() || card.open("SLOTS",0x40))return 114;
        if(palCardEntrySpaceRpc(card,0,0,"SLOTS")!=0 ||
           palCardEntrySpaceRpc(card,0,0,"")!=-4 ||
           palCardEntrySpaceRpc(card,0,0,"MISSING")!=-4 ||
           palCardEntrySpaceRpc(card,1,0,"SLOTS")!=-12 ||
           palCardEntrySpaceRpc(card,0,1,"SLOTS")!=-12)return 148;
        const auto initial=card.available();
        for(unsigned i=0;i<3;++i){
            int fd=card.open("SLOTS/"+std::to_string(i),0x200);
            if(fd<0 || card.close(fd) || card.available()!=initial-1-i/2)return 115;
            if(palCardEntrySpaceRpc(card,0,0,"/SLOTS")!=int(!(i&1)))return 149;
        }
        if(card.erase("SLOTS/2",0) || card.available()!=initial-2)return 116;
        if(palCardEntrySpaceRpc(card,0,0,"SLOTS")!=2)return 150;
        freeAfterErase=card.available();
    }
    {
        PalCard card;
        if(!card.mount() || card.available()!=freeAfterErase)return 117;
        if(palCardEntrySpaceRpc(card,0,0,"SLOTS")!=2)return 151;
        // A terminal slash resolves an existing record, never an unnamed
        // child or a request to create the missing final component.
        int dirFd=card.open("SLOTS/",0x200);
        if(dirFd<0 || card.seek(dirFd,0,2)!=5 || card.close(dirFd) ||
           card.open("SLOTS/",0x40)!=-4 || card.open("SLOTS/MISSING/",0x200)!=-4 ||
           card.open("MISSING/",0x40)!=-4 || card.open("MISSING",1)!=-4 ||
           palCardEntrySpaceRpc(card,0,0,"/SLOTS/")!=2 ||
           card.list("SLOTS/*",0,-1,nullptr)!=2 || card.available()!=freeAfterErase)return 168;
        int fileFd=card.open("SLOTS/0/",1);
        if(fileFd<0 || card.seek(fileFd,0,2)!=0 || card.close(fileFd))return 169;
        int fd=card.open("SLOTS/NEW",0x200);
        if(fd<0 || card.close(fd) || card.available()!=freeAfterErase)return 118;
        if(palCardEntrySpaceRpc(card,0,0,"SLOTS")!=1)return 152;
    }
    if(!checkSlotCycle())return 167;
    {
        PalCard card;
        std::array<unsigned char,1026> dma{};
        dma.front()=dma.back()=0x5a;
        auto cd=[&](const char* path,const char* expected){
            return !palCardChangeDirRpc(card,0,0,path,dma.data()+1) &&
                !strcmp(reinterpret_cast<const char*>(dma.data()+1),expected) &&
                dma.front()==0x5a && dma.back()==0x5a;
        };
        if(!card.mount() || card.open("/CWD",0x40) || !cd("CWD","/CWD") ||
           card.open("SUB",0x40) || !cd("./SUB/","/CWD/SUB"))return 170;
        const int fd=card.open("FILE",0x203);
        std::array<unsigned char,1024> body{};
        for(size_t i=0;i<body.size();++i)body[i]=static_cast<unsigned char>(i+7);
        if(fd<0 || palCardWriteRpc(card,fd,nullptr,0,body.data(),1024)!=1024 ||
           card.close(fd))return 171;
        // Failed ChangeDir still returns the previous write's scratch bytes.
        if(palCardChangeDirRpc(card,0,0,"MISSING/..",dma.data()+1)!=-4 ||
           memcmp(dma.data()+1,body.data(),1024) ||
           palCardChangeDirRpc(card,0,0,"",dma.data()+1)!=-4 ||
           palCardChangeDirRpc(card,0,0,"*",dma.data()+1)!=-4 ||
           !cd(".","/CWD/SUB") || dma[33]!=0 || dma[34]!=body[33] ||
           card.list("*",0,-1,nullptr)!=1 || card.list("/CWD/SUB/*",0,-1,nullptr)!=1 ||
           card.entrySpace(".")!=1 || !cd("..","/CWD"))return 172;
        unsigned char info[64]{};
        memcpy(info+32,"RENAMED",8);
        if(card.setInfo("/CWD",info,16) || !cd(".","/RENAMED") ||
           card.list("SUB/FILE",0,-1,nullptr)!=1 || card.erase("SUB/FILE",0) ||
           !cd("/","/") || card.open("RENAMED/SUB/FILE",1)!=-4 ||
           !cd("/RENAMED/SUB","/RENAMED/SUB"))return 173;
        PalCard next;
        if(!next.mount() || next.list("RENAMED/SUB",0,-1,nullptr)!=1)return 174;
    }
    fs::current_path(old);
    fs::remove(dir/"PAL-slot1.ttmc.bak");
    fs::remove(dir/"PAL-slot1.ttmc");
    fs::remove(dir);
}

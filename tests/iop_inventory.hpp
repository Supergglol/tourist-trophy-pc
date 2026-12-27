#pragma once
// Standalone fixture. Never alter the loader's session or its module order.
static void checkIopInventory(){
    Session fixture;
    fixture.rebooted=fixture.dvdMode=true;
    require(fixture.coreService(0x80001300)==~0u);
    require(fixture.mapModule("cdrom0:\\IRX\\unknown.IRX;1")==0);
    unsigned loaded=0;
    for(auto& f:std::filesystem::directory_iterator(".")){
        auto name=f.path().filename().string();
        if(f.path().extension()!=".IRX")continue;
        auto path="cdrom0:\\IRX\\"+name+";1";
        if(fixture.moduleCount==fixture.modules.size())break;
        if(fixture.mapModule(path.c_str()))++loaded;
    }
    require(loaded==16 && fixture.padServices==3);
    for(auto id:{0x80001300u,0x8000131cu,0x8000131eu,0x8000131fu,
                 0x50434456u,0x50636476u,0x53545250u,0x564f4943u,
                 0x5042474du,0x4d504731u,0x4d504732u,0x53505550u,
                 0x53505554u,0x62737550u,0x42535550u,0x50555354u}){
        require(fixture.coreService(id)!=~0u);
    }
    require(fixture.coreService(0)==~0u);
    // Exercise refill, unaligned final chunk and uncached alias independently.
    Machine guest;
    fixture.iso.open("DBCMAN.IRX",std::ios::binary);
    std::array<uint8_t,71> expected{};
    require(bool(fixture.iso.read(reinterpret_cast<char*>(expected.data()),expected.size())));
    fixture.streams.push_back({0,71,{expected.begin(),expected.begin()+16}});
    fixture.transferStream(guest,0x30000,0x20000100,19);
    fixture.transferStream(guest,0x30000,0x113,64);
    require(!memcmp(guest.ram.data()+256,expected.data(),71) && fixture.streamed==71);
    require(guest.ram[255]==0xa5 && guest.ram[327]==0xa5);
    fixture.transferStream(guest,0x30000,0x147,1);
    require(fixture.streamed==71 && guest.ram[327]==0xa5);
    fixture.streams.front().closed=true;
    bool rejected=false;
    try{fixture.transferStream(guest,0x30000,0x147,1);}
    catch(const std::runtime_error&){rejected=true;}
    require(rejected && guest.ram[327]==0xa5);
    std::cerr<<"Validated "<<loaded<<" IRX load segments independently of CORE\n";
}

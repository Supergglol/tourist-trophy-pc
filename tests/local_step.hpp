#pragma once
#include <process.h>
#include <unordered_map>
#include <sstream>

// Opt-in development trace only. A normal build always uses static units.
// The helper only accepts aligned PAL addresses and compiles locally.
class LocalStep {
    using Block=bool(*)(Machine&);
    std::unordered_map<unsigned,Block> blocks;
    unsigned remaining=0;
    std::string dir;
public:
    void start(){
        char limit[5]{};
        auto n=GetEnvironmentVariableA("TT_LOCAL_STEPS",limit,sizeof limit);
        if(!n || n>=sizeof limit || (presentFrame && !std::getenv("TT_TRACE_WINDOW")))return;
        remaining=std::min(200u,unsigned(std::atoi(limit)));
        dir="trace-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64());
        require(std::filesystem::create_directory(dir));
    }
    bool run(Machine& s){
        if(dir.empty() || s.pc<0x100000 || s.pc>=0x57bf6c || (s.pc&3))return false;
        if(auto it=blocks.find(s.pc);it!=blocks.end())return it->second(s);
        if(!remaining)return false;
        --remaining;
        std::ostringstream name;
        name<<std::hex<<s.pc;
        auto root=name.str();
        std::cerr<<"Local step "<<root<<" from "<<std::hex<<s.lo[31]<<std::dec<<std::endl;
        if(_spawnlp(_P_WAIT,"pwsh.exe","pwsh.exe","-NoProfile","-NonInteractive","-File",
                    "../tools/LocalStep.ps1",dir.c_str(),root.c_str(),nullptr)!=0)return false;
        auto base=std::filesystem::absolute(dir)/root;
        auto module=LoadLibraryExW((base.wstring()+L".dll").c_str(),nullptr,
                                   LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
        require(module!=nullptr);
        auto block=reinterpret_cast<Block>(GetProcAddress(module,"stepPal"));
        require(block!=nullptr);
        std::ifstream entries(base.string()+".pcs");
        unsigned entry;
        while(entries>>entry)blocks.emplace(entry,block);
        require(blocks.contains(s.pc));
        return block(s);
    }
};

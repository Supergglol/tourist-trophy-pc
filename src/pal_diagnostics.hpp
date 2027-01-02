#pragma once
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <exception>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace palLog {
// The handlers never walk guest memory or use iostreams. Record the last
// completed field even if the failure occurred on the presentation thread.
inline std::atomic<unsigned> frame{},guest{},link{},lastEvent{},lastArg{};
inline std::atomic<uint64_t> transitions{};
inline std::atomic_flag recorded=ATOMIC_FLAG_INIT;
inline char preset[48]="HD";
inline bool active=false;
inline void checkpoint(unsigned flip,unsigned pc,unsigned ra,uint64_t steps) noexcept{
    frame.store(flip,std::memory_order_relaxed);
    guest.store(pc,std::memory_order_relaxed);
    link.store(ra,std::memory_order_relaxed);
    transitions.store(steps,std::memory_order_relaxed);
}
inline void event(unsigned pc,unsigned arg) noexcept{
    lastEvent.store(pc,std::memory_order_relaxed);
    lastArg.store(arg,std::memory_order_relaxed);
}
inline void report(const char* reason,DWORD code=0,void* address=nullptr) noexcept{
    if(!active || recorded.test_and_set())return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char text[1536];
    auto base=uintptr_t(GetModuleHandleW(nullptr));
    auto at=uintptr_t(address);
    MEMORY_BASIC_INFORMATION memory{};
    if(address && VirtualQuery(address,&memory,sizeof memory))base=uintptr_t(memory.AllocationBase);
    const int size=std::snprintf(text,sizeof text,
        "Tourist Trophy PAL | Build 72b | %04u-%02u-%02u %02u:%02u:%02u\r\n"
        "Mode=%s Thread=%lu Code=0x%08lx Address=%p ModuleBase=%p Offset=0x%llx\r\n"
        "Flip=%u EE_PC=%08x EE_RA=%08x Steps=%llu LastEvent=%08x Arg=%08x\r\n"
        "Reason=%.650s\r\n",
        now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,
        preset,GetCurrentThreadId(),code,address,reinterpret_cast<void*>(base),
        static_cast<unsigned long long>(at>=base?at-base:0),
        frame.load(),guest.load(),link.load(),static_cast<unsigned long long>(transitions.load()),
        lastEvent.load(),lastArg.load(),reason);
    if(size<=0 || size>=int(sizeof text))return;
    HANDLE file=CreateFileW(L"ultimo-fallo.tmp",GENERIC_WRITE,FILE_SHARE_READ,nullptr,
                            CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD done=0;
    bool ok=WriteFile(file,text,DWORD(size),&done,nullptr) && done==DWORD(size) && FlushFileBuffers(file);
    CloseHandle(file);
    if(ok)MoveFileExW(L"ultimo-fallo.tmp",L"ultimo-fallo.log",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
inline LONG WINAPI exception(EXCEPTION_POINTERS* error){
    auto record=error->ExceptionRecord;
    report("Excepcion nativa de Windows",record->ExceptionCode,record->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}
inline void begin(const wchar_t* mode){
    WideCharToMultiByte(CP_UTF8,0,mode,-1,preset,sizeof preset,nullptr,nullptr);
    active=true;
    ULONG reserve=32768;
    SetThreadStackGuarantee(&reserve);
    SetUnhandledExceptionFilter(exception);
    std::set_terminate([]{
        try{if(auto e=std::current_exception())std::rethrow_exception(e);}
        catch(const std::exception& e){report(e.what());}
        catch(...){report("Excepcion C++ no identificada");}
        report("std::terminate");
        std::abort();
    });
}
}

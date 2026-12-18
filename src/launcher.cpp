#include <windows.h>
#include <commdlg.h>
#include <filesystem>
#include <iostream>
#include <process.h>
#include <string>
int wmain(int argc,wchar_t** argv){
    wchar_t path[32768]{};
    if(!GetModuleFileNameW(nullptr,path,32768)) return 1;
    auto dir=std::filesystem::path(path).parent_path();
    std::wstring iso;
    if(argc==1){
        path[0]=0;
        OPENFILENAMEW dialog{sizeof(dialog)};
        dialog.lpstrFile=path;
        dialog.nMaxFile=32768;
        dialog.lpstrFilter=L"Tourist Trophy PAL (*.iso)\0*.iso\0";
        dialog.lpstrTitle=L"Prueba experimental | Selecciona tu ISO legal PAL";
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&dialog))return 1;
        iso=path;
    }else iso=std::filesystem::absolute(argv[1]).wstring();
    if(iso.find(L'"')!=iso.npos || !std::filesystem::is_regular_file(iso)){
        std::cerr<<"ISO no encontrada\n";return 2;
    }
    std::filesystem::current_path(dir);
    auto quoted=L"\""+iso+L"\"";
    wchar_t system[MAX_PATH]{};
    if(!GetSystemDirectoryW(system,MAX_PATH)) return 3;
    auto shell=std::filesystem::path(system)/L"WindowsPowerShell"/L"v1.0"/L"powershell.exe";
    auto result=_wspawnl(_P_WAIT,shell.c_str(),L"powershell.exe",L"-NoProfile",L"-File",L"Launcher.ps1",quoted.c_str(),nullptr);
    if(result==-1)std::cerr<<"No se pudo iniciar Windows PowerShell\n";
    if(argc==1){std::cout<<"Pulsa Enter para salir.\n";std::cin.get();}
    return result==0?0:1;
}

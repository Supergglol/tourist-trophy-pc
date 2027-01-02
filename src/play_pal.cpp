#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <string>
#include <fstream>
#include <vector>
#include <shellapi.h>
#include <commdlg.h>
#include <bcrypt.h>
#include <iostream>
#include "pal_diagnostics.hpp"
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"comdlg32.lib")

static bool matchesPAL(const std::filesystem::path& file){
    // Let Windows prefetch the next extent while CNG hashes the current one.
    // Read every byte on every launch, even when the path hasn't changed.
    std::vector<BYTE> buffer(4*1024*1024);
    auto input=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                          OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(input==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};
    BCRYPT_ALG_HANDLE provider{};
    BCRYPT_HASH_HANDLE hash{};
    bool ok=GetFileSizeEx(input,&size) && size.QuadPart==3173777408LL &&
        BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0 &&
        BCryptCreateHash(provider,&hash,nullptr,0,nullptr,0,0)==0;
    for(auto left=size.QuadPart;ok && left>0;){
        DWORD got=0;
        ok=ReadFile(input,buffer.data(),DWORD(buffer.size()),&got,nullptr) &&
           got && got<=left && BCryptHashData(hash,buffer.data(),got,0)==0;
        left-=got;
    }
    CloseHandle(input);
    BYTE digest[32];
    ok=ok && BCryptFinishHash(hash,digest,sizeof digest,0)==0
        && !memcmp(digest,"\x3e\xef\x5d\x72\xff\xb9\xa6\xf9\x49\xa6\xb9\x89\x49\xf5\x0d\xdb"
                                     "\xa2\xf4\xcb\xab\x89\xbd\x87\x98\x86\x0d\x81\xdd\x64\xe9\xef\xd1",32);
    if(hash)BCryptDestroyHash(hash);
    if(provider)BCryptCloseAlgorithmProvider(provider,0);
    return ok;
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int){
    namespace fs=std::filesystem;
    wchar_t path[32768];
    if(!GetModuleFileNameW(nullptr,path,32768))return 1;
    auto root=fs::path(path).parent_path();
    if(!std::getenv("TT_RENDERER") && GetPrivateProfileIntW(L"Graphics",L"Renderer",12,(root/L"Graphics.ini").c_str())==11)
        _putenv_s("TT_RENDERER","11");
    _putenv_s("TT_WIDE_OUTPUT",GetPrivateProfileIntW(L"Graphics",L"Wide",0,(root/L"Graphics.ini").c_str())?"1":"");
    wchar_t preset[32]{};
    GetPrivateProfileStringW(L"Graphics",L"Mode",L"HD",preset,32,(root/L"Graphics.ini").c_str());
    _putenv_s("TT_NATIVE_FAST","");
    // Keep diagnostic environment overrides independent of local presets.
    if(!std::getenv("TT_SCENE_HD") && !std::getenv("TT_LEGACY_FIELD")){
        if(!_wcsicmp(preset,L"Ultra rendimiento")){
            _putenv_s("TT_NATIVE_FAST","1");
            _putenv_s("TT_CHAIN_EE","1");
            _putenv_s("TT_FAST_SELECTOR","1");
        }
        if(!_wcsicmp(preset,L"Ultra")){
            _putenv_s("TT_SCENE_HD","1");
            if(!std::getenv("TT_SAMPLE_GEOMETRY")){
                wchar_t mode[16]{};
                GetPrivateProfileStringW(L"Graphics",L"Geometry",L"Auto",mode,16,(root/L"Graphics.ini").c_str());
                if(!_wcsicmp(mode,L"CPU"))_putenv_s("TT_SAMPLE_GEOMETRY","0");
                if(!_wcsicmp(mode,L"GPU"))_putenv_s("TT_SAMPLE_GEOMETRY","1");
            }
            if(!std::getenv("TT_GRID_GPU")){
                wchar_t grid[16]{};
                GetPrivateProfileStringW(L"Graphics",L"GpuGrid",L"Auto",grid,16,(root/L"Graphics.ini").c_str());
                _putenv_s("TT_GRID_GPU",!_wcsicmp(grid,L"CPU")?"0":!_wcsicmp(grid,L"GPU")?"1":"auto");
            }
        }
        if(!GetPrivateProfileIntW(L"Graphics",L"UltraSelector",1,(root/L"Graphics.ini").c_str()))
            _putenv_s("TT_FAST_SELECTOR","1");
        if(!_wcsicmp(preset,L"Legacy"))_putenv_s("TT_LEGACY_FIELD","1");
    }
    auto fail=[](const wchar_t* message){
        MessageBoxW(nullptr,message,L"Tourist Trophy PAL",MB_OK|MB_ICONERROR);
        return 1;
    };
    int count=0;
    auto argv=CommandLineToArgvW(GetCommandLineW(),&count);
    if(!argv)return 1;
    if(count==2 && !wcscmp(argv[1],L"--mando")){
        LocalFree(argv);
        std::error_code error;
        auto logs=root/L"PAL-Logs";
        fs::create_directories(logs,error);
        if(error)return 4;
        extern int checkPalPad(const fs::path&);
        return checkPalPad(logs/L"mando.txt");
    }
    const bool check=count>1 && !wcscmp(argv[1],L"--check");
    const bool route=count>1 && !wcscmp(argv[1],L"--ruta");
    const bool profile=count>1 && !wcscmp(argv[1],L"--perfil");
    const bool gpu=count>1 && !wcscmp(argv[1],L"--gpu");
    const bool live=count>1 && !wcscmp(argv[1],L"--career-live");
    const bool probe=count>1 && !wcscmp(argv[1],L"--career-probe");
    const bool careerTest=live || probe || count>1 && !wcscmp(argv[1],L"--career-test");
    const bool sequence=careerTest || (count>1 && !wcscmp(argv[1],L"--route-test"));
    const bool bootTest=(sequence && !live) || (count>1 && !wcscmp(argv[1],L"--boot-test"));
    // Keep --iso alone as the picker, and also accept --iso <path>.
    const bool explicitIso=count>2 && !wcscmp(argv[1],L"--iso");
    const int fileArg=route?4:profile?3:(check || gpu || bootTest || live || explicitIso?2:1);
    _putenv_s("TT_CARD_PROFILE","");
    if(profile){
        bool valid=false;
        if(count>=3)for(auto code:{"en","fr","de","it","es"}){
            if(argv[2]==std::wstring(code,code+2)){
                valid=_putenv_s("TT_CARD_PROFILE",code)==0;
                break;
            }
        }
        if(!valid){LocalFree(argv);return fail(L"Perfil esperado: en, fr, de, it o es.");}
    }
    auto steps=[](const wchar_t* value,unsigned limit){
        return *value && wcsspn(value,L"0123456789")==wcslen(value)
            && wcstoul(value,nullptr,10)<=limit;
    };
    if(count<fileArg || count>fileArg+1 ||
        (route && (!steps(argv[2],100) || !steps(argv[3],500) ||
                   _wputenv_s(L"TT_ROUTE_COURSE",argv[2]) ||
                   _wputenv_s(L"TT_ROUTE_BIKE",argv[3])))){
        LocalFree(argv);
        return 3;
    }
    fs::path disc=root/L"Tourist Trophy TRRS.iso";
    if(auto env=_wgetenv(L"TT_DISC"); env && *env)disc=env;
    if(count>fileArg)disc=argv[fileArg];
    LocalFree(argv);
    std::error_code ec;
    if(!check && (disc==L"--iso" || !fs::is_regular_file(disc,ec))){
        path[0]=0;
        OPENFILENAMEW dialog{sizeof(dialog)};
        dialog.lpstrFilter=L"Tourist Trophy PAL (*.iso)\0*.iso\0";
        dialog.lpstrFile=path;
        dialog.nMaxFile=32768;
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&dialog))return CommDlgExtendedError()?1:0;
        disc=path;
    }
    disc=fs::absolute(disc,ec);
    if(ec || !matchesPAL(disc))
        return check?2:fail(L"No se pudo validar la ISO PAL SCES-533.72. Comprueba el archivo y su SHA-256.");
    if(check)return 0;
    if(_wputenv_s(L"TT_DISC",disc.c_str()))return fail(L"Ruta de disco no disponible.");
    if(gpu && _putenv_s("TT_GPU","1"))return fail(L"No se pudo activar Direct3D.");
    for(auto key:{"TT_AUDIO_TEST","TT_TEST_FLIPS","TT_PAD_SEQUENCE","TT_AUTO_MENU",
                  "TT_AUTO_TSUKUBA","TT_AUTO_FUJI","TT_AUTO_MOTEGI","TT_LOCAL_STEPS",
                  "TT_TEST_DBC","TT_TEST_ALTERNATE","TT_CAPTURE_PAL"})
        if(!sequence || strcmp(key,"TT_TEST_FLIPS"))_putenv_s(key,"");
    _putenv_s("TT_LIVE_FIELD",(live || probe)?"2650":"");
    if(live && (!std::getenv("TT_LIVE_FIELD") || !std::getenv("TT_MENU_TAPS")))return 3;
    if(sequence)_putenv_s("TT_PAD_SEQUENCE","1");
    // Keep diagnostic scripts independent from the player's saved data.
    _putenv_s("TT_CARD",careerTest?"test":route || bootTest?"":"1");
    _putenv_s("TT_AUTO_ARCADE",route?"1":"");
    _putenv_s("TT_AUTO_ROUTE",route?"1":"");
    _putenv_s("TT_PRESENT",bootTest?"":"1");
    _putenv_s("TT_TIMINGS","1");
    if(!bootTest && !std::getenv("TT_NO_PC_SAMPLES") && !std::getenv("TT_NATIVE_FAST"))_putenv_s("TT_SAMPLE_PC","1");
    auto logs=root/L"PAL-Logs";
    fs::create_directories(logs,ec);
    if(ec || !SetCurrentDirectoryW(logs.c_str())){
        if(!bootTest && !live && !route)
            fail(L"No se pudo abrir PAL-Logs. Coloca el programa en una carpeta con permiso de escritura.");
        return 4;
    }
    if(careerTest && !fs::is_regular_file(L"PAL-slot1.ttmc",ec))return 4;
    auto lock=CreateFileW(L"pal-session.lock",GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                          FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if(lock==INVALID_HANDLE_VALUE)return fail(L"Hay otra partida abierta o falta permiso de escritura.");
    palLog::begin(preset);
    if(!route && !bootTest && !live){
        fs::create_directories(root/L"PAL-Saves",ec);
        if(ec)return fail(L"No se pudo abrir PAL-Saves.");
    }
    if(!bootTest)MoveFileExW(L"prueba-visual.log",L"partida-anterior.log",MOVEFILE_REPLACE_EXISTING);
    if(!freopen(bootTest?"desktop-boot.log":"prueba-visual.log","w",stderr) ||
       !freopen("NUL","w",stdout))
        return fail(L"No se pudo abrir la cache local o el registro.");
    // Flush at diagnostic boundaries (endl), not on every formatted field.
    std::cerr.unsetf(std::ios::unitbuf);
    std::cerr.tie(nullptr);
    std::cerr<<"PAL build 72b mode "<<palLog::preset<<" native_fast "<<(std::getenv("TT_NATIVE_FAST")!=nullptr)<<std::endl;
    extern int runPalDesktop(bool);
    try{
        int result=runPalDesktop(bootTest);
        if(result)palLog::report("Salida con error del nucleo",DWORD(result));
        return result;
    }catch(const std::exception& e){
        palLog::report(e.what());
        fprintf(stderr,"%s\n",e.what());
        return bootTest?5:fail(L"El juego se ha detenido. Consulta PAL-Logs\\ultimo-fallo.log.");
    }catch(...){
        palLog::report("Excepcion desconocida");
        return bootTest?5:fail(L"El juego se ha detenido. Consulta PAL-Logs\\ultimo-fallo.log.");
    }
}

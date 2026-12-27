#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <string>
#include <fstream>
#include <vector>
#include <shellapi.h>
#include <commdlg.h>
#include <wincrypt.h>
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"comdlg32.lib")

static bool matchesPAL(const std::filesystem::path& file){
    std::ifstream input(file,std::ios::binary|std::ios::ate);
    if(input.tellg()!=std::streamoff(3173777408LL))return false;
    input.seekg(0);
    std::vector<BYTE> buffer(1024*1024);
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    if(!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))return false;
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash);
    while(ok && input){
        input.read(reinterpret_cast<char*>(buffer.data()),buffer.size());
        if(input.gcount())ok=CryptHashData(hash,buffer.data(),DWORD(input.gcount()),0);
    }
    BYTE digest[32];
    DWORD size=sizeof digest;
    ok=ok && input.eof() && !input.bad() && CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0)
        && size==32 && !memcmp(digest,"\x3e\xef\x5d\x72\xff\xb9\xa6\xf9\x49\xa6\xb9\x89\x49\xf5\x0d\xdb"
                                     "\xa2\xf4\xcb\xab\x89\xbd\x87\x98\x86\x0d\x81\xdd\x64\xe9\xef\xd1",32);
    if(hash)CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    return ok;
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int){
    namespace fs=std::filesystem;
    wchar_t path[32768];
    if(!GetModuleFileNameW(nullptr,path,32768))return 1;
    auto root=fs::path(path).parent_path();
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
    if(!route && !bootTest && !live){
        fs::create_directories(root/L"PAL-Saves",ec);
        if(ec)return fail(L"No se pudo abrir PAL-Saves.");
    }
    if(!freopen(bootTest?"desktop-boot.log":"prueba-visual.log","w",stderr) ||
       !freopen("NUL","w",stdout))
        return fail(L"No se pudo abrir la cache local o el registro.");
    extern int runPalDesktop(bool);
    try{return runPalDesktop(bootTest);}
    catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return bootTest?5:fail(L"Error de lectura. Consulta PAL-Logs.");}
}

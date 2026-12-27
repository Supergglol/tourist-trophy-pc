#requires -Version 7.0
<#
.SYNOPSIS
Comprueba el entorno y genera el port PAL en una carpeta nueva, sin sustituir el EXE original.
.EXAMPLE
./tools/Build-PalLocal.ps1 -Iso 'D:\Discos\Tourist Trophy.iso' -PlanOnly
.EXAMPLE
./tools/Build-PalLocal.ps1 -Iso 'D:\Discos\Tourist Trophy.iso' -Destination 'D:\TT-local'
.NOTES
Requiere PowerShell 7 x64 (winget install -e --id Microsoft.PowerShell).
No descarga herramientas, no copia la ISO y no empaqueta traducciones.
El directorio de trabajo y el ejecutable resultante son de uso local.
#>
param(
    [string]$Iso=$env:TT_DISC,
    [string]$Destination,
    [ValidateRange(1,32)][int]$Jobs=2,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
if(!$IsWindows -or [Runtime.InteropServices.RuntimeInformation]::ProcessArchitecture -ne 'X64'){
    throw 'Usa PowerShell 7 x64 en Windows.'
}
$root=Split-Path -Parent $PSScriptRoot
if(!$Iso){$Iso=Join-Path $root 'Tourist Trophy TRRS.iso'}
if(!$Destination){$Destination=Join-Path $root "build/local-$([guid]::NewGuid().ToString('N').Substring(0,8))"}
$Iso=[IO.Path]::GetFullPath($Iso,$PWD.Path)
$Destination=[IO.Path]::GetFullPath($Destination,$PWD.Path)
$source=Join-Path $Destination 'src-local'
$build=Join-Path $Destination 'work'
$exe=Join-Path $source 'Tourist Trophy.exe'
$issues=[Collections.Generic.List[string]]::new()
if(Test-Path -LiteralPath $Destination){$issues.Add('Elige una carpeta -Destination que todavía no exista.')}
if($Iso.Contains(';') -or $Destination.Contains(';')){$issues.Add('Evita puntos y coma en las rutas de CMake.')}
if(![IO.File]::Exists($Iso) -or [IO.FileInfo]::new($Iso).Length -ne 3173777408){
    $issues.Add('Indica con -Iso la imagen propia PAL SCES-533.72 de 3.173.777.408 bytes.')
}
$packages=@{
    'cmake.exe'='Kitware.CMake'
    'ninja.exe'='Ninja-build.Ninja'
    'clang++.exe'='LLVM.LLVM'
    '7z.exe'='7zip.7zip'
    'pwsh.exe'='Microsoft.PowerShell'
}
$bins=@{}
foreach($name in $packages.Keys){
    $path=(Get-Command $name -CommandType Application -ErrorAction Ignore | Select-Object -First 1).Source
    if(!$path -and $name -eq '7z.exe' -and [IO.File]::Exists("$env:ProgramFiles\7-Zip\7z.exe")){
        $path="$env:ProgramFiles\7-Zip\7z.exe"
    }
    if(!$path){
        $issues.Add("Falta $name en PATH. Si no está instalado, ejecuta winget install -e --id $($packages[$name]) y vuelve a abrir PowerShell.")
    }else{$bins[$name]=$path}
}
if($bins['cmake.exe']){
    $version=& $bins['cmake.exe'] --version | Select-Object -First 1
    if($version -notmatch '^cmake version (\d+\.\d+)' -or [version]$Matches[1] -lt [version]'3.24'){
        $issues.Add('Se necesita CMake 3.24 o posterior. Ejecuta winget upgrade -e --id Kitware.CMake.')
    }
}
$vcvars="$env:ProgramFiles\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
$developer=$env:VSCMD_ARG_TGT_ARCH -eq 'x64' -and (Get-Command cl.exe -ErrorAction Ignore)
if(!$developer -and ![IO.File]::Exists($vcvars)){
    $vswhere="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if([IO.File]::Exists($vswhere)){
        $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if($vs){$vcvars=Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'}
    }
    if(![IO.File]::Exists($vcvars)){
        $issues.Add('Falta el entorno C++ x64 con Windows SDK. En Visual Studio Installer activa Desarrollo de escritorio con C++, o ejecuta winget install -e --id Microsoft.VisualStudio.2022.Community --override "--wait --passive --add Microsoft.VisualStudio.Workload.NativeDesktop --includeRecommended"')
    }
}
# play_pal escribe en CMAKE_SOURCE_DIR. Aislar también las fuentes protege el EXE existente.
$files=@('CMakeLists.txt','InspectCore.ps1','Notice.ps1','tools/IndexDispatch.ps1','tools/frame_replay.cpp')
foreach($dir in 'src','tests'){
    $files+=Get-ChildItem -LiteralPath (Join-Path $root $dir) -File -Recurse |
        Where-Object {$_.Extension -in '.cpp','.hpp','.txt' -or $_.Name -eq 'gs_road.hlsl.inc'} |
        ForEach-Object {[IO.Path]::GetRelativePath($root,$_.FullName)}
}
foreach($file in $files+@('src/recompiler/core_catalog.txt','src/play_pal.cpp','src/gs_road.hlsl.inc','tests/probe.cpp')){
    if(![IO.File]::Exists((Join-Path $root $file))){$issues.Add("Falta en las fuentes: $file")}
}
function Assert-PalBuildIdle {
    if(Get-Process coretest,ninja,ctest -ErrorAction Ignore){throw 'Hay un coretest, ninja o ctest activo.'}
}
if($PlanOnly){
    return [pscustomobject]@{
        Iso=$Iso; SHA256='Pendiente de verificar al compilar';Destination=$Destination
        Target='play_pal';Configuration='Release';Jobs=$Jobs;Executable=$exe
        Sources=$files.Count;Tools=$bins;MSVC=if($developer){'Entorno x64 activo'}else{$vcvars}
        Busy=[bool](Get-Process coretest,ninja,ctest -ErrorAction Ignore)
        Issues=$issues.ToArray()
    }
}
if($issues.Count){throw ($issues -join [Environment]::NewLine)}
Assert-PalBuildIdle
Write-Host 'Verificando SHA-256 de la ISO PAL...'
if((Get-FileHash -LiteralPath $Iso -Algorithm SHA256).Hash -ne '3eef5d72ffb9a6f949a6b98949f50ddba2f4cbab89bd8798860d81dd64e9efd1'){
    throw 'La ISO no corresponde a la revisión PAL admitida.'
}
if(Test-Path -LiteralPath $Destination){throw 'El destino ya existe.'}
foreach($file in $files){
    $target=Join-Path $source $file
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
    [IO.File]::Copy((Join-Path $root $file),$target,$false)
}
$oldDisc=$env:TT_DISC
$oldPath=$env:PATH
try{
    $env:TT_DISC=$Iso
    $env:PATH="$(Split-Path -Parent $bins['7z.exe']);$oldPath"
    if(!$developer){
        # Importar las variables de vcvars solo para este proceso y restaurarlas al salir.
        $saved=@{}
        $vars=& cmd.exe /d /c "call `"$vcvars`" >nul && set"
        if($LASTEXITCODE){throw 'No se pudo preparar MSVC x64.'}
        foreach($line in $vars){
            if($line -match '^(PATH|INCLUDE|LIB|LIBPATH|VCINSTALLDIR|VCToolsInstallDir|VSINSTALLDIR|WindowsSdkDir|WindowsSDKVersion|UniversalCRTSdkDir|UCRTVersion|VSCMD_ARG_TGT_ARCH)=(.*)$'){
                $key=$Matches[1]
                $value=$Matches[2]
                $old=[Environment]::GetEnvironmentVariable($key)
                if($old -cne $value){
                    $saved[$key]=$old
                    [Environment]::SetEnvironmentVariable($key,$value)
                }
            }
        }
    }
    if(!(Get-Command cl.exe -ErrorAction Ignore) -or !(Get-Command rc.exe -ErrorAction Ignore)){
        throw 'Faltan MSVC x64 o Windows SDK. En Visual Studio Installer activa Desarrollo de escritorio con C++ y Windows SDK.'
    }
    Assert-PalBuildIdle
    & $bins['cmake.exe'] -S $source -B $build -G Ninja '-DCMAKE_BUILD_TYPE=Release' "-DCMAKE_CXX_COMPILER=$($bins['clang++.exe'])" "-DCMAKE_MAKE_PROGRAM=$($bins['ninja.exe'])" "-DSEVEN=$($bins['7z.exe'])"
    if($LASTEXITCODE){throw "Error de configuración en $build"}
    Assert-PalBuildIdle
    & $bins['cmake.exe'] --build $build --target play_pal --parallel $Jobs
    if($LASTEXITCODE -or ![IO.File]::Exists($exe)){throw "Error de compilación en $build"}
    Write-Host "Arrastra tu ISO a $exe para iniciar el juego. Conserva los archivos generados en local."
    $exe
}finally{
    if(!$developer -and $saved){
        foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
    }
    $env:TT_DISC=$oldDisc
    $env:PATH=$oldPath
}

#requires -Version 5.1
# Entrada de setup para Windows PowerShell x64. No modifica la politica de ejecucion.
param(
    [Parameter(Mandatory)][string]$Iso,
    [Parameter(Mandatory)][string]$Destination,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
$builder=Join-Path $PSScriptRoot 'Build-PalLocal.ps1'
if(![Environment]::Is64BitProcess -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64'){
    throw 'Ejecuta setup desde Windows x64 con PowerShell x64.'
}
if(![IO.File]::Exists($builder)){throw "Falta $builder en las fuentes."}
foreach($path in $Iso,$Destination){
    if($path -notmatch '^(?:[A-Za-z]:[\\/]|\\\\[^\\]+\\[^\\]+)' -or $path.Contains(';')){
        throw 'Usa rutas completas sin punto y coma.'
    }
}
$Iso=[IO.Path]::GetFullPath($Iso)
$Destination=[IO.Path]::GetFullPath($Destination).TrimEnd('\','/')
if(![IO.File]::Exists($Iso) -or [IO.FileInfo]::new($Iso).Length -ne 3173777408){
    throw 'Se necesita la ISO propia PAL SCES-533.72 de 3173777408 bytes.'
}
if(Test-Path -LiteralPath $Destination){throw 'Elige una carpeta de destino que no exista.'}

function Update-PalToolPath([switch]$Refresh){
    $paths=@()
    if($Refresh){
        foreach($scope in 'Machine','User'){
            $paths+=[Environment]::GetEnvironmentVariable('Path',$scope) -split ';'
        }
    }
    foreach($subdir in 'PowerShell\7','CMake\bin','LLVM\bin','7-Zip'){
        $dir=Join-Path $env:ProgramFiles $subdir
        if([IO.Directory]::Exists($dir)){$paths+=$dir}
    }
    $paths+=$env:Path -split ';'
    $env:Path=($paths | Where-Object {$_} | Select-Object -Unique) -join ';'
}
function Find-PalApplication([string]$Name){
    (Get-Command $Name -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
}
function Test-PalCppTools {
    if($env:VSCMD_ARG_TGT_ARCH -eq 'x64' -and (Find-PalApplication 'cl.exe') -and (Find-PalApplication 'rc.exe')){return $true}
    $vcvars="$env:ProgramFiles\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    $vswhere="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if(![IO.File]::Exists($vcvars) -and [IO.File]::Exists($vswhere)){
        $install=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if($install){$vcvars=Join-Path $install 'VC\Auxiliary\Build\vcvars64.bat'}
    }
    if(![IO.File]::Exists($vcvars)){return $false}
    & "$env:SystemRoot\System32\cmd.exe" /d /c "call `"$vcvars`" >nul && where cl.exe >nul && where rc.exe >nul"
    return ($LASTEXITCODE -eq 0)
}
function Get-PalMissingPackages {
    $pwsh=Find-PalApplication 'pwsh.exe'
    if($pwsh){
        & $pwsh -NoProfile -NonInteractive -Command 'if($PSVersionTable.PSVersion.Major -lt 7 -or ![Environment]::Is64BitProcess){exit 1}'
    }
    if(!$pwsh -or $LASTEXITCODE -ne 0){'Microsoft.PowerShell'}
    $cmake=Find-PalApplication 'cmake.exe'
    $version=''
    if($cmake){$version=(& $cmake --version | Select-Object -First 1)}
    if($version -notmatch '^cmake version (\d+\.\d+)' -or [version]$Matches[1] -lt [version]'3.24'){'Kitware.CMake'}
    if(!(Find-PalApplication 'ninja.exe')){'Ninja-build.Ninja'}
    if(!(Find-PalApplication 'clang++.exe')){'LLVM.LLVM'}
    if(!(Find-PalApplication '7z.exe')){'7zip.7zip'}
    if(!(Test-PalCppTools)){'Microsoft.VisualStudio.2022.BuildTools'}
}

$originalPath=$env:Path
try{
    Update-PalToolPath
    $missing=@(Get-PalMissingPackages)
    if($missing.Count){
        Write-Host "Requisitos ausentes o incompatibles: $($missing -join ', ')"
        if($missing -contains 'Microsoft.VisualStudio.2022.BuildTools'){
            Write-Host 'Build Tools 2022 incluye herramientas C++ x64 y Windows SDK (varios GB).'
        }
    }else{Write-Host 'Herramientas de compilacion disponibles.'}
    if($PlanOnly){
        Write-Host "Plan local: $builder -Iso [$Iso] -Destination [$Destination]"
        Write-Host 'Sin instalar ni compilar. El SHA-256 se verifica al compilar.'
        return
    }
    if($missing.Count){
        $winget=Find-PalApplication 'winget.exe'
        if(!$winget){throw 'Instala App Installer de Microsoft para usar winget o instala los requisitos manualmente.'}
        Write-Host 'winget descargara e instalara solo los requisitos indicados. Puede solicitar licencias, permisos de administrador o reinicio.'
        if((Read-Host 'Instalar estos requisitos y continuar con la compilacion local? Escribe SI para aceptar') -ne 'SI'){
            Write-Host 'Instalacion cancelada.'
            exit 1223
        }
        foreach($id in $missing){
            $options=@('install','--exact','--source','winget','--id',$id)
            if($id -eq 'Microsoft.VisualStudio.2022.BuildTools'){
                $options+=@('--override','--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended')
            }
            & $winget @options
            if($LASTEXITCODE -ne 0){
                $code=$LASTEXITCODE
                Write-Warning "Error de winget para $id ($code). Si ya tienes Visual Studio, revisa C++ y Windows SDK en Visual Studio Installer."
                exit $code
            }
        }
        Update-PalToolPath -Refresh
        $remaining=@(Get-PalMissingPackages)
        if($remaining.Count){throw "Reabre la consola y revisa la instalacion de: $($remaining -join ', ')"}
    }
    $pwsh=Find-PalApplication 'pwsh.exe'
    & $pwsh -NoProfile -File $builder -Iso $Iso -Destination $Destination
    exit $LASTEXITCODE
}finally{
    $env:Path=$originalPath
}

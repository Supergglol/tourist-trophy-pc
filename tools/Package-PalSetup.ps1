#requires -Version 7.0
# Package the source bootstrapper, never the translated play_pal binary.
$ErrorActionPreference='Stop'
if(Get-Process coretest,ninja,ctest -ErrorAction Ignore){throw 'Hay pruebas activas'}
$root=Split-Path -Parent $PSScriptRoot
$stage=Join-Path $root "build/setup-$([guid]::NewGuid().ToString('N').Substring(0,8))"
[void][IO.Directory]::CreateDirectory($stage)
$files=@('CMakeLists.txt','InspectCore.ps1','Notice.ps1','LICENSE.md','README.es.md','PORT-PC.md',
    'tools/IndexDispatch.ps1','tools/frame_replay.cpp','tools/Build-PalLocal.ps1','tools/Install-PalPrerequisites.ps1')
$safe="safe.directory="+$root.Replace('\','/')
$files+=git -C $root -c $safe ls-files src tests
if($LASTEXITCODE){throw 'Git index unavailable'}
$zip=Join-Path $stage 'source.zip'
$archive=[IO.Compression.ZipFile]::Open($zip,'Create')
try{
    foreach($name in $files){
        if($name -notmatch '\.(cpp|hpp|txt|ps1|md)$' -and $name -ne 'src/gs_road.hlsl.inc'){throw "Unexpected file: $name"}
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path $root $name),$name)
    }
}finally{$archive.Dispose()}
$out=Join-Path $stage 'Tourist-Trophy-PAL-Setup.exe'
Push-Location -LiteralPath $stage
try {
    & "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /platform:x64 /optimize+ /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /r:System.Windows.Forms.dll "/resource:source.zip,source.zip" "/out:$out" (Join-Path $PSScriptRoot "PalSetup.cs") | Out-Host
} finally { Pop-Location }
if($LASTEXITCODE){throw 'Setup build failed'}
$out

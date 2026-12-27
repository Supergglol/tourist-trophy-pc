param(
    [ValidatePattern('^trace-[0-9]+-[0-9]+$')][string]$Dir,
    [ValidatePattern('^[1-5][0-9a-f]{4}[048c]$')][string]$Root
)
# Invoked by the local stream test from build/. Keep stdout clear.
$ErrorActionPreference='Stop'
$log='local-step.log'
$prefix="$Dir/$Root"
$manifest='../src/recompiler/core_race.txt'
$known="$Dir/known.txt"
try {
    Add-Content -LiteralPath $log -Value "Reached $Root in $Dir"
    if([Convert]::ToUInt32($Root,16) -ge 0x57bf6c){exit 2}
    if(Select-String -Quiet -LiteralPath $manifest -Pattern "^$Root\s*$"){exit 2}
    foreach($part in 'paths','extra','live','menu','race','catalog'){
        if(Select-String -Quiet -LiteralPath "core_$part.inc.gaps" -Pattern "^$Root[.]"){exit 2}
    }
    if(!(Test-Path -LiteralPath $known)){
        foreach($file in 'core_live.inc','core_menu.inc','core_race.inc','core_catalog.inc'){
            [IO.File]::AppendAllLines($known,[string[]]([IO.File]::ReadLines($file).Where({$_.StartsWith('case ')})))
        }
    }
    [IO.File]::WriteAllText("$prefix.txt",$Root)
    & .\extend.exe core-local.bin core.inc "$prefix.txt" "$prefix.inc" core_paths.inc core_extra.inc $known *>> $log
    if($LASTEXITCODE){exit 3}
    $cases=[string[]]([IO.File]::ReadLines("$prefix.inc").Where({$_.StartsWith('case ')}))
    $pcs=[string[]]($cases | ForEach-Object {$_.Split(':')[0].Substring(5)})
    if($pcs -notcontains [string][Convert]::ToUInt32($Root,16)){
        Get-Content -LiteralPath "$prefix.inc.gaps" -TotalCount 3 >> $log
        exit 2
    }
    [IO.File]::WriteAllLines("$prefix.pcs",$pcs)
    $cpp=@"
#include "../../src/runtime/machine.hpp"
#include "$Root.inc"
extern "C" __declspec(dllexport) bool stepPal(Machine& s){return executeMenu(s);}
"@
    [IO.File]::WriteAllText("$prefix.cpp",$cpp)
    # Each trace has its own directory, so no PCH can outlive a rebuild.
    $flags=@('-std=gnu++20','-O0','-DNDEBUG','-D_DLL','-D_MT','-Xclang','--dependent-lib=msvcrt')
    $pch="$Dir/machine.pch"
    $use=@()
    if(!$env:TT_NO_PCH){
        if(!(Test-Path -LiteralPath $pch)){
            & clang++ @flags -x c++-header ../src/runtime/machine.hpp -o $pch *>> $log
            if($LASTEXITCODE){exit 4}
        }
        $use=@('-include-pch',$pch)
    }
    & clang++ -shared @flags @use -fuse-ld=lld "$prefix.cpp" pal_raster.lib -o "$prefix.dll" *>> $log
    if($LASTEXITCODE){exit 4}
    [IO.File]::AppendAllLines($known,$cases)
    Add-Content -LiteralPath $manifest -Value $Root -Encoding ascii
}catch{
    Add-Content -LiteralPath $log -Value $_.Exception.Message
    exit 5
}

param(
    [string]$Build=(Join-Path (Split-Path -Parent $PSScriptRoot) 'build'),
    [ValidateRange(0,200)][int]$Extend=0
)
# Compile before every observation. Append only PCs reached by the live EE
# program, never instruction bytes or file offsets from the user's disc.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
# Keep observed roots in the incremental graph. Updating core_menu also
# invalidates the large stable dispatcher on every discovery.
$manifest=Join-Path $root 'src/recompiler/core_race.txt'
$inspector=Join-Path $root 'InspectCore.ps1'
$gaps=@('paths','extra','live','menu','race','catalog' | ForEach-Object {Join-Path $Build "core_$_.inc.gaps"})
$trace=Join-Path $Build 'trace.log'
$buildLog=Join-Path $Build 'extend.log'
for($round=0; $round -le $Extend; ++$round) {
    if(Get-Process coretest -ErrorAction Ignore){throw 'Ya hay un coretest activo'}
    # Keep Windows PowerShell from terminating on the guest diagnostic stream.
    $ErrorActionPreference='Continue'
    cmake --build $Build --target coretest 2>&1 | Out-File -LiteralPath $buildLog -Encoding utf8
    $status=$LASTEXITCODE
    if($status){
        Get-Content -LiteralPath $buildLog -Tail 10
        exit $status
    }
    [IO.File]::WriteAllText($trace,'')
    try { & $inspector -Build $Build -TraceFile $trace | Out-Null; $status=0 }
    catch { Write-Warning $_; $status=1 }
    $ErrorActionPreference='Stop'
    $out=Get-Content -LiteralPath $trace -Raw
    if($out -match 'fault |transition budget' -or
       $out -notmatch 'untranslated PC ([1-5][0-9a-f]{4}[048c]) from ([a-f0-9]+) '){
        Get-Content -LiteralPath $trace | Where-Object {$_ -match 'fault |constructors |stopped at |CORE video|Native processing failed'} | Select-Object -Last 7
        exit $status
    }
    $pc=$Matches[1]
    Write-Output ("Reached 0x{0} from 0x{1}" -f $pc,$Matches[2])
    if([Convert]::ToUInt32($pc,16) -ge 0x57bf6c){throw 'Outside PAL code'}
    if(Select-String -Quiet -LiteralPath $gaps -Pattern ('^'+$pc+'[.]')){
        Write-Output 'Untranslated instruction or control flow. Inspect .inc.gaps files.'
        exit 2
    }
    if($round -eq $Extend){exit $status}
    if(Select-String -Quiet -LiteralPath $manifest -Pattern ('^'+$pc+'\s*$')){throw 'Repeated PC'}
    Add-Content -LiteralPath $manifest -Value $pc -Encoding Ascii
}

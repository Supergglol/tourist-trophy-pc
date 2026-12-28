#requires -Version 7.0
param([ValidateRange(0,9)][int[]]$Cases=(0..9))
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$dir=Join-Path $root ('build/heap-'+[guid]::NewGuid())
[void][IO.Directory]::CreateDirectory($dir)
Write-Host $dir
$keys='TT_CHECK_HEAP','TT_CARD','TT_PAD_SEQUENCE','TT_LOCAL_STEPS','TT_TRACE_TRANSFERS','TT_CAPTURE_PAL'
$saved=@{}
foreach($key in $keys){$saved[$key]=[Environment]::GetEnvironmentVariable($key)}
$failed=@()
try {
    foreach($key in $keys){[Environment]::SetEnvironmentVariable($key,[NullString]::Value)}
    foreach($case in $Cases){
        if(Get-Process coretest,ninja -ErrorAction Ignore){throw 'Build or test in use'}
        $env:TT_CHECK_HEAP="$case"
        $log=Join-Path $dir "$case.log"
        try {
            & (Join-Path $root 'InspectCore.ps1') -TraceFile $log *>&1 |
                Out-File -LiteralPath (Join-Path $dir "$case.host.log")
            $hit=Select-String -LiteralPath $log -Pattern '^PAL heap [0-9a-f]+ PC [0-9a-f]+ table [0-9a-f]+ OK$'
            if(!$hit -or (Select-String -LiteralPath $log -Pattern '^(fault |Local step |untranslated PC )')){
                throw 'Incomplete trace'
            }
            Write-Host $hit.Line
        }catch{
            $failed+=$case
            Write-Warning "Case $case $_"
        }
    }
}finally{
    foreach($key in $keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
}
if($failed.Count){throw "Failed cases $failed"}

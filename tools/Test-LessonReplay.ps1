#requires -Version 7.0
# Solo estados locales de la misma versión de coretest.
param(
    [Parameter(Mandatory)][ValidateRange(1,9)][int[]]$Lessons,
    [switch]$CompareDispatch
)
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$saved=@{}
$failed=@()
try{
    foreach($key in 'TT_LEGACY_DISPATCH','TT_LESSON_SNAPSHOT','TT_LOCAL_STEPS'){
        $saved[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,[NullString]::Value)
    }
    foreach($n in $Lessons){
        $file=Join-Path $build "novice$n-local.bin"
        if(![IO.File]::Exists($file)){throw "Falta $file"}
        foreach($mode in 'indexed','legacy'){
            if($mode -eq 'legacy' -and !$CompareDispatch){break}
            if(Get-Process coretest,ctest,ninja -ErrorAction Ignore){throw 'Núcleo ocupado'}
            if($mode -eq 'legacy'){$env:TT_LEGACY_DISPATCH='1'}
            else{[Environment]::SetEnvironmentVariable('TT_LEGACY_DISPATCH',[NullString]::Value)}
            $clock=[Diagnostics.Stopwatch]::StartNew()
            $output=@(& (Join-Path $build 'coretest.exe') --lesson-replay $file 2>&1 | ForEach-Object {"$_"})
            $code=$LASTEXITCODE
            $elapsed=$clock.ElapsedMilliseconds
            $status=@($output -match '^Lesson ')
            if($mode -eq 'indexed'){$baseline=$status -join '|'}
            elseif(($status -join '|') -ne $baseline){throw "Divergencia de despacho en N$n"}
            $ok=($code -eq 0 -and ($status -match '^Lesson records copied in '))
            if(!$ok){$failed+=$n}
            [pscustomobject]@{Lesson=$n;Mode=$mode;Milliseconds=$elapsed;RecordsCopied=[bool]$ok;Details=$output -join ' | '}
        }
    }
}finally{
    foreach($key in $saved.Keys){
        [Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))
    }
}
if($failed.Count){throw "Carga pendiente en Novato $(($failed|Sort-Object -Unique) -join ', ')"}

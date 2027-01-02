#requires -Version 7.0
<#
Verifica las cinco condiciones de licencia en memoria sin recorrer menús.
Usa coretest ya compilado. -Full compara también el despacho anterior,
los predicados originales y las evidencias históricas de N10 y guardado.
#>
param([switch]$Full)
$ErrorActionPreference='Stop'
$clock=[Diagnostics.Stopwatch]::StartNew()
$build=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../build'))
$exe=Join-Path $build coretest.exe
if(Get-Process coretest,ctest,ninja -ErrorAction Ignore){throw 'Núcleo ocupado'}
$binary=Get-Item -LiteralPath $exe
foreach($source in 'tests/probe.cpp','tests/flow.hpp','src/runtime/pal_card.hpp'){
    if((Get-Item -LiteralPath "$PSScriptRoot/../$source").LastWriteTimeUtc -gt $binary.LastWriteTimeUtc){
        throw "Recompilar con ./dev.ps1 core-only antes de probar $source"
    }
}
$saved=@{}
$baseline=$null
$runs=@()
$history=$null
try{
    foreach($key in 'TT_LEGACY_DISPATCH','TT_LESSON_SNAPSHOT','TT_LOCAL_STEPS','TT_DEBUG_EXAM','TT_TRACE_TRANSFERS','TT_CARD'){
        $saved[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,[NullString]::Value)
    }
    foreach($n in 5,6){
        $snapshot=Join-Path $build "novice$n-local.bin"
        if(!(Test-Path -LiteralPath $snapshot -PathType Leaf)){throw "Falta $snapshot"}
        foreach($dispatch in 'indexed','legacy'){
            if($dispatch -eq 'legacy' -and !$Full){break}
            if($dispatch -eq 'legacy'){$env:TT_LEGACY_DISPATCH='1'}
            else{[Environment]::SetEnvironmentVariable('TT_LEGACY_DISPATCH',[NullString]::Value)}
            $timer=[Diagnostics.Stopwatch]::StartNew()
            $out=@(& $exe --exam-replay $snapshot 2>&1 | ForEach-Object {"$_"})
            $elapsed=$timer.ElapsedMilliseconds
            if($LASTEXITCODE -or $out[-1] -notmatch '^Exam combinations 18432 in (\d+) ms$'){
                throw "Error de licencia en N$n ($dispatch) $($out -join ' | ')"
            }
            $internal=[int]$Matches[1]
            $slots=@($out -match '^Class [1-4] slots ')
            if($slots.Count -ne 4){throw 'Faltan clases'}
            foreach($i in 0..3){
                $first=329+10*$i
                $expected="Class $($i+1) slots "+($first..($first+9) -join ' ')
                if($slots[$i] -ne $expected){throw "Mapa de licencia distinto en $($slots[$i])"}
            }
            if(!$baseline){$baseline=$slots -join '|'}
            if(($slots -join '|') -ne $baseline){throw 'Diferencia entre estados o despachos'}
            $runs+=[pscustomobject]@{Snapshot=$n;Dispatch=$dispatch;Cases=18432;CoreMs=$internal;WallMs=$elapsed}
        }
    }
    if($Full){
        $leaf=@(& python3.12 -B "$PSScriptRoot/TestPalLicenseGates.py")
        if($LASTEXITCODE){throw 'Divergencia en los predicados'}
        $control='menu-es-7ee30095-d60f-4330-ac2f-5c8301029425'
        $debug='debug-exam-es-f2b3391a-ee16-4301-a276-75a93eb9668b'
        $denied=& "$PSScriptRoot/Test-PalDebugExam.ps1" -Control -ReviewRun $control
        $allowed=& "$PSScriptRoot/Test-PalDebugExam.ps1" -ReviewRun $debug
        $before=(Get-FileHash -LiteralPath "$build/$control-2310.bmp").Hash
        if($before -ne (Get-FileHash -LiteralPath "$build/$debug-2310.bmp").Hash -or $denied.N10 -or
            !$allowed.N10 -or $allowed.Checks -ne 9){throw 'Comparación histórica de N10 inconsistente'}
        $chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -Lesson 6 -PreviousCard "$build/menu-es-e9f1f2c5-d2cb-4bfd-adc6-73ac7def7e56-card/PAL-slot1.ttmc" -SaveRun 'menu-es-2463eda7-e6c4-48e3-adc9-000f38bdfab4' -ReloadRun 'desktop-reload-53f53b8c-89b0-44f9-93d3-c86e4a554c32'
        $history=[ordered]@{N10Control=$denied;N10Debug=$allowed;SameBefore=$true;N6Reloaded=$chain.Reloaded}
    }
}finally{
    foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
}
$report=[ordered]@{
    CoreSHA256=(Get-FileHash -LiteralPath $exe).Hash
    UniqueCases=18432
    Runs=$runs
    Slots=$baseline.Split('|')
    Predicates=if($Full){$leaf -join ' '}
    Historical=$history
    ElapsedMs=$clock.ElapsedMilliseconds
}
$file=if($Full){'exam-full.json'}else{'exam-fast.json'}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath "$build/$file"
$runs
Write-Host "18432 casos distintos, $($runs.Count) ejecuciones. Total $($report.ElapsedMs) ms. Informe en build/$file"

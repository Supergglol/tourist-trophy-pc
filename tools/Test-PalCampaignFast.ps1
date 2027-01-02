#requires -Version 7.0
<#
Pruebas de campaña en memoria, con tarjeta temporal sin interfaz. -Full compara
ambos despachos y añade los ensayos de licencias y las trazas de la 69.
No clasificar estos resultados como carreras ganadas.
#>
param([switch]$Full)
$ErrorActionPreference='Stop'
$clock=[Diagnostics.Stopwatch]::StartNew()
$build=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../build'))
$exe=Get-Item -LiteralPath "$build/coretest.exe"
foreach($source in 'tests/probe.cpp','tests/pal_campaign_tests.inc','tests/flow.hpp','src/runtime/pal_card.hpp'){
    if((Get-Item -LiteralPath "$PSScriptRoot/../$source").LastWriteTimeUtc -gt $exe.LastWriteTimeUtc){
        throw "Recompilar con ./dev.ps1 core-only antes de probar $source"
    }
}
$file=if($Full){'campaign-full.json'}else{'campaign-fast.json'}
$report=[ordered]@{
    UTC=[datetime]::UtcNow.ToString('o')
    CoreSHA256=(Get-FileHash -LiteralPath $exe.FullName).Hash
    Passed=$false
    Scope='Rutinas PAL con datos de prueba en memoria. Tarjeta temporal para el perfil. Sin conducción ni confirmación de premios por victoria.'
    Runs=@()
}
$saved=@{}
try{
    foreach($key in 'TT_LEGACY_DISPATCH','TT_LESSON_SNAPSHOT','TT_LOCAL_STEPS','TT_DEBUG_EXAM','TT_TRACE_TRANSFERS','TT_CARD_PROFILE','TT_CARD','TT_TEST_CARD_DIR','TT_CAMPAIGN_CARD'){
        $saved[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,[NullString]::Value)
    }
    $baseline=$null
    foreach($n in 5,6){
        $snapshot=Get-Item -LiteralPath "$build/novice$n-local.bin"
        $hash=(Get-FileHash -LiteralPath $snapshot.FullName).Hash
        foreach($dispatch in 'indexed','legacy'){
            if($dispatch -eq 'legacy' -and !$Full){break}
            if(Get-Process coretest,ctest,ninja -ErrorAction Ignore){throw 'Núcleo ocupado'}
            if($dispatch -eq 'legacy'){$env:TT_LEGACY_DISPATCH='1'}
            else{[Environment]::SetEnvironmentVariable('TT_LEGACY_DISPATCH',[NullString]::Value)}
            $env:TT_CAMPAIGN_CARD='1'
            $sandbox=Join-Path $build ("campaign-"+[guid]::NewGuid().ToString('N'))
            $env:TT_TEST_CARD_DIR=$sandbox
            $timer=[Diagnostics.Stopwatch]::StartNew()
            $out=@(& $exe.FullName --campaign-replay $snapshot.FullName 2>&1 | ForEach-Object {"$_"})
            foreach($key in 'TT_CARD','TT_CAMPAIGN_CARD','TT_TEST_CARD_DIR'){
                [Environment]::SetEnvironmentVariable($key,[NullString]::Value)
            }
            $elapsed=$timer.ElapsedMilliseconds
            if($LASTEXITCODE -or $out[-1] -notmatch '^Campaign calls (\d+) in (\d+) ms$'){
                throw "Fallo en N$n ($dispatch) $($out -join ' | ')"
            }
            $calls=[int]$Matches[1]
            $internal=[int]$Matches[2]
            $checks=$out[0..($out.Count-2)]
            foreach($expected in 'Events 406 challenge labels 118','Present bits 928 duplicate writes 928',
                'Result transitions 768 scores 257','License progressions 4 records 40','Championship permutations 720',
                'Championship ties 243','Series 11 stages 43','Challenge branch 472 paths','Garage models 135 label matches 107',
                'Card payload 147216 remount exact','Profile bytes 147216 roundtrip exact'){
                if($expected -notin $checks){throw "Falta la comprobación $expected"}
            }
            # Delete only the generated test card on success. Keep failures for inspection.
            $card=Join-Path $sandbox 'PAL-slot1.ttmc'
            foreach($suffix in '','.bak'){[IO.File]::Delete($card+$suffix)}
            [IO.Directory]::Delete($sandbox,$false)
            $signature=($checks -join '|')+"|$calls"
            if(!$baseline){$baseline=$signature;$report.Checks=$checks}
            if($baseline -ne $signature){throw "Divergencia en N$n ($dispatch)"}
            $report.Runs+=[ordered]@{Snapshot=$n;SHA256=$hash;Dispatch=$dispatch;Calls=$calls;CoreMs=$internal;WallMs=$elapsed}
        }
        if((Get-FileHash -LiteralPath $snapshot.FullName).Hash -ne $hash){throw 'Captura modificada'}
    }
    if($Full){
        & "$PSScriptRoot/Test-PalExamFast.ps1" -Full | Out-Null
        $report.Licenses=Get-Content -LiteralPath "$build/exam-full.json" -Raw | ConvertFrom-Json
        if($report.Licenses.CoreSHA256 -ne $report.CoreSHA256){throw 'El núcleo ha cambiado'}
    }
    $report.Passed=$true
}catch{
    $report.Failure=$_.Exception.Message
    throw
}finally{
    foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
    $report.ElapsedMs=$clock.ElapsedMilliseconds
    $report | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath "$build/$file"
}
Write-Host "Campaña en memoria, $($report.Runs.Count) ejecuciones en $($report.ElapsedMs) ms. Informe en build/$file"

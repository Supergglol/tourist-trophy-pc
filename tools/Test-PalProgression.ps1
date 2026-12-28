#requires -Version 7.0
<#
.SYNOPSIS
Valida las pruebas históricas de progresión ES y opcionalmente las copias
de lección con el coretest actual. Nunca modifica tarjetas ni lanza el juego.
#>
param([switch]$ReplayLessons,
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Novice6Run='menu-es-e2c8ec00-1fda-4c01-b677-c5138bf33d7f')
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$report=Join-Path $build 'progression-es.json'
$run='menu-es-bb41a446-a44d-4433-932a-e7739b50efd0'
$summary=[ordered]@{
    UTC=[DateTime]::UtcNow.ToString('o')
    EstadoAuditoria='Incompleta'
    MedallasHistoricas=@()
    AccesosHistoricos=@()
    ReproduccionActual=@()
    Fallos=@()
}
function Invoke-PalEvidence([string]$name,[scriptblock]$action){
    try { & $action }
    catch { $summary.Fallos+=("$name - "+$_.Exception.Message) }
}
Invoke-PalEvidence 'Índice' {
    & "$PSScriptRoot/Invoke-PalMedalBatch.ps1" | Out-Null
    $summary.RutasHistoricas=@(Import-Csv -LiteralPath (Join-Path $build 'career-es-evidence.csv'))
    $summary.ModosES=@(& "$PSScriptRoot/Measure-PalModesES.ps1")
}
Invoke-PalEvidence 'Premios y recarga' {
    $summary.MedallasHistoricas=@(& "$PSScriptRoot/Test-PalMedals.ps1")
    if($summary.MedallasHistoricas.Count -ne 2){throw 'Se esperaban dos medallas de referencia.'}
    $previous=Join-Path $build 'desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc'
    foreach($row in Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'novice-medals.csv')){
        $n=[int]$row.Lesson
        if($n -ne $summary.MedallasHistoricas.Count+1){throw "Secuencia de medallas incorrecta en N$n"}
        $chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -Lesson $n -PreviousCard $previous -SaveRun $row.Save -ReloadRun $row.Reload -ReloadField $row.ReloadField
        $result=Join-Path $build "$($row.Save)-step-$($row.ResultField).bmp"
        if(![IO.File]::Exists($result)){
            $result=Join-Path $build "$($row.Save)-$($row.ResultField).bmp"
        }
        $reload=Join-Path $build "$($row.Reload)-$($row.ReloadField).bmp"
        if($chain.SHA256 -ne $row.CardHash -or $chain.SaveField -le [int]$row.ResultField -or
            (Get-FileHash -LiteralPath $result).Hash -ne $row.ResultHash -or
            (Get-FileHash -LiteralPath $reload).Hash -ne $row.ReloadHash){throw "Referencia de N$n alterada"}
        $summary.MedallasHistoricas+=[pscustomobject]@{Leccion="N$n";Medalla=$row.Medal;TiempoMs=[int]$row.TimeMs;CampoGuardado=$chain.SaveField;CapturaRecarga=$reload}
        $previous=$chain.SavedCard
    }
}
Invoke-PalEvidence 'Persistencia N2 y señales de resultado' {
    $summary.CadenaN2=& "$PSScriptRoot/Test-PalSaveChain.ps1" -Lesson 2 -PreviousCard (Join-Path $build 'desktop-N1Save-303d27f2-08b0-463f-a7d9-1b334e03844e/PAL-Logs/PAL-slot1.ttmc') -SaveRun desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572 -ReloadRun menu-es-e2c8ec00-1fda-4c01-b677-c5138bf33d7f
    $summary.Indicadores=@(Import-Csv -LiteralPath (Join-Path $build 'novice-results.csv'))
    if(!($summary.Indicadores|Where-Object {$_.Run -eq 'desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572' -and $_.Cue -eq 'silver' -and $_.Write -eq 'True'})){throw 'Falta la señal de plata guardada de N2'}
}
foreach($attempt in @(@(8,2900,3640),@(9,3640,4730))){
    Invoke-PalEvidence "N$($attempt[0])" {
        $summary.AccesosHistoricos+=& "$PSScriptRoot/Test-PalUnlocks.ps1" -Run $run -Lesson $attempt[0] -From $attempt[1] -To $attempt[2] -Expect AccesoPista
    }
}
Invoke-PalEvidence 'Examen con dos platas' {
    $summary.AccesosHistoricos+=& "$PSScriptRoot/Test-PalUnlocks.ps1" -Expect Denegado
}
if($ReplayLessons){
    Invoke-PalEvidence 'Copia de lecciones' {
        $summary.CoreSHA256=(Get-FileHash -LiteralPath (Join-Path $build 'coretest.exe')).Hash
        & "$PSScriptRoot/Test-LessonReplay.ps1" -Lessons 5,6 -CompareDispatch |
            ForEach-Object {$summary.ReproduccionActual+=$_}
        if($summary.ReproduccionActual.Count -ne 4){throw 'Faltan resultados de los dos despachos.'}
    }
}
if($Novice6Run){
    Invoke-PalEvidence 'Novato 6 desde tarjeta ES' {
        $prefix=Join-Path $build $Novice6Run
        $check=& "$PSScriptRoot/Test-PalNovice.ps1" -Lessons 6 -AuditRun $Novice6Run
        if(!$check.RunAndCaptureOK){throw 'Falta cierre o captura de N6'}
        $events=@(& rg --no-filename -e '^(Card op 5 .* result 153344|CORE lookup |CORE capture limit )' -- "$prefix.log")
        $read=$events -match '^Card op 5 '
        if(!$read){throw 'Falta lectura de tarjeta'}
        $pos=[array]::IndexOf($events,$read[0])
        foreach($expected in 'CORE lookup ttmode/ES/LicenseDetailRoot.gpb','CORE lookup uk/license/uklt10006','CORE lookup quick-license/ES/LicenseRoot.gpb','CORE capture limit 2451'){
            $pos=[array]::IndexOf($events,$expected,($pos+1))
            if($pos -lt 0){throw "Evento ausente o desordenado $expected"}
        }
        foreach($asset in 'tt_motegi.ad','open/ttya0012.pat'){
            if("CORE lookup $asset" -notin $events){throw "No se encontró $asset"}
        }
        $summary.SesionN6=[ordered]@{Traza=$Novice6Run;CampoFinal=2451;Resultado='Carga comprobada'
            Capturas=@(2190,2375,2450|ForEach-Object {
                (Get-FileHash -LiteralPath "$prefix-$_.bmp").Hash
            })}
        # Solo identificar el resultado de fotogramas ya revisados visualmente.
        if($summary.SesionN6.Capturas[0] -eq '23C408F944706B9D62DD8C304BF7254AFA40D05304697A8C0513F3356434C270' -and
           $summary.SesionN6.Capturas[1] -eq '4BA964775D8F84DEA2B5075DD4CCDAD092699842BD981A9E32D7F645766D7DDB'){
            $summary.SesionN6.Resultado='Pista y fracaso de referencia, sin medalla'
        }
    }
}
if(!$summary.Fallos.Count){
    $summary.EstadoAuditoria='Referencias comprobadas'
    $confirmed=@($summary.MedallasHistoricas.Leccion | Sort-Object -Unique)
    $remaining=@(1..10 | ForEach-Object {"N$_"} | Where-Object {$_ -notin $confirmed})
    $summary.Novato=[ordered]@{
        Acreditadas="$($confirmed.Count)/10"
        Pendientes=$remaining
        ExamenAprobado=('N10' -in $confirmed)
    }
    Write-Host "Novato $($confirmed.Count)/10 acreditadas. Faltan $($remaining.Count) pruebas ($($remaining -join ', '))."
}
$summary|ConvertTo-Json -Depth 7|Set-Content -LiteralPath $report -Encoding utf8
$summary.MedallasHistoricas|Select-Object Leccion,Medalla,TiempoMs,CampoGuardado
$summary.AccesosHistoricos|Format-Table Novato,Resultado,Desde,Hasta
$summary.ReproduccionActual|Format-Table Lesson,Mode,RecordsCopied
Write-Host 'Informe local en build/progression-es.json. No acredita la finalización del juego.'
if($summary.Fallos.Count){throw ($summary.Fallos -join ' | ')}

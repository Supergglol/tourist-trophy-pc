#requires -Version 7.0
<#
.SYNOPSIS
Regresión local sin arrancar desde ISO. Separa ejecución actual, cobertura
histórica y progresión. No concede medallas ni altera tarjetas.
#>
param([switch]$Offline)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../build'
$issues=@()
if(!$Offline -and (Get-Process coretest,ninja -ErrorAction Ignore)){throw 'Sesión activa. Usar -Offline'}
$gaps=foreach($name in 'catalog','extra','live','menu','paths','race'){
    $file=Get-Item -LiteralPath (Join-Path $dir "core_$name.inc.gaps")
    if($file.Length){$issues+=$file.Name}
    [pscustomobject]@{File=$file.Name;Bytes=$file.Length}
}
$osd=& "$PSScriptRoot/Test-PalRelocation.ps1"
& "$PSScriptRoot/Test-PalProgression.ps1" -ReplayLessons:(!$Offline) | Out-Null
$p=Get-Content -LiteralPath (Join-Path $dir 'progression-es.json') -Raw|ConvertFrom-Json
$pairs=@(& "$PSScriptRoot/Measure-ArcadeCoverage.ps1")
$continuous=@(& "$PSScriptRoot/Test-PalContinuous.ps1" -NoReport -Through 4 -Runs 'menu-es-a0a803ac-1eee-4b22-a963-65537d0591b3','menu-es-4634fc1c-125f-49fa-86b5-8c0dc7856cef','menu-es-1cf87208-e4ef-4657-90a1-5f6ec8371f4a' -ReloadRun 'menu-es-032dcf7a-916c-49bb-989d-0b1fa54a1315')
if($continuous.Count -ne 3 -or ($continuous|Where-Object {!$_.Reloaded -or !$_.CardMatches})){
    $issues+='Faltan referencias de la cadena N2 a N4'
}
$modes=@($p.ModosES|Where-Object SesionesLimpiasUnModo -gt 0)
$missing=@($p.RutasHistoricas|Where-Object {[int]$_.CierreLimpio -eq 0}|ForEach-Object {"N$($_.Novato)"})
if($pairs.Count -lt 45){$issues+='Revisar referencias Arcade'}
if($modes.Count -lt 6){$issues+='Revisar referencias de modos'}
$report=[ordered]@{
    UTC=$p.UTC;Offline=[bool]$Offline;Gaps=$gaps;OSD=$osd
    Actual=$p.ReproduccionActual;CoreSHA256=$p.CoreSHA256
    ModosHistoricos=$modes;ParesHistoricos=$pairs;Novato=$p.Novato;CadenaHistorica=$continuous
    SinCierreHistorico=$missing;Incidencias=$issues
}
$report|ConvertTo-Json -Depth 7|Set-Content -LiteralPath (Join-Path $dir 'pal-fast.json')
[pscustomobject]@{CopiasActuales=$p.ReproduccionActual.Count;ModosHistoricos=$modes.Count;ParesArcade=$pairs.Count
    Circuitos=($pairs.Circuito|Sort-Object -Unique).Count;Motos=($pairs.Moto|Sort-Object -Unique).Count
    SinCierre=$missing -join ',';Novato=$p.Novato.Acreditadas;RecargasHistoricas=$continuous.Count}
if($issues.Count){throw ($issues -join ', ')}

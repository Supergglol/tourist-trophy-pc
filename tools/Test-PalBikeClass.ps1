#requires -Version 7.0
# Arcade ES, sin tarjeta. Selección de cilindrada en pal-1569.bmp.
# Cada foto documenta una posición solicitada. Revisar nombres y duplicados.
param(
    [ValidateRange(0,12)][int]$ClassSteps=1,
    [ValidateRange(1,54)][int]$Count=2,
    [switch]$Race,
    [switch]$Step,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
$taps=@('1200=4096','1300=4096','1430=4096')
$shots=@(1519)
for($i=0;$i -lt $ClassSteps;$i++){
    $taps+="$((1520+45*$i))=8"
    $shots+=1564+45*$i
}
$confirm=1570+45*$ClassSteps
$taps+="$confirm=4096"
for($i=0;$i -lt $Count;$i++){
    if($i){$taps+="$($confirm+90+75*($i-1))=8"}
    $shots+=$confirm+89+75*$i
}
$end=$shots[-1]+1
if($Race){
    # Confirmar la última moto mostrada con el mismo guion de Arcade.
    $delay=45*$ClassSteps+75*($Count-1)
    foreach($field in 1660,1760,1840,1930,2120){$taps+="$($field+$delay)=4096"}
    $taps+="$($delay+2150)=4096:440"
    foreach($field in 2350,2495,2589){$shots+=$field+$delay}
    $end=$delay+2590
}
$plan=@{Languages='es';Taps=$taps -join ',';Shots=$shots;StaticOnly=$true;Limit=$end}
if($Step){$plan.PauseField=$end;$plan.Limit=10000}
if($PlanOnly){return [pscustomobject]$plan}
$prefix=''
& (Join-Path $PSScriptRoot 'Test-PalMenus.ps1') @plan -RunPrefix ([ref]$prefix)
if($Race -and !$Step){
    $report=& "$PSScriptRoot/Read-Route.ps1" "$prefix.log"
    if(!$report.Course -or !$report.SelectedLoaded -or $report.Fault -or
       $report.RecompiledOnDemand -or $report.Limit -ne [string]$end){
        throw "Carrera sin verificar en $prefix.log"
    }
    $report | Export-Csv -LiteralPath "$prefix-route.csv" -NoTypeInformation
}
foreach($shot in $shots){
    [pscustomobject]@{Field=$shot;Menu=if($shot -lt $confirm){'Clase'}elseif($Race -and $shot -ge ($delay+2350)){'Arcade'}else{'Moto'};Capture="$prefix-$shot.bmp"}
}

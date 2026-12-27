#requires -Version 7.0
# Arcade ES sin tarjeta. Comparar las capturas para detectar el final o la vuelta al inicio.
param(
    [Alias('ClassSteps')][ValidateRange(1,12)][int]$Steps=8,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
# Reutilizar la navegación de Arcade y cortar justo antes de aceptar la cilindrada.
$route=& "$PSScriptRoot/Test-PalBikeClass.ps1" -ClassSteps $Steps -Count 1 -PlanOnly
$shots=$route.Shots[0..$Steps]
$end=$shots[-1]+1
$taps=@($route.Taps -split ',' | Where-Object {[int]($_.Split('=')[0]) -lt $end})
if($taps.Count -ne 3+$Steps -or ($taps[3..($Steps+2)] -notmatch '^\d+=8$')){
    throw 'La ruta de cilindradas ha cambiado. Revisar los desplazamientos.'
}
$plan=@{Languages='es';Taps=$taps -join ',';Shots=$shots;StaticOnly=$true;Limit=$end}
if($PlanOnly){return [pscustomobject]$plan}
$prefix=''
& "$PSScriptRoot/Test-PalMenus.ps1" @plan -RunPrefix ([ref]$prefix)
for($i=0;$i -le $Steps;$i++){
    [pscustomobject]@{ClassSteps=$i;Field=$shots[$i];Capture="$prefix-$($shots[$i]).bmp"}
}

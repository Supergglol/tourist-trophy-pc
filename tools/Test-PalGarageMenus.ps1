#requires -Version 7.0
param(
    [string]$SavedCard=(Join-Path $PSScriptRoot '../build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc'),
    [ValidateRange(1,9)][int]$Icons=9,
    [switch]$Estado,
    [switch]$Pilotaje,
    [ValidateRange(1,6)][int]$Pages=1,
    [switch]$Step,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
if(!(Test-Path -LiteralPath $SavedCard -PathType Leaf)){throw 'Falta SavedCard'}
# GarageN2, career-1510.bmp muestra nueve iconos y Tus motos seleccionado.
# build/garage-check.png, tercera captura (1630) Forma de pilotaje y sexta (1810) Estado.
if($Pilotaje -and $Estado){throw 'Pilotaje y Estado son rutas independientes'}
if(!$Estado -and $Pages -gt 1){throw 'Pages requiere -Estado'}
if($Pilotaje){
    if($PSBoundParameters.ContainsKey('Icons') -and $Icons -ne 3){throw 'Pilotaje requiere el tercer icono'}
    $Icons=3
}
if($Estado){
    if($PSBoundParameters.ContainsKey('Icons') -and $Icons -ne 6){throw 'Estado requiere el sexto icono'}
    $Icons=6
}
$taps=@('680=2','740=4096')
$shots=@(900,1510)
for($i=1;$i -lt $Icons;$i++){
    $taps+="$($shots[-1]+10)=8"
    $shots+=$shots[-1]+60
}
if($Estado -or $Pilotaje){
    $selected=$shots[-1]
    $taps+="$($selected+10)=4096"
    $shots+=($selected+140),($selected+240)
    for($page=2;$page -le $Pages;$page++){
        $taps+="$($shots[-1]+10)=8"
        $shots+=$shots[-1]+120
    }
}
$end=$shots[-1]+1
$plan=@{
    Languages='es'; ResumeCard=$true; CardCopy=$SavedCard; StaticOnly=$true
    Taps=$taps -join ','; Shots=$shots; Limit=$end
}
if($Step){$plan.Limit=10000; $plan.PauseField=$end}
if($PlanOnly){return [pscustomobject]$plan}
$prefix=$null
& "$PSScriptRoot/Test-PalMenus.ps1" @plan -RunPrefix ([ref]$prefix)
if(!(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern '^CORE lookup ttmode/ES/HomeRoot\.gpb$')){
    throw "Falta HomeRoot ES en $prefix.log"
}
foreach($shot in $shots[1..($shots.Count-1)]){"$prefix-$shot.bmp"}

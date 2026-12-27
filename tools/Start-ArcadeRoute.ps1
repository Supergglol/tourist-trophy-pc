#requires -Version 7.0
param([int]$Choice=0,[switch]$ListOnly)
$ErrorActionPreference='Stop'
$routes=@(& (Join-Path $PSScriptRoot 'Measure-ArcadeCoverage.ps1') |
    Where-Object { $_.EntradaGiro -and $_.Traza -match '^route-\d+-\d+-' } |
    Sort-Object Circuito,Moto)
if(!$routes.Count){throw 'Sin rutas con captura y entrada de giro'}
for($i=0;$i -lt $routes.Count;$i++){
    $r=$routes[$i]
    Write-Host ("{0,3}  {1,-24} {2}" -f ($i+1),$r.Circuito,$r.Moto)
}
if(!$Choice -and $ListOnly){return}
if(!$Choice){$Choice=[int](Read-Host 'Elige una ruta experimental (0 para salir)')}
if(!$Choice){return}
if($Choice -lt 1 -or $Choice -gt $routes.Count){throw 'Ruta fuera de la lista'}
$parts=$routes[$Choice-1].Traza.Split('-')
$env:TT_ROUTE_COURSE=$parts[1]
$env:TT_ROUTE_BIKE=$parts[2]
Write-Host "Pasos de circuito y moto $env:TT_ROUTE_COURSE / $env:TT_ROUTE_BIKE"
if(!$ListOnly){
    & (Join-Path $PSScriptRoot '../PROBAR-AVANCE.cmd') --ruta
    exit $LASTEXITCODE
}

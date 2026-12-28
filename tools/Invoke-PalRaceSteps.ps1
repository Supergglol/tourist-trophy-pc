#requires -Version 7.0
<#
.SYNOPSIS
Continúa una sesión ES pausada con Step-Pal. Sin -Execute solo prepara los controles.
.DESCRIPTION
El CSV acepta Route,Field,Next,Taps y opcionalmente SHA256 de la captura de
origen. Field y Next son campos absolutos. Para una fila sin pulsaciones
usar 0=0. Se comprueba el lote entero antes de enviar la primera orden.
Con -Reference se leen los .go de una sesión anterior hasta su stop o
hasta -Until y se exige igualdad de cada captura de origen al reproducir.
El script deja el juego pausado al final o al detectar una divergencia.
Route identifica el plan, no acredita el modo, la vuelta ni el premio.
Usar el mismo StepLimit que al iniciar la sesión.
.EXAMPLE
./tools/Invoke-PalRaceSteps.ps1 -Route TT -Field 1850 -Reference menu-es-e8e5271c-390d-4c7f-8b6b-668cad30ca04 -Until 3600
.EXAMPLE
./tools/Invoke-PalRaceSteps.ps1 -Route Challenge -Field 2900 -Plan ./build/curvas.csv -StepLimit 30000 -Run $run -Execute
#>
[CmdletBinding(DefaultParameterSetName='Csv')]
param(
    [Parameter(Mandatory)][ValidateSet('Cup','Challenge','Libre','TT','Arcade')][string]$Route,
    [Parameter(Mandatory)][ValidateRange(550,99999)][int]$Field,
    [Parameter(Mandatory,ParameterSetName='Csv')][string]$Plan,
    [Parameter(Mandatory,ParameterSetName='Replay')][ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Reference,
    [Parameter(ParameterSetName='Replay')][ValidateRange(551,99999)][int]$Until,
    [ValidateRange(551,100000)][int]$StepLimit=10000,
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Run,
    [ValidateRange(1,3600)][int]$TimeoutSeconds=600,
    [switch]$Execute
)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../build'
if($Execute -and (!$Run -or $Run -eq $Reference)){throw 'Hace falta una sesión de destino distinta'}
$at=$Field
$rows=@(if($Reference){
    while(!$Until -or $at -lt $Until){
        $origin=Join-Path $dir "$Reference-step-$at"
        $command=[IO.File]::ReadAllText("$origin.go").Trim()
        if($command -eq "$at stop"){break}
        if($command -notmatch '^([0-9]+) ([0-9=,:-]+)$' -or [int]$Matches[1] -le $at){throw "Paso inválido en $at"}
        $next=[int]$Matches[1]
        [pscustomobject]@{Route=$Route;Field=$at;Next=$next;Taps=$Matches[2];SHA256=(Get-FileHash -LiteralPath "$origin.bmp").Hash}
        $at=$next
    }
    if($Until -and $at -ne $Until){throw "La referencia no tiene pausa en $Until"}
}else{
    Import-Csv -LiteralPath $Plan | Where-Object {$_.Route -eq $Route -and [int]$_.Field -ge $Field}
})
if(!$rows.Count){throw "Sin pasos para $Route desde $Field"}
$at=$Field
foreach($row in $rows){
    $next=[int]$row.Next
    if([int]$row.Field -ne $at -or $next -le $at -or $next -ge $StepLimit){throw "Pausa discontinua o fuera de límite en $at"}
    if($row.SHA256 -and $row.SHA256 -notmatch '^[0-9a-f]{64}$'){throw "Hash inválido en $at"}
    if($row.Taps -ne '0=0'){
        foreach($tap in $row.Taps.Split(',')){
            if($tap -notmatch '^([0-9]+)=([0-9]+)(?::([0-9]+)(?::(-?[0-9]+))?)?$'){throw "Entrada inválida $tap"}
            $start=[int]$Matches[1]
            $length=if($Matches[3]){[int]$Matches[3]}else{4}
            $axis=[int]$Matches[4]
            if($start -lt $at -or $length -lt 1 -or $start+$length -gt $next -or
                [int]$Matches[2] -gt 65535 -or $axis -lt -32768 -or $axis -gt 32767){throw "Entrada fuera de rango $tap"}
        }
    }
    $at=$next
}
if(!$Execute){$rows;return}
$base=Join-Path $dir $Run
function Wait-PalRacePause([int]$number){
    $prefix="$base-step-$number"
    $clock=[Diagnostics.Stopwatch]::StartNew()
    while(![IO.File]::Exists("$prefix.ready")){
        if([IO.File]::Exists("$base.log") -or $clock.Elapsed.TotalSeconds -ge $TimeoutSeconds -or
           !(Get-Process coretest -ErrorAction Ignore)){throw "No se alcanzó la pausa $number"}
        Start-Sleep -Milliseconds 250
    }
    if([IO.File]::Exists("$prefix.go") -or [IO.File]::Exists("$base.log") -or
        [IO.File]::GetLastWriteTimeUtc("$prefix.ready") -lt [datetime]::UtcNow.AddMinutes(-10)){
        throw "Pausa usada o caducada en $number"
    }
    if(!(& "$PSScriptRoot/Test-FieldVisible.ps1" -Path "$prefix.bmp")){throw "Revisar captura oscura $prefix.bmp"}
    return "$prefix.bmp"
}
$frame=Wait-PalRacePause $Field
foreach($row in $rows){
    if($row.SHA256 -and (Get-FileHash -LiteralPath $frame).Hash -ne $row.SHA256){
        throw "Captura distinta en $frame. Se conserva la pausa"
    }
    & "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $row.Field -Next $row.Next -Taps $row.Taps
    $frame=Wait-PalRacePause $row.Next
    [pscustomobject]@{Route=$Route;Run=$Run;Field=$row.Field;Next=$row.Next;Taps=$row.Taps;Capture=$frame}
}

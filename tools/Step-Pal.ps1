#requires -Version 7.0
param(
    [Parameter(Mandatory)][ValidatePattern('^menu-(en|fr|de|it|es)-[0-9a-f-]{36}$')][string]$Run,
    [Parameter(Mandatory)][ValidateRange(550,99999)][int]$Field,
    [ValidateRange(551,100000)][int]$Next,
    [switch]$Stop,
    [ValidatePattern('^\d+=\d+(:\d+(:-?\d+)?)?(,\d+=\d+(:\d+(:-?\d+)?)?)*$')][string]$Taps='0=0'
)
$ErrorActionPreference='Stop'
$base=Join-Path $PSScriptRoot "../build/$Run-step-$Field"
if($Stop -and ($Next -or $Taps -ne '0=0')){throw 'Stop incompatible con Next o Taps'}
if((!$Stop -and $Next -le $Field) -or ![IO.File]::Exists("$base.ready") -or [IO.File]::Exists("$base.go")){throw 'Pausa no disponible'}
if($Taps -ne '0=0'){
    foreach($tap in $Taps.Split(',')){
        $at,$mask,$duration,$axis=$tap -split '[=:]'
        if([int]$axis -lt -32768 -or [int]$axis -gt 32767){throw 'Eje fuera de rango'}
        if([int]$at -lt $Field -or [int]$at -ge $Next -or [int]$mask -gt 65535){throw 'Entrada fuera del intervalo'}
    }
}
$command=if($Stop){"$Field stop"}else{"$Next $Taps"}
$temp="$base-$([guid]::NewGuid()).tmp"
[IO.File]::WriteAllText($temp,$command)
[IO.File]::Move($temp,"$base.go")

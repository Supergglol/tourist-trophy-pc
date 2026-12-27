#requires -Version 7.0
<#
.SYNOPSIS
Recorre lecciones consecutivas de Novato ES desde una pausa de coretest.
.DESCRIPTION
Parte de una captura de pausa revisada. Compara los botones de pausa antes
de salir de cada pista. Nunca confirma medallas, partidas ni desbloqueos.
Si el menú cambia, deja la sesión detenida para inspección con Step-Pal.
#>
param(
    [Parameter(Mandatory)][ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Run,
    [Parameter(Mandatory)][ValidateRange(550,9999)][int]$Field,
    [Parameter(Mandatory)][ValidateRange(1,9)][int]$Lesson,
    [ValidateRange(1,9)][int]$Through=9,
    [Parameter(Mandatory)][string]$Reference,
    [switch]$StopAtEnd,
    [switch]$Audit
)
$ErrorActionPreference='Stop'
$log=Join-Path $PSScriptRoot "../build/$Run.log"
$prefix=Join-Path $PSScriptRoot "../build/$Run-step-"
function Read-NoviceButtons([string]$File){
    $data=[IO.File]::ReadAllBytes((Get-Item -LiteralPath $File).FullName)
    if($data.Length -ne 54+640*512*4 -or [BitConverter]::ToUInt16($data,0) -ne 0x4d42){
        throw "BMP inesperado $File"
    }
    # Compare only the central text and button fill, excluding the moving scene.
    foreach($y in 206,210,214,238,242,246,270,274,278,302,306,310){
        for($x=252;$x -lt 388;$x+=3){
            $pos=54+4*((511-$y)*640+$x)
            [int]$data[$pos+1]
        }
    }
}
if($Through -lt $Lesson -or $Field+1090*($Through-$Lesson) -ge 10000){throw 'Intervalo fuera del límite de sesión'}
$expected=@(Read-NoviceButtons $Reference)
for($i=$Lesson;$i -le $Through;++$i){
    $base="$prefix$Field"
    $timeout=(Get-Date).AddMinutes(6)
    while(![IO.File]::Exists("$base.ready")){
        if($Audit -or (Get-Date) -ge $timeout -or [IO.File]::Exists($log)){
            throw "Sin pausa N$i en $Field"
        }
        Start-Sleep -Milliseconds 500
    }
    $actual=@(Read-NoviceButtons "$base.bmp")
    $diff=0
    for($k=0;$k -lt $expected.Count;++$k){
        if([Math]::Abs($actual[$k]-$expected[$k]) -gt 35){++$diff}
    }
    if($diff -gt $expected.Count*0.1){throw "Revisar N$i en $base.bmp ($diff muestras distintas)"}
    Write-Host "N$i pausa ES $Field ($diff diferencias)"
    if($Audit){$Field+=1090;continue}
    if($i -eq $Through){
        if($StopAtEnd){& "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $Field -Stop}
        break
    }
    # Rolling starts can leave the track within seconds. Pause early there.
    $drive=if($i+1 -ge 6){'830=4096:30','870=16'}else{'830=4096:185','1030=16'}
    $taps=foreach($pair in (@('0=2','30=2','60=4096','160=32768','300=8','390=4096','650=4096')+$drive)){
        $offset,$mask=$pair.Split('=')
        "$($Field+[int]$offset)=$mask"
    }
    & "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $Field -Next ($Field+1090) -Taps ($taps -join ',')
    $Field+=1090
}

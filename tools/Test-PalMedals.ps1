#requires -Version 7.0
<#
.SYNOPSIS
Audita las dos platas de Novato ES ya confirmadas en las capturas del ejecutable.
.DESCRIPTION
Solo lee evidencias locales. Los parámetros opcionales indican carpetas PAL-Logs.
Una diferencia con la referencia exige revisión, incluso si se obtuvo otro tiempo válido.
El informe acredita estas sesiones históricas, no la compilación actual ni otros premios.
#>
param(
    [string]$N1Save="$PSScriptRoot/../build/desktop-N1Save-303d27f2-08b0-463f-a7d9-1b334e03844e/PAL-Logs",
    [string]$N1Reload="$PSScriptRoot/../build/desktop-N1Reload-36f0d862-5306-4f88-9c9c-3f251ec07e6e/PAL-Logs",
    [string]$N2Save="$PSScriptRoot/../build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs",
    [string]$N2Reload="$PSScriptRoot/../build/desktop-Novice-57bed08f-403a-4a24-b374-7828eceb8ad4/PAL-Logs"
)
$ErrorActionPreference='Stop'
$initial='57B4698C5E1629E7C7E28EA0414B5AD0D2A74C8F62F231A37B48AC743019D55A'
$silver1='B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253'
$silver2='1F59ECEB9DD52ACCB470619440FE19EB68536F7313948FF9A70BA3D7907A4016'

function Assert-PalMedalSession($Path,$Lesson,$Before,$After,$Field,$Digest){
    $log=Join-Path $Path 'desktop-boot.log'
    $pattern='^(?:fault |untranslated PC |Local step |CORE capture limit |CORE lookup (?:ttmode/ES/LicenseDetailRoot\.gpb|uk/license/uklt)|Card op [56] )'
    $lines=@(Select-String -LiteralPath $log -Pattern $pattern | Select-Object -ExpandProperty Line)
    if($lines -match '^(fault |untranslated PC |Local step )'){throw "Fallo en $log"}
    $end=@($lines -match '^CORE capture limit ')
    if($end.Count -ne 1 -or $end[0] -notmatch '^CORE capture limit (\d+)$'){throw "Sin cierre único en $log"}
    $limit=[int]$Matches[1]
    if($limit -le $Field -or $lines[-1] -ne $end[0]){throw "Cierre incompatible en $log"}
    $read=-1
    $detail=$false
    $loaded=$false
    $write=-1
    foreach($line in $lines){
        if($line -match '^Card op 5 .* flip (\d+) .* result 153344$'){$read=[int]$Matches[1]}
        if($read -ge 0 -and $line -eq 'CORE lookup ttmode/ES/LicenseDetailRoot.gpb'){$detail=$true}
        if($line -match '^CORE lookup uk/license/uklt(\d+)$'){
            if(!$detail -or [int]$Matches[1] -ne 10000+$Lesson){throw "Lección inesperada en $log"}
            $loaded=$true
        }
        if($line -match '^Card op 6 .* flip (\d+) .* result 153344$'){
            if(!$loaded -or $Before -eq $After){throw "Escritura inesperada en $log"}
            $write=[int]$Matches[1]
        }
    }
    if(!$detail -or $read -lt 0 -or $read -ge $Field){throw "Falta lectura de partida ES en $log"}
    if($Before -ne $After -and ($write -le $Field -or $write -ge $limit)){throw "Falta guardado tras N$Lesson en $log"}
    $expected=@{'PAL-slot1.ttmc.bak'=$Before;'PAL-slot1.ttmc'=$After;"career-$Field.bmp"=$Digest}
    foreach($key in $expected.Keys){
        $file=Join-Path $Path $key
        if((Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash -ne $expected[$key]){
            throw "Diferencia con la referencia de N$Lesson en $file"
        }
    }
    return $write
}

$one=Assert-PalMedalSession $N1Save 1 $initial $silver1 5230 '0F54506EE1B1B48A994BF98FD0A0E6B55D62F0B50AC11FD85CE0F6355C9015C3'
$null=Assert-PalMedalSession $N1Reload 1 $silver1 $silver1 1110 'C88A3702C44406368A87DA81BC2007108BA952FAE28726777A90A9D13C0F56F4'
$two=Assert-PalMedalSession $N2Save 2 $silver1 $silver2 3540 'C204827AEB749476173646517912FBB6DB71DB497F07578D2276C5D0DC1B5898'
$null=Assert-PalMedalSession $N2Reload 2 $silver2 $silver2 1200 '3C367F1C5F64AFF1BD540DED8F2B19F1C99797E8E02F0D316B7388DAFED27984'
[pscustomobject]@{Leccion='N1';Medalla='Plata';TiempoMs=27919;CampoGuardado=$one;CapturaRecarga=(Join-Path $N1Reload 'career-1110.bmp')}
[pscustomobject]@{Leccion='N2';Medalla='Plata';TiempoMs=18459;CampoGuardado=$two;CapturaRecarga=(Join-Path $N2Reload 'career-1200.bmp')}

#requires -Version 7.0
<#
.SYNOPSIS
Audita el acceso a pista de una lección de Novato ES sin enviar entradas.
.DESCRIPTION
Por defecto verifica la denegación original de N10 con dos platas.
Para una nueva sesión, indicar la pausa antes del intento y la pausa de
pista o aviso posterior. La carga del recurso por sí sola no acredita acceso.
La salida AccesoPista no implica medalla ni persistencia del desbloqueo.
#>
param(
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')]
    [string]$Run='menu-es-d820449a-7eb1-4438-a4aa-5aae46005e9d',
    [ValidateRange(1,10)][int]$Lesson=10,
    [ValidateRange(550,9999)][int]$From=2311,
    [ValidateRange(551,10000)][int]$To=2540,
    [ValidateSet('Denegado','AccesoPista','Observar')][string]$Expect='Denegado'
)
$ErrorActionPreference='Stop'
if($From -ge $To){throw 'Se necesitan dos pausas consecutivas y ordenadas.'}
$dir=Join-Path $PSScriptRoot '../build'
$prefix=Join-Path $dir $Run
$src="$prefix-step-$From"
$dst="$prefix-step-$To"
foreach($path in "$src.bmp","$src.ready","$src.go","$dst.bmp","$dst.ready","$prefix.log"){
    if(![IO.File]::Exists($path)){throw "Falta evidencia $path"}
}
$cmd=[IO.File]::ReadAllText("$src.go").Trim()
if(!$cmd.StartsWith("$To ") -or $cmd -notmatch '(?: |,)\d+=4096(?:$|[:,])'){throw 'Falta orden de confirmación.'}
$lines=@(& rg --no-heading --no-filename '^(Card op 5 .* result 153344|CORE lookup (ttmode/ES/LicenseDetailRoot\.gpb|uk/license/uklt\d+|quick-license/ES/LicenseRoot\.gpb|tt_license_map/lt\d+\.img|tt_quick2\.adm)|PAL step |fault |untranslated PC |Local step )' -- "$prefix.log")
if($LASTEXITCODE){throw 'Sin traza de progresión.'}
$start=[array]::IndexOf($lines,"PAL step $From -> $cmd")
if($start -le 0){throw 'La orden no coincide con la traza.'}
$before=$lines[0..($start-1)]
if(!($before -match '^Card op 5 ') -or !($before -match '^CORE lookup ttmode/ES/LicenseDetailRoot') -or
   ($before -match '^(fault |untranslated PC |Local step )')){throw 'Falta recarga verificable de licencia ES.'}
# El tiempo de espera del guion tras volver a N3 no invalida el intento anterior.
$events=@(for($i=$start+1;$i -lt $lines.Count;$i++){
    if($lines[$i] -match '^PAL step '){break}
    $lines[$i]
})
if($events -match '^(fault |untranslated PC |Local step )'){throw 'Error durante el intento.'}
$id='100{0:d2}' -f $Lesson
$loads=@($events -match '^CORE lookup uk/license/uklt'|Select-Object -Unique)
$status='SinConfirmar'
if($Lesson -eq 10 -and !$loads.Count -and
   (Get-FileHash -LiteralPath "$src.bmp").Hash -eq '08DB7073D27C2A03F6E37ABB36C4FC923053A346BC16725708D76E390876B6CE' -and
   (Get-FileHash -LiteralPath "$dst.bmp").Hash -eq '0BF230F21C1314E9470A335CB897BB7E6067B600A9C0827B5432C74A4460B5F6'){
    $status='Denegado'
}elseif($loads.Count -eq 1 -and $loads[0] -eq "CORE lookup uk/license/uklt$id" -and
         $events -contains 'CORE lookup quick-license/ES/LicenseRoot.gpb' -and
         $events -contains "CORE lookup tt_license_map/lt$id.img" -and
         $events -contains 'CORE lookup tt_quick2.adm' -and $cmd -match ',\d+=16(?:$|[:,])'){
    $ref=Join-Path $dir 'menu-es-3d44e852-4934-40fd-a262-fe2d05d579eb-step-2150.bmp'
    if((Get-FileHash -LiteralPath $ref).Hash -ne '9787A9D9C3DC12D9C8E3A2FE022FC1C7341614ECE1767805DB3564C27725F522'){
        throw 'Referencia de pausa alterada.'
    }
    # El comparador reconoce los botones comunes de pausa N1–9. No se
    # presupone que los del examen sean idénticos si no hay coincidencia.
    & "$PSScriptRoot/Step-PalNovice.ps1" -Run $Run -Field $To -Lesson 1 -Through 1 -Reference $ref -Audit 6>$null
    $status='AccesoPista'
}
[pscustomobject]@{Novato=$Lesson;Resultado=$status;Desde=$From;Hasta=$To;Captura="$dst.bmp"}
if($Expect -ne 'Observar' -and $status -ne $Expect){throw "Esperado $Expect, observado $status en N$Lesson."}

#requires -Version 7.0
# Una nueva salida tras un fracaso no borra el resultado del último intento terminado.
param([Parameter(Mandatory)][ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Run)
$ErrorActionPreference='Stop'
$base=Join-Path $PSScriptRoot "../build/$Run"
$events=@(& rg --crlf --no-filename '^(CORE lookup ads/uk/tt_(license_start|retire|gold|silver|bronze).ads$|CORE capture limit |fault |untranslated PC |Local step |Card op [56] .* result 153344$)' -- "$base.log")
if($LASTEXITCODE -or $events[-1] -notmatch '^CORE capture limit ' -or
    ($events -match '^(fault |untranslated PC |Local step )') -or !($events -match '^Card op 5 ')){
    throw "Sesión incompleta o sin tarjeta $Run"
}
$last=$null
$started=$false
$count=0
foreach($event in $events){
    if($event -match 'tt_license_start.ads$'){$started=$true}
    if($event -match 'tt_(gold|silver|bronze|retire).ads$'){
        $last=$Matches[1]
        $started=$false
        $count++
    }
}
$card="$base-card/PAL-slot1.ttmc"
$changed=(Get-FileHash -LiteralPath $card).Hash -ne (Get-FileHash -LiteralPath "$card.bak").Hash
$writes=@($events -match '^Card op 6 ').Count
if($changed -and !$writes){throw "Tarjeta alterada sin escritura registrada en $Run"}
[pscustomobject]@{Run=$Run;Cue=$last;Signals=$count;StartedAgain=($started -and $count -gt 0);CardChanged=$changed;Writes=$writes}

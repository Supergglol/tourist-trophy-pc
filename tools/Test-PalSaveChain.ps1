#requires -Version 7.0
<#
.SYNOPSIS
Comprueba una escritura de Novato ES y la lectura del mismo contenido
en otra sesión. No identifica la medalla ni certifica un premio.
#>
param(
    [Parameter(Mandatory)][ValidateRange(1,10)][int]$Lesson,
    [Parameter(Mandatory)][string]$PreviousCard,
    [Parameter(Mandatory)][string]$SaveRun,
    [Parameter(Mandatory)][string]$ReloadRun,
    [int]$ReloadField=0
)
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
function Read-PalChainSession([string]$key){
    if($key -notmatch '^(desktop-[a-z0-9_-]+|menu-es)-[a-f0-9-]{36}$'){throw "Prefijo de sesión inválido $key"}
    $base=Join-Path $build $key
    if($key.StartsWith('desktop-')){
        $log="$base/PAL-Logs/desktop-boot.log"
        $card="$base/PAL-Logs/PAL-slot1.ttmc"
    }else{
        $log="$base.log"
        $card="$base-card/PAL-slot1.ttmc"
    }
    $events=@(& rg --crlf --no-filename --no-heading -e '^(CORE lookup (uk/license/uklt[0-9]+|ttmode/ES/LicenseDetailRoot\.gpb)|CORE capture limit [0-9]+|Card op [56] .* result 153344$|fault |untranslated PC |Local step )' -- $log)
    if($LASTEXITCODE -ne 0 -or ($events -match '^(fault |untranslated PC |Local step )') -or
       $events[-1] -notmatch '^CORE capture limit '){throw "Sesión incompleta o con fallo $key"}
    if($events[0] -notmatch '^Card op 5 ' -or $events[1] -ne 'CORE lookup ttmode/ES/LicenseDetailRoot.gpb'){
        throw "Falta lectura antes de abrir Autoescuela ES en $key"
    }
    [pscustomobject]@{
        Events=$events
        Card=$card
        Before=(Get-FileHash -LiteralPath "$card.bak").Hash
        After=(Get-FileHash -LiteralPath $card).Hash
    }
}
if($SaveRun -eq $ReloadRun){throw 'Se necesitan dos sesiones distintas'}
$save=Read-PalChainSession $SaveRun
if($save.Before -ne (Get-FileHash -LiteralPath $PreviousCard).Hash -or $save.After -eq $save.Before){
    throw 'La tarjeta de origen no coincide o no ha cambiado'
}
$writes=@($save.Events -match '^Card op 6 ')
if($writes.Count -ne 1 -or $writes[0] -notmatch ' flip (\d+) '){throw 'Escritura ausente o ambigua'}
$field=[int]$Matches[1]
$beforeWrite=$save.Events[0..([array]::IndexOf($save.Events,$writes[0])-1)]
$resources=@($beforeWrite -match '^CORE lookup uk/license/uklt')
if(!$resources.Count -or $resources[-1] -ne ('CORE lookup uk/license/uklt100{0:d2}' -f $Lesson)){
    throw "La última lección antes de guardar no fue N$Lesson"
}
$reload=Read-PalChainSession $ReloadRun
$laterWrites=@($reload.Events -match '^Card op 6 ')
$reused=$false
if($ReloadField -gt 0 -and $laterWrites.Count -eq 1 -and $laterWrites[0] -match ' flip (\d+) '){
    $writeAt=[int]$Matches[1]
    $readAt=[int]($reload.Events[0] -split ' flip ')[1].Split(' ')[0]
    $reused=$readAt -lt $ReloadField -and $ReloadField -lt $writeAt -and
        $reload.After -ne $reload.Before -and
        [IO.File]::Exists((Join-Path $build "$ReloadRun-$ReloadField.bmp"))
}
if($save.After -ne $reload.Before -or (!$reused -and ($save.After -ne $reload.After -or $laterWrites.Count))){
    throw 'La recarga no conserva el contenido guardado'
}
[pscustomobject]@{Lesson=$Lesson;SavedCard=$save.Card;SHA256=$save.After;Reloaded=$true;SaveField=$field;LaterSave=$reused}

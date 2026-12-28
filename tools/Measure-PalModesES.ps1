#requires -Version 7.0
<#
.SYNOPSIS
Inventario histórico de accesos a recursos ES de seis modos de conducción.
.DESCRIPTION
Lee menu-es-*.log y desktop-boot.log. Una petición de recurso no demuestra
que se haya visto la pantalla ni conducido. Las señales de sonido se asocian
solo con sesiones de un modo y cierre limpio. No prueban victoria ni premio.
Para consultar medallas con recarga usar Test-PalProgression.ps1.
#>
param([string]$Build=(Join-Path $PSScriptRoot '../build'))
$ErrorActionPreference='Stop'
$modes=[ordered]@{
    'quick-license/ES/LicenseRoot.gpb'='Autoescuela'
    'quick-challenge/ES/TopRoot.gpb'='Desafío'
    'quick-event/ES/RaceEventRoot.gpb'='Carreras'
    'quick-freerun/ES/FreeRunRoot.gpb'='Recorrido libre'
    'quick-arcade/ES/ArcadeRoot.gpb'='Arcade'
    'quick-tt/ES/TimeTrialRoot.gpb'='Contrarreloj'
}
$sessions=@{}
$pattern='^(CORE lookup (quick-[^/]+/ES/[^/]+Root\.gpb|ads/uk/tt_(normal_start|license_start|retire|gold|silver|bronze)\.ads)|CORE capture limit [0-9]+|fault .*|untranslated PC .*|Local step .*)$'
& rg --crlf --no-heading --no-line-number --color never --with-filename --no-ignore -g 'menu-es-*.log' -g 'desktop-boot.log' -g '!**/analysis-local/**' -e $pattern -- $Build | ForEach-Object {
    if($_ -notmatch '^(.+\.log):(.*)$'){throw "Línea no reconocida $_"}
    $file=$Matches[1]
    $line=$Matches[2]
    if(!$sessions.ContainsKey($file)){
        $sessions[$file]=@{File=$file;Modes=@{};End=$false;Fault=$false;Start=$false;Retire=$false;Medal=$false}
    }
    $s=$sessions[$file]
    if($line -match '^CORE lookup (quick-.*)$'){
        if($modes.Contains($Matches[1])){$s.Modes[$Matches[1]]=$true}
    }elseif($line -match '^CORE capture limit '){$s.End=$true}
    elseif($line -match '^(fault |untranslated PC |Local step )'){$s.Fault=$true}
    elseif($s.Modes.Count){
        if($line -match '_start\.ads$'){$s.Start=$true}
        elseif($line -match '_retire\.ads$'){$s.Retire=$true}
        elseif($line -match '_(gold|silver|bronze)\.ads$'){$s.Medal=$true}
    }
}
if($LASTEXITCODE -gt 1){throw 'Error al leer las trazas'}
foreach($key in $modes.Keys){
    $all=@($sessions.Values | Where-Object {$_.Modes.ContainsKey($key)})
    $clean=@($all | Where-Object {$_.End -and !$_.Fault -and $_.Modes.Count -eq 1} | Sort-Object File)
    [pscustomobject]@{
        Modo=$modes[$key]
        AccesosRecurso=$all.Count
        SesionesLimpiasUnModo=$clean.Count
        ConSenalInicio=@($clean | Where-Object {$_.Start}).Count
        ConSenalRetirada=@($clean | Where-Object {$_.Retire}).Count
        ConSenalMedalla=@($clean | Where-Object {$_.Medal}).Count
        FinalModo='Sin acreditar'
        Recurso=$key
        Ejemplo=($clean | Select-Object -First 1 -ExpandProperty File)
    }
}

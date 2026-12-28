#requires -Version 7.0
<#
.SYNOPSIS
Busca señales históricas de carreras ES sin arrancar el núcleo.
.DESCRIPTION
Solo incluye sesiones de un modo con cierre limpio. Los recursos de
interfaz y audio podrían precargarse. Ni siquiera una escritura posterior
prueba victoria, vuelta terminada o premio. CopaEtapa1 identifica la ruta
de referencia mediante el guion Cup y Grand Valley Este, no su resultado.
#>
param([string]$Build=(Join-Path $PSScriptRoot '../build'))
$ErrorActionPreference='Stop'
$roots=[ordered]@{
    'quick-event/ES/RaceEventRoot.gpb'='Carreras'
    'quick-challenge/ES/TopRoot.gpb'='Desafío'
    'quick-arcade/ES/ArcadeRoot.gpb'='Arcade'
    'quick-tt/ES/TimeTrialRoot.gpb'='Contrarreloj'
    'quick-freerun/ES/FreeRunRoot.gpb'='Recorrido libre'
}
$sessions=@{}
$lap='(?:lap[_-]?(?:time|finish|complete|record)|(?:fastest|best|new)[_-]?(?:lap|record)|time[_-]?record)'
$result='finish|result|victory'
$reward='prize|award|reward'
$signal="$result|$reward|$lap"
$pattern='^(CORE lookup (quick-[^/]+/ES/[^/]+Root\.gpb|tt_[^/ ]+\.ad|ads/uk/tt_\w+\.ads|[^ ]*(?i:'+$signal+')[^ ]*)|CORE capture limit \d+|Card op 6 .* result 153344|(?:fault|untranslated PC|Local step) .*)$'
& rg --crlf --no-heading --no-line-number --color never --with-filename --no-ignore -g 'desktop-boot.log' -g 'menu-es-*.log' -g 'route-*.log' -g '!**/analysis-local/**' -e $pattern -- $Build | ForEach-Object {
    if($_ -notmatch '^(.+\.log):(.*)$'){throw "Formato de traza inesperado"}
    $file=$Matches[1];$line=$Matches[2]
    if(!$sessions.ContainsKey($file)){
        $sessions[$file]=@{Roots=@{};Bad=$false;End=$false;Tracks=@{};Audio=@{};Signals=@{};Write=$false}
    }
    $s=$sessions[$file]
    if($line -match '^CORE lookup (quick-.+Root\.gpb)$'){
        $s.Roots[$Matches[1]]=$true
    }elseif($line -match '^(fault|untranslated PC|Local step) '){$s.Bad=$true}
    elseif($line -match '^CORE capture limit '){$s.End=$true}
    elseif($s.Roots.Count -and !$s.End){
        if($line -match '^CORE lookup (tt_\w+)\.ad$'){$s.Tracks[$Matches[1]]=$true}
        elseif($line -match '^CORE lookup ads/uk/tt_(\w+)\.ads$'){$s.Audio[$Matches[1]]=$true}
        elseif($line -match '^CORE lookup (.+)$'){$s.Signals[$Matches[1]]=$true}
        elseif($line -match '^Card op 6 ' -and ($s.Signals.Count -or ($s.Audio.Keys -match $signal))){$s.Write=$true}
    }
}
if($LASTEXITCODE -gt 1){throw 'Lectura incompleta de trazas de carrera'}
foreach($root in $roots.Keys){
    $cases=@(foreach($file in ($sessions.Keys|Sort-Object)){
        $s=$sessions[$file]
        if(!$s.End -or $s.Bad -or $s.Roots.Count -ne 1 -or !$s.Roots.ContainsKey($root)){continue}
        $cup=$root -like 'quick-event/*' -and $s.Tracks.ContainsKey('tt_grandvalley_east') -and
             ($file -match '[/\\]desktop-Cup-[a-f0-9-]+[/\\]' -or $file.EndsWith('menu-es-09b0a2e6-e67a-4917-84e0-69f2cdfa4427.log'))
        $assets=@($s.Signals.Keys)+@($s.Audio.Keys)
        [pscustomobject]@{
            Traza=$file
            Copa=[bool]$cup
            Inicio=[bool]($s.Audio.Keys -match '^(normal_start|uk_race\d+)$')
            Retirada=$s.Audio.ContainsKey('retire')
            Resultado=[bool]($assets -match $result)
            Premio=[bool]($assets -match $reward)
            RecursoVuelta=[bool]($assets -match $lap)
            EscrituraTrasRecurso=$s.Write
            Circuitos=@($s.Tracks.Keys|Sort-Object)
            Recursos=@($assets|Sort-Object)
        }
    })
    [pscustomobject]@{
        Modo=$roots[$root]
        SesionesLimpias=$cases.Count
        SenalInicio=@($cases|Where-Object Inicio).Count
        SenalRetirada=@($cases|Where-Object Retirada).Count
        SenalResultado=@($cases|Where-Object Resultado).Count
        SenalPremio=@($cases|Where-Object Premio).Count
        SenalVuelta=@($cases|Where-Object RecursoVuelta).Count
        CopaEtapa1=@($cases|Where-Object Copa).Count
        FinalCarrera='Sin acreditar'
        Victoria=if($roots[$root] -in 'Contrarreloj','Recorrido libre'){'No aplica'}else{'Sin acreditar'}
        Evidencias=$cases
    }
}

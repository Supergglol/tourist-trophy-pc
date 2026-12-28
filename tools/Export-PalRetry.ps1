#requires -Version 7.0
<#
.SYNOPSIS
Extrae el último reintento con medalla, escritura y recarga verificadas.
.DESCRIPTION
Lee novice-medals.csv tras registrar y revisar las capturas. Requiere que
la traza muestre REINTENTAR enviado al comienzo de una pausa. No inventa
entradas si el intento empezó antes de la primera pausa o desde el arranque.
Genera un CSV para Step-PalRetries en build sin sobrescribir guiones.
.EXAMPLE
./tools/Export-PalRetry.ps1 -Lesson 4
#>
param([Parameter(Mandatory)][ValidateRange(4,10)][int]$Lesson)
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$rows=Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'novice-medals.csv')
$current=@($rows|Where-Object {[int]$_.Lesson -eq $Lesson})
$previous=@($rows|Where-Object {[int]$_.Lesson -eq ($Lesson-1)})
if($current.Count -ne 1 -or $previous.Count -ne 1){throw "Falta una referencia única para N$Lesson o su predecesora"}
$row=$current[0]
$prev=$previous[0]
$card=Join-Path $build "$($prev.Save)-card/PAL-slot1.ttmc"
$chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -Lesson $Lesson -PreviousCard $card -SaveRun $row.Save -ReloadRun $row.Reload
$prefix=Join-Path $build $row.Save
$reload=Join-Path $build "$($row.Reload)-$($row.ReloadField).bmp"
if($chain.SHA256 -ne $row.CardHash -or $chain.SaveField -le [int]$row.ResultField -or
    (Get-FileHash -LiteralPath $card).Hash -ne $prev.CardHash -or
    (Get-FileHash -LiteralPath "$prefix-step-$($row.ResultField).bmp").Hash -ne $row.ResultHash -or
    (Get-FileHash -LiteralPath $reload).Hash -ne $row.ReloadHash){throw "Referencia N$Lesson alterada"}
$cue=@{Oro='gold';Plata='silver';Bronce='bronze'}[$row.Medal]
$events=@(& rg --crlf --no-filename --no-heading '^(PAL step [0-9]+ -> |CORE lookup ads/uk/tt_(license_start|retire|gold|silver|bronze)\.ads$|Card op 6 .* result 153344$)' -- "$prefix.log")
if($LASTEXITCODE -ne 0 -or !$cue){throw 'Sin referencia de resultado'}
$retired=$started=$won=$false
$origin=$exitField=$null
$written=$false
$inputs=[Collections.Generic.List[string]]::new()
foreach($event in $events){
    if($event -match '^Card op 6 '){
        if(!$won -or !$exitField){throw 'Sin medalla y salida previas a la escritura'}
        $written=$true
        break
    }
    if($event -eq 'CORE lookup ads/uk/tt_retire.ads'){
        $retired=$true
        $origin=$exitField=$null
        $started=$won=$false
        $inputs.Clear()
        continue
    }
    if(!$retired){continue}
    if($event -eq 'CORE lookup ads/uk/tt_license_start.ads'){
        if($null -eq $origin -or $started){throw 'Inicio de reintento ambiguo'}
        $started=$true
        continue
    }
    if($event -eq "CORE lookup ads/uk/tt_$cue.ads"){
        if(!$started -or $won -or $next -gt [int]$row.ResultField){throw 'Resultado fuera del intento'}
        $won=$true
        continue
    }
    if($event -notmatch '^PAL step (\d+) -> (\d+) (.+)$'){throw "Evento inesperado $event"}
    $from=[int]$Matches[1]
    $to=[int]$Matches[2]
    $cmd=$Matches[3]
    if($won){
        if($exitField){continue}
        if($cmd -match '^(\d+)=2(,|$)'){$exitField=[int]$Matches[1];continue}
        if($cmd -ne '0=0'){throw 'Salida no reconocida'}
        continue
    }
    if($null -eq $origin){
        if($cmd -eq '0=0'){continue}
        if($cmd -notmatch "^$from=4096(,|$)"){throw 'No se identificó el inicio de REINTENTAR'}
        $origin=$from
        $end=$from+1
        $cmd=$cmd -replace "^$from=4096,?",''
    }elseif($from -ne $next){throw 'Faltan pasos intermedios'}
    $next=$to
    if(!$cmd -or $cmd -eq '0=0'){continue}
    foreach($token in $cmd.Split(',')){
        if($token -notmatch '^(\d+)=((?:0|4096|16384):(\d+)(?::(-?\d+))?)$'){throw "Entrada incompatible $token"}
        $at=[int]$Matches[1]
        $axis=[int]$Matches[4]
        $duration=[int]$Matches[3]
        if($at -lt $from -or $at -lt $end -or $duration -lt 1 -or $at+$duration -gt $to -or
            $axis -lt -32768 -or $axis -gt 32767){throw "Entrada fuera del intervalo $token"}
        $end=$at+$duration
        $inputs.Add("$($at-$origin)=$($Matches[2])")
    }
}
if(!$written -or !$inputs.Count -or !$exitField -or $exitField -lt [int]$row.ResultField -or
    $exitField -ge $chain.SaveField){throw 'Falta una salida verificada antes de guardar'}
$interval=$exitField-$origin
$out="$prefix-N$Lesson-retry.csv"
$csv="Interval,Drive`n$interval,`"$($inputs -join ',')`"`n"
if([IO.File]::Exists($out)){
    if([IO.File]::ReadAllText($out) -ne $csv){throw "El destino ya contiene otro guion $out"}
}else{Set-Content -LiteralPath $out -Value $csv -NoNewline -Encoding utf8}
[pscustomobject]@{Lesson=$Lesson;Medal=$row.Medal;Origin=$origin;Interval=$interval;Entries=$inputs.Count;Saved=$chain.SaveField;Reloaded=$chain.Reloaded;Path=$out}

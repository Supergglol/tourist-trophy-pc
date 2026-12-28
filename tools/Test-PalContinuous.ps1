#requires -Version 7.0
<#
.SYNOPSIS
Reproduce sesiones completas desde la tarjeta de N1. -Execute arranca la
ISO. -Runs audita sesiones ya terminadas en orden desde N2. Sin parámetros
comprueba el plan sin ejecutar. No altera el índice de medallas revisadas.
-VerifyLast abre la última partida en otra sesión. En auditoría se puede
usar -ReloadRun para comprobar una recarga existente sin arrancar la ISO.
CardMatches exige coincidencia binaria. FrameMatches es solo diagnóstico.
#>
param([ValidateRange(2,4)][int]$Through=4,
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string[]]$Runs=@(),
    [switch]$Execute,[switch]$VerifyLast,[switch]$NoReport,
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$ReloadRun)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../build'
$source=Join-Path $dir 'desktop-N1Save-303d27f2-08b0-463f-a7d9-1b334e03844e/PAL-Logs/PAL-slot1.ttmc'
$plans=Get-Content -LiteralPath "$PSScriptRoot/novice-continuous.json" -Raw|ConvertFrom-Json
$rows=Import-Csv -LiteralPath "$PSScriptRoot/novice-medals.csv"
$journal=Join-Path $dir "continuous-$([guid]::NewGuid()).json"
$report=@()
$previous=$null
$card=$source
$core=Join-Path $dir 'coretest.exe'
function Get-Digest($file){(Get-FileHash -LiteralPath $file).Hash}
if((Get-Digest $source) -ne 'B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253'){throw 'Tarjeta N1 inesperada'}
if($Runs.Count -gt $Through-1){throw 'Sobran sesiones'}
if($VerifyLast -and !$Execute){throw 'VerifyLast requiere Execute'}
if($NoReport -and $Execute){throw 'NoReport solo se admite al auditar'}
if($ReloadRun -and ($Execute -or $Runs.Count -ne $Through-1)){throw 'ReloadRun requiere una auditoría completa sin Execute'}
foreach($n in 2..$Through){
    $job=$plans[$n-2]
    if($job.Lesson -ne $n){throw 'Plan desordenado'}
    $end=0
    foreach($tok in $job.Taps.Split(',')){
        $at,$mask,$length,$axis=$tok -split '[=:]'
        if([int]$at -lt $end -or [int]$axis -lt -32768 -or [int]$axis -gt 32767 -or [int]$mask -gt 65535){throw "Entrada inválida $tok"}
        $end=[int]$at+[Math]::Max(1,[int]$length)
    }
    if($end -gt $job.Limit){throw "Entrada fuera de N$n"}
    $fresh=$n-2 -ge $Runs.Count
    if($fresh -and !$Execute){
        if(!$Runs.Count){[pscustomobject]@{Lesson=$n;Limit=$job.Limit;Inputs=$job.Taps.Split(',').Count}}
        continue
    }
    if($fresh){
        if(Get-Process coretest,ninja -ErrorAction Ignore){throw 'Núcleo ocupado'}
        $prefix=$null
        & "$PSScriptRoot/Test-PalMenus.ps1" -Languages es -ResumeCard -StaticOnly -CardCopy $card -Taps $job.Taps -Shots $job.Shots -Limit $job.Limit -RunPrefix ([ref]$prefix) | Out-Host
        $run=[IO.Path]::GetFileName($prefix)
    }else{
        $run=$Runs[$n-2]
        $prefix=Join-Path $dir $run
    }
    $log=@(& rg --crlf --no-filename '^(CORE lookup (uk/license/uklt|ads/uk/tt_(silver|bronze|gold|retire)\.ads|ttmode/ES/LicenseDetailRoot)|Card op [56] .* result 153344$|CORE capture limit |PAL step |fault |untranslated PC |Local step )' -- "$prefix.log")
    if($LASTEXITCODE -or $log[-1] -ne "CORE capture limit $($job.Limit)" -or
        ($log -match '^(PAL step |fault |untranslated PC |Local step )')){throw "Sesión incompleta o no continua $run"}
    $assets=@($log -match '^CORE lookup uk/license/'|Select-Object -Unique)
    $cue=if($n -eq 4){'bronze'}else{'silver'}
    $writes=@($log -match '^Card op 6 ')
    $result=[array]::LastIndexOf($log,"CORE lookup ads/uk/tt_$cue.ads")
    if($assets.Count -ne 1 -or $assets[0] -ne "CORE lookup uk/license/uklt1000$n" -or
        $log[0] -notmatch '^Card op 5 ' -or $log[1] -ne 'CORE lookup ttmode/ES/LicenseDetailRoot.gpb' -or
        $result -le [array]::IndexOf($log,$assets[0]) -or $writes.Count -ne 1 -or
        [array]::IndexOf($log,$writes[0]) -le $result -or ($log[($result+1)..($log.Count-1)] -match 'tt_retire\.ads')){
        throw "Revisar resultado y guardado de N$n en $run"
    }
    $out="$prefix-card/PAL-slot1.ttmc"
    if((Get-Digest "$out.bak") -ne (Get-Digest $card) -or (Get-Digest $out) -eq (Get-Digest $card)){throw "Origen o escritura incorrecta en $run"}
    if($previous){
        $at=if($n -eq 3){1200}else{1440}
        $chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -PreviousCard $previous.Input -Lesson ($n-1) -SaveRun $previous.Run -ReloadRun $run -ReloadField $at
        $previous.Reloaded=$chain.Reloaded
        $previous.ReloadRun=$run
    }
    $ref=if($n -eq 2){'C204827AEB749476173646517912FBB6DB71DB497F07578D2276C5D0DC1B5898'}else{$rows[$n-3].ResultHash}
    $shot=if($n -eq 2){3540}else{$rows[$n-3].ResultField}
    $expected=if($n -eq 2){'1F59ECEB9DD52ACCB470619440FE19EB68536F7313948FF9A70BA3D7907A4016'}else{$rows[$n-3].CardHash}
    $previous=[pscustomobject]@{Lesson=$n;Run=$run;Input=$card;Cue=$cue;Write=$writes[0];Reloaded=$false;ReloadRun=$null
        CoreSHA256=if($fresh){Get-Digest $core}else{$null}
        FrameMatches=((Get-Digest "$prefix-$shot.bmp") -eq $ref);CardSHA256=(Get-Digest $out)
        CardMatches=((Get-Digest $out) -eq $expected)}
    $report+=$previous
    if(!$NoReport){ConvertTo-Json -InputObject $report -Depth 4|Set-Content -LiteralPath $journal}
    $card=$out
    if(!$previous.CardMatches){throw "Tarjeta distinta de la referencia N$n. Revisar $run antes de continuar"}
    if(!$NoReport){Write-Host "N$n $cue guardado. Informe $journal"}
}
if($VerifyLast){
    if(Get-Process coretest,ninja -ErrorAction Ignore){throw 'Núcleo ocupado'}
    $offset=@{2=1200;3=1440;4=1580}[$Through]
    $taps=@('700=1','765=4','850=4096','985=4096','1110=8','1230=8','1470=8','1620=8')
    $prefix=$null
    & "$PSScriptRoot/Test-PalMenus.ps1" -Languages es -ResumeCard -StaticOnly -CardCopy $card -Taps ($taps[0..($Through+3)] -join ',') -Shots @($offset,($offset+150)) -Limit ($offset+151) -RunPrefix ([ref]$prefix) | Out-Host
    $ReloadRun=[IO.Path]::GetFileName($prefix)
}
if($ReloadRun){
    $at=@{2=1200;3=1440;4=1580}[$Through]
    $frame=Join-Path $dir "$ReloadRun-$at.bmp"
    if(!(& "$PSScriptRoot/Test-FieldVisible.ps1" $frame)){throw "Falta imagen visible al recargar N$Through"}
    $chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -PreviousCard $previous.Input -Lesson $Through -SaveRun $previous.Run -ReloadRun $ReloadRun
    $previous.Reloaded=$chain.Reloaded
    $previous.ReloadRun=$ReloadRun
    if(!$NoReport){ConvertTo-Json -InputObject $report -Depth 4|Set-Content -LiteralPath $journal}
}
$report|Select-Object Lesson,Cue,CardMatches,FrameMatches,Reloaded,Run

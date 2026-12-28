#requires -Version 7.0
param([switch]$Refresh,[switch]$RequireNoviceSaves)
$ErrorActionPreference='Stop'
$dir=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../build'))
$cache=Join-Path $dir 'career-es-index.json'
$old=if(!$Refresh -and [IO.File]::Exists($cache)){
    Get-Content -LiteralPath $cache -Raw|ConvertFrom-Json -AsHashtable
}else{@{}}
$index=@{}
$files=@(Get-ChildItem -LiteralPath $dir -Filter 'menu-es-*.log' -File)
foreach($folder in Get-ChildItem -LiteralPath $dir -Filter 'desktop-N*' -Directory){
    $log=Join-Path $folder.FullName 'PAL-Logs/desktop-boot.log'
    if([IO.File]::Exists($log)){$files+=Get-Item -LiteralPath $log}
}
$new=0
foreach($file in $files){
    $desktop=$file.Name -eq 'desktop-boot.log'
    $key=if($desktop){$file.Directory.Parent.Name}else{$file.BaseName}
    $stamp="v3-$($file.Length)-$($file.LastWriteTimeUtc.Ticks)"
    if($old[$key].Stamp -eq $stamp){$index[$key]=$old[$key];continue}
    $new++
    $lines=@(& rg --no-filename --no-heading -e '^(CORE lookup (ads/uk/tt_(silver|gold|bronze|retire|license_start)\.ads\r?$|uk/license/uklt[0-9]+|ttmode/ES/LicenseDetailRoot\.gpb)|CORE capture limit [0-9]+|Card op [56] .* result 153344|fault [a-f0-9]+|untranslated PC [a-f0-9]+|Local step [a-f0-9]+)' -- $file.FullName)
    if($LASTEXITCODE -gt 1){throw "No se pudo leer $key"}
    $lessons=@($lines|ForEach-Object {if($_ -match 'uklt100(\d\d)$'){[int]$Matches[1]}}|Select-Object -Unique)
    $errors=@($lines|ForEach-Object {if($_ -match '^(?:fault|untranslated PC|Local step) (\w+)'){$Matches[1]}}|Select-Object -Unique)
    $last=0
    $after=@(foreach($line in $lines){
        if($line -match 'uklt100(\d\d)$'){$last=[int]$Matches[1]}
        elseif($last -and $line -match '^(?:fault|untranslated PC) (\w+)'){"$last/$($Matches[1])"}
    })
    $last=0
    $signal=$null
    $attempts=@(foreach($line in $lines){
        if($line -match 'uklt100(\d\d)$'){$last=[int]$Matches[1];$signal=$null}
        elseif($last -and $line -match 'ads/uk/tt_(\w+)\.ads$'){
            $signal=@{Lesson=$last;Cue=$Matches[1];Saved=$false}
            $signal
        }elseif($signal -and $line -match '^Card op 6 '){$signal.Saved=$true}
    })
    $index[$key]=@{Stamp=$stamp;Lessons=$lessons;Errors=$errors;Attempts=$attempts
        Stops=$after;End=[bool]($lines -match '^CORE capture limit ')
        Read=[bool]($lines -match '^Card op 5 ');Write=[bool]($lines -match '^Card op 6 ')
        LicenseES=[bool]($lines -match 'ttmode/ES/LicenseDetailRoot')}
}
$index|ConvertTo-Json -Depth 6|Set-Content -LiteralPath $cache
function Get-CardDigest([string]$key,[string]$suffix){
    $base=if($key.StartsWith('desktop-')){"$key/PAL-Logs"}else{"$key-card"}
    $path=Join-Path $dir "$base/PAL-slot1.ttmc$suffix"
    if([IO.File]::Exists($path)){(Get-FileHash -LiteralPath $path).Hash}
}
$rows=foreach($n in 1..10){
    $found=@($index.Keys|Where-Object {$index[$_].Lessons -contains $n}|Sort-Object)
    $clean=@($found|Where-Object {$index[$_].End -and !$index[$_].Errors.Count})
    $fault=@($found|ForEach-Object {$index[$_].Stops}|Where-Object {$_ -like "$n/*"}|
        ForEach-Object {$_.Split('/')[1]}|Sort-Object -Unique)
    $chain=$null
    foreach($k in $found){
        if(!$index[$k].Write -or !$index[$k].End -or $index[$k].Errors.Count -or
           $index[$k].Lessons.Count -ne 1 -or !$index[$k].LicenseES){continue}
        $hash=Get-CardDigest $k ''
        $before=Get-CardDigest $k '.bak'
        if(!$hash -or !$before -or $before -eq $hash){continue}
        foreach($other in ($index.Keys|Sort-Object)){
            $item=$index[$other]
            if($other -eq $k -or !$item.Read -or !$item.LicenseES -or !$item.End -or $item.Errors.Count){continue}
            if((Get-CardDigest $other '.bak') -eq $hash){$chain="$k -> $other";break}
        }
        if($chain){break}
    }
    [pscustomobject]@{Novato=$n;Recurso=$found.Count;CierreLimpio=$clean.Count
        FallosTrasRecurso=($fault -join ',')
        GuardadoLeido=$chain;Referencia=($clean|Sort-Object|Select-Object -First 1)}
}
$rows|Export-Csv -LiteralPath (Join-Path $dir 'career-es-evidence.csv') -NoTypeInformation
"$($files.Count) trazas, $new nuevas o cambiadas. Cierre limpio no implica medalla."
$rows|Select-Object Novato,Recurso,CierreLimpio,FallosTrasRecurso,@{n='TarjetaReleida';e={[bool]$_.GuardadoLeido}}|Format-Table
$missing=@($rows|Where-Object {!$_.GuardadoLeido}|ForEach-Object {$_.Novato})
"Sin evidencia de escritura y lectura posterior en una ruta individual de Novato: $($missing -join ', ')"
'La tarjeta releída acredita persistencia del archivo. Medallas, desbloqueos y final requieren evidencia del juego.'
if($RequireNoviceSaves -and $missing.Count){throw 'Faltan guardados de Novato con lectura posterior.'}

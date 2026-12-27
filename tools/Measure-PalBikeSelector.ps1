#requires -Version 7.0
# Distinguish menu requests from bikes actually observed in a race.
param([string]$Build=(Join-Path $PSScriptRoot '../build'))
$ErrorActionPreference='Stop'
$positions=@{}
foreach($report in Get-ChildItem -LiteralPath $Build -Filter 'route-*-route.csv' -File){
    if($report.Name -notmatch '^route-(\d+)-(\d+)-[0-9a-f-]{36}-route\.csv$'){continue}
    $steps=[int]$Matches[2]
    $r=Import-Csv -LiteralPath $report.FullName
    if(!$r -or $r.Fault -or $r.RecompiledOnDemand -or $r.SelectedLoaded -ne 'True'){continue}
    if($report.Name -ne ([IO.Path]::GetFileNameWithoutExtension($r.Trace)+'-route.csv')){continue}
    $path=Join-Path $Build $r.Trace
    if(![IO.File]::Exists($path)){continue}
    $tap=0
    $seen=@{}
    foreach($line in [IO.File]::ReadLines($path)){
        if($line.StartsWith('Selector tap 1620 flip ')){++$tap}
        elseif($line.StartsWith('CORE lookup menu/tt') -and $line -match '^CORE lookup menu/(tt[a-z]{2}\d{4})$'){
            $seen[$tap]=$Matches[1]
        }
    }
    if($tap -ne $steps -or !$seen.Count){continue}
    $last=($seen.Keys|Measure-Object -Maximum).Maximum
    if($seen[[int]$last] -ne $r.Selector){continue}
    for($i=0;$i -le $steps;++$i){
        if(!$positions.ContainsKey($i)){$positions[$i]=@{Runs=0;Requests=0;Models=@{};Final=@{}}}
        $p=$positions[$i]
        $p.Runs++
        if($seen.ContainsKey($i)){$p.Requests++;$p.Models[$seen[$i]]=$true}
        if($i -eq $steps){$p.Final[$r.Selector]=$true}
    }
}
foreach($i in $positions.Keys|Sort-Object){
    $p=$positions[$i]
    [pscustomobject]@{Steps=$i;Runs=$p.Runs;RunsWithLookup=$p.Requests
        MenuModels=($p.Models.Keys|Sort-Object) -join ',';RaceModels=($p.Final.Keys|Sort-Object) -join ','}
}

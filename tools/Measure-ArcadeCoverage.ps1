#requires -Version 7.0
param([string]$Build=(Join-Path $PSScriptRoot '../build'))
$ErrorActionPreference='Stop'
# Only count distinct loaded pairs. Steering input is not proof of movement.
$reports=Get-ChildItem -LiteralPath $Build -Filter '*-route.csv' | Sort-Object LastWriteTime -Descending
$seen=@{}
foreach($report in $reports){
    $r=Import-Csv -LiteralPath $report.FullName
    if(!$r.Course -or !$r.Selector -or $r.SelectedLoaded -ne 'True' -or
       $r.Fault -or $r.RecompiledOnDemand -or !$r.Limit -or $r.Course.Contains(',')){continue}
    $key="$($r.Course)/$($r.Selector)"
    if($seen.ContainsKey($key)){continue}
    $base=[IO.Path]::GetFileNameWithoutExtension($r.Trace)
    if(![IO.File]::Exists((Join-Path $Build $r.Trace))){continue}
    $last=Join-Path $Build "$base-$([int]$r.Limit-1).bmp"
    if(![IO.File]::Exists($last) -or !(& (Join-Path $PSScriptRoot 'Test-FieldVisible.ps1') $last)){continue}
    $seen[$key]=$true
    [pscustomobject]@{
        Circuito=$r.Course
        Moto=$r.Selector
        MotoCargada=$true
        Fuente='Guion'
        VueltaVerificada=$false
        EntradaGiro=($r.Inputs -match 'steer -?[1-9]')
        UltimoFlip=[int]$r.Limit-1
        Traza=$r.Trace
    }
}

#requires -Version 7.0
# Isolate game failures so a single bad course cannot stop the remaining pairs.
param(
    [Parameter(Mandatory)][int[]]$Courses,
    [Parameter(Mandatory)][int[]]$Bikes,
    [ValidateRange(1,500)][int]$Count=5,
    [switch]$Extended,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$exe=Join-Path $root 'Tourist Trophy.exe'
$digest=(Get-FileHash -LiteralPath $exe).Hash
$build=Join-Path $root 'build'
$plan=@(& "$PSScriptRoot/Plan-PalArcade.ps1" -Courses $Courses -Bikes $Bikes -Count $Count -Extended:$Extended)
if($PlanOnly){$plan;return}
$failed=@()
foreach($route in $plan){
    $c=$route.CourseSteps
    $b=$route.BikeSteps
    $label=if($c -or $b){"route-$c-$b"}else{'tsukuba'}
    $old=@(Get-ChildItem -LiteralPath $build -Filter "$label-*.log" -Name)
    try{
        & "$PSScriptRoot/Test-ArcadeRoutes.ps1" -Courses $c -Bikes $b -Extended:$Extended
    }catch{
        $logs=Get-ChildItem -LiteralPath $build -Filter "$label-*.log" -File |
            Where-Object {$_.Name -notin $old -and $_.Name -notlike '*-times.log'}
        $fault=foreach($log in $logs){
            Select-String -LiteralPath $log.FullName -Pattern '^(fault |untranslated PC )' |
                Select-Object -First 1
        }
        if(!$fault){throw}
        $failed+=$label
        Write-Warning "$label $(@($fault)[0].Line)"
    }finally{
        if((Get-FileHash -LiteralPath $exe).Hash -ne $digest){throw 'Cambió el ejecutable principal'}
    }
}
if($failed.Count){throw "Fallos de juego en $($failed -join ', ')"}

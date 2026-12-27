#requires -Version 7.0
<#
.SYNOPSIS
Propone rutas de Arcade sin compilar ni ejecutar el juego.
.DESCRIPTION
Courses y Bikes son cantidades de pulsaciones desde la selección inicial.
Los nombres internos de los recursos pueden repetirse en varias posiciones.
Se consideran cargas con traza estática y captura final visible, sin inferir
conducción ni vueltas. Extended exige la prueba larga para omitir una pareja.
.EXAMPLE
$plan = @(./tools/Plan-PalArcade.ps1 -Courses (0..20) -Bikes (0..20) -Count 5)
if ($plan.Count) { ./tools/Test-ArcadeRoutes.ps1 -Courses $plan.CourseSteps -Bikes $plan.BikeSteps }
#>
param(
    [Parameter(Mandatory)][ValidateRange(0,100)][int[]]$Courses,
    [Parameter(Mandatory)][ValidateRange(0,500)][int[]]$Bikes,
    [ValidateRange(1,50601)][int]$Count=8,
    [switch]$Extended,
    [string]$Build=(Join-Path $PSScriptRoot '../build')
)
$ErrorActionPreference='Stop'
$done=@{}
$seenCourse=@{}
$seenBike=@{}
# Measure-ArcadeCoverage agrupa por IDs. Aquí cada par de índices cuenta
# por separado, de modo que partimos de los CSV de cada ejecución.
foreach($file in Get-ChildItem -LiteralPath $Build -Filter '*-route.csv' -File){
    if($file.Name -notmatch '^(route-(\d+)-(\d+)|tsukuba)-[0-9a-f-]{36}-route\.csv$'){continue}
    $c=[int]$Matches[2]
    $b=[int]$Matches[3]
    $base=$file.Name.Substring(0,$file.Name.Length-10)
    $rows=@(Import-Csv -LiteralPath $file.FullName)
    if($rows.Count -ne 1){continue}
    $r=$rows[0]
    if($r.Trace -ne "$base.log" -or $r.Fault -or $r.RecompiledOnDemand -or
       !$r.Course -or $r.Course.Contains(',') -or !$r.Selector -or
       $r.SelectedLoaded -ne 'True' -or $r.Selector -notin ($r.Loaded -split ',') -or
       $r.Limit -notmatch '^\d{1,6}$'){continue}
    $length=[int]$r.Limit-45*$c-75*$b
    if($length -lt 2591 -or ![IO.File]::Exists((Join-Path $Build $r.Trace))){continue}
    $shot=Join-Path $Build "$base-$([int]$r.Limit-1).bmp"
    if(![IO.File]::Exists($shot) -or !(& "$PSScriptRoot/Test-FieldVisible.ps1" $shot)){continue}
    $seenCourse[$c]=$true
    $seenBike[$b]=$true
    if(!$Extended -or $length -ge 2941){$done["$c-$b"]=$true}
}
Write-Verbose "Índices con carga previa en el archivo local de pruebas. Circuitos $($seenCourse.Count), motos $($seenBike.Count), parejas válidas $($done.Count)."
$courseList=$Courses | Sort-Object -Unique
$bikeList=$Bikes | Sort-Object -Unique
$end=if($Extended){2941}else{2591}
$candidates=foreach($c in $courseList){
    foreach($b in $bikeList){
        if(!$done["$c-$b"]){
            [pscustomobject]@{CourseSteps=$c; BikeSteps=$b; Fields=$end+45*$c+75*$b}
        }
    }
}
$ordered=@($candidates | Sort-Object Fields,CourseSteps,BikeSteps)
# Primero cubrir dos índices nuevos, después uno y finalmente parejas nuevas.
# El coste de navegación desempata en cada grupo.
$selected=0
$batchCourses=@{}
$batchBikes=@{}
foreach($priority in 2,1,0){
  # Entre opciones de igual cobertura, variar ambas selecciones en este lote.
  foreach($distinct in 2,1,0){
    foreach($option in $ordered){
        $c=$option.CourseSteps
        $b=$option.BikeSteps
        if($done["$c-$b"]){continue}
        if(([int](!$batchCourses[$c])+[int](!$batchBikes[$b])) -ne $distinct){continue}
        $newCourse=!$seenCourse[$c]
        $newBike=!$seenBike[$b]
        if(([int]$newCourse+[int]$newBike) -ne $priority){continue}
        [pscustomobject]@{
            CourseSteps=$c
            BikeSteps=$b
            NewCourseIndex=$newCourse
            NewBikeIndex=$newBike
            Fields=$option.Fields
        }
        $done["$c-$b"]=$true
        $batchCourses[$c]=$true
        $batchBikes[$b]=$true
        $seenCourse[$c]=$true
        $seenBike[$b]=$true
        if(++$selected -ge $Count){return}
    }
  }
}

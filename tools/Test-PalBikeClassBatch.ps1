#requires -Version 7.0
# Ejemplo: ./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 1,2 -BikeSteps 0,1,2 -PlanOnly
# Índices desde cero. El selector puede repetir la misma moto en varias posiciones.
param(
    # El selector PAL ES se detiene en la quinta categoría.
    [Parameter(Mandatory)][ValidateRange(0,4)][int[]]$ClassSteps,
    [ValidateRange(0,53)][int[]]$BikeSteps=@(0),
    [ValidateRange(1,270)][int]$Count=5,
    [switch]$PlanOnly,
    [switch]$RetryVerified
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root 'build'
$ledger=Join-Path $build 'pal-bike-class-races.csv'
$runner=Join-Path $PSScriptRoot 'Test-PalBikeClass.ps1'
$reader=Join-Path $PSScriptRoot 'Read-Route.ps1'
$previous=@{}
if(!$RetryVerified -and (Test-Path -LiteralPath $ledger)){
    foreach($row in (Import-Csv -LiteralPath $ledger)){
        $previous["$($row.ClassSteps)/$($row.BikeSteps)"]=$row
    }
}
function Test-BikeRaceEvidence($report,$limit){
    return ($report.Course -and $report.SelectedLoaded -and !$report.RecompiledOnDemand -and
        !$report.Fault -and $report.Limit -eq [string]$limit)
}
$remaining=$Count
$plan=@(
    :classes foreach($c in ($ClassSteps | Select-Object -Unique)){
        foreach($b in ($BikeSteps | Select-Object -Unique)){
            $route=& $runner -ClassSteps $c -Count ($b+1) -Race -PlanOnly
            $row=$previous["$c/$b"]
            if($row -and $row.Taps -eq $route.Taps -and $row.Trace -match '^menu-es-[a-f0-9-]+\.log$'){
                $trace=Join-Path $build $row.Trace
                if(Test-Path -LiteralPath $trace -PathType Leaf){
                    $saved=& $reader $trace
                    if($saved.Selector -eq $row.Selector -and (Test-BikeRaceEvidence $saved $route.Limit)){continue}
                }
            }
            [pscustomobject]@{ClassSteps=$c;BikeSteps=$b;Limit=$route.Limit;Taps=$route.Taps}
            $remaining--
            if(!$remaining){break classes}
        }
    }
)
if($PlanOnly){$plan;return}
if(!$plan.Count){Write-Host 'Sin rutas pendientes en la selección';return}
$exe=Join-Path $root 'Tourist Trophy.exe'
$digest=(Get-FileHash -LiteralPath $exe).Hash
$failed=@()
foreach($item in $plan){
    $c=$item.ClassSteps
    $b=$item.BikeSteps
    if(Get-Process coretest,'Tourist Trophy' -ErrorAction Ignore){throw 'Juego en uso'}
    try{
        $last=& $runner -ClassSteps $c -Count ($b+1) -Race |
            Where-Object {$_.Menu -eq 'Arcade'} | Select-Object -Last 1
        if($last.Field -ne ($item.Limit-1)){throw "Captura final ausente $c/$b"}
        $trace=$last.Capture -replace '-\d+\.bmp$','.log'
        $report=& $reader $trace
        if(!(Test-BikeRaceEvidence $report $item.Limit)){throw "Sin evidencia en $trace"}
        $record=[pscustomobject]@{
            ClassSteps=$c;BikeSteps=$b;Selector=$report.Selector;Course=$report.Course
            Trace=$report.Trace;Limit=$report.Limit;Taps=$item.Taps
        }
        $record | Export-Csv -LiteralPath $ledger -NoTypeInformation -Append
        $record
    }catch{
        if($_.Exception.Message -notmatch '(Fallo en |Carrera sin verificar en ).*menu-es-.*\.log'){throw}
        $failed+="$c/$b"
        Write-Warning $_.Exception.Message
    }finally{
        if((Get-FileHash -LiteralPath $exe).Hash -ne $digest){throw 'Cambió el ejecutable principal'}
    }
}
if($failed.Count){throw "Rutas pendientes de revisión $($failed -join ', ')"}

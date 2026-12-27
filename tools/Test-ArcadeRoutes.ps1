#requires -Version 7.0
param(
    [Parameter(Mandatory)][int[]]$Courses,
    [Parameter(Mandatory)][int[]]$Bikes,
    [switch]$CrossProduct,
    [switch]$Extended,
    [switch]$Repeat
)
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$driver=Join-Path $PSScriptRoot 'Test-Tsukuba.ps1'
if(!$CrossProduct -and $Courses.Count -ne $Bikes.Count){throw 'Se necesita una moto por circuito o CrossProduct'}
$seen=@{}
foreach($i in 0..($Courses.Count-1)){
    $c=$Courses[$i]
    $choices=if($CrossProduct){$Bikes}else{$Bikes[$i]}
    foreach($b in $choices){
        $key="$c-$b"
        if($seen.ContainsKey($key)){continue}
        $seen[$key]=$true
        $steer=if($c%2){18000}else{-16000}
        $at=2496
        $end=2591
        $shots=1750,2350,2495,2535,2590
        if($Extended){
            $at=2796
            $end=2941
            $shots=1750,2590,2695,2770,2835,2940
            if($c%2){$steer=16000}
        }
        $delay=$c*45+$b*75
        $label=if($c -or $b){"route-$key"}else{'tsukuba'}
        $existing=Get-ChildItem -LiteralPath $build -Filter "$label-*-route.csv" |
            Sort-Object LastWriteTime -Descending
        $skip=$false
        $pending=$null
        foreach($file in $existing){
            $r=Import-Csv -LiteralPath $file.FullName
            if($r.Fault -or $r.SelectedLoaded -ne 'True' -or
                $r.Limit -ne [string]($end+$delay)){continue}
            $inputs=if($Extended){"pad 2150 4096,pad 2404 4096,pad 2500 4096,steer $steer"}
                    else{"pad 2150 4096,pad 2404 4096,steer $steer,pad 2500 4096"}
            if($r.Inputs -ne $inputs){continue}
            $base=Join-Path $build ([IO.Path]::GetFileNameWithoutExtension($r.Trace))
            if(![IO.File]::Exists("$base.log") -or ![IO.File]::Exists("$base-times.log")){continue}
            $missing=@($shots|Where-Object {![IO.File]::Exists("$base-$($_+$delay).bmp")})
            if(!$missing.Count -and (& (Join-Path $PSScriptRoot 'Test-FieldVisible.ps1') "$base-$($delay+$end-1).bmp")){
                if($r.RecompiledOnDemand){$pending=$r}else{$skip=$true}
                break
            }
        }
        if($skip -and !$Repeat){Write-Host "Traza disponible $key $($r.Trace)";continue}
        if(Get-Process coretest -ErrorAction Ignore){throw 'Juego en uso'}
        $trial=$pending
        $argsRoute=@{CourseSteps=$c;BikeSteps=$b;Flips=$end;Throttle=$true;Steer=$steer;SteerAt=$at;Screenshots=$shots}
        if(!$pending){
            & $driver @argsRoute -RouteResult ([ref]$trial)
            $prefix=Join-Path $build ([IO.Path]::GetFileNameWithoutExtension($trial.Trace))
            $trial | Export-Csv -LiteralPath "$prefix-route.csv" -NoTypeInformation
        }
        if($trial.RecompiledOnDemand){
            $first=Join-Path $build ([IO.Path]::GetFileNameWithoutExtension($trial.Trace))
            Write-Host "Revalidando $key tras recompilar $($trial.RecompiledOnDemand)"
            & $driver @argsRoute -RouteResult ([ref]$trial) -CircuitBaseline "$first-times.log"
            if($trial.RecompiledOnDemand){throw "Persisten bloques pendientes en $key"}
            $second=Join-Path $build ([IO.Path]::GetFileNameWithoutExtension($trial.Trace))
            foreach($shot in $shots){
                $suffix="-$($shot+$delay).bmp"
                if((Get-FileHash -LiteralPath "$first$suffix").Hash -ne (Get-FileHash -LiteralPath "$second$suffix").Hash){
                    throw "Divergencia gráfica en $key flip $($shot+$delay)"
                }
            }
            Write-Host "Pasos y $($shots.Count) capturas coinciden en $key"
            $trial | Export-Csv -LiteralPath "$second-route.csv" -NoTypeInformation
        }
    }
}

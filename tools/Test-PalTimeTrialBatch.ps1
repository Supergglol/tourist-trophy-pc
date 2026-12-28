#requires -Version 7.0
# Pares explícitos de posiciones del selector. No asumir que las motos de
# Contrarreloj coinciden con las de 1 contra 1 en el mismo índice.
param(
    [Parameter(Mandatory)][ValidateRange(0,100)][int[]]$Courses,
    [Parameter(Mandatory)][ValidateRange(0,4)][int[]]$Classes,
    [Parameter(Mandatory)][ValidateRange(0,76)][int[]]$Bikes,
    [switch]$PlanOnly,[switch]$Repeat
)
$ErrorActionPreference='Stop'
if($Courses.Count -ne $Classes.Count -or $Courses.Count -ne $Bikes.Count){throw 'Se necesita una clase y una moto por pista.'}
$dir=Join-Path $PSScriptRoot '../build'
$ledger=Join-Path $dir 'time-trial-es.csv'
$driver=Join-Path $PSScriptRoot 'Test-PalTimeTrial.ps1'
$rows=@(if(!$Repeat -and (Test-Path -LiteralPath $ledger)){Import-Csv -LiteralPath $ledger})
$seen=@{}
$failed=@()
for($i=0;$i -lt $Courses.Count;$i++){
    $argsTrial=@{CourseSteps=$Courses[$i];ClassSteps=$Classes[$i];BikeSteps=$Bikes[$i];Short=$true}
    $key="$($Courses[$i])/$($Classes[$i])/$($Bikes[$i])"
    if($seen[$key]){continue}
    $seen[$key]=$true
    $plan=& $driver @argsTrial -PlanOnly
    $verified=$false
    foreach($row in $rows){
        if($row.Key -ne $key -or $row.Taps -ne $plan.Taps -or $row.Trace -notmatch '^menu-es-[a-f0-9-]{36}\.log$'){continue}
        $trace=Join-Path $dir $row.Trace
        $last=$trace -replace '\.log$',"-$($plan.Limit-1).bmp"
        if(![IO.File]::Exists($trace) -or ![IO.File]::Exists($last)){continue}
        $r=& "$PSScriptRoot/Read-Route.ps1" $trace
        if($r.Fault -or $r.RecompiledOnDemand -or !$r.SelectedLoaded -or $r.Limit -ne [string]$plan.Limit -or
           $r.Selector -ne $row.Moto -or $r.Course -ne $row.Circuito){continue}
        if((Select-String -LiteralPath $trace -Quiet -Pattern '^CORE lookup ES/TimeTrialRoot\.gpb$') -and
           (& "$PSScriptRoot/Test-FieldVisible.ps1" $last)){$verified=$true;break}
    }
    if($verified){continue}
    if($PlanOnly){[pscustomobject]@{Key=$key;Limit=$plan.Limit};continue}
    if(Get-Process coretest,ninja,'Tourist Trophy' -ErrorAction Ignore){throw 'Juego o compilación en curso'}
    try{
        $result=& $driver @argsTrial | Select-Object -Last 1
        if(!$result.Traza -or !(& "$PSScriptRoot/Test-FieldVisible.ps1" $result.Captura)){throw "Captura ausente o vacía en $key"}
        $entry=[pscustomobject]@{Key=$key;Circuito=$result.Circuito;Moto=$result.Moto
            Trace=[IO.Path]::GetFileName($result.Traza);Taps=$plan.Taps;VueltaVerificada=$false}
        $entry|Export-Csv -LiteralPath $ledger -NoTypeInformation -Append
        $entry
    }catch{
        if($_.Exception.Message -notmatch 'Fallo en |Carga de Contrarreloj|Captura ausente'){throw}
        $failed+=$key;Write-Warning $_.Exception.Message
    }
}
if($failed.Count){throw "Revisar $failed"}

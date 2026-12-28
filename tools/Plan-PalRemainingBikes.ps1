#requires -Version 7.0
# Una fila por posición observada y una propuesta de exploración por categoría.
# Una carga en cualquier circuito cubre el modelo, nunca demuestra conducción.
param(
    [string]$Build=(Join-Path $PSScriptRoot '../build'),
    [ValidateRange(0,4)][int[]]$ClassSteps=(0..4),
    [switch]$IncludeCovered
)
$ErrorActionPreference='Stop'
$coverage=@(& "$PSScriptRoot/Measure-ArcadeCoverage.ps1" -Build $Build)
$loaded=@{}
foreach($race in $coverage){$loaded[$race.Moto]=$true}
$evidence=@{}
$noLookup=@{}
function Add-PalObservation([int]$Class,[int]$Index,[string]$Model,[string]$Trace){
    $key="$Class/$Index"
    if(!$evidence.ContainsKey($key)){$evidence[$key]=@{}}
    $evidence[$key][$Model]=$Trace
}
# Las rutas normales siempre usan la primera cilindrada. Exigir un tap por paso.
$pattern='^(Selector tap 1620 flip |CORE lookup menu/tt|CORE capture limit |Test pad 1[1-9][0-9]{2} [1-9]|Test pad 1934 |Local step |fault |untranslated PC )'
$rg=Get-Command rg -CommandType Application -ErrorAction Ignore | Select-Object -First 1
function Read-PalBikeLines($file){
    if($rg){
        & $rg.Source --no-config --color never --no-heading -N -I -e $pattern -- $file
        if($LASTEXITCODE -gt 1){throw "No se pudo leer $file"}
    }else{
        Select-String -LiteralPath $file -Pattern $pattern | Select-Object -ExpandProperty Line
    }
}
if(0 -in $ClassSteps){
    foreach($race in $coverage){
        if($race.Traza -notmatch '^route-\d+-(\d+)-[a-f0-9-]{36}\.log$'){continue}
        $count=[int]$Matches[1]
        $index=0
        $found=@{}
        foreach($line in Read-PalBikeLines (Join-Path $Build $race.Traza)){
            if($line.StartsWith('Selector tap 1620 flip ')){$index++}
            elseif($line -match '^CORE lookup menu/(tt[a-z]{2}\d{4})$'){$found[$index]=$Matches[1]}
        }
        if($index -ne $count -or !$found.Count){continue}
        $last=($found.Keys | Sort-Object | Select-Object -Last 1)
        if($found[$last] -ne $race.Moto){continue}
        foreach($i in $found.Keys){Add-PalObservation 0 $i $found[$i] $race.Traza}
        if($last -lt $count){$noLookup["0/$count"]=$race.Traza}
    }
}
# En los guiones explícitos las pulsaciones se registran continuamente hasta 1935.
# Comprobar la secuencia completa de entrada a Arcade y asociar cada consulta
# a su propio desplazamiento, sin arrastrar modelos de posiciones anteriores.
foreach($log in Get-ChildItem -LiteralPath $Build -Filter 'menu-es-*.log' -File){
    if($log.Name -notmatch '^menu-es-[a-f0-9-]{36}\.log$'){continue}
    $lines=@(Read-PalBikeLines $log.FullName)
    if(!($lines -match '^CORE capture limit ') -or ($lines -match '^(fault |Local step |untranslated PC )')){continue}
    $buttons=@($lines -match '^Test pad \d+ [1-9]')
    $starts=@()
    $prev=-2
    foreach($button in $buttons){
        if($button -notmatch '^Test pad (\d+) (\d+)$'){continue}
        $field=[int]$Matches[1]
        if($field -gt 1935){break}
        if($field -ne $prev+1){$starts+="$field=$($Matches[2])"}
        $prev=$field
    }
    if($starts.Count -lt 4 -or ($starts[0..2] -join ',') -ne '1200=4096,1300=4096,1430=4096'){continue}
    $c=0
    while($starts[3+$c] -eq "$((1520+45*$c))=8"){$c++}
    $confirm=1570+45*$c
    if($c -notin $ClassSteps -or $starts[3+$c] -ne "$confirm=4096"){continue}
    $index=-1
    $next=$confirm
    $prev=-2
    foreach($line in $lines){
        if($line -match '^Test pad (\d+) (\d+)$'){
            $field=[int]$Matches[1]
            if($field -lt $confirm){continue}
            if($field -ge 1934){break}
            if($field -ne $prev+1){
                if($field -ne $next -or ($index -ge 0 -and $Matches[2] -ne '8')){break}
                $index++
                $next=$confirm+90+75*$index
            }
            $prev=$field
        }elseif($index -ge 0 -and $line -match '^CORE lookup menu/(tt[a-z]{2}\d{4})$'){
            Add-PalObservation $c $index $Matches[1] $log.Name
        }
    }
}
# El registro del lote conserva el destino final incluso fuera de la ventana
# del pad. Exigir coincidencia con la ruta generada y su captura validada.
$ledger=Join-Path $Build 'pal-bike-class-races.csv'
if([IO.File]::Exists($ledger)){
    foreach($row in Import-Csv -LiteralPath $ledger){
        if($row.ClassSteps -notmatch '^[0-4]$' -or $row.BikeSteps -notmatch '^([0-9]|[1-4][0-9]|5[0-3])$'){continue}
        $c=[int]$row.ClassSteps
        $i=[int]$row.BikeSteps
        if($c -notin $ClassSteps){continue}
        $match=$coverage | Where-Object {$_.Traza -eq $row.Trace -and $_.Moto -eq $row.Selector}
        if(!$match){continue}
        $plan=& "$PSScriptRoot/Test-PalBikeClass.ps1" -ClassSteps $c -Count ($i+1) -Race -PlanOnly
        if($row.Taps -eq $plan.Taps -and $match.UltimoFlip -eq $plan.Limit-1){
            Add-PalObservation $c $i $row.Selector $row.Trace
        }
    }
}
$planned=@{}
$rows=foreach($c in ($ClassSteps | Sort-Object -Unique)){
    $gap=$false
    for($i=0;$i -lt 54;$i++){
        $models=$evidence["$c/$i"]
        $stale=$noLookup["$c/$i"]
        if(!$models -and !$stale -and $gap){continue}
        $model=($models.Keys | Sort-Object) -join ','
        $status=if(!$models -and $stale){'Sin nueva consulta'}
            elseif(!$models){'Sin evidencia'}
            elseif($models.Count -gt 1){'Ambigua'}
            elseif($loaded[$model]){'Cargada'}
            elseif($planned[$model]){'Repetida'}
            else{$planned[$model]=$true;'Pendiente'}
        if($IncludeCovered -or $status -notin 'Cargada','Repetida','Sin nueva consulta'){
            [pscustomobject]@{
                ClassSteps=$c;BikeSteps=$i;Moto=$model;Estado=$status
                Traza=if($models){($models.Values | Sort-Object -Unique) -join ','}else{$stale}
            }
        }
        if(!$models){$gap=$true}
    }
}
$rows | Sort-Object @{Expression={$_.Estado -ne 'Pendiente'}},ClassSteps,BikeSteps

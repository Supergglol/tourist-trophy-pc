#requires -Version 7.0
param([ValidateRange(2125,10000)][int]$Flips=2350,[switch]$Window,
      [switch]$Fuji,[switch]$Throttle,[switch]$Brake,
      [ValidateRange(0,100)][int]$CourseSteps=0,
      [ValidateRange(0,500)][int]$BikeSteps=0,
      [string]$ExpectedCourse,[string]$ExpectedBike,
      [int[]]$Screenshots=@(),
      [ValidateRange(-32768,32767)][int]$Steer=0,
      [ValidateRange(2150,9999)][int]$SteerAt=2496,
      [string]$Baseline,[string]$CircuitBaseline,[ref]$RouteResult)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root 'build'
if(Get-Process coretest -ErrorAction Ignore){throw 'Ya hay un coretest activo'}
$custom=$CourseSteps -or $BikeSteps
if($custom -and $Fuji){throw 'Usa CourseSteps y BikeSteps sin Fuji'}
$delay=45*$CourseSteps+75*$BikeSteps
$limit=$Flips+$delay
$route=if($custom){"route-$CourseSteps-$BikeSteps"}elseif ($Fuji) { 'fuji' } else { 'tsukuba' }
$prefix=Join-Path $build ("$route-"+[guid]::NewGuid())
$trace="$prefix.log"
$timing=Join-Path $build 'pal-timing.log'
$settings=@{
    TT_TEST_FLIPS="$limit"; TT_TIMINGS='1'; TT_LOCAL_STEPS='180'; TT_PAD_SEQUENCE='1'
    TT_TEST_COURSE_STEPS="$CourseSteps"; TT_TEST_BIKE_STEPS="$BikeSteps"
    TT_FIELD_PREFIX=$prefix; TT_FIELD_LIST=$null
    TT_TEST_STEER=$null
    TT_LANGUAGE='es'; TT_MENU_TAPS=$null
    TT_TEST_STEER_AT="$SteerAt"
    TT_TRACE_WINDOW=$null; TT_CAPTURE_PAL=$null; TT_TEST_ALTERNATE=$null
    TT_TEST_THROTTLE=$null
    TT_TEST_BRAKE=$null
    TT_BIKE_SWEEP=$null; TT_AUTO_MENU=$null; TT_REPLAY_FLIP=$null; TT_VU_TRACE=$null; TT_AUDIO_TEST=$null
}
if($Screenshots.Count){
    $settings.TT_FIELD_LIST=($Screenshots|ForEach-Object {
        if($_ -lt 1660 -or $_ -ge $Flips){throw 'Captura fuera de la ruta'}
        $_+$delay
    }) -join ','
}
if ($Window) { $settings.TT_TRACE_WINDOW='1'; $settings.TT_CAPTURE_PAL='1' }
if ($Fuji) { $settings.TT_TEST_ALTERNATE='1' }
if ($Throttle) { $settings.TT_TEST_THROTTLE='1' }
if ($Steer) { $settings.TT_TEST_STEER="$Steer" }
if ($Brake) { $settings.TT_TEST_BRAKE='1' }
& (Join-Path $root 'dev.ps1') core-only
$saved=@{}
$offset=if ([IO.File]::Exists($timing)) { (Get-Item -LiteralPath $timing).Length } else { 0 }
try {
    foreach ($key in $settings.Keys) {
        $saved[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,($settings[$key] ?? [NullString]::Value))
    }
    Write-Host "Guion $route $trace"
    & (Join-Path $root 'InspectCore.ps1') -Build $build -TraceFile $trace | Out-Null
    if (!(Select-String -LiteralPath $trace -Quiet -Pattern "^CORE capture limit $limit$")) {
        throw "No se alcanzaron $limit flips"
    }
    foreach($n in $Screenshots){
        if(![IO.File]::Exists("$prefix-$($n+$delay).bmp")){throw "Falta la captura $n"}
    }
    $result=& (Join-Path $PSScriptRoot 'Read-Route.ps1') $trace
    if($Screenshots.Count){
        $lastShot=($Screenshots|Measure-Object -Maximum).Maximum+$delay
        if(!(& (Join-Path $PSScriptRoot 'Test-FieldVisible.ps1') "$prefix-$lastShot.bmp")){
            throw "Pantalla final casi negra en $prefix-$lastShot.bmp"
        }
    }
    if($result.Fault){throw $result.Fault}
    if($custom -and !$result.SelectedLoaded){throw 'La moto del selector no aparece en pista'}
    if($ExpectedBike -and $result.Selector -ne $ExpectedBike){throw "Selector: $($result.Selector)"}
    $course=if ($Fuji) { 'tt_new_fisco.ad' } else { 'tt_tsukuba.ad' }
    $required=@()
    if(!$custom){$required+="CORE lookup $course"}
    if($ExpectedCourse){$required+="CORE lookup $ExpectedCourse.ad"}
    if($ExpectedBike){$required+="CORE lookup $ExpectedBike.pat"}
    $assets=Select-String -LiteralPath $trace -Pattern '^CORE lookup tt\S+\.(ad|pat)$' |
        Select-Object -ExpandProperty Line -Unique
    $assets
    if(!($assets -match '\.ad$') -or !($assets -match '\.pat$')){throw 'Faltan recursos de pista o moto'}
    if ($Brake -and $Flips -gt 2404) { $required+='Test pad 2404 16384' }
    if ($Steer -and $Flips -gt $SteerAt) { $required+="Test steer $Steer" }
    if ($Fuji) { $required+='Test pad 1390 8','Test pad 1620 8' }
    $buttons=if ($Throttle) { 4096 } else { 0 }
    foreach ($n in 2150,2250,2400,2500) {
        if ($n -lt $Flips) { $required+="Test pad $n $buttons" }
    }
    foreach ($line in $required) {
        if (!(Select-String -LiteralPath $trace -Quiet -Pattern ('^'+[regex]::Escape($line)+'$'))) {
            throw "Falta en la traza de $route la línea $line"
        }
    }
} finally {
    foreach ($key in $saved.Keys) { [Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value)) }
    if ([IO.File]::Exists($timing) -and (Get-Item -LiteralPath $timing).Length -gt $offset) {
        $source=[IO.File]::OpenRead($timing)
        try {
            $source.Position=$offset
            $output=[IO.File]::Open("$prefix-times.log",'CreateNew')
            try { $source.CopyTo($output) } finally { $output.Dispose() }
        } finally { $source.Dispose() }
        Get-Content -LiteralPath $timing -Tail 1
    }
    if ([IO.File]::Exists($trace)) {
        Select-String -LiteralPath $trace -Pattern '^fault |untranslated PC |^CORE capture limit ' |
            Select-Object -Last 3 -ExpandProperty Line
    }
}
$measure=Join-Path $PSScriptRoot 'fliptrace/Measure-Flip.ps1'
$end=if ($Flips -ge 2150) { 2150 } else { 2100 }
if($custom){
    $start=[int](50*[math]::Ceiling((2200+$delay)/50))
    $last=$limit-$limit%50
    if($last -gt $start){& $measure "$prefix-times.log" $start $last -Baseline $CircuitBaseline}
} else {
# Collision fixes changed the EE path from flip 2000 onward. A comparison
# requires a trace from the same path. Preserve the strict checkpoint test.
& $measure "$prefix-times.log" 1650 $end -Baseline $Baseline
if ($Flips -ge 2250) {
    & $measure "$prefix-times.log" 2200 ($Flips - $Flips % 50) -Baseline $CircuitBaseline
}
}
if($null -ne $RouteResult){$RouteResult.Value=$result}
else{$result | Export-Csv -LiteralPath "$prefix-route.csv" -NoTypeInformation}

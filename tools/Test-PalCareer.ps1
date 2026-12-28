#requires -Version 7.0
param(
    [Parameter(Mandatory)][ValidateSet('N1','Tsukuba','Line','Challenge','Cup','N1Exit','N1Reload','N1Save','GarageES','N2','GarageN2','N2Save','Novice','N3')][string]$Route,
    [ValidateSet('es','en','fr','de','it')][string]$Language='es',
    [string]$SavedCard,
    [ValidateRange(1800,2750)][int]$BrakeAt=2556,
    [ValidateRange(1,10)][int]$Lesson=3,
    [ValidateRange(-32768,32767)][int]$Steer=0,
    [ValidateRange(3310,3670)][int]$From=3490,
    [ValidateRange(1,360)][int]$Duration=100,
    [ValidateRange(1230,100000)][int]$StepLimit=10000,
    [switch]$BeforeTurn,[switch]$PlanOnly,
    [switch]$Step,[switch]$StaticOnly,[switch]$Desktop,[switch]$Live,[switch]$ProbePad
)
$ErrorActionPreference='Stop'
if($BeforeTurn -and (!$Step -or $Route -ne 'Challenge')){throw 'BeforeTurn requiere Challenge -Step'}
if(!$Step -and $PSBoundParameters.ContainsKey('StepLimit')){throw 'StepLimit requiere Step'}
if($PlanOnly -and ($Desktop -or $Live -or $ProbePad)){throw 'PlanOnly requiere coretest'}
if($Language -ne 'es' -and $Route -ne 'Cup'){throw 'Language requiere Cup'}
if($PSBoundParameters.ContainsKey('BrakeAt') -and $Route -ne 'N2'){throw 'BrakeAt requiere N2'}
if($PSBoundParameters.ContainsKey('Lesson') -and $Route -ne 'Novice'){throw 'Lesson requiere Novice'}
if($Live -or $ProbePad){
    if($Route -ne "Challenge" -or $Step -or ($Live -and $ProbePad)){throw "Usa Challenge con Live o ProbePad"}
    $Desktop=$true
}
$argsPal=@{
    Languages='es'
    ResumeCard=$true
    StaticOnly=$StaticOnly
    CardCopy=Join-Path $PSScriptRoot '../build/PAL-test-first-save.ttmc'
}
if((Get-FileHash -LiteralPath $argsPal.CardCopy).Hash -ne '57B4698C5E1629E7C7E28EA0414B5AD0D2A74C8F62F231A37B48AC743019D55A'){
    throw 'La partida de referencia ha cambiado'
}
$start='680=2,740=4096,1520=4096'
if($Route -in 'N1Reload','GarageES','N2','GarageN2','N2Save','Novice','N3'){
    if(!$SavedCard -or !(Test-Path -LiteralPath $SavedCard -PathType Leaf)){throw 'Falta SavedCard'}
    $argsPal.CardCopy=$SavedCard
    $argsPal.Taps="700=1,765=4,850=4096,985=4096"
    $argsPal.Shots=675,755,840,970,1110,1230
    $end=1231
    if($Route -in 'GarageES','GarageN2'){
        $argsPal.Taps="$start,1660=4096,1800=4096"
        $argsPal.Shots=675,900,1510,1650,1780,1930
        $end=1931
    }
    if($Route -eq 'GarageN2'){
        $argsPal.Taps+=',1931=2,1970=4096,2010=2,2050=4096,2110=4096,2150=32768,2260=32768,2350=1,2415=4,2500=4096,2635=4096,2760=8'
        $argsPal.Shots+=1931,2010,2110,2350,2830
        $end=2831
    }
    if($Route -in 'Novice','N3'){
        for($i=1;$i -lt $Lesson;++$i){
            $at=1110+($i-1)*120
            $argsPal.Taps+=",$at=8"
            $argsPal.Shots+=($at+90)
        }
        $end=1231+($Lesson-1)*120
        $argsPal.Shots=($argsPal.Shots+($end-1)) | Sort-Object -Unique
        if($Route -eq 'N3'){
            if(!$PSBoundParameters.ContainsKey('Steer')){$Steer=25000}
            $argsPal.Taps+=",1470=4096,1730=4096,1910=4096:248,2158=4096:253:$Steer"
            $argsPal.Shots+=1700,1940,2150,2200,2300,2410
            $end=2411
        }
    }
    if($Route -in 'N2','N2Save'){
        $argsPal.Taps+=",1110=8,1250=4096,1510=4096,1690=4096:$($BrakeAt-1690),$BrakeAt=16384:$([Math]::Min(325,3050-$BrakeAt))"
        $argsPal.Shots+=1470,1700,2000,2350,2500,2605,2700,2800,2920,3050
        $argsPal.Shots=($argsPal.Shots+$BrakeAt) | Sort-Object -Unique
        $end=3051
        if($Route -eq 'N2Save'){
            $argsPal.Taps+=',3160=2,3210=4096,3380=4,3420=4096,3540=32768,3640=32768'
            $argsPal.Shots+=3160,3320,3540,3750
            $end=3751
        }
    }
}elseif($Route -eq 'Cup'){
    if($Language -ne 'es'){
        $argsPal.Languages=$Language
        $argsPal.CardCopy=Join-Path $PSScriptRoot "../build/PAL-slot1-$Language.ttmc"
    }
    $argsPal.Taps="$start,1645=8,1715=8,1820=4096,1940=4096,1990=4096,2050=4096,2180=4096,2320=4096,2600=4096,2670=4096:280"
    $argsPal.Shots=1820,1940,2050,2180,2320,2600,2800,2950
    $end=2951
}elseif($Route -eq 'Challenge'){
    $argsPal.Taps="$start,1645=8,1715=4096,1845=4096,1910=4096,1975=4096,2085=4096,2185=4096," +
        '2305=4096,2575=4096,2650=4096:250,2900=4096:200:18500,3105=4096,' +
        '3230=16384:67:23500,3297=0:13:24500,3310=16384:70:17000'
    $argsPal.Shots=1840,2080,2300,2570,2900,3100,3230,3310,3380
    $end=3381
    if($Live -or $ProbePad){
        $argsPal.Taps=$argsPal.Taps.Split(",2650=",[StringSplitOptions]::None)[0]
        $argsPal.Shots=2080,2570,2650,2710
        $end=2711
    }
}elseif($Route -in 'N1','N1Exit','N1Save'){
    if($Steer){throw 'La prueba de frenada usa dirección neutra'}
    $argsPal.Taps="$start,1660=4096,1800=4096,1940=4096,2080=4096,2250=4096:1435,3685=16384:355,4400=2,4460=4096,4690=8,4725=8,4760=8,4795=8,4830=8,4865=8,4900=8,4935=8,4970=8,5030=4096"
    $argsPal.Shots=2300,3600,4000,5230
    $end=5231
    if($Route -in 'N1Exit','N1Save'){
        $argsPal.Taps+=',5231=8192,5500=8192,5570=16,5640=1,5710=4096,5790=8192,5830=1,5860=4096,5930=2,5955=2,5980=4096'
        $argsPal.Shots+=5930,6040,6200
        $end=6201
        if($Route -eq 'N1Save'){
            $argsPal.Taps+=',6200=4,6250=4096,6370=8192,6680=4,6740=4096,6870=32768,6940=32768,7060=32768'
            $argsPal.Shots+=6370,6940,7060,7170
            $end=7171
        }
    }
}else{
    $garage='1645=8,1715=8,1815=2,1885=2,1955=4,2025=4096,2105=4,2135=4,2175=8,2205=8,2235=8,2265=8,2295=8,2325=8,2395=8,2465=8,2500=4096'
    $course='2560=4,2605=4,2635=4,2665=4,2725=4096,2855=4096,2910=4096,2975=2,3030=4096,3075=4096,3215=4096'
    $argsPal.Taps="$start,$garage,$course,3310=4096:470,$From=4096:${Duration}:$Steer"
    $argsPal.Shots=1710,2100,2850,3210,3490,3570,3670,3780
    $end=3781
    if($Route -eq 'Line'){
        $argsPal.Taps="$start,$garage,$course,3310=4096:470,3470=4096:145:18000," +
            '3781=16384:48:31000,3829=0:71:31000,3990=4096:110:22000,4100=4096:90:-17000,' +
            '4330=4096:120:11300,4450=4096:100:21500,4550=4096:100:18200,' +
            '4650=4096:42:-16000,4692=4096:98,4790=4096:20:-14000,4810=4096:150'
        $argsPal.Shots+=3781,4100,4330,4550,4650,4790,4960
        $end=4961
    }
}
$argsPal.Limit=$end
if($BeforeTurn){
    $argsPal.Taps=$argsPal.Taps.Split(',2900=',[StringSplitOptions]::None)[0]
    $argsPal.Shots=@($argsPal.Shots|Where-Object {$_ -lt 2900})+2899
    $end=2900
}
if($Step){
    if($StepLimit -le $end){throw 'StepLimit debe superar el campo de pausa'}
    $argsPal.PauseField=$end
    $argsPal.Limit=$StepLimit
}
if($PlanOnly){return [pscustomobject]$argsPal}
if(!$Desktop){
    & "$PSScriptRoot/Test-PalMenus.ps1" @argsPal
    return
}
if($Step){throw 'Step requiere coretest'}
$root=Split-Path -Parent $PSScriptRoot
$test=Join-Path $root "build/desktop-$Route-$([guid]::NewGuid())"
$logs=Join-Path $test 'PAL-Logs'
[void][IO.Directory]::CreateDirectory($logs)
$exe=Join-Path $test 'Tourist Trophy.exe'
Copy-Item -LiteralPath (Join-Path $root 'Tourist Trophy.exe') -Destination $exe
Copy-Item -LiteralPath $argsPal.CardCopy -Destination (Join-Path $logs 'PAL-slot1.ttmc')
Write-Host $test
$settings=@{
    TT_TEST_FLIPS="$end"; TT_MENU_TAPS=$argsPal.Taps; TT_RESUME_TEST='1'
    TT_LANGUAGE=$Language; TT_FIELD_LIST=$argsPal.Shots -join ','; TT_FIELD_PREFIX='career'
}
$saved=@{}
try{
    foreach($key in $settings.Keys){
        $saved[$key]=[Environment]::GetEnvironmentVariable($key)
        [Environment]::SetEnvironmentVariable($key,$settings[$key])
    }
    $mode=if($Live){"--career-live"}elseif($ProbePad){"--career-probe"}else{"--career-test"}
    & $exe $mode (Join-Path $root 'Tourist Trophy TRRS.iso') | Out-Null
    if($LASTEXITCODE){throw "Salida $LASTEXITCODE"}
    if($Live){return}
    $log=Join-Path $logs 'desktop-boot.log'
    if(!(Select-String -LiteralPath $log -Quiet -Pattern "^CORE capture limit $end$")){throw 'Falta fin de prueba'}
    foreach($shot in $argsPal.Shots){
        if(![IO.File]::Exists((Join-Path $logs "career-$shot.bmp"))){throw "Falta $shot"}
    }
    if($Route -in 'N1Reload','N1Save','N1Exit'){
        & "$PSScriptRoot/Check-PalN1.ps1" -Route $Route -Logs $logs
    }
    if($Route -in 'GarageN2','N2','N2Save','Novice','N3'){
        foreach($screen in 'LicenseRoot','LicenseDetailRoot'){
            if(!(Select-String -LiteralPath $log -Quiet -Pattern "^CORE lookup ttmode/ES/$screen\.gpb$")){
                throw "No se alcanzó $screen en español"
            }
        }
        if($Route -eq 'GarageN2' -and !(Select-String -LiteralPath $log -Quiet -Pattern '^CORE lookup ttmode/ES/MachineListRoot\.gpb$')){
            throw 'Falta Tus motos'
        }
        if($Route -in 'N2','N2Save' -and !(Select-String -LiteralPath $log -Quiet -Pattern '^CORE lookup tt_testcourse_500m\.ad$')){
            throw 'Falta la pista de frenada'
        }
        if($Route -eq 'N2Save' -and !(Select-String -LiteralPath $log -Quiet -Pattern '^Card op 6 .* result 153344$')){
            throw 'Falta escritura de partida'
        }
        $before=(Get-FileHash -LiteralPath (Join-Path $logs 'PAL-slot1.ttmc.bak')).Hash
        $silver1='B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253'
        $silver2='1F59ECEB9DD52ACCB470619440FE19EB68536F7313948FF9A70BA3D7907A4016'
        if($Route -eq 'N2Save' -and $before -eq $silver1){
            $result=(Get-FileHash -LiteralPath (Join-Path $logs 'career-3540.bmp')).Hash
            if($result -ne 'C204827AEB749476173646517912FBB6DB71DB497F07578D2276C5D0DC1B5898'){
                throw 'N2 distinta de la captura de plata de 18,459 s'
            }
            if((Get-FileHash -LiteralPath (Join-Path $logs 'PAL-slot1.ttmc')).Hash -ne $silver2){
                throw 'Tarjeta N2 distinta de la referencia. Revisar la recarga.'
            }
        }
        if($Route -in 'Novice','N3' -and $Lesson -ge 2 -and $before -eq $silver2){
            $result=(Get-FileHash -LiteralPath (Join-Path $logs 'career-1200.bmp')).Hash
            if($result -ne '3C367F1C5F64AFF1BD540DED8F2B19F1C99797E8E02F0D316B7388DAFED27984'){
                throw 'Recarga distinta de la ficha verificada con dos platas'
            }
        }
    }
    if($ProbePad){ & "$PSScriptRoot/Check-PalHandoff.ps1" -Logs $logs -RequireImmediate }
    if($Route -eq 'Cup'){
        $region=@{es='ES';en='GB';fr='FR';it='IT';de='DE'}[$Language]
        if(!(Select-String -LiteralPath $log -Quiet -Pattern "^CORE lookup $region/TopRoot\.gpb$")){throw "Falta idioma $region"}
        if(Select-String -LiteralPath $log -Quiet -Pattern '^(fault |untranslated PC |Local step )'){throw 'Fallo en ruta estática'}
        foreach($resource in "tt/$region/display.gpb",'tt_grandvalley_east.ad','tt_uk_race09.adm'){
            if(!(Select-String -LiteralPath $log -Quiet -Pattern ('^CORE lookup '+[regex]::Escape($resource)+'$'))){
                throw "Falta recurso de carrera $resource"
            }
        }
        Write-Host "Cup $region Grand Valley East"
    }
    Write-Host "EXE $Route OK $end"
}finally{
    foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
}

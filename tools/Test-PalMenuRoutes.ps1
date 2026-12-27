#requires -Version 7.0
param(
    [ValidateSet('World','Options','Split','SplitRace','SplitDrive')][string]$Route='Options',
    [string]$SavedCard=(Join-Path $PSScriptRoot '../build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc'),
    [string]$AuditRun
)
$ErrorActionPreference='Stop'
# Use a copy of the two-silver Spanish profile. Fields correspond to
# observed menu transitions. No screenshots or saves are shipped.
$second=$null
switch($Route){
    World {
        $taps='700=32768,840=32768,905=4,952=4096,1060=4096,1140=32768,1215=8,1250=4096,1285=32768,1325=4096,1440=8,1485=4096,1530=32768,1610=8,1650=4096,1690=0,1750=4096,1810=32768,1845=32768,1880=4096,1985=32768,2040=4,2090=4096,2160=32768,2260=8,2300=8,2340=8,2380=4096,2450=8,2500=8,2560=4096,2620=32768,2720=8,2750=32768,2850=8,2890=8,2960=32768,3015=4096,3180=2,3220=4096,3310=1,3340=4096,3390=2,3420=2,3440=4096,3480=32768,3520=4096,3610=2,3650=4096'
        $shots=1060,1140,1530,1750,1810,2160,2450,2620,3180,3310,3390,3480,3760
        $roots='ttmode/PhotoMode','labomode/Photo','labomode/LoadReplay','ttmode/CourseEntry','ttmode/Closet','labomode/ReplayTheater','slide/Music'
    }
    Options {
        $taps='700=32768,755=4096,940=2,980=2,1020=2,1070=4096,1180=4096,1240=32768,1275=8,1305=4096,1350=32768,1385=8,1415=4096,1460=32768,1495=8,1525=4096,1570=32768,1605=8,1635=4096,1680=32768,1715=2,1745=4096,1790=32768,1825=4,1855=4096,1900=32768,1935=4,1965=4096,2010=32768,2045=4,2075=4096,2120=32768,2155=4,2185=4096,2230=32768,2265=2,2295=4096,2340=32768,2375=8,2405=4096,2450=32768,2485=8,2515=4096,2560=32768,2595=8,2625=4096,2670=32768,2710=32768,2810=2,2850=4096,2960=2,3000=4096,3080=32768,3130=2,3170=4096,3250=32768,3340=2,3380=1,3415=1,3450=1,3490=4096,3580=2,3620=4096,3670=2,3705=4096'
        $shots=1180,1240,1350,1460,1570,1680,1790,1900,2010,2120,2230,2340,2450,2560,2670,3080,3250,3620,3670,3750
        $roots=@('Option','Race','Replay','Screen','Color','Sound','Keyconfig','Controller','SplitBattle','Arcade','Album','Misc','Unit','Language') | ForEach-Object {"option/$_"}
        $roots+='arcade/Credit','slide/Music'
    }
    {$_ -in 'Split','SplitRace','SplitDrive'} {
        $taps='700=32768,755=4096,940=1,990=4096,1040=8,1080=8,1120=8,1160=4096,1260=4096,1380=4096,1530=4096,1600=4096,1660=4096,1790=4096,1910=4096,2020=8,2080=4096,2150=4096,2210=4096,2290=4096,2410=32768,2500=4096,2620=32768,2700=4,2730=4096,2840=32768,2940=4,2980=4096,3100=32768,3200=4,3240=4096'
        $shots=1910,2050,2290,2410,2500,2730,2840,2980,3100,3240,3350
        $roots='arcade/Course','arcade/Split','arcade/Car'
        if($Route -eq 'SplitRace'){
            $taps=($taps -split '2410=32768')[0]+'2410=4096,2810=4096:140'
            $second='2810=8192:60:-18000,2890=4096:80:16000'
            $shots=2410,2600,2820,2970
        }elseif($Route -eq 'SplitDrive'){
            $taps=($taps -split '2410=32768')[0]+'2410=4096,2810=4096:750,3580=16'
            $second='3060=4096:460,3520=16384:50'
            $shots=2820,3100,3300,3500,3575,3630
        }
    }
}
$prefix=$null
if($AuditRun){
    if($AuditRun -notmatch '^menu-es-[0-9a-f-]{36}$'){throw 'Identificador de prueba incorrecto'}
    $prefix=Join-Path $PSScriptRoot "../build/$AuditRun"
}else{
    if((Get-FileHash -LiteralPath $SavedCard).Hash -ne '1F59ECEB9DD52ACCB470619440FE19EB68536F7313948FF9A70BA3D7907A4016'){throw 'Perfil ES de dos platas requerido'}
    $extra=@{}
    if($second){$extra.TapsP2=$second}
    & "$PSScriptRoot/Test-PalMenus.ps1" -Languages es -ResumeCard -StaticOnly -CardCopy $SavedCard -Taps $taps -Shots $shots -Limit ($shots[-1]+1) -RunPrefix ([ref]$prefix) @extra
}
$seen=Select-String -LiteralPath "$prefix.log" -Pattern '^CORE lookup [^/]+/ES/.*Root\.gpb$' | Select-Object -ExpandProperty Line -Unique
if($second){
    $events=@('J1 flip 2810 buttons 49151 LX 128')
    if($Route -eq 'SplitRace'){
        $events+='J2 flip 2810 buttons 57343 LX 57','J2 flip 2890 buttons 49151 LX 190'
    }else{
        $events+='J2 flip 3060 buttons 49151 LX 128','J2 flip 3520 buttons 32767 LX 128','J1 flip 3580 buttons 65527 LX 128'
    }
    foreach($event in $events){
        if(!(Select-String -LiteralPath "$prefix.log" -SimpleMatch "Test DBC $event" -Quiet)){throw "Falta $event"}
    }
}
foreach($root in $roots){
    $path=$root.Replace('/','/ES/')
    if("CORE lookup ${path}Root.gpb" -notin $seen){throw "Falta $path"}
}
foreach($n in $shots){
    if(![IO.File]::Exists("$prefix-$n.bmp") -and ![IO.File]::Exists("$prefix-step-$n.bmp")){throw "Falta captura $n"}
}
$fault=Select-String -LiteralPath "$prefix.log" -Pattern '^(fault |Local step |untranslated PC )' | Select-Object -First 1
if($fault){Write-Warning $fault.Line}
[pscustomobject]@{Route=$Route; Resources=$roots.Count; Captures=$shots.Count; CleanExit=(!$fault -and (Select-String -LiteralPath "$prefix.log" -Quiet -Pattern '^CORE capture limit ')); Prefix=$prefix}

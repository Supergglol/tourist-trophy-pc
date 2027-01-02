#requires -Version 7.0
param(
    [ValidateSet('en','fr','de','it','es')][string[]]$Languages=@('en','fr','de','it','es'),
    [ValidatePattern('^\d+=\d+(:\d+(:-?\d+)?)?(,\d+=\d+(:\d+(:-?\d+)?)?)*$')][string]$Taps='1150=2,1200=4096',
    [ValidateRange(1230,100000)][int]$Limit=1500,
    [int[]]$Shots=@(489,1174,1290,1499),
    [switch]$Card,[switch]$ResumeCard,[switch]$SeparateProfiles,
    [string]$CardCopy,
    [switch]$StaticOnly,
    [switch]$DebugExam,
    [ValidateRange(0,99999)][int]$PauseField=0,
    [ref]$RunPrefix,
    [ValidatePattern('^\d+=\d+(:\d+(:-?\d+)?)?(,\d+=\d+(:\d+(:-?\d+)?)?)*$')][string]$TapsP2
)
$ErrorActionPreference='Stop'
if($DebugExam -and (!$CardCopy -or !$ResumeCard -or !$StaticOnly -or $SeparateProfiles)){
    throw 'DebugExam requiere una copia aislada de tarjeta y -ResumeCard -StaticOnly'
}
foreach($tap in @($Taps,$TapsP2) -split ',' | Where-Object {$_}){
    $axis=[int](($tap -split '[=:]')[3])
    if($axis -lt -32768 -or $axis -gt 32767){throw 'Eje fuera de rango'}
}
$root=Split-Path -Parent $PSScriptRoot
$build=Join-Path $root 'build'
if($PauseField -and ($PauseField -lt 550 -or $PauseField -ge $Limit -or $Languages.Count -ne 1)){throw 'Pausa fuera de rango o varios idiomas'}
$regions=@{en='GB';fr='FR';de='DE';it='IT';es='ES'}
foreach($shot in $Shots){if($shot -lt 1 -or $shot -ge $Limit){throw "Captura fuera de rango $shot"}}
foreach($language in $Languages){
    if(Get-Process coretest,'Tourist Trophy' -ErrorAction Ignore){throw 'Juego en uso'}
    & (Join-Path $root 'dev.ps1') core-only
    $kind=if($DebugExam){'debug-exam'}else{'menu'}
    $prefix=Join-Path $build "$kind-$language-$([guid]::NewGuid())"
    if($RunPrefix){$RunPrefix.Value=$prefix}
    $cardDir=$null
    if($CardCopy){
        if(!$ResumeCard -or $SeparateProfiles){throw 'CardCopy requiere ResumeCard sin SeparateProfiles'}
        $cardDir="$prefix-card"
        [void][IO.Directory]::CreateDirectory($cardDir)
        Copy-Item -LiteralPath $CardCopy -Destination (Join-Path $cardDir 'PAL-slot1.ttmc')
    }
    $settings=@{
        TT_DEBUG_EXAM=if($DebugExam){'1'}else{$null}
        TT_TEST_CARD_DIR=$cardDir
        TT_LANGUAGE=$language; TT_MENU_TAPS=$Taps; TT_TEST_FLIPS="$Limit"
        TT_MENU_TAPS_P2=if($TapsP2){$TapsP2}else{$null}
        TT_PAUSE_FIELD=if($PauseField){"$PauseField"}else{$null}
        TT_CARD=if($Card -or $ResumeCard){'1'}else{$null}
        TT_CARD_PROFILE=if($SeparateProfiles){$language}else{$null}
        TT_RESUME_TEST=if($ResumeCard){'1'}else{$null}
        TT_TIMINGS='1'; TT_PAD_SEQUENCE='1'
        TT_LOCAL_STEPS=if($StaticOnly){$null}else{'180'}
        TT_FIELD_LIST=$Shots -join ','; TT_FIELD_PREFIX=$prefix
        TT_TEST_COURSE_STEPS='0'; TT_TEST_BIKE_STEPS='0'
        TT_AUDIO_TEST=$null; TT_TEST_ALTERNATE=$null; TT_AUTO_MENU=$null
        TT_TEST_THROTTLE=$null; TT_TEST_BRAKE=$null; TT_TEST_STEER=$null
    }
    $saved=@{}
    try{
        foreach($key in $settings.Keys){
            $saved[$key]=[Environment]::GetEnvironmentVariable($key)
            [Environment]::SetEnvironmentVariable($key,($settings[$key] ?? [NullString]::Value))
        }
        Write-Host "$prefix $Taps"
        & (Join-Path $root 'InspectCore.ps1') -Build $build -TraceFile "$prefix.log" | Out-Null
        $region=$regions[$language]
        $screen=if($Card -or $ResumeCard){'(CheckRoot|MovieRoot)'}else{'TopRoot'}
        $end=$Limit
        if($PauseField){
            $stopLine=Select-String -LiteralPath "$prefix.log" -Pattern '^PAL step stop (\d+)$'
            if($stopLine){$end=[int]$stopLine.Matches[0].Groups[1].Value}
        }
        foreach($pattern in @("^CORE capture limit $end$","^CORE lookup $region/$screen\.gpb$")){
            if(!(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern $pattern)){throw "Falta $pattern en $prefix.log"}
        }
        if(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern '^(fault |untranslated PC )'){throw "Fallo en $prefix.log"}
        foreach($shot in $Shots){if(![IO.File]::Exists("$prefix-$shot.bmp")){throw "Falta $shot"}}
        Select-String -LiteralPath "$prefix.log" -Pattern "^CORE lookup $region/.*Root\.gpb$|^Local step " |
            Select-Object -ExpandProperty Line -Unique | Select-Object -Last 10
    }finally{
        foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,($saved[$key] ?? [NullString]::Value))}
    }
}

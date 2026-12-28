#requires -Version 7.0
# Arcade ES sin tarjeta. Verificar el icono antes de contar la ruta.
param(
    [ValidateRange(0,100)][int]$CourseSteps=0,
    [ValidateRange(0,4)][int]$ClassSteps=0,
    [ValidateRange(0,76)][int]$BikeSteps=0,
    [switch]$Short,
    [switch]$Step,
    [ValidateRange(1851,100000)][int]$StepLimit=10000,
    [switch]$PlanOnly
)
$ErrorActionPreference='Stop'
if($Step -and $Short){throw 'Elige -Step o -Short.'}
if(!$Step -and $PSBoundParameters.ContainsKey('StepLimit')){throw 'StepLimit requiere Step'}
$delay=45*($CourseSteps+$ClassSteps)+75*$BikeSteps
if(!$Step -and $delay -gt $(if($Short){7320}else{6079})){
    throw 'La ruta supera el límite de 10000 campos. Reduce los desplazamientos.'
}
$argsMenu=@{
    Languages='es'; StaticOnly=$true
    Taps='1200=4096,1290=8,1340=8,1390=4096,1520=4096,1660=4096,1750=4096'
    Shots=1289,1389,1519,1659,1749,1849
    Limit=1850
}
if($Step){$argsMenu.PauseField=1850;$argsMenu.Limit=$StepLimit}
elseif($Short){
    # Mismo inicio, 440 campos de aceleración. No acredita vuelta ni resultado.
    $argsMenu.Taps+=',1855=4096,1935=4096,2025=4096,2210=4096,2240=4096:440'
    $argsMenu.Shots+=2440,2679
    $argsMenu.Limit=2680
}
else{
    # Entradas observadas en una ejecución por pasos. No acreditan una vuelta.
    $argsMenu.Taps+=',1855=4096,1935=4096,2025=4096,2210=4096,2240=4096:200,2440=4096:160,2600=4096:130:25000'
    $argsMenu.Taps+=',2730=16384:85:17000,2815=4096:45:16000,2980=4096:70,3050=4096:120:23000,3170=0:80:11000'
    $argsMenu.Taps+=',3250=4096:45:15000,3295=4096:85:-10000,3380=4096:100:-15500,3480=4096:120:-18000'
    $argsMenu.Taps+=',3600=4096:60:19000,3662=16,3715=2,3760=4096'
    $argsMenu.Shots+=2440,2730,2860,3050,3600,3710,3920
    $argsMenu.Limit=3921
}
if($delay){
    # 1519, 1659 y 1749 muestran circuito, cilindrada y moto en la traza base.
    $taps=@($argsMenu.Taps -split ',')
    foreach($stage in @(
        @{Start=1490;Steps=$CourseSteps;Interval=45},
        @{Start=1610+45*$CourseSteps;Steps=$ClassSteps;Interval=45},
        @{Start=1710+45*($CourseSteps+$ClassSteps);Steps=$BikeSteps;Interval=75}
    )){
        if(!$stage.Steps){continue}
        $shift=$stage.Steps*$stage.Interval
        $taps=@(foreach($tap in $taps){
            $at,$value=$tap -split '=',2
            if([int]$at -ge $stage.Start){"$([int]$at+$shift)=$value"}else{$tap}
        })
        for($i=0;$i -lt $stage.Steps;$i++){$taps+="$($stage.Start+$i*$stage.Interval)=8"}
        $argsMenu.Shots=@(foreach($shot in $argsMenu.Shots){
            if($shot -ge $stage.Start){$shot+$shift}else{$shot}
        })
    }
    $argsMenu.Taps=($taps | Sort-Object {[int]($_ -split '=')[0]}) -join ','
    if($Step){$argsMenu.PauseField+=$delay}else{$argsMenu.Limit+=$delay}
}
if($Step -and $argsMenu.PauseField -ge $StepLimit){throw 'Pausa fuera del límite de la sesión.'}
if($PlanOnly){return [pscustomobject]$argsMenu}
$prefix=''
& "$PSScriptRoot/Test-PalMenus.ps1" @argsMenu -RunPrefix ([ref]$prefix)
if(!$Step){
    $assets=@('ES/TimeTrialRoot.gpb')
    if(!$CourseSteps){$assets+='tt_tsukuba.ad'}
    if(!$ClassSteps -and !$BikeSteps){$assets+='open/ttya0008.pat'}
    foreach($asset in $assets){
        if(!(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern ('^CORE lookup '+[regex]::Escape($asset)+'$'))){
            throw "Falta $asset en $prefix.log"
        }
    }
    if($delay -or $Short){
        $hits=Select-String -LiteralPath "$prefix.log" -Pattern '^CORE lookup (menu/tt[a-z]{2}\d{4}|tt\S+\.ad|open/tt[a-z]{2}\d{4}\.pat)$','^Local step '
        $lines=@($hits.Line)
        $models=@($lines -match '^CORE lookup menu/' -replace '^CORE lookup menu/','')
        $courses=@($lines -match '\.ad$' -replace '^CORE lookup |\.ad$','' | Select-Object -Unique)
        if(!$models.Count -or $courses.Count -ne 1 -or $lines -match '^Local step ' -or
           $lines -notcontains "CORE lookup open/$($models[-1]).pat"){
            throw "Carga de Contrarreloj sin verificar en $prefix.log"
        }
        [pscustomobject]@{
            CourseSteps=$CourseSteps;ClassSteps=$ClassSteps;BikeSteps=$BikeSteps
            Circuito=$courses[0];Moto=$models[-1];Traza="$prefix.log"
            Captura="$prefix-$($argsMenu.Shots[-1]).bmp";VueltaVerificada=$false
        }
    }
}

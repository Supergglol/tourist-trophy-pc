#requires -Version 7.0
<#
Prueba técnica N10 en una tarjeta desechable. El núcleo solo presenta
bronce al predicado de acceso. No concede medallas ni certifica progreso.
#>
param([string]$Card,[switch]$Control,[string]$ReviewRun)
$ErrorActionPreference='Stop'
$reference=!$Card
if(!$Card){
    $last=Import-Csv -LiteralPath "$PSScriptRoot/novice-medals.csv" | Select-Object -Last 1
    $Card=Join-Path $PSScriptRoot "../build/$($last.Save)-card/PAL-slot1.ttmc"
}
$hash=(Get-FileHash -LiteralPath $Card).Hash
if($reference -and $hash -ne $last.CardHash){throw 'La tarjeta de referencia ha cambiado'}
$taps=@('700=1','765=4','850=4096','985=4096')
foreach($i in 1..9){$taps+="$((990+120*$i))=8"}
$taps+='2311=4096'
$limit=2541
$shots=@(2310,2540)
if(!$Control){
    $taps+='2571=4096','2790=16'
    $limit=2901
    $shots+=2780,2900
}
$prefix=$null
if($ReviewRun){
    $kind=if($Control){'menu'}else{'debug-exam'}
    if($ReviewRun -notmatch "^$kind-es-[a-f0-9-]{36}$"){throw 'Traza incompatible'}
    $prefix=Join-Path $PSScriptRoot "../build/$ReviewRun"
    if(!(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern "^CORE capture limit $limit$") -or
        (Select-String -LiteralPath "$prefix.log" -Quiet -Pattern '^(fault |untranslated PC |Local step |Card op 6 )')){
        throw "Traza incompleta o con incidencias $ReviewRun"
    }
    foreach($shot in $shots){
        if(!(Test-Path -LiteralPath "$prefix-$shot.bmp" -PathType Leaf)){throw "Falta la captura $shot"}
    }
}else{
    & "$PSScriptRoot/Test-PalMenus.ps1" -Languages es -ResumeCard -StaticOnly -CardCopy $Card -DebugExam:(!$Control) -RunPrefix ([ref]$prefix) -Taps ($taps -join ',') -Limit $limit -Shots $shots
}
foreach($path in $Card,"$prefix-card/PAL-slot1.ttmc","$prefix-card/PAL-slot1.ttmc.bak"){
    if((Get-FileHash -LiteralPath $path).Hash -ne $hash){throw "Tarjeta modificada en $path"}
}
$log="$prefix.log"
$checks=@(Select-String -LiteralPath $log -Pattern '^DEBUG exam flip \d+ lesson (\d+) original (\d+) record (\d+)')
$loaded=Select-String -LiteralPath $log -Quiet -Pattern '^CORE lookup uk/license/uklt10010$'
if($Control){
    if($checks.Count){throw 'Se activó el modo debug durante el control'}
    # Original and build 69 denials, both reviewed in the Spanish UI.
    $denied=@('0BF230F21C1314E9470A335CB897BB7E6067B600A9C0827B5432C74A4460B5F6',
              '33A6E7ECE3C8FC52EACEA122CCD147896C59FF2554DCD350D70840C7A0B74C9C')
    if($reference -and ($loaded -or (Get-FileHash -LiteralPath "$prefix-2540.bmp").Hash -notin $denied)){
        throw "Revisar el aviso de acceso a N10 en $prefix-2540.bmp"
    }
}else{
    $lessons=@($checks | ForEach-Object {$_.Matches[0].Groups[1].Value} | Sort-Object -Unique)
    if($lessons.Count -ne 9 -or !$loaded){throw "N10 sin verificar en $log"}
    foreach($asset in 'tt_license_map/lt10010.img','quick-license/ES/LicenseRoot.gpb'){
        if(!(Select-String -LiteralPath $log -SimpleMatch -Quiet -Pattern "CORE lookup $asset")){
            throw "Falta $asset en $log"
        }
    }
}
[pscustomobject]@{Run=[IO.Path]::GetFileName($prefix);Historical=[bool]$ReviewRun;Debug=!$Control;Checks=$checks.Count;N10=$loaded;CardUnchanged=$true}

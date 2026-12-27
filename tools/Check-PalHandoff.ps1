#requires -Version 7.0
param([Parameter(Mandatory)][string]$Logs,[switch]$RequireImmediate)
$ErrorActionPreference='Stop'
# Challenge, tarjeta de referencia española, capturas del 27/12.
$reference=@{
    2080='A2BCF467D83FCAD9503DB52EF8ED8C35577E4ABC402BF8622C942CC0146B2F2F'
    2570='944AED04DE50A57F76E139E914F2ACFF81BA8A5957469C78478597BB7CE1C94F'
}
foreach($field in 2080,2570){
    $bmp=Join-Path $Logs "career-$field.bmp"
    if((Get-FileHash -LiteralPath $bmp).Hash -ne $reference[$field]){
        throw "Captura distinta en $field. Revisar la ruta antes de validar el mando."
    }
}
$log=Join-Path $Logs 'desktop-boot.log'
if(![IO.File]::Exists($log)){$log=Join-Path $Logs 'prueba-visual.log'}
$first=$null
$buttons=0
$min=255
$max=0
foreach($hit in Select-String -LiteralPath $log -Pattern '^XInput slot (\d+) directions (\d+) flip (\d+) LX (-?\d+) DS2 (\d+) (\d+) (\d+)$'){
    $g=$hit.Matches[0].Groups
    $n=[int]$g[3].Value
    if($n -lt 2650){throw "Entrada XInput anticipada en $n"}
    if(!$first){
        if($RequireImmediate -and $n -ne 2650){throw "Primer informe en $n, se esperaba 2650"}
        $first=$hit.Line
    }
    $buttons=$buttons -bor [int]$g[2].Value
    $axis=[int]$g[7].Value
    $min=[Math]::Min($min,$axis)
    $max=[Math]::Max($max,$axis)
}
if(!$first){throw 'Sin informe XInput tras la cesión'}
Write-Host $first
Write-Host "Capturas 2080 y 2570 OK. A registrado $([bool]($buttons -band 4096)), X registrado $([bool]($buttons -band 16384)), LX DS2 $min..$max. Solo entradas."

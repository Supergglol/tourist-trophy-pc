#requires -Version 7.0
param(
    [Parameter(Mandatory)][ValidateSet('N1Reload','N1Save','N1Exit')][string]$Route,
    [Parameter(Mandatory)][string]$Logs
)
$ErrorActionPreference='Stop'
$log=Join-Path $Logs 'desktop-boot.log'
function Assert-PalTrace([string]$Pattern){
    if(!(Select-String -LiteralPath $log -Pattern $Pattern -Quiet)){throw "No se encontró $Pattern"}
}
if(Select-String -LiteralPath $log -Pattern '^(fault |untranslated PC |Local step )' -Quiet){throw 'Fallo en ruta estática'}
if($Route -eq 'N1Reload'){
    Assert-PalTrace '^CORE capture limit 1231$'
    Assert-PalTrace '^CORE lookup ttmode/ES/LicenseDetailRoot\.gpb$'
    Assert-PalTrace '^Card op 5 .* result 153344$'
    # Referencia de la tarjeta española de plata. Otras partidas pueden mostrar otros tiempos.
    if((Get-FileHash -LiteralPath (Join-Path $Logs 'PAL-slot1.ttmc.bak')).Hash -eq 'B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253'){
        $bmp=Join-Path $Logs 'career-1110.bmp'
        if((Get-FileHash -LiteralPath $bmp).Hash -ne 'C88A3702C44406368A87DA81BC2007108BA952FAE28726777A90A9D13C0F56F4'){
            throw 'Revisar captura N1, distinta de la referencia de plata'
        }
        Write-Host 'N1 ES, plata y 27,919 s coinciden con la captura verificada'
    }
}else{
    Assert-PalTrace '^PDISTR reuse 0 flip 6031$'
    if($Route -eq 'N1Save'){
        Assert-PalTrace '^CORE capture limit 7171$'
        Assert-PalTrace '^Card op 6 .* result 153344$'
        $card=Join-Path $Logs 'PAL-slot1.ttmc'
        if((Get-FileHash -LiteralPath $card).Hash -eq (Get-FileHash -LiteralPath "$card.bak").Hash){throw 'Tarjeta sin cambios'}
    }else{Assert-PalTrace '^CORE capture limit 6201$'}
}

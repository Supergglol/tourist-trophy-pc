#requires -Version 7.0
<#
.SYNOPSIS
Reconoce FRACASO y REINTENTAR seleccionado. Con -Run envía entradas solo
desde esa pausa. Si cambia la pantalla conserva la pausa para revisión.
#>
[CmdletBinding(DefaultParameterSetName='Audit')]
param(
    [Parameter(Mandatory,ParameterSetName='Audit')][string[]]$Audit,
    [Parameter(Mandatory,ParameterSetName='Live')][ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Run,
    [Parameter(Mandatory,ParameterSetName='Live')][ValidateRange(550,99999)][int]$Field,
    [Parameter(ParameterSetName='Live')][ValidateRange(551,100000)][int]$StepLimit=10000,
    [Parameter(Mandatory,ParameterSetName='Live')][string]$Plan
)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../build'
$ref=Join-Path $dir 'menu-es-3b822c33-dee0-4ccc-90f8-960c9f4c3535-2700.bmp'
if((Get-FileHash -LiteralPath $ref).Hash -ne '9C9A861208BC5FFE23E1AEF236138B799303114571603EB4312EC69EDD34B42B'){throw 'Referencia de fracaso alterada'}
function Read-PalFrame($path){
    $b=[IO.File]::ReadAllBytes((Get-Item -LiteralPath $path).FullName)
    if($b.Length -ne 54+640*512*4 -or [BitConverter]::ToInt32($b,18) -ne 640 -or [BitConverter]::ToInt32($b,22) -ne 512){throw 'Se esperaba BMP 640x512'}
    return ,$b
}
$template=Read-PalFrame $ref
# Variante de N5 verificada visualmente con REINTENTAR seleccionado.
$n5=Join-Path $dir 'menu-es-2f43af6e-0301-4226-9f01-fd03b20f4d34-3250.bmp'
$alternate=$null
if([IO.File]::Exists($n5) -and (Get-FileHash -LiteralPath $n5).Hash -eq '866753B27A2DD724BE4B85650B421AC06FA01DA766AF78862030CB0165BC823D'){
    $alternate=Read-PalFrame $n5
}
$flash=Join-Path $dir 'menu-es-6fd8efdc-c3b5-420f-8518-e2b2cb615118-step-6180.bmp'
$highlight=$null
if([IO.File]::Exists($flash) -and (Get-FileHash -LiteralPath $flash).Hash -eq '26B00F09FEC5A05685EC02A98CE8A1AD0B77847A1EC1186024E074CDD21501FF'){
    $highlight=Read-PalFrame $flash
}
function Test-PalRetryFrame($path){
    $frame=Read-PalFrame $path
    if(Compare-PalRetryRegions $frame $template){return $true}
    if($null -ne $highlight -and (Compare-PalRetryRegions $frame $highlight)){return $true}
    return ($null -ne $alternate -and (Compare-PalRetryRegions $frame $alternate))
}
function Compare-PalRetryRegions($frame,$template){
    foreach($region in @(@(373,200,613,241),@(384,322,516,341))){
        $left,$top,$right,$bottom=$region
        $bad=0
        for($y=$top;$y -le $bottom;$y+=2){
            for($x=$left;$x -le $right;$x+=2){
                $offset=54+4*((511-$y)*640+$x)
                for($c=0;$c -lt 3;$c++){
                    if([Math]::Abs([int]$frame[$offset+$c]-$template[$offset+$c]) -gt 20){$bad++;break}
                }
            }
        }
        if($bad -gt 5){return $false}
    }
    return $true
}
if($Audit){
    foreach($file in $Audit){[pscustomobject]@{Retry=(Test-PalRetryFrame $file);Frame=[IO.Path]::GetFileName($file)}}
    return
}
function Wait-PalRetryFrame([int]$atField){
    $base=Join-Path $dir "$Run-step-$atField"
    $deadline=(Get-Date).AddMinutes(8)
    while(![IO.File]::Exists("$base.ready")){
        if((Get-Date) -ge $deadline -or [IO.File]::Exists((Join-Path $dir "$Run.log"))){throw "No se alcanzó $atField"}
        Start-Sleep -Milliseconds 400
    }
    if([IO.File]::Exists("$base.go")){throw "Pausa ya usada $atField"}
    return Test-PalRetryFrame "$base.bmp"
}
$retry=Wait-PalRetryFrame $Field
foreach($attempt in Import-Csv -LiteralPath $Plan){
    if(!$retry){Write-Warning "Revisar pausa $Field";return}
    $next=$Field+[int]$attempt.Interval
    if($next -ge $StepLimit){throw 'Sin espacio para otra pausa'}
    $taps=@("$Field=4096")
    $end=$Field+1
    foreach($token in $attempt.Drive.Split(',')){
        if($token -notmatch '^(\d+)=(?:0|4096|16384):(\d+)(:-?\d+)?$'){throw "Entrada inválida $token"}
        $at=$Field+[int]$Matches[1]
        if($at -lt $end -or [int]$Matches[2] -lt 1){throw 'Duración o inicio inválido'}
        $end=$at+[int]$Matches[2]
        if($end -gt $next){throw 'Entrada posterior a la pausa'}
        $taps+="$at="+$token.Split('=')[1]
    }
    & "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $Field -Next $next -Taps ($taps -join ',')
    Write-Host "Reintento $Field hasta $next"
    $retry=Wait-PalRetryFrame $next
    $result=[pscustomobject]@{Run=$Run;From=$Field;To=$next;RetryVisible=$retry;Drive=$attempt.Drive}
    $result | Export-Csv -LiteralPath (Join-Path $dir "$Run-retries.csv") -Append -NoTypeInformation
    $result
    $Field=$next
}

#requires -Version 7.0
param([Parameter(Mandatory)][ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$Run,
 [Parameter(Mandatory)][int]$Field,[Parameter(Mandatory)][string]$Plan,[switch]$PlanOnly,
 [ValidateRange(0,969)][int]$Elapsed=0,
 [ValidateRange(1851,100000)][int]$StepLimit=10000)
$ErrorActionPreference='Stop'
$base=Join-Path $PSScriptRoot "../build/$Run"
function Wait-N5Frame($f){
 $timer=[Diagnostics.Stopwatch]::StartNew()
 while(![IO.File]::Exists("$base-step-$f.ready")){
  if($timer.Elapsed.TotalMinutes -gt 6 -or [IO.File]::Exists("$base.log")){throw "Pausa ausente $f"}
  Start-Sleep -Milliseconds 150
 }
 if([IO.File]::Exists("$base-step-$f.go")){throw "Pausa consumida $f"}
 "$base-step-$f.bmp"
}
function Test-N5Map($path){
 $b=[IO.File]::ReadAllBytes($path)
 if($b.Length -ne 54+640*512*4){throw 'BMP PAL inesperado'}
 for($y=111;$y -le 127;$y++){
  for($x=90;$x -le 171;$x++){
   $i=54+4*((511-$y)*640+$x)
   if($b[$i+2] -gt 185 -and $b[$i+1] -lt 70 -and $b[$i] -lt 65){return $true}
  }
 }
 # El marcador parpadea. Confirmar también los tres tiempos fijos de N5.
 $ref=Join-Path $PSScriptRoot '../build/menu-es-2f43af6e-0301-4226-9f01-fd03b20f4d34-3050.bmp'
 if(![IO.File]::Exists($ref)){return $false}
 $sample=[IO.File]::ReadAllBytes($ref)
 $hits=0;$miss=0
 for($y=103;$y -le 180;$y++){
  for($x=520;$x -le 608;$x++){
   $i=54+4*((511-$y)*640+$x)
   if($sample[$i] -eq 199 -and $sample[$i+1] -eq 199 -and $sample[$i+2] -eq 199){
    $hits++
    if($b[$i] -lt 180 -or $b[$i+1] -lt 180 -or $b[$i+2] -lt 180){$miss++}
   }
  }
 }
 return ($hits -gt 200 -and $miss -lt 0.18*$hits)
}
function Get-TrialPrefix($controls,[int]$until){
 (@(foreach($c in $controls){
  if($c.At -ge $until){break}
  "$($c.At)=$($c.Mask):$([Math]::Min($until,$c.End)-$c.At):$($c.Axis)"
 }) -join ',')
}
$history="$base-failed-prefixes.csv"
$failed=@(if([IO.File]::Exists($history)){Import-Csv -LiteralPath $history})
foreach($row in Import-Csv -LiteralPath $Plan){
 $origin=$Field-$Elapsed
 $end=0
 $controls=@(foreach($token in $row.Drive.Split(',')){
  if($token -notmatch '^(\d+)=(0|4096|16384):(\d+)(:-?\d+)?$'){throw "Entrada inválida $token"}
  $at=[int]$Matches[1];$len=[int]$Matches[3];$axis=[int]($Matches[4] -replace '^:','')
  if($at -lt $end -or $len -lt 1 -or $axis -lt -32768 -or $axis -gt 32767){throw "Solape o rango $token"}
  $end=$at+$len
  [pscustomobject]@{At=$at;End=$end;Mask=$Matches[2];Axis=$axis}
 })
 if($end -gt 1600 -or $controls[0].At -lt 1){throw 'Duración no válida'}
 $resume=$Elapsed
 if(!$resume -and ($failed|Where-Object {(Get-TrialPrefix $controls ([int]$_.Until)) -eq $_.Prefix})){
  Write-Warning "Omitida $($row.Variant), idéntica hasta un fracaso de esta sesión"
  continue
 }
 if($origin+1840 -ge $StepLimit){Write-Warning "Límite de sesión en $origin";break}
 if(!$PlanOnly){
  $frame=Wait-N5Frame $Field
  if($Elapsed){if(!(Test-N5Map $frame)){throw 'Sin mapa para reanudar'}}
  elseif(!(& "$PSScriptRoot/Step-PalRetries.ps1" -Audit $frame).Retry){Write-Warning "Revisar $frame";break}
 }
 $prev=$Elapsed
 $Elapsed=0
 foreach($next in @(970,1030,1090,1150,1210,1270,1330,1390,1450,1510,1570,1630)){
  $keys=@(if(!$prev){"$origin=4096"}
   foreach($key in $controls){
    $start=[Math]::Max($prev,$key.At)
    $duration=[Math]::Min($next,$key.End)-$start
    if($duration -gt 0){"$($origin+$start)=$($key.Mask):$($duration):$($key.Axis)"}
   })
  $taps=if($keys.Count){$keys -join ','}else{'0=0'}
  if($PlanOnly){$taps}
  else{
   & "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $Field -Next ($origin+$next) -Taps $taps
   $Field=$origin+$next
   $frame=Wait-N5Frame $Field
   if(!(Test-N5Map $frame)){break}
  }
  $prev=$next
 }
 if($PlanOnly){continue}
 & "$PSScriptRoot/Step-Pal.ps1" -Run $Run -Field $Field -Next ($Field+210)
 $Field+=210
 $frame=Wait-N5Frame $Field
 $retry=(& "$PSScriptRoot/Step-PalRetries.ps1" -Audit $frame).Retry
 if($retry -and !$resume -and $prev -lt $next){
  $failure=[pscustomobject]@{Until=$next;Prefix=(Get-TrialPrefix $controls $next);Variant=$row.Variant}
  $failure|Export-Csv -LiteralPath $history -Append
  $failed+=$failure
 }
 $item=[pscustomobject]@{Variant=$row.Variant;From=$origin;LastMap=$prev;To=$Field;Retry=$retry;Frame=$frame}
 $item|Export-Csv -LiteralPath "$base-trials.csv" -NoTypeInformation -Append
 $item
 if(!$retry){break}
}

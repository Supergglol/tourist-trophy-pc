#requires -Version 7.0
<#
.SYNOPSIS
Agrupa evidencias locales sin abrir la ISO. -Current añade las pruebas
del núcleo. -Refresh vuelve a leer los registros aunque no hayan cambiado.
#>
param([switch]$Current,[switch]$Refresh)
$ErrorActionPreference='Stop'
$build=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../build'))
$timer=[Diagnostics.Stopwatch]::StartNew()
$issues=@()
if($Current){
 if(Get-Process coretest,ninja,ctest -ErrorAction Ignore){throw 'Núcleo ocupado'}
 ctest --test-dir $build -E '^core_entry$' --output-on-failure 2>&1 | Set-Content -LiteralPath "$build/matrix-tests.log"
 if($LASTEXITCODE){$issues+='CTest'}
 try{& "$PSScriptRoot/../InspectCore.ps1" -Build (Get-Item -LiteralPath $build).FullName -TraceFile (Join-Path $build 'matrix-boot.log') |Out-Null}
 catch{$issues+="Arranque $($_.Exception.Message)"}
}
$fast=& "$PSScriptRoot/Test-PalFast.ps1" -Offline:(!$Current)
$routes=@{World='4fd7704a-d175-491d-8432-5ef0d358024e';Options='80c29046-f896-457d-bf35-a5b7e2dd13ae';SplitRace='bb47a5d0-0515-4413-b101-f6bb9c2fd1e3';SplitDrive='e2b204eb-458e-488e-b92f-bccb8f3902fc'}
$menus=@(foreach($route in $routes.Keys){
 try{
  $run="menu-es-$($routes[$route])"
  $fresh=Join-Path $build "matrix-$route.log"
  if([IO.File]::Exists($fresh)){
   $line=Get-Content -LiteralPath $fresh -First 10|Where-Object {$_ -match 'menu-es-[a-f0-9-]{36} \d+='}|Select-Object -First 1
   if($line -match '(menu-es-[a-f0-9-]{36}) '){$run=$Matches[1]}
  }
  $check=& "$PSScriptRoot/Test-PalMenuRoutes.ps1" -Route $route -AuditRun $run
  if(!$check.CleanExit){throw 'sin cierre limpio'}
  $check
 }catch{$issues+="$route $($_.Exception.Message)"}
})
$sessions=@{}
$cache=Join-Path $build 'matrix-index-v1.json'
$old=if(!$Refresh -and [IO.File]::Exists($cache)){
 Get-Content -LiteralPath $cache -Raw|ConvertFrom-Json -AsHashtable
}else{@{}}
$index=@{}
$changed=[Collections.Generic.List[string]]::new()
$files=@(& rg --files --no-ignore -g '*.log' -g '!**/analysis-local/**' -- $build)
if($LASTEXITCODE -ne 0){throw 'No se pudieron enumerar las trazas'}
foreach($file in $files){
 $info=[IO.FileInfo]::new($file)
 $key=[IO.Path]::GetRelativePath($build,$file)
 $stamp="$($info.Length)-$($info.LastWriteTimeUtc.Ticks)"
 if($old[$key].Stamp -eq $stamp){
  $index[$key]=$old[$key]
  if($index[$key].Session){$sessions[$file]=$index[$key].Session}
 }else{
  $index[$key]=@{Stamp=$stamp;Session=$null}
  $changed.Add($file)
 }
}
$pat='^(CORE lookup (?:[^/ ]+/)?ES/[^/ ]*Root\.gpb$|CORE capture limit |fault |untranslated PC |Local step )'
for($i=0;$i -lt $changed.Count;$i+=48){
$batch=$changed.GetRange($i,[Math]::Min(48,$changed.Count-$i)).ToArray()
& rg --no-ignore --crlf --no-heading --no-line-number --with-filename --color never -e $pat -- @batch |ForEach-Object {
 if($_ -notmatch '^(.+\.log):(.*)$'){return}
 $file=$Matches[1];$line=$Matches[2]
 if(!$sessions.ContainsKey($file)){$sessions[$file]=@{Roots=@{};End=$false;Faults=@{}}}
 $s=$sessions[$file]
 if($line -match '^CORE lookup (.+)$'){$s.Roots[$Matches[1]]=$true}
 elseif($line -match '^CORE capture limit '){$s.End=$true}
 elseif($line -match 'PAL step timeout'){$s.Faults['PauseTimeout']=$true}
 elseif($line -match '^((?:fault|untranslated PC|Local step) \S+)'){$s.Faults[$Matches[1]]=$true}
}
if($LASTEXITCODE -gt 1){throw 'Error al leer trazas'}
foreach($file in $batch){$index[[IO.Path]::GetRelativePath($build,$file)].Session=$sessions[$file]}
}
if($changed.Count -or $old.Count -ne $index.Count){
 $index|ConvertTo-Json -Depth 7 -Compress|Set-Content -LiteralPath $cache
}
$roots=@{};$faults=@{}
foreach($file in $sessions.Keys){
 $s=$sessions[$file]
 foreach($root in $s.Roots.Keys){
  if(!$roots.ContainsKey($root)){$roots[$root]=0}
  if($s.End -and !$s.Faults.Count){$roots[$root]++}
 }
 foreach($errorKey in $s.Faults.Keys){
  if(!$faults.ContainsKey($errorKey)){$faults[$errorKey]=@()}
  $faults[$errorKey]+=$file
 }
}
$retry=@($roots.Keys|Where-Object {!$roots[$_]})
$queue=foreach($route in $routes.Keys){
 if($route -notin $menus.Route){"./tools/Test-PalMenuRoutes.ps1 -Route $route"}
}
$coverage=@(& "$PSScriptRoot/Measure-PalMenuCoverage.ps1" -Roots $roots)
$races=@(& "$PSScriptRoot/Measure-PalRaceResults.ps1" -Build $build)
$rewards=& "$PSScriptRoot/Measure-PalRewards.ps1" -Build $build
$sections=@($coverage|Where-Object Grupo -ne 'ES sin contexto')
$missing=@($coverage.Recursos|Where-Object {!$_.Observado}|ForEach-Object Ruta)
if($missing.Count){$issues+="Recursos de referencia ausentes: $($missing.Count)"}
if($rewards.Novato -ne $fast.Novato){$issues+='Diferencia en el recuento de medallas'}
$targets=@{
 'Carreras'='Copa Street Machine, clasificación y paso a la siguiente etapa'
 'Desafío'='Victoria, moto concedida y visible al recargar el garaje'
 'Arcade'='Bandera a cuadros y clasificación contra rival'
 'Contrarreloj'='Vuelta válida y persistencia del récord'
 'Recorrido libre'='Completar una vuelta cronometrada en Tsukuba tras el inicio ya documentado'
}
$tasks=@(foreach($race in $races){
 if(!$race.SesionesLimpias){$issues+="Sin traza limpia de $($race.Modo)"}
 $signals=@($race.Evidencias|Where-Object {$_.Resultado -or $_.Premio -or $_.RecursoVuelta})
 [pscustomobject]@{Modo=$race.Modo;Sesiones=$race.SesionesLimpias
   Accion=if($signals.Count){'Revisar capturas antes de repetir'}else{'Falta evidencia'}
   Objetivo=$targets[$race.Modo];Trazas=@($signals.Traza)}
}
foreach($lesson in $rewards.Pendientes){
 [pscustomobject]@{Modo='Autoescuela';Sesiones=$null;Accion=if($lesson -eq 'N10' -and $rewards.Pendientes.Count -gt 1){'Esperar requisitos'}else{'Falta evidencia'}
   Objetivo="$lesson medalla y recarga";Trazas=@()}
})
$tasks|Select-Object Modo,Sesiones,Accion,Objetivo|Export-Csv -LiteralPath "$build/pal-pendientes.csv" -Encoding utf8BOM
$report=[ordered]@{UTC=[datetime]::UtcNow;Current=[bool]$Current;Fast=$fast;Menus=$menus;HistoricalRoots=$roots;HistoricalFaults=$faults;NeedsReview=$retry;Issues=$issues;Repeat=@($queue)
 MenuCoverage=$coverage;RaceEvidence=$races;Progression=$rewards;Pending=$tasks;MissingRoots=$missing;LogsReindexed=$changed.Count}
$report|ConvertTo-Json -Depth 10|Set-Content -LiteralPath "$build/pal-matrix.json"
Write-Host "Índice de menús actualizado en $($changed.Count) trazas. $($sections.Count) secciones, $(($races|Measure-Object SesionesLimpias -Sum).Sum) sesiones de carrera, $($rewards.RecargasVerificadas) medallas recargadas."
[pscustomobject]@{Seconds=[Math]::Round($timer.Elapsed.TotalSeconds,2);Logs=$sessions.Count;RootsES=$roots.Count;WithoutCleanExit=$retry.Count;HistoricalFaultGroups=$faults.Count;Menus=$menus.Count;Shots=($menus|Measure-Object Captures -Sum).Sum;Novato=$fast.Novato}
if($issues.Count){throw ($issues -join ' | ')}

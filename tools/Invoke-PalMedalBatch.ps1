#requires -Version 7.0
<#
.SYNOPSIS
Sin parámetros resume los intentos locales. -Plan recibe un CSV con Lesson,
Drive (entradas relativas al inicio de conducción) y Exit (campo relativo
de salida tras el resultado). -Execute lanza las filas en orden sobre copias.
Ejemplo de Drive: 0=4096:300,300=4096:230:22100
El sonido solo indica un premio posible. Revisar las capturas de recarga.
-ResumeVerified retoma la última tarjeta verificada, omite lecciones ya
acreditadas y las incluye al calcular los requisitos para probar N10.
Si sigue la lección consecutiva, su arranque en otra copia sirve de
recarga. Se conserva la captura anterior a la selección de esa lección.
-Repeat permite repetir un fracaso sin escritura con el mismo núcleo,
tarjeta, capturas y controles. Por defecto se omite si la traza sigue válida.
#>
param([string]$Plan,[switch]$Execute,[switch]$CheckExam,[switch]$ResumeVerified,[switch]$Repeat,
    [string]$Card="$PSScriptRoot/../build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc")
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot '../build'
function Read-PalAttempts {
    & "$PSScriptRoot/Measure-PalProgress.ps1" | Out-Null
    Get-Content -LiteralPath (Join-Path $dir 'career-es-index.json') -Raw | ConvertFrom-Json -AsHashtable
}
function Start-PalAttempt($spec,$cardPath){
    if(Get-Process coretest,ninja -ErrorAction Ignore){throw 'Núcleo o compilador ocupado'}
    $prefix=$null
    & "$PSScriptRoot/Test-PalMenus.ps1" @spec -Languages es -ResumeCard -StaticOnly -CardCopy $cardPath -RunPrefix ([ref]$prefix) | Out-Host
    [IO.Path]::GetFileName($prefix)
}
function Test-PalExamCard($cardPath){
    $taps=@('700=1','765=4','850=4096','985=4096')
    foreach($i in 1..9){$taps+="$((990+120*$i))=8"}
    $taps+='2311=4096','2571=4096','2790=16'
    $spec=@{Taps=$taps -join ',';Limit=2901;Shots=@(2310,2540,2780,2900)}
    if(!$Execute){return $spec}
    $run=Start-PalAttempt $spec $cardPath
    $base=Join-Path $dir $run
    $s=(Read-PalAttempts)[$run]
    if(!$s.Read -or !$s.LicenseES -or !$s.End -or $s.Errors.Count -or $s.Write -or
       (Get-FileHash -LiteralPath $cardPath).Hash -ne (Get-FileHash -LiteralPath "$base-card/PAL-slot1.ttmc").Hash){throw "Recarga N10 no comprobada $run"}
    $state='Sin confirmar'
    if(!$s.Lessons.Count -and (Get-FileHash -LiteralPath "$base-2540.bmp").Hash -eq '0BF230F21C1314E9470A335CB897BB7E6067B600A9C0827B5432C74A4460B5F6'){
        $state='Aviso de denegación de referencia'
    }elseif($s.Lessons.Count -eq 1 -and $s.Lessons[0] -eq 10){
        $state='Recurso N10 cargado'
        $assets=@(& rg --crlf --no-filename '^CORE lookup (tt_license_map/lt10010\.img|tt_quick2\.adm|quick-license/ES/LicenseRoot\.gpb)$' -- "$base.log"|Sort-Object -Unique)
        if($assets.Count -eq 3 -and (& "$PSScriptRoot/Test-FieldVisible.ps1" "$base-2900.bmp")){$state='Carga de pista N10, revisar captura'}
    }
    [pscustomobject]@{Lesson=10;Run=$run;Estado=$state;Card=$cardPath}
}
$persisted=@{}
if($ResumeVerified){
    if($PSBoundParameters.ContainsKey('Card') -or !$Plan){throw 'ResumeVerified requiere Plan y elige su propia tarjeta'}
    & "$PSScriptRoot/Test-PalProgression.ps1" | Out-Null
    $proof=Get-Content -LiteralPath (Join-Path $dir 'progression-es.json') -Raw|ConvertFrom-Json
    if($proof.EstadoAuditoria -ne 'Referencias comprobadas'){throw 'Faltan referencias'}
    foreach($row in Import-Csv -LiteralPath "$PSScriptRoot/novice-medals.csv"){
        $n=[int]$row.Lesson
        if($n -gt 9){break}
        if("N$n" -notin $proof.MedallasHistoricas.Leccion){throw "Sin acreditar N$n"}
        $Card=Join-Path $dir "$($row.Save)-card/PAL-slot1.ttmc"
        if((Get-FileHash -LiteralPath $Card).Hash -ne $row.CardHash){throw "Tarjeta alterada N$n"}
        $persisted[$n]=$true
    }
}
if(!$Plan -and $CheckExam){return Test-PalExamCard $Card}
if(!$Plan){
    if($Execute){throw 'Falta el CSV de entradas'}
    $index=Read-PalAttempts
    $rows=foreach($key in $index.Keys){
        $s=$index[$key]
        foreach($a in $s.Attempts){
            if($a.Cue -eq 'license_start'){continue}
            [pscustomobject]@{Lesson=$a.Lesson;Cue=$a.Cue;Write=$a.Saved
                Clean=($s.End -and !$s.Errors.Count);Run=$key}
        }
    }
    $rows|Sort-Object Lesson,Run|Export-Csv -LiteralPath (Join-Path $dir 'novice-results.csv') -NoTypeInformation
    $rows|Group-Object Lesson,Cue,Write,Clean|Select-Object Name,Count
    return
}
$jobs=foreach($row in Import-Csv -LiteralPath $Plan){
    $n=[int]$row.Lesson
    if($n -lt 3 -or $n -gt 9){throw 'Solo N3 a N9'}
    if($persisted.ContainsKey($n)){continue}
    $menu=@('700=1','765=4','850=4096','985=4096')
    for($i=1;$i -lt $n;$i++){$menu+="$((990+120*$i))=8"}
    $select=1470+120*($n-3)
    $start=$select+440
    $exit=$start+[int]$row.Exit
    if($exit+591 -gt 10000 -or $exit -le $start+100){throw 'Salida fuera de rango'}
    $taps=$menu+@("$select=4096","$($select+260)=4096")
    $end=$start
    foreach($token in $row.Drive.Split(',')){
        if($token -notmatch '^(\d+)=(\d+):(\d+)(:-?\d+)?$'){throw "Entrada inválida $token"}
        $at=$start+[int]$Matches[1]
        $duration=[int]$Matches[3]
        $axis=[int]($Matches[4] -replace '^:','')
        if($at -lt $end -or $duration -lt 1 -or [int]$Matches[2] -gt 65535 -or $axis -lt -32768 -or $axis -gt 32767){throw "Entrada fuera de rango $token"}
        $end=$at+$duration
        $taps+="$at="+$token.Split('=')[1]
    }
    if($end -gt $exit){throw 'Conducción solapada con la salida'}
    # Secuencia de salida y guardado de N2Save, sujeta a comprobación por traza.
    $taps+="$exit=2","$($exit+50)=4096","$($exit+220)=4","$($exit+260)=4096","$($exit+380)=32768","$($exit+480)=32768"
    $shots=@($start,($exit-100),($exit-1),($exit+170),($exit+590))
    if($n -eq 5){
        $shots+=@(for($f=$start+500;$f -lt $exit-100;$f+=100){$f})
    }
    [pscustomobject]@{Lesson=$n
        Race=@{Limit=$exit+591;Taps=$taps -join ',';Shots=@($shots|Sort-Object -Unique)}
        Reload=@{Limit=$select+61;Taps=$menu -join ',';Shots=@($select,($select+60))}}
}
if(!$jobs){
    if($CheckExam -and $persisted.Count -eq 7){return Test-PalExamCard $Card}
    if($persisted.Count){Write-Host 'No quedan filas nuevas en el plan';return}
    throw 'Plan vacío'
}
if(!$Execute){
    $jobs
    if($CheckExam){Test-PalExamCard $Card}
    return
}
$journal=Join-Path $dir "batch-$([guid]::NewGuid()).jsonl"
Write-Host $journal
$jobs=@($jobs)
$prefetched=$null
function Get-AttemptKey($spec,$source){
    $core=Join-Path $dir 'coretest.exe'
    if(![IO.File]::Exists($core)){return $null}
    $identity=@((Get-FileHash -LiteralPath $core).Hash,(Get-FileHash -LiteralPath $source).Hash,
        $spec.Taps,$spec.Limit,($spec.Shots -join ',')) -join '|'
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($identity)))
}
$retired=@{}
if(!$Repeat){
    foreach($file in Get-ChildItem -LiteralPath $dir -Filter 'batch-*.jsonl'){
        foreach($line in [IO.File]::ReadLines($file.FullName)){
            try{$old=$line|ConvertFrom-Json -ErrorAction Stop}catch{continue}
            if($old.Key -and $old.Cue -eq 'retire' -and !$old.CardChanged -and $old.Writes -eq 0){
                $retired[$old.Key]=$old.Run
            }
        }
    }
}
for($index=0;$index -lt $jobs.Count;$index++){
    $job=$jobs[$index]
    if($ResumeVerified -and $persisted.ContainsKey($job.Lesson)){continue}
    if($prefetched){
        $run=$prefetched
        $prefetched=$null
    }else{
        if(!$Repeat){
            $key=Get-AttemptKey $job.Race $Card
            if($key -and $retired[$key] -and [IO.File]::Exists((Join-Path $dir "$($retired[$key]).log"))){
                $dry=@(ninja -C $dir -n coretest 2>&1)
                if(!$LASTEXITCODE -and $dry[-1] -eq 'ninja: no work to do.'){
                $prior=& "$PSScriptRoot/Read-PalOutcome.ps1" -Run $retired[$key]
                if($prior.Cue -eq 'retire' -and !$prior.CardChanged -and !$prior.Writes){
                    Write-Host "N$($job.Lesson) omitida por fracaso idéntico $($prior.Run). Usa -Repeat para repetir."
                    continue
                }
                }
            }
        }
        $run=Start-PalAttempt $job.Race $Card
    }
    $s=(Read-PalAttempts)[$run]
    $record=[ordered]@{Lesson=$job.Lesson;Run=$run;Reloaded=$false}
    try{
        if(!$s.End -or $s.Errors.Count -or $s.Lessons.Count -ne 1 -or $s.Lessons[0] -ne $job.Lesson){throw "Ruta inesperada $run"}
        $outcome=& "$PSScriptRoot/Read-PalOutcome.ps1" -Run $run
        $record.Cue=$outcome.Cue
        $record.StartedAgain=$outcome.StartedAgain
        $record.CardChanged=$outcome.CardChanged
        $record.Writes=$outcome.Writes
        $record.Key=Get-AttemptKey $job.Race $Card
        if($record.Cue -eq 'retire' -and !$record.CardChanged -and !$record.Writes){
            $retired[$record.Key]=$run
        }
        $last=$s.Attempts|Select-Object -Last 1
        if($last.Saved -and $last.Cue -in 'silver','bronze','gold'){
            $candidate=Join-Path $dir "$run-card/PAL-slot1.ttmc"
            if(!$outcome.CardChanged -or $outcome.Writes -ne 1 -or
                (Get-FileHash -LiteralPath "$candidate.bak").Hash -ne (Get-FileHash -LiteralPath $Card).Hash){
                throw "Guardado ambiguo, no se encadena $run"
            }
            $next=$index+1
            while($ResumeVerified -and $next -lt $jobs.Count -and
                ($jobs[$next].Lesson -eq $job.Lesson -or $persisted.ContainsKey($jobs[$next].Lesson))){$next++}
            $record.ReloadField=0
            if($next -lt $jobs.Count -and $jobs[$next].Lesson -eq ($job.Lesson+1)){
                $following=$jobs[$next]
                $record.ReloadField=$following.Reload.Shots[0]-10
                $following.Race.Shots=@($record.ReloadField)+$following.Race.Shots
                $prefetched=Start-PalAttempt $following.Race $candidate
                $record.Reload=$prefetched
            }else{
                $record.Reload=Start-PalAttempt $job.Reload $candidate
            }
            $chain=& "$PSScriptRoot/Test-PalSaveChain.ps1" -Lesson $job.Lesson -PreviousCard $Card -SaveRun $run -ReloadRun $record.Reload -ReloadField $record.ReloadField
            $record.Reloaded=$chain.Reloaded
            $record.SHA256=$chain.SHA256
            $Card=$chain.SavedCard
            $persisted[$job.Lesson]=$true
        }
    }finally{
        $record|ConvertTo-Json -Compress|Add-Content -LiteralPath $journal
        [pscustomobject]$record
    }
}
if($CheckExam -and $persisted.Count -eq 7){Test-PalExamCard $Card}
elseif($CheckExam){Write-Warning "Examen aplazado, $($persisted.Count)/7 guardados candidatos recargados"}

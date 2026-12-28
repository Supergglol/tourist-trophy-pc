#requires -Version 7.0
# Both binaries inherit the same TT_* settings. Times measure one replay, not game FPS.
param(
    [Parameter(Mandatory,Position=0)][string]$Baseline,
    [string]$Candidate=(Join-Path $PSScriptRoot '../build/frame_replay.exe'),
    [string[]]$Captures=@("$PSScriptRoot/../build/contra-baseline.bin","$PSScriptRoot/../build/motegi3300.bin"),
    [ValidateRange(1,100)][int]$Pairs=2,
    [ValidateRange(1,999)][int]$Samples=5
)
$ErrorActionPreference='Stop'
function Get-ReplayMedian([double[]]$Values){
    $sorted=@($Values | Sort-Object)
    $half=$sorted.Count -shr 1
    if($sorted.Count % 2){return $sorted[$half]}
    return ($sorted[$half-1]+$sorted[$half])/2
}
$exe=@{
    A=(Get-Item -LiteralPath $Baseline).FullName
    B=(Get-Item -LiteralPath $Candidate).FullName
}
$id=[guid]::NewGuid().ToString('N')
foreach($path in $Captures){
    $capture=Get-Item -LiteralPath $path
    $times=@{A=@(); B=@()}
    for($i=0;$i -lt $Pairs;$i++){
        $order=if($i%2){'B','A'}else{'A','B'}
        foreach($key in $order){
            $bmp=Join-Path $PSScriptRoot "../build/replay-$id-$($capture.BaseName)-$key.bmp"
            $lines=@(& $exe[$key] $capture.FullName $bmp ($Samples+1) 2>&1)
            $status=$LASTEXITCODE
            $rows=@($lines | Where-Object {$_ -match '\breplay_ms\s'})
            if($status -ne 0 -or $rows.Count -ne ($Samples+1)){
                throw "$($exe[$key]) $path exit=$status, $($rows.Count) muestras. $($lines | Select-Object -Last 2)"
            }
            for($j=0;$j -lt $rows.Count;$j++){
                if($rows[$j] -notmatch '\bgpu_failures 0 replay_ms (\S+) rgb_equal 1 vram_equal 1\s*$'){
                    throw "$key $path $($rows[$j])"
                }
                $ms=[double]::Parse($Matches[1],[cultureinfo]::InvariantCulture)
                if(![double]::IsFinite($ms) -or $ms -le 0){throw "Tiempo inválido $ms"}
                if($j -gt 0){$times[$key]+=$ms} # Validate but exclude cold start.
            }
        }
    }
    $a=Get-ReplayMedian $times.A
    $b=Get-ReplayMedian $times.B
    [pscustomobject]@{
        Capture=$capture.Name
        SamplesPerBinary=$times.A.Count
        BaselineMs=$a
        CandidateMs=$b
        TimeSavedPercent=[math]::Round(100*($a-$b)/$a,2)
    }
}

#requires -Version 7.0
param([ValidateRange(2,100)][int]$Runs=5,
      [string[]]$Frames=@('fuji-gas','fuji-hh','tsu-throttle','tsu-coast','tsu2250-33b6c98e-e4e6-4fdc-960a-6cc7a6ea977c'))
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$exe=Join-Path $build 'frame_replay.exe'
$old=$env:TT_GPU
$strict=$env:TT_REQUIRE_GPU
try {
    foreach($name in $Frames){
        $file=Join-Path $build "$name.bin"
        foreach($backend in 'cpu','gpu'){
            if($backend -eq 'gpu'){
                $env:TT_GPU='1'
                $env:TT_REQUIRE_GPU='1'
            }else{
                $env:TT_GPU=$null
                $env:TT_REQUIRE_GPU=$null
            }
            $lines=& $exe $file (Join-Path $build "$name-$backend.bmp") $Runs
            if($LASTEXITCODE -or $lines.Count -ne $Runs){throw "$name $backend $lines"}
            $ms=foreach($line in $lines){
                if($line -notmatch 'gpu_passes (\d+) gpu_failures 0 replay_ms ([0-9.]+) rgb_equal 1 vram_equal 1'){
                    throw $line
                }
                $passes=[int]$Matches[1]
                [double]::Parse($Matches[2],[cultureinfo]::InvariantCulture)
            }
            $warm=$ms | Select-Object -Skip 1 | Measure-Object -Average
            [pscustomobject]@{Frame=$name;Backend=$backend;Passes=$passes;ColdMs=$ms[0];WarmMeanMs=[math]::Round($warm.Average,2)}
        }
    }
} finally {
    $env:TT_GPU=$old
    $env:TT_REQUIRE_GPU=$strict
}

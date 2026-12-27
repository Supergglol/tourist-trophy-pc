# SPDX-License-Identifier: MIT
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Path,
    [Parameter(Mandatory)][long]$StartFlip,
    [Parameter(Mandatory)][long]$EndFlip,
    [string]$Baseline,
    [ValidateRange(0,100)][double]$MaxLossPercent
)
$ErrorActionPreference = 'Stop'
if ($StartFlip -lt 0 -or $EndFlip -le $StartFlip) { throw 'Invalid flip interval' }

function Read-FlipWindow([string]$File) {
    $rows = [ordered]@{}
    $previous = $null
    $reader = [IO.File]::OpenText((Get-Item -LiteralPath $File).FullName)
    try {
      while ($null -ne ($line = $reader.ReadLine())) {
        if ($line -notmatch '\bflip\b') { continue }
        if ($line -notmatch '^(\d+) ms flip (\d+) steps (\d+)\s*$') { throw 'Malformed flip sample' }
        $ms, $flip, $steps = [long]$Matches[1], [long]$Matches[2], [long]$Matches[3]
        if ($flip -lt $StartFlip -or $flip -gt $EndFlip) { continue }
        if ($previous -and ($flip -le $previous.Flip -or $ms -le $previous.Ms -or $steps -lt $previous.Steps)) {
            throw 'Non-monotonic samples'
        }
        $previous = [pscustomobject]@{ Flip=$flip; Ms=$ms; Steps=$steps }
        $rows["$flip"] = $previous
      }
    } finally { $reader.Dispose() }
    if (!$rows.Contains("$StartFlip") -or !$rows.Contains("$EndFlip")) { throw 'Missing endpoint' }
    return $rows
}

$data = Read-FlipWindow $Path
$guard = $PSBoundParameters.ContainsKey('MaxLossPercent')
if ($guard -and !$Baseline) { throw 'Threshold requires baseline' }
$loss = $null
if ($Baseline) {
    $reference = Read-FlipWindow $Baseline
    foreach ($key in $data.Keys) {
        if (!$reference.Contains($key) -or $reference[$key].Steps -ne $data[$key].Steps) {
            throw "Checkpoint mismatch at flip $key"
        }
    }
    if ($reference.Count -ne $data.Count) { throw 'Different checkpoint counts' }
}
$elapsed = $data["$EndFlip"].Ms - $data["$StartFlip"].Ms
if ($Baseline) {
    $baseMs = $reference["$EndFlip"].Ms - $reference["$StartFlip"].Ms
    $loss = 100.0 * ($elapsed - $baseMs) / $elapsed
    if ($guard -and $loss -gt $MaxLossPercent) {
        throw ('Throughput regression {0:F3}% > {1}%' -f $loss,$MaxLossPercent)
    }
}
# Each observation is an interval average, never an individual frame estimate.
$previous = $null
$intervals = @(foreach ($point in $data.Values) {
    if ($previous) { ($point.Ms - $previous.Ms) / ($point.Flip - $previous.Flip) }
    $previous = $point
})
$sorted = @($intervals | Sort-Object)
$n = $sorted.Count
[pscustomobject]@{
    StartFlip=$StartFlip
    EndFlip=$EndFlip
    Samples=$data.Count
    ElapsedMs=$elapsed
    FlipsPerSecond=1000.0 * ($EndFlip - $StartFlip) / $elapsed
    StepsCompared=[bool]$Baseline
    LossPercent=$loss
    MeanMsPerFlip=$elapsed / ($EndFlip - $StartFlip)
    IntervalMedianMsPerFlip=($sorted[[math]::Floor(($n-1)/2)] + $sorted[[math]::Floor($n/2)]) / 2
    IntervalP95MsPerFlip=$sorted[([math]::Ceiling(.95*$n)-1)]
    IntervalP99MsPerFlip=$sorted[([math]::Ceiling(.99*$n)-1)]
    IntervalWorstMsPerFlip=$sorted[-1]
}

# SPDX-License-Identifier: MIT
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Path,
    [Parameter(Mandatory)][long]$StartFlip,
    [Parameter(Mandatory)][long]$EndFlip,
    [string]$Baseline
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
[pscustomobject]@{
    StartFlip=$StartFlip
    EndFlip=$EndFlip
    Samples=$data.Count
    ElapsedMs=$elapsed
    FlipsPerSecond=1000.0 * ($EndFlip - $StartFlip) / $elapsed
    StepsCompared=[bool]$Baseline
}

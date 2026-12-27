# SPDX-License-Identifier: MIT
$ErrorActionPreference = 'Stop'
$tool = Join-Path $PSScriptRoot 'Measure-Flip.ps1'
$sample = Join-Path $PSScriptRoot 'sample.txt'
$temp = [IO.Path]::GetTempFileName()
try {
    $lines = Get-Content -LiteralPath $sample
    $lines.Replace('600 ms','1100 ms') | Set-Content -LiteralPath $temp
    $result = & $tool $temp 0 10 -Baseline $sample
    if ($result.FlipsPerSecond -ne 10 -or $result.Samples -ne 3 -or !$result.StepsCompared) { throw 'Rate or comparison failed' }
    function Assert-Rejected($Rows, $Expected) {
        Set-Content -LiteralPath $temp -Value $Rows
        try { & $tool $temp 0 10 -Baseline $sample }
        catch { if ($_.Exception.Message -like "$Expected*") { return }; throw }
        throw "Expected $Expected"
    }
    Assert-Rejected $lines[0..1] 'Missing endpoint'
    Assert-Rejected $lines.Replace('180','181') 'Checkpoint mismatch'
    Assert-Rejected $lines.Replace('350','100') 'Non-monotonic'
    Assert-Rejected $lines.Replace('180','10') 'Non-monotonic'
    Assert-Rejected $lines.Replace('flip 5','flip 0') 'Non-monotonic'
    Assert-Rejected $lines.Replace('flip 5','flip x') 'Malformed'
    Assert-Rejected $lines[0,3] 'Different checkpoint counts'
    $lines.Replace('600 ms','1100 ms') | Set-Content -LiteralPath $temp
    $stats = & $tool $temp 0 10 -Baseline $sample -MaxLossPercent 50
    if ($stats.LossPercent -ne 50 -or $stats.IntervalMedianMsPerFlip -ne 100 -or
        $stats.IntervalP95MsPerFlip -ne 150 -or $stats.IntervalWorstMsPerFlip -ne 150) { throw 'Interval statistics' }
    try { & $tool $temp 0 10 -Baseline $sample -MaxLossPercent 49; throw 'Missed loss' }
    catch { if ($_.Exception.Message -notlike 'Throughput regression*') { throw } }
    $one = & $tool $sample 0 5
    if ($one.IntervalP99MsPerFlip -ne 50 -or $null -ne $one.LossPercent) { throw 'Single interval' }
    '11 synthetic checks passed'
} finally {
    Remove-Item -LiteralPath $temp
}

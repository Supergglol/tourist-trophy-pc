param([Parameter(Mandatory)][string]$Output)
$ErrorActionPreference = 'Stop'
$dxc = Get-Command dxc.exe -ErrorAction Ignore | Select-Object -First 1 -ExpandProperty Source
if (!$dxc) {
    $dxc = Get-ChildItem -Path "${env:ProgramFiles(x86)}/Windows Kits/10/bin/*/x64/dxc.exe" |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (!$dxc) { throw 'Falta dxc.exe del SDK de Windows.' }
$text = Get-Content -LiteralPath (Join-Path $PSScriptRoot '../src/gs_road.hlsl.inc') -Raw
$start = $text.IndexOf('(') + 1
$source = "$Output.hlsl"
try {
    $text.Substring($start, $text.LastIndexOf(')') - $start) | Set-Content -LiteralPath $source -Encoding ascii
    & $dxc -T cs_6_0 -E main -Gis -O3 -D GRID12=1 -Fh $Output -Vn roadDX $source
    if ($LASTEXITCODE) { throw 'Error compilando la geometría DX12.' }
} finally {
    Remove-Item -LiteralPath $source -ErrorAction Ignore
}

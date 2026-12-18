$ErrorActionPreference = 'Stop'
$elf = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'build\SCES_533.72'))
$core = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'build\CORE.TT'))
function Read-Word([int]$va) { [BitConverter]::ToUInt32($elf, ($va-0xfff000)) }
if ([BitConverter]::ToUInt32($elf,24) -ne 0x1000008) { throw 'Entry mismatch' }
foreach ($pc in 0x10001e8,0x10001f0,0x10001fc,0x1000210,0x10005b4,0x100038c) {
    $ins = Read-Word $pc
    if (($ins -shr 26) -ne 3) { throw 'Expected JAL' }
    '{0:X8} JAL {1:X8}' -f $pc,(($ins -band 0x3ffffff) -shl 2)
}
foreach ($pc in 0x1000338,0x100033c,0x1000344) {
    $lw = Read-Word $pc
    $rs = ($lw -shr 21) -band 31
    $lui = @(foreach ($p in 0x100032c,0x1000330,0x1000334) {
        $op = Read-Word $p
        if (($op -shr 16) -eq (0x3c00 + $rs)) { $op }
    })
    if ($lui.Count -ne 1 -or ($lw -shr 26) -ne 35) { throw 'Expected LUI/LW' }
    $slot = (($lui[0] -band 65535) -shl 16) + (($lw -band 65535) -bxor 32768) - 32768
    $ptr = Read-Word $slot
    if ([Text.Encoding]::ASCII.GetString($elf,($ptr-0xfff000),8) -cne "core.tt`0") { throw 'Bad reference' }
    '{0:X8} LW [{1:X8}] -> {2:X8} core.tt' -f $pc,$slot,$ptr
}
$counts = New-Object 'int[]' 256
foreach ($byte in $core) { $counts[$byte]++ }
$h = 0.0
foreach ($n in $counts) {
    if ($n) { $p = $n / $core.Length; $h -= $p * [Math]::Log($p,2) }
}
'CORE.TT {0} bytes, Shannon {1:F6} bits/byte' -f $core.Length,$h
'Embedded ELF magic offset: {0}' -f ([Text.Encoding]::ASCII.GetString($core).IndexOf(([char]127+'ELF'),[StringComparison]::Ordinal))

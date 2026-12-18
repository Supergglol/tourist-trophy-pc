param([string]$Build=(Join-Path $PSScriptRoot 'build'),[switch]$Generate)
$ErrorActionPreference='Stop'
$start=[Diagnostics.ProcessStartInfo]::new()
$start.WorkingDirectory=$Build
$start.FileName=Join-Path $start.WorkingDirectory 'probe.exe'
$start.Arguments='--stream'
$start.UseShellExecute=$false
$start.RedirectStandardOutput=$true
$proc=[Diagnostics.Process]::Start($start)
try {
    $stream=$proc.StandardOutput.BaseStream
    $br=[IO.BinaryReader]::new($stream)
    $type=$br.ReadUInt16()
    $length=$br.ReadUInt32()
    if($type -ne 257 -or $length -gt 32MB){throw 'Header mismatch'}
    $z=[IO.Compression.DeflateStream]::new($stream,[IO.Compression.CompressionMode]::Decompress,$true)
    $buf=[byte[]]::new($length)
    $used=0
    while($used -lt $length){
        $n=$z.Read($buf,$used,$length-$used)
        if(!$n){throw 'Short output'}
        $used+=$n
    }
    if($z.ReadByte() -ne -1){throw 'Excess output'}
    $stream.CopyTo([IO.Stream]::Null)
    $proc.WaitForExit()
    if($proc.ExitCode){throw 'Native processing failed'}
    "Inflated $used bytes"
    $base=4+[BitConverter]::ToUInt16($buf,0)
    $base+=[BitConverter]::ToUInt16($buf,($base-2))
    $entry=[BitConverter]::ToUInt32($buf,($base+4))
    $first=$base+40
    $addr=[BitConverter]::ToUInt32($buf,$first)
    $len=[BitConverter]::ToUInt32($buf,($first+4))
    $second=$first+8+$len
    $addr2=[BitConverter]::ToUInt32($buf,$second)
    $len2=[BitConverter]::ToUInt32($buf,($second+4))
    if($entry -ne 0x100008 -or $addr -ne 0x100000 -or $len -ne 0x47c5b0 -or
       $addr2 -ne 0x57c600 -or $len2 -ne 0xa2d7c -or $second+8+$len2 -ne $used){
        throw 'Unexpected PAL memory layout'
    }
    $child=[Diagnostics.ProcessStartInfo]::new()
    $child.WorkingDirectory=$Build
    $child.UseShellExecute=$false
    $child.RedirectStandardInput=$true
    if($Generate){
        $child.FileName=Join-Path $Build 'lift.exe'
        $child.Arguments='--core core.inc'
    } else {
        $child.FileName=Join-Path $Build 'coretest.exe'
    }
    $worker=[Diagnostics.Process]::Start($child)
    try {
        $pipe=$worker.StandardInput.BaseStream
        if($Generate){$pipe.Write($buf,($first+8),0x410000)}
        else {
            $pipe.Write($buf,($first+8),$len)
            $pipe.Write($buf,($second+8),$len2)
        }
        $worker.StandardInput.Close()
        $worker.WaitForExit()
        if($worker.ExitCode){throw 'CORE worker failed'}
    } finally { $worker.Dispose() }
} finally {
    if(!$proc.HasExited){$proc.Kill()}
    $proc.Dispose()
}

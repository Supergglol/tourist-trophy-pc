param([string]$Build=(Join-Path $PSScriptRoot 'build'),[switch]$Generate,[switch]$Window,[switch]$WindowTest,[string]$TraceFile)
$ErrorActionPreference='Stop'
$start=[Diagnostics.ProcessStartInfo]::new()
$start.WorkingDirectory=$Build
$start.FileName=Join-Path $start.WorkingDirectory 'probe.exe'
$start.Arguments='--stream'
if($Window){$start.Arguments="--live"}
if($WindowTest){$start.Arguments="--live-test"}
$start.UseShellExecute=$false
$start.RedirectStandardOutput=$true
if(!$Generate){
    $start.FileName=Join-Path $Build 'coretest.exe'
    $start.RedirectStandardInput=$true
}
$start.RedirectStandardError=[bool]$TraceFile
$proc=[Diagnostics.Process]::Start($start)
try {
    if($TraceFile){$diagnostics=$proc.StandardError.ReadToEndAsync()}
    $stream=$proc.StandardOutput.BaseStream
    $br=[IO.BinaryReader]::new($stream)
    $type=$br.ReadUInt16()
    $length=$br.ReadUInt32()
    if($type -ne 257 -or $length -gt 32MB){throw 'Header mismatch'}
    $data=$br.ReadBytes(1855341)
    if($data.Length -ne 1855341){throw 'Incomplete compressed stream'}
    $z=[IO.Compression.DeflateStream]::new([IO.MemoryStream]::new($data),[IO.Compression.CompressionMode]::Decompress,$true)
    $buf=[byte[]]::new($length)
    $used=0
    while($used -lt $length){
        $n=$z.Read($buf,$used,$length-$used)
        if(!$n){throw 'Short output'}
        $used+=$n
    }
    if($z.ReadByte() -ne -1){throw 'Excess output'}
    if(!$Generate){
        $proc.StandardInput.BaseStream.Write($buf,0,$used)
        $proc.StandardInput.Close()
    }
    $stream.CopyTo([IO.Stream]::Null)
    $proc.WaitForExit()
    if($TraceFile){[IO.File]::WriteAllText($TraceFile,$diagnostics.GetAwaiter().GetResult())}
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
    if(!$Generate){return}
    $image=Join-Path $Build 'core-local.bin'
    if(![IO.File]::Exists($image) -or ![Linq.Enumerable]::SequenceEqual([IO.File]::ReadAllBytes($image),$buf)){
        [IO.File]::WriteAllBytes($image,$buf)
    }
    $child.FileName=Join-Path $Build 'lift.exe'
    $child.Arguments='--core core.pending.inc'
    $worker=[Diagnostics.Process]::Start($child)
    try {
        $pipe=$worker.StandardInput.BaseStream
        $pipe.Write($buf,($first+8),0x47c5b0)
        $worker.StandardInput.Close()
        $worker.WaitForExit()
        if($worker.ExitCode){throw 'CORE worker failed'}
        $pending=Join-Path $Build 'core.pending.inc'
        $current=Join-Path $Build 'core.inc'
        if(![IO.File]::Exists($current) -or ![Linq.Enumerable]::SequenceEqual([IO.File]::ReadAllBytes($current),[IO.File]::ReadAllBytes($pending))){
            [IO.File]::Copy($pending,$current,$true)
        }
    } finally { $worker.Dispose() }
} finally {
    if(!$proc.HasExited){$proc.Kill()}
    $proc.Dispose()
}




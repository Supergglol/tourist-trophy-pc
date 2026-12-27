$ErrorActionPreference='Stop'
$b=[IO.File]::ReadAllBytes('SCES_533.72'); 
$ms=[IO.MemoryStream]::new($b,0x39880,($b.Length-0x39880));$g=[IO.Compression.GZipStream]::new($ms,[IO.Compression.CompressionMode]::Decompress);
$b=New-Object byte[] 118160
$n=0
while($n -lt $b.Length){
    $read=$g.Read($b,$n,$b.Length-$n)
    if(!$read){throw 'Tex1 truncado'}
    $n+=$read
}
if($g.ReadByte() -ne -1){throw 'Longitud Tex1 inesperada'}
$g.Dispose()
[IO.File]::WriteAllBytes('notice.tex',$b)





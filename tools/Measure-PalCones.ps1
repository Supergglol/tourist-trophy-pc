#requires -Version 7.0
# Solo mide candidatos visibles del eslalon N5 en el BMP del núcleo.
# Una lista vacía también puede indicar oclusión o cámara distinta.
param([Parameter(Mandatory)][string[]]$Frames)
$ErrorActionPreference='Stop'
foreach($file in $Frames){
    $path=(Get-Item -LiteralPath $file).FullName
    $b=[IO.File]::ReadAllBytes($path)
    if($b.Length -ne 54+640*512*4 -or [BitConverter]::ToUInt16($b,0) -ne 0x4d42 -or
       [BitConverter]::ToInt32($b,18) -ne 640 -or [BitConverter]::ToInt32($b,22) -ne 512 -or
       [BitConverter]::ToInt16($b,28) -ne 32){throw "Se esperaba BMP PAL de 640x512 y 32 bits $path"}
    # La vista de conducción de Fuji tiene marcador rojo en la recta del mapa.
    $map=$false
    for($y=111;$y -le 127 -and !$map;$y++){
        for($x=35;$x -le 191;$x++){
            $i=54+4*((511-$y)*640+$x)
            if($b[$i+2] -gt 190 -and $b[$i+1] -lt 65 -and $b[$i] -lt 55){$map=$true;break}
        }
    }
    if(!$map){continue}
    $mask=[byte[]]::new(640*512)
    $hits=[Collections.Generic.List[int]]::new()
    # Amarillo del balizamiento. Evita la hierba, el velocímetro y el podio.
    for($y=184;$y -lt 420;$y++){
        for($x=16;$x -lt 624;$x++){
            if(($y -gt 350 -and ($x -lt 80 -or $x -gt 470)) -or
               ($y -ge 260 -and $x -ge 258 -and $x -le 378) -or
               ($y -lt 195 -and $x -gt 450)){continue}
            $i=54+4*((511-$y)*640+$x)
            $red=$b[$i+2]
            if($red -lt 75 -or $b[$i] -gt $red*0.44){continue}
            $green=$b[$i+1]
            if($green -lt $red*0.65 -or $green -gt $red*0.94){continue}
            $pos=$y*640+$x
            $mask[$pos]=1
            $hits.Add($pos)
        }
    }
    $queue=[Collections.Generic.Queue[int]]::new()
    $items=foreach($seed in $hits){
        if(!$mask[$seed]){continue}
        $mask[$seed]=0
        $queue.Enqueue($seed)
        $left=$top=640
        $right=$bottom=$count=0
        while($queue.Count){
            $p=$queue.Dequeue()
            $x=$p%640
            $y=($p-$x)/640
            $count++
            if($x -lt $left){$left=$x}
            if($x -gt $right){$right=$x}
            if($y -lt $top){$top=$y}
            if($y -gt $bottom){$bottom=$y}
            # Une las franjas amarillas separadas por negro del mismo cono.
            foreach($offset in -15360,-10240,-7680,-5120,-3840,-2560,-1280,-641,-640,-639,-2,-1,1,2,639,640,641,1280,2560,3840,5120,7680,10240,15360){
                $next=$p+$offset
                if($mask[$next]){
                    $mask[$next]=0
                    $queue.Enqueue($next)
                }
            }
        }
        $width=$right-$left+1
        $height=$bottom-$top+1
        if($count -lt 4 -or $height -lt 4 -or $width -gt $height -or $height -lt ($bottom-180)*0.1){continue}
        $cx=($right+$left)/2
        [pscustomobject]@{Frame=[IO.Path]::GetFileNameWithoutExtension($path);X=$cx;Y=$bottom;OffsetX=$cx-320;Width=$width;Height=$height;Pixels=$count}
    }
    $items | Sort-Object Y -Descending
}

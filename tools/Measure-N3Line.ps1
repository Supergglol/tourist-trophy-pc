#requires -Version 7.0
# Mide el punto rojo del mapa de N3 en capturas PAL. Unidades de pantalla.
param([Parameter(Mandatory)][string[]]$Frames)
$ErrorActionPreference='Stop'
foreach($path in $Frames){
    $bytes=[IO.File]::ReadAllBytes((Get-Item -LiteralPath $path).FullName)
    if($bytes.Length -ne 54+640*512*4 -or [BitConverter]::ToInt32($bytes,18) -ne 640 -or
        [BitConverter]::ToInt32($bytes,22) -ne 512){throw "Formato inesperado $path"}
    $n=$sx=$sy=0
    for($y=99;$y -le 218;$y++){
        for($x=24;$x -le 142;$x++){
            $i=54+4*((511-$y)*640+$x)
            if($bytes[$i+2] -gt 205 -and $bytes[$i+1] -lt 65 -and $bytes[$i] -lt 55){
                $sx+=$x;$sy+=$y;$n++
            }
        }
    }
    $angle=$radius=$null
    if($n -ge 5 -and $n -le 65){
        $dx=$sx/$n-81.5
        $dy=($sy/$n-159.5)*0.91
        $radius=[Math]::Round([Math]::Sqrt($dx*$dx+$dy*$dy),2)
        $angle=[Math]::Round(([Math]::Atan2($dx,-$dy)*180/[Math]::PI+360)%360,1)
    }
    [pscustomobject]@{Field=[int](([IO.Path]::GetFileNameWithoutExtension($path) -split '-')[-1]);Pixels=$n;Radius=$radius;Angle=$angle}
}

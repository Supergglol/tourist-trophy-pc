#requires -Version 7.0
<#
.SYNOPSIS
Agrupa las últimas capturas válidas de cada par circuito/moto de Arcade.
Conserva los píxeles originales para revisar el HUD al 100 % de zoom.
Una imagen aislada no demuestra movimiento ni una vuelta completada.
#>
param(
    [string]$Build=(Join-Path $PSScriptRoot '../build'),
    [ValidateRange(1,12)][int]$Columns=5
)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$routes=@(& (Join-Path $PSScriptRoot 'Measure-ArcadeCoverage.ps1') -Build $Build |
    Sort-Object @{Expression={if($_.Traza -match '^route-(\d+)-'){[int]$Matches[1]}else{[int]::MaxValue}}},Circuito,Moto)
if(!$routes.Count){throw 'No hay capturas válidas de Arcade'}
$Columns=[Math]::Min($Columns,$routes.Count)
$rows=[int][Math]::Ceiling($routes.Count/$Columns)
$output=Join-Path $Build 'arcade-coverage.png'
$sheet=[Drawing.Bitmap]::new(648*$Columns,560*$rows)
$canvas=$font=$null
try{
    $canvas=[Drawing.Graphics]::FromImage($sheet)
    $canvas.Clear([Drawing.Color]::FromArgb(19,26,37))
    $font=[Drawing.Font]::new('Consolas',20,[Drawing.GraphicsUnit]::Pixel)
    for($i=0;$i -lt $routes.Count;$i++){
        $route=$routes[$i]
        $base=[IO.Path]::GetFileNameWithoutExtension($route.Traza)
        $file=Join-Path $Build "$base-$($route.UltimoFlip).bmp"
        $x=4+648*($i%$Columns)
        $y=560*[int][Math]::Floor($i/$Columns)
        $pair=if($base -match '^route-(\d+-\d+)-'){$Matches[1]}else{'?'}
        $label="$pair  $($route.Circuito) / $($route.Moto)  ·  flip $($route.UltimoFlip)"
        $canvas.DrawString($label,$font,[Drawing.Brushes]::White,$x,($y+8))
        $frame=[Drawing.Bitmap]::FromFile($file)
        try{
            if($frame.Width -ne 640 -or $frame.Height -ne 512){throw "Dimensiones inesperadas en $file"}
            $canvas.DrawImageUnscaled($frame,$x,($y+40))
        }finally{$frame.Dispose()}
    }
    $sheet.Save($output,[Drawing.Imaging.ImageFormat]::Png)
    [pscustomobject]@{Capturas=$routes.Count;Ancho=$sheet.Width;Alto=$sheet.Height;Archivo=$output}
}finally{
    if($font){$font.Dispose()}
    if($canvas){$canvas.Dispose()}
    $sheet.Dispose()
}

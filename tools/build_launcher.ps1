param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference = 'Stop'
if (Get-Process coretest -ErrorAction Ignore) { throw 'Hay un coretest activo.' }
$dir = (Get-Item -LiteralPath $Directory).FullName
$compiler = Join-Path $env:SystemRoot 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$source = Join-Path $PSScriptRoot '..\src\Launcher.cs'
$report = Join-Path $PSScriptRoot '..\src\PalReport.cs'
$output = Join-Path $dir 'Jugar.exe'
& $compiler /nologo /target:winexe /codepage:65001 /optimize+ "/out:$output" $source $report
if ($LASTEXITCODE) { throw 'Falló la compilación del lanzador.' }
$app = Start-Process -FilePath $output -ArgumentList '--check' -WindowStyle Hidden -PassThru -Wait
if ($app.ExitCode) { throw 'Comprueba el ejecutable seleccionado en Graphics.ini.' }

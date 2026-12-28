#requires -Version 7.0
# Invoke in a separate pwsh session to isolate the technical test environment.
param([string]$Python="$HOME/AppData/Local/Python/bin/python.exe")
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if(Get-Process coretest,ninja -ErrorAction Ignore){throw 'busy'}
$dir=Join-Path $PWD ('build/swarm-copy-'+[guid]::NewGuid())
[void][IO.Directory]::CreateDirectory($dir)
Copy-Item -LiteralPath 'build/PAL-slot1-es.ttmc' -Destination (Join-Path $dir PAL-slot1.ttmc)
$env:TT_TEST_CARD_DIR=$dir
$env:TT_CARD_PROFILE=$null
$env:TT_PAD_SEQUENCE='1'
$env:TT_CARD='1'
$env:TT_TRACE_CARD='1'
$env:TT_RESUME_TEST='1'
$env:TT_TEST_FLIPS='850'
$env:TT_LANGUAGE='es'
$env:TT_MENU_TAPS='849=0'
$env:TT_TRACE_TRANSFERS='1'
$log=Join-Path $dir 'trace.log'
$dir
./InspectCore.ps1 -TraceFile $log *>&1 | Out-File -LiteralPath (Join-Path $dir 'host.log')
rg 'capture limit|Local step|fault |untranslated PC|slot124|video fields|reports |card .*rc' $log | Select-Object -Last 10
if((Get-FileHash -LiteralPath 'build/PAL-slot1-es.ttmc').Hash -ne (Get-FileHash -LiteralPath (Join-Path $dir PAL-slot1.ttmc)).Hash){throw 'Cambió la copia de prueba'}
& $Python -B tools/Check-PalTransfers.py $log
if($LASTEXITCODE){throw 'Traza incompleta'}

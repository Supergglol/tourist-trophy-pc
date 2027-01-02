# Replay an existing private capture without writing to the original files.
param([string]$Python="$HOME/AppData/Local/Python/bin/python.exe")
$ErrorActionPreference='Stop'
if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'Núcleo ocupado'}
Push-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
try {
    foreach($name in 'CheckPalRpcDelivery','CheckPalRpcIrq','TestPalRpcEnd'){
        & $Python -B "tools/$name.py"
        if($LASTEXITCODE){throw "Falló $name"}
    }
} finally {
    Pop-Location
}

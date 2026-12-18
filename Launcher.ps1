param([string]$Iso)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
Write-Host 'Tourist Trophy PC | Prueba de recompilacion PAL. No inicia el juego completo.'
if (!$Iso) { $Iso = (Read-Host 'Ruta de tu copia legal (.iso)').Trim('"') }
if (!$Iso -or ![IO.File]::Exists($Iso) -or [IO.Path]::GetExtension($Iso) -ne '.iso') {
    throw 'Se requiere una ISO local.'
}
$env:TT_DISC = (Resolve-Path -LiteralPath $Iso).Path
Write-Host 'Verificando imagen completa (SHA-256)...'
$sha=[Security.Cryptography.SHA256]::Create()
$inputFile=[IO.File]::OpenRead($env:TT_DISC)
try { $digest=[BitConverter]::ToString($sha.ComputeHash($inputFile)).Replace("-","") }
finally { $inputFile.Dispose(); $sha.Dispose() }
if ($digest -ne '3EEF5D72FFB9A6F949A6B98949F50DDBA2F4CBAB89BD8798860D81DD64E9EFD1') {
    throw 'Imagen distinta de la copia PAL SCES-53372 verificada. No se ejecutara.'
}
& .\verify.cmd
if ($LASTEXITCODE) { throw 'Fallo la compilacion o la prueba.' }
& .\Analyze.ps1

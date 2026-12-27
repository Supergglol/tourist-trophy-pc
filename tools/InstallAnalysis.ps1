$ErrorActionPreference='Stop'
$dir=Join-Path (Split-Path -Parent $PSScriptRoot) '.tt-local'
[IO.Directory]::CreateDirectory($dir) | Out-Null
function Install-VerifiedArchive($url,$sha,$target,$marker){
    if(Test-Path -LiteralPath (Join-Path $target $marker)){return}
    $zip=Join-Path $dir ($url.Split('/')[-1])
    if(!(Test-Path -LiteralPath $zip) -or (Get-FileHash -LiteralPath $zip).Hash -ne $sha){
        & curl.exe -fsSL --retry 2 -o "$zip.partial" $url
        if($LASTEXITCODE -or (Get-FileHash -LiteralPath "$zip.partial").Hash -ne $sha){throw "Archivo no verificado $url"}
        [IO.File]::Move("$zip.partial",$zip,$true)
    }
    [IO.Directory]::CreateDirectory($target) | Out-Null
    & tar.exe -xf $zip -C $target
    if($LASTEXITCODE -or !(Test-Path -LiteralPath (Join-Path $target $marker))){throw "Extracción incompleta $zip"}
}
Install-VerifiedArchive 'https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.2_build/ghidra_12.2_PUBLIC_20261016.zip' '2c2cd776db3c1f6a097ba418922378ac3649cadd5e844a6f5f088ae628a7be67' $dir 'ghidra_12.2_PUBLIC/support/analyzeHeadless.bat'
$extensions=Join-Path $dir 'ghidra_12.2_PUBLIC/Ghidra/Extensions'
Install-VerifiedArchive 'https://github.com/chaoticgd/ghidra-emotionengine-reloaded/releases/download/v2.1.39/ghidra_12.2_PUBLIC_20261029_ghidra-emotionengine-reloaded.zip' '68a5657c54252ebd6075ebeb26d7bdec1881d18da4d053f62d9a040cb1de70c6' $extensions 'ghidra-emotionengine-reloaded/extension.properties'

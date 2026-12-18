$ErrorActionPreference='Stop'
$files=@('Analyze.ps1','Launcher.ps1','InspectCore.ps1','verify.cmd','README.md','CMakeLists.txt','src/launcher.cpp','src/recompiler/lift.cpp','src/recompiler/ranges.hpp','tests/flow.hpp','tests/probe.cpp','tests/ranges_test.hpp','docs/core.md','docs/arranque.md','docs/viabilidad.md','.gitignore')
$stage=Join-Path $PWD.Path ('build/package-'+[guid]::NewGuid())
foreach($file in $files){
    $target=Join-Path $stage $file
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
    Copy-Item -LiteralPath $file -Destination $target
}
Copy-Item -LiteralPath 'build/TTLauncher.exe' -Destination $stage
[IO.Compression.ZipFile]::CreateFromDirectory($stage,(Join-Path $PWD.Path 'build/TTLauncher-win64.zip'))

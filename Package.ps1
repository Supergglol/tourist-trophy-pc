$ErrorActionPreference='Stop'
$files=@('Analyze.ps1','Launcher.ps1','InspectCore.ps1','verify.cmd','README.md','CMakeLists.txt','src/launcher.cpp','src/notice.cpp','Notice.ps1','src/video.hpp','src/pad.hpp','src/pal_window.hpp','src/graphics_bus.hpp','tests/graphics.cpp','src/recompiler/lift.cpp','src/recompiler/ranges.hpp','tests/video.cpp','tests/flow.hpp','tests/probe.cpp','tests/ranges_test.hpp','docs/core.md','docs/arranque.md','docs/viabilidad.md','.gitignore')
$stage=Join-Path $PWD.Path ('build/package-'+[guid]::NewGuid())
foreach($file in $files){
    $target=Join-Path $stage $file
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
    Copy-Item -LiteralPath $file -Destination $target
}
Copy-Item -LiteralPath 'build/TTLauncher.exe' -Destination $stage
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip=Join-Path $PWD.Path 'build/TTLauncher-win64.zip'
[IO.Compression.ZipFile]::CreateFromDirectory($stage,"$stage.zip")
[IO.File]::Copy("$stage.zip",$zip,$true)
$stage




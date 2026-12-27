#requires -Version 7.0
param(
 [Parameter(Mandatory,Position=0)]
 [ValidateSet('setup','build','core-only','run','test','test-fast','diagnose','benchmark','compare','package','replay','capture')]
 [string]$Action,
 [string]$Capture,
 [string]$Trace='build/menu-live-fixed.log',[string]$Baseline='build/menu-live-fixed.log',
 [long]$StartFlip=1000,[long]$EndFlip=1300,
 [ValidateRange(0,100)][double]$MaxLossPercent=5,
 [ValidateRange(1,3600)][int]$TimeoutSeconds=120
)
$ErrorActionPreference='Stop'
function Invoke-DevBuild {
    if (Get-Process coretest,ninja,ctest -ErrorAction Ignore) { throw 'coretest, ninja o ctest activo' }
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $line='cmake --build build'
    $targets=@()
    if ($Action -eq 'core-only') {
        $line+=' --target coretest'
        $targets=@('coretest')
    }
    if ($Action -eq 'replay') {
        $line+=' --target frame_replay'
        $targets=@('frame_replay')
    }
    if ($Action -eq 'setup') {
        $line='cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release && '+$line
    } else {
        $dry=@(ninja -C build -n @targets 2>&1)
        if (!$LASTEXITCODE -and $dry[-1] -eq 'ninja: no work to do.') {
            Write-Host "Sin cambios ($($clock.ElapsedMilliseconds) ms)"
            return
        }
    }
    if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
        $line='call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && '+$line
    }
    cmd.exe /d /c $line
    if ($LASTEXITCODE) { throw "Build $LASTEXITCODE" }
    Write-Host "Build $($clock.ElapsedMilliseconds) ms"
}
Push-Location -LiteralPath $PSScriptRoot
try {
    switch ($Action) {
        capture {
            $name="tsu2250-$([guid]::NewGuid()).bin"
            $previous=$env:TT_RECORD_FRAME,$env:TT_FRAME_PATH
            try {
                $env:TT_RECORD_FRAME='2250'
                $env:TT_FRAME_PATH=$name
                & ./tools/Test-Tsukuba.ps1 -Flips 2251
                if (!(Test-Path -LiteralPath "build/$name")) { throw 'Falta captura' }
                Write-Host "Captura build/$name"
            } finally {
                $env:TT_RECORD_FRAME=$previous[0]
                $env:TT_FRAME_PATH=$previous[1]
            }
        }
        replay {
            if (!$Capture) {
                $Capture=(Get-ChildItem -LiteralPath build -Filter 'tsu2250-*.bin' |
                    Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName
            }
            if (!$Capture) { throw 'Ejecuta dev.ps1 capture una vez' }
            Invoke-DevBuild
            $image="build/replay-$([guid]::NewGuid()).bmp"
            & ./build/frame_replay.exe $Capture $image
            $rc=$LASTEXITCODE
            if (Test-Path -LiteralPath $image) { Write-Host $image }
            if ($rc -eq 2) { throw 'Diferencia con la captura original' }
            if ($rc) { throw "Replay $rc" }
        }
        diagnose {
            foreach ($tool in 'cmake','ninja','ctest','clang++','sccache','rg','pwsh') {
                $path=(Get-Command $tool -ErrorAction Ignore).Source
                "$tool = $($path ?? 'fuera de PATH')"
            }
            Get-Process coretest,ninja,ctest -ErrorAction Ignore | Select-Object Name,Id,CPU
        }
        benchmark { & ./tools/fliptrace/Measure-Flip.ps1 $Trace $StartFlip $EndFlip }
        compare {
            if ((Get-Item -LiteralPath $Trace).FullName -eq (Get-Item -LiteralPath $Baseline).FullName) {
                throw 'Indica -Trace distinto de -Baseline'
            }
            & ./tools/fliptrace/Measure-Flip.ps1 $Trace $StartFlip $EndFlip -Baseline $Baseline -MaxLossPercent $MaxLossPercent
        }
        package {
            # Only standalone tooling. Package.ps1 also collects private sources.
            & ./tools/fliptrace/Test-Flip.ps1
            $files='LICENSE','README.md','sample.txt','Measure-Flip.ps1','Test-Flip.ps1' |
                ForEach-Object { (Get-Item -LiteralPath "tools/fliptrace/$_").FullName }
            $zip=Join-Path $PWD.Path "build/fliptrace-$([guid]::NewGuid()).zip"
            $archive=[IO.Compression.ZipFile]::Open($zip,'Create')
            try {
                foreach ($file in $files) {
                    [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$file,[IO.Path]::GetFileName($file))
                }
            } finally { $archive.Dispose() }
            $zip
        }
        default {
            Invoke-DevBuild
            if ($Action -like 'test*') {
                & ./tools/fliptrace/Test-Flip.ps1
                $options=@('--test-dir','build','--no-tests=error','--timeout',$TimeoutSeconds,'--output-on-failure')
                if ($Action -eq 'test-fast') { $options+=@('-E','^core_entry$') }
                ctest @options
                if ($LASTEXITCODE) { throw "CTest $LASTEXITCODE" }
            } elseif ($Action -eq 'run') {
                & ./PROBAR-MENU.cmd
                if ($LASTEXITCODE) { throw "Menu $LASTEXITCODE" }
            }
        }
    }
} finally { Pop-Location }


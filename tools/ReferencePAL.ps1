# PCSX2 1.6 local reference. Keep firmware sidecars and saves separate.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$folder=Join-Path $root '.tt-local\reference'
$exe=Join-Path ${env:ProgramFiles(x86)} 'PCSX2\pcsx2.exe'
$docs=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'PCSX2'
$disc=if($env:TT_DISC){$env:TT_DISC}else{Join-Path $root 'Tourist Trophy TRRS.iso'}
if(Get-Process -Name 'pcsx2','pcsx2-qt','coretest' -ErrorAction SilentlyContinue){throw 'Hay una sesión activa'}
foreach($part in 'inis','bios','snaps','sstates','memcards','logs'){
    [IO.Directory]::CreateDirectory((Join-Path $folder $part))|Out-Null
}
$config=Join-Path $folder 'inis'
$ui=Join-Path $config 'PCSX2_ui.ini'
if(!(Test-Path -LiteralPath $ui)){
    $settings=[IO.File]::ReadAllText((Join-Path $docs 'inis\PCSX2_ui.ini'))
    $rom=([regex]::Match($settings,'(?m)^BIOS=([^\r\n]+)').Groups[1].Value).Replace('\\','\')
    if(!(Test-Path -LiteralPath $rom -PathType Leaf)){throw 'BIOS local no configurada'}
    Copy-Item -LiteralPath $rom -Destination (Join-Path $folder 'bios')
    foreach($part in 'PCSX2_vm.ini','LilyPad.ini','GSdx.ini','SPU2-X.ini'){
        Copy-Item -LiteralPath (Join-Path $docs "inis\$part") -Destination $config
    }
    $settings=$settings.Replace($docs.Replace('\','\\'),$folder.Replace('\','\\'))
    $settings=$settings -creplace '(?m)^CurrentIso=.*','CurrentIso='
    $settings=$settings -replace '(?m)^(Slot[12]_Enable|UseDefault(Snapshots|Savestates|MemoryCards|Logs|Bios))=enabled','$1=disabled'
    [IO.File]::WriteAllText($ui,$settings)
}
$p=Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -ArgumentList @('--nogui','--windowed','--cfgpath',('"{0}"' -f $config),('"{0}"' -f $disc)) -PassThru
$p.Id

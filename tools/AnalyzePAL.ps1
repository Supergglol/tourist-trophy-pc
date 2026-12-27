param([ValidateSet('boot','core')][string]$Image='core',[ValidatePattern('^[0-9a-fA-F]{1,8}$')][string]$Address,[switch]$Import,[switch]$Refresh)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=if($Image -eq 'boot'){'SCES_533.72'}else{'core-local.bin'}
$digest=(Get-FileHash -LiteralPath (Join-Path $root "build/$source")).Hash.ToLowerInvariant()
$name=if($Image -eq 'boot'){$source}else{"CORE_$($digest.Substring(0,16)).bin"}
$index=Join-Path $root 'tools/IndexPAL.py'
if($Address -and ($Import -or $Refresh)){
    & $PSCommandPath -Image $Image -Import:$Import -Refresh:$Refresh
    $Import=$false
    $Refresh=$false
}
$generation='12.2-2.1.39-'+((Get-FileHash -LiteralPath "$PSScriptRoot\ExportPAL.java").Hash)+((Get-FileHash -LiteralPath "$PSScriptRoot\SeedPAL.java").Hash)
if(!$Refresh -and !$Import){
    if($Address){
        & py $index --image $Image --cached $generation | Out-Null
        if($LASTEXITCODE){& $PSCommandPath -Image $Image -Refresh}
    }
    $lookup=@('--image',$Image,'--cached',$generation)
    if($Address){$lookup+=@('--addr',$Address)}
    & py $index @lookup
    if(!$LASTEXITCODE){return}
}
[IO.Directory]::CreateDirectory((Join-Path $root 'build/ghidra'))|Out-Null
if($Import -and $Image -eq 'core'){
    & py $index --prepare
    if($LASTEXITCODE){throw 'CORE'}
}
$drive=90..70|ForEach-Object {"$([char]$_):"}|Where-Object {!(Test-Path -LiteralPath "$_\")}|Select-Object -First 1
if(!$drive){throw 'Sin unidad libre'}
& subst.exe $drive $root
if($LASTEXITCODE){throw 'subst'}
try{
    $env:JAVA_HOME=Split-Path (Split-Path (Get-Command javac.exe).Source)
    $env:GHIDRA_HEADLESS_MAXMEM='3G'
    $gh="$drive\.tt-local\ghidra_12.2_PUBLIC\support\analyzeHeadless.bat"
    $params=@("$drive\build\ghidra",'PAL','-scriptPath',"$drive\tools",'-max-cpu','4')
    if($Import){
        $params+=@('-import',"$drive\build\$name",'-processor','r5900:LE:32:default','-cspec','default','-analysisTimeoutPerFile','900')
        if($Image -eq 'core'){$params+=@('-loader','BinaryLoader','-loader-baseAddr','100000','-preScript','SeedPAL.java','100008','4d1480','4d1254','2263a8','4c3e60','4d60c0','4bbde8','465d28')}
    }else{$params+=@('-process',$name,'-noanalysis')}
    $out="$drive\build\gh-$Image-$PID.jsonl"
    $log="$drive\build\gh-$Image-export.log"
    $params+=@('-postScript','ExportPAL.java',$out,$digest,$generation)
    if($Address){$params+=$Address}
    & $gh @params *> $log
    if($LASTEXITCODE -or !(Select-String -Quiet -LiteralPath $log -SimpleMatch 'PAL_EXPORT_OK')){throw "Ghidra: build/gh-$Image-export.log"}
    $load=@('--image',$Image,'--import-json',$out)
    if($Address){$load+=@('--addr',$Address)}
    & py $index @load
    if($LASTEXITCODE){throw 'SQLite'}
    Remove-Item -LiteralPath $out
}finally{& subst.exe $drive /D}

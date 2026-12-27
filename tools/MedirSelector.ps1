param([string]$Build='build')
$ErrorActionPreference='Stop'
$log=Join-Path $Build 'pal-timing.log'
$trace=Join-Path $Build 'trace.log'
if(!(Select-String -LiteralPath $trace -Quiet -Pattern 'CORE capture limit 2110')){
    throw 'La última prueba no terminó en 2110.'
}
function Get-SelectorTimes([string]$Path) {
    $samples=@{}
    foreach($line in Get-Content -LiteralPath $Path -Tail 10){
        if($line -match '^(\d+) ms flip (\d+) steps (\d+)'){
            $samples[[int]$Matches[2]]=@([long]$Matches[1],[long]$Matches[3])
        }
    }
    foreach($i in 1650..2100 | Where-Object {$_ % 50 -eq 0}){
        if(!$samples.ContainsKey($i)){throw "Falta la muestra $i en $Path"}
    }
    return $samples
}
$times=Get-SelectorTimes $log
$base=Join-Path $Build 'fps-base'
if(Test-Path -LiteralPath $base){
    $ref=Get-SelectorTimes (Join-Path $base 'pal-timing.log')
    foreach($i in $times.Keys){
        if($times[$i][1] -ne $ref[$i][1]){throw "Divergencia de pasos en $i"}
    }
    foreach($bmp in Get-ChildItem -LiteralPath $base -Filter 'pal-*.bmp'){
        $actual=Get-FileHash -LiteralPath (Join-Path $Build $bmp.Name)
        if($actual.Hash -ne (Get-FileHash -LiteralPath $bmp.FullName).Hash){
            Write-Warning "Cambió la imagen $($bmp.Name)"
        }
    }
}
foreach($interval in @(@(1650,1750),@(1750,1950),@(1950,2000),@(2000,2100),@(1650,2100))){
    $a,$b=$interval
    $ms=($times[$b][0]-$times[$a][0])/($b-$a)
    [pscustomobject]@{Tramo="$a-$b";Ms=[math]::Round($ms,2);FPS=[math]::Round(1000/$ms,2)}
}

#requires -Version 7.0
param([ValidateRange(1500,10000)][int]$Limit=1500,
      [string]$Taps='680=2,740=4096,1520=4096,1645=8')
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot '../build'
$timing=Join-Path $build 'pal-timing.log'
$card=Join-Path $build 'PAL-test-first-save.ttmc'
$baseline=(Get-FileHash -LiteralPath $card).Hash
$previous=$env:TT_LEGACY_DISPATCH
$shots=@(489,1499,($Limit-1)) | Sort-Object -Unique
try{
    foreach($mode in 'legacy','index'){
        if($mode -eq 'legacy'){$env:TT_LEGACY_DISPATCH='1'}else{$env:TT_LEGACY_DISPATCH=$null}
        $offset=if([IO.File]::Exists($timing)){[IO.FileInfo]::new($timing).Length}else{0}
        $log=Join-Path $build "compare-$mode-$([guid]::NewGuid()).log"
        & "$PSScriptRoot/Test-PalMenus.ps1" -Languages es -ResumeCard -CardCopy $card -Limit $Limit -Shots $shots -Taps $Taps *>&1 | Out-File -LiteralPath $log
        if((Get-FileHash -LiteralPath $card).Hash -ne $baseline){throw "Tarjeta modificada en $mode"}
        $run=(Select-String -LiteralPath $log -Pattern 'menu-es-[a-f0-9-]{36}' | Select-Object -First 1).Matches[0].Value
        $prefix=Join-Path $build $run
        $file=[IO.File]::OpenRead($timing)
        try{
            $file.Position=$offset
            $rows=[IO.StreamReader]::new($file).ReadToEnd().Trim() -split '\r?\n'
        }finally{$file.Dispose()}
        $ticks=@{}
        $checks=foreach($row in $rows){
            if($row -notmatch '^(\d+) ms flip (\d+) steps (\d+)$'){throw "Lectura inválida $row"}
            $ticks.Add([int]$Matches[2],[long]$Matches[1])
            "$($Matches[2]) $($Matches[3])"
        }
        $last=$Limit-($Limit%50)
        if(!$ticks.ContainsKey(150) -or !$ticks.ContainsKey($last)){throw 'Medición incompleta'}
        $ms=$ticks[$last]-$ticks[150]
        foreach($shot in $shots){$checks+="$shot "+(Get-FileHash -LiteralPath "$prefix-$shot.bmp").Hash}
        $checks | Set-Content -LiteralPath "$prefix.checks"
        Write-Host "$mode $run 150-$last $ms ms"
        if($mode -eq 'legacy'){$reference=$checks;$before=$ms}
        else{
            if(($reference -join '|') -ne ($checks -join '|')){throw 'Diferencias en pasos o capturas'}
            Write-Host ("{0} puntos y {1} BMP idénticos. Reducción de tiempo {2:P2}" -f $rows.Count,$shots.Count,(1-$ms/$before))
        }
    }
}finally{$env:TT_LEGACY_DISPATCH=$previous}

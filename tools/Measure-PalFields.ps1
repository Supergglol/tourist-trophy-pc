#requires -Version 7.0
param([string]$Log=(Join-Path $PSScriptRoot '../build/pal-timing.log'),
      [int]$From=2400,[int]$To=2750)
$ErrorActionPreference='Stop'
$samples=@()
foreach($line in (Get-Content -LiteralPath $Log -Tail 220)){
    if($line -notmatch '^(\d+) ms flip (\d+) steps (\d+)'){continue}
    $ms=[long]$Matches[1];$flip=[int]$Matches[2];$steps=[long]$Matches[3]
    if($samples.Count -and $flip -le $samples[-1].Field){$samples=@()}
    if($flip -le $To -and $flip -ge $From){
        $samples+=[pscustomobject]@{Field=$flip;Ms=$ms;Steps=$steps}
    }
}
if($samples.Count -lt 2 -or $samples[0].Field -ne $From -or $samples[-1].Field -ne $To){
    throw 'Faltan extremos en la última ejecución. Usa campos registrados en el log.'
}
$elapsed=$samples[-1].Ms-$samples[0].Ms
if($elapsed -le 0){throw 'Tiempos no válidos'}
[pscustomobject]@{
    From=$From;To=$To;ElapsedMs=$elapsed
    Steps=$samples[-1].Steps-$samples[0].Steps
    MsPerField=[math]::Round($elapsed/($To-$From),3)
    FieldsPerSecond=[math]::Round(1000*($To-$From)/$elapsed,3)
}

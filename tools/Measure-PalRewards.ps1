#requires -Version 7.0
<#
.SYNOPSIS
Resume referencias históricas ya comprobadas por Test-PalProgression.
Una señal de audio o una carga de pista no acredita un premio ni un desbloqueo.
No lanza el juego ni escribe en la tarjeta.
#>
param([string]$Build=(Join-Path $PSScriptRoot '../build'))
$ErrorActionPreference='Stop'
$p=Get-Content -LiteralPath (Join-Path $Build 'progression-es.json') -Raw | ConvertFrom-Json
if($p.EstadoAuditoria -ne 'Referencias comprobadas' -or $p.Fallos.Count -or !$p.Novato){
    throw 'La auditoría de progresión está incompleta'
}
$byLesson=@{}
foreach($m in $p.MedallasHistoricas){
    if($m.Leccion -notmatch '^N([1-9]|10)$' -or $byLesson.ContainsKey($m.Leccion) -or
       $m.Medalla -notin 'Oro','Plata','Bronce' -or [int]$m.TiempoMs -le 0 -or
       [int]$m.CampoGuardado -le 0 -or ![IO.File]::Exists($m.CapturaRecarga)){
        throw "Referencia de medalla ausente o inválida en $($m.Leccion)"
    }
    $byLesson[$m.Leccion]=$m
}
$pending=@(1..10 | ForEach-Object {"N$_"} | Where-Object {!$byLesson.ContainsKey($_)})
if($p.Novato.Acreditadas -ne "$($byLesson.Count)/10" -or
   ($pending -join ',') -ne ($p.Novato.Pendientes -join ',') -or
   $p.Novato.ExamenAprobado -ne $byLesson.ContainsKey('N10')){
    throw 'El contador de Novato no coincide con las medallas históricas'
}
# Las cadenas del índice pueden corresponder a otra sesión de la misma lección.
# Se informan por separado y nunca se suman como nuevas medallas.
$chains=@($p.RutasHistoricas | Where-Object GuardadoLeido | Select-Object Novato,GuardadoLeido)
$access=@($p.AccesosHistoricos | Where-Object Resultado -eq 'AccesoPista')
$denied=@($p.AccesosHistoricos | Where-Object Resultado -eq 'Denegado')
$exam=if($byLesson.ContainsKey('N10')){'Aprobado'}
      elseif(10 -in $access.Novato){'Acceso a pista acreditado'}
      else{'Sin acceso positivo acreditado'}
[pscustomobject]@{
    UTC=$p.UTC
    Novato=$p.Novato.Acreditadas
    Medallas=@($p.MedallasHistoricas)
    RecargasVerificadas=$byLesson.Count
    CadenasHistoricas=$chains
    AccesosPista=$access
    Denegaciones=$denied
    ExamenN10=$exam
    PremiosMoto='Sin evidencia de concesión y recarga en este índice'
    Pendientes=$pending
}

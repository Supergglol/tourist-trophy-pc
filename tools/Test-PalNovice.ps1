#requires -Version 7.0
<#
.SYNOPSIS
Carga lecciones de Novato ES sin exigir medallas. Cada intento usa una
copia de la tarjeta y un proceso de pruebas, sin construir el ejecutable.
.DESCRIPTION
Para una sesión en marcha se puede continuar con Step-PalNovice.ps1.
RunAndCaptureOK comprueba el recurso, el cierre y una imagen visible.
No acredita que se haya ganado una medalla ni que la imagen sea de pista.
Para reproducir bloqueos, usa -Lessons 6 o una lista. Un fallo del juego
queda registrado y se prueba el resto. Un fallo de infraestructura aborta.
#>
param(
    [Parameter(Mandatory)][ValidateRange(1,9)][int[]]$Lessons,
    [string]$SavedCard=(Join-Path $PSScriptRoot '../build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc'),
    [switch]$Step,[switch]$TraceLicense,
    [ValidatePattern('^menu-es-[0-9a-f-]{36}$')][string]$AuditRun
)
$ErrorActionPreference='Stop'
if(($Step -or $AuditRun) -and $Lessons.Count -ne 1){throw 'Step y AuditRun requieren una lección inicial'}
$root=Split-Path -Parent $PSScriptRoot
$original=(Get-FileHash -LiteralPath (Join-Path $root 'Tourist Trophy.exe')).Hash
$previous=$env:TT_TRACE_LICENSE
$failed=@()
try{
    if($TraceLicense){$env:TT_TRACE_LICENSE='1'}
    foreach($n in ($Lessons|Select-Object -Unique)){
        $at=1150+120*($n-1)
        $taps=@('700=1','765=4','850=4096','985=4096')
        for($i=1;$i -lt $n;++$i){$taps+="$((990+120*$i))=8"}
        $taps+="$at=4096","$($at+260)=4096","$($at+440)=4096:185","$($at+640)=16"
        $pause=$at+700
        $options=@{Languages='es';ResumeCard=$true;StaticOnly=$true;CardCopy=$SavedCard
            Taps=$taps -join ',';Shots=@(($at-70),($at+210),($at+440),($at+625))
            Limit=$pause+1}
        if($Step){$options.PauseField=$pause;$options.Limit=10000}
        else{$options.Shots+=$pause}
        $prefix=$null
        if($AuditRun){
            $prefix=Join-Path $root "build/$AuditRun"
        }else{
            try{
                & "$PSScriptRoot/Test-PalMenus.ps1" @options -RunPrefix ([ref]$prefix) | Out-Host
            }catch{
                if(!$prefix -or ![IO.File]::Exists("$prefix.log") -or
                    !(Select-String -LiteralPath "$prefix.log" -Quiet -Pattern '^(fault |untranslated PC )')){throw}
            }
        }
        $lines=@(Select-String -LiteralPath "$prefix.log" -Pattern '^(CORE lookup (uk/license/uklt[0-9]+|tt[^/ ]+\.ad|open/tt[^/ ]+\.pat)$|fault |untranslated PC |Local step |CORE capture limit )' |
            Select-Object -ExpandProperty Line -Unique)
        $expected='CORE lookup uk/license/uklt100{0:d2}' -f $n
        $bad=@($lines -match '^(fault |untranslated PC |Local step )')
        $shot=if($Step){"$prefix-step-$pause.bmp"}else{"$prefix-$pause.bmp"}
        $limitOK=if($Step){
            $stops=@($lines -match '^CORE capture limit ')
            $stops.Count -eq 1 -and [int]($stops[0].Split(' ')[-1]) -ge $pause
        }else{"CORE capture limit $($pause+1)" -in $lines}
        $ok=(!$bad.Count -and $expected -in $lines -and $limitOK -and
             [IO.File]::Exists($shot) -and (& "$PSScriptRoot/Test-FieldVisible.ps1" $shot))
        if(!$ok){$failed+=$n}
        [pscustomobject]@{Lesson=$n;Resource=$expected -in $lines;RunAndCaptureOK=[bool]$ok
            Fault=$bad|Select-Object -First 1;Prefix=$prefix}
    }
}finally{
    [Environment]::SetEnvironmentVariable('TT_TRACE_LICENSE',($previous ?? [NullString]::Value))
    if((Get-FileHash -LiteralPath (Join-Path $root 'Tourist Trophy.exe')).Hash -ne $original){throw 'Ejecutable modificado durante las pruebas'}
}
if($failed.Count){throw "Revisar Novato $($failed -join ', ')"}

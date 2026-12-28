#requires -Version 7.0
<#
.SYNOPSIS
Agrupa HistoricalRoots de pal-matrix.json sin leer las trazas otra vez.
.DESCRIPTION
El catálogo refleja las rutas ES observadas en la matriz del 28/12/2026.
Un cierre limpio acredita una solicitud en la traza, no que la pantalla
sea interactiva. Las rutas ES/ sin contexto se conservan aparte. No se
suman sesiones entre recursos porque pueden compartir una misma traza.
#>
param([Parameter(Mandatory)][System.Collections.IDictionary]$Roots)
$ErrorActionPreference='Stop'
$catalog=[ordered]@{
    'Arranque'='boot/Check boot/Entry boot/Explain boot/Movie cursor/Cursor'
    'Arcade'='arcade/Capacity arcade/Car arcade/Course arcade/Game arcade/Top quick-arcade/Arcade'
    'Multijugador'='arcade/Split'
    'Contrarreloj'='quick-tt/TimeTrial'
    'Mundo'='ttmode/World ttmode/CourseEntry ttmode/Closet'
    'Garaje'='ttmode/Home ttmode/MachineList ttmode/FormEdit ttmode/Status'
    'Fabricantes'='ttmode/Maker'
    'Autoescuela'='ttmode/License ttmode/LicenseDetail quick-license/License'
    'Desafío'='ttmode/Challenge quick-challenge/Top'
    'Carreras'='ttmode/EventCourse ttmode/EventRace quick-event/RaceEvent'
    'Recorrido libre'='quick-freerun/FreeRun'
    'Fotografía'='ttmode/PhotoMode labomode/Photo'
    'Repeticiones'='labomode/LoadReplay labomode/ReplayTheater'
    'Música y créditos'='slide/Music arcade/Credit'
    'Opciones'='option/Album option/Arcade option/Color option/Controller option/Keyconfig option/Language option/Misc option/Option option/Race option/Replay option/Screen option/Sound option/SplitBattle option/Unit'
}
$groups=[ordered]@{}
$generic=@{}
foreach($name in $catalog.Keys){
    $groups[$name]=@(foreach($short in $catalog[$name].Split(' ')){
        $folder,$root=$short.Split('/')
        $generic["ES/${root}Root.gpb"]=$true
        "$folder/ES/${root}Root.gpb"
    })
}
$groups['ES sin contexto']=@($generic.Keys)
$known=@{}
foreach($paths in $groups.Values){foreach($path in $paths){$known[$path]=$true}}
$extra=@($Roots.Keys | Where-Object {$_ -match '^(?:[^/]+/)?ES/[^/]+Root\.gpb$' -and !$known.ContainsKey($_)})
if($extra.Count){$groups['Otros por clasificar']=$extra}
foreach($name in $groups.Keys){
    $resources=@(foreach($path in ($groups[$name]|Sort-Object)){
        $seen=$Roots.Contains($path)
        $count=if($seen){[int]$Roots[$path]}else{0}
        if($count -lt 0){throw "Recuento negativo en $path"}
        [pscustomobject]@{Ruta=$path;Observado=$seen;SesionesLimpias=$count}
    })
    $missing=@($resources|Where-Object {!$_.Observado})
    $open=@($resources|Where-Object {$_.Observado -and !$_.SesionesLimpias})
    [pscustomobject]@{
        Grupo=$name
        Observados=$resources.Count-$missing.Count
        ConCierre=$resources.Count-$missing.Count-$open.Count
        SinCierre=$open.Count
        Ausentes=$missing.Count
        Recursos=$resources
    }
}

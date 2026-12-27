#requires -Version 7.0
param([Parameter(Mandatory)][string]$Trace)
$ErrorActionPreference='Stop'
# Assets requested by the game. Validate the selected menu bike separately
# from the opponents loaded into the race.
$hits=Select-String -LiteralPath $Trace -Pattern '^(CORE lookup (menu/tt[a-z]{2}\d{4}$|tt\S+\.(ad|pat)$)|CORE capture limit |Test pad (2150|2404|2500) |Test steer |Local step |fault |untranslated PC )'
$lines=@($hits.Line)
$menu=@($lines -match '^CORE lookup menu/' -replace '^CORE lookup menu/','')
$models=@($lines -match '\.pat$' -replace '^CORE lookup |\.pat$',''|Select-Object -Unique)
$tracks=@($lines -match '\.ad$' -replace '^CORE lookup |\.ad$',''|Select-Object -Unique)
[pscustomobject]@{
    Trace=Split-Path -Leaf $Trace
    Course=$tracks -join ','
    Selector=$menu[-1]
    Loaded=$models -join ','
    SelectedLoaded=($menu.Count -gt 0 -and $models -contains $menu[-1])
    Inputs=($lines -match '^Test ' -replace '^Test ','') -join ','
    RecompiledOnDemand=($lines -match '^Local step ' -replace '^Local step (\w+).*','$1') -join ','
    Fault=($lines -match '^(fault |untranslated PC )') -join ','
    Limit=($lines -match '^CORE capture limit ' -replace '^CORE capture limit ','') -join ','
}

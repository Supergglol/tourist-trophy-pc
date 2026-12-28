#requires -Version 7.0
param([string]$Output,[string[]]$Units=@('core.inc','core_paths.inc','core_extra.inc','core_live.inc','core_menu.inc'))
$ErrorActionPreference='Stop'
$pcs=[Collections.Generic.SortedSet[int]]::new()
$pattern=[regex]::new('(?m)^case ([0-9]+):run_([a-f0-9]+)\(s\);return true;', 'Compiled')
foreach($name in $Units){
    $src=[IO.File]::ReadAllText([IO.Path]::GetFullPath($name))
    $matchesPc=$pattern.Matches($src)
    if(!$matchesPc.Count){throw "Missing block manifest in $name"}
    foreach($m in $matchesPc){
        $pc=[int]$m.Groups[1].Value
        if($pc -ne [Convert]::ToInt32($m.Groups[2].Value,16) -or $pc%4 -or $pc -lt 0x100000 -or $pc -ge 0x580000){
            throw "Unexpected block $pc in $name"
        }
        [void]$pcs.Add($pc)
    }
}
$writer=[IO.StringWriter]::new()
try{
    $writer.WriteLine('struct Machine;')
    foreach($pc in $pcs){$writer.WriteLine("void run_$($pc.ToString('x'))(Machine&);")}
    $writer.WriteLine('namespace { struct Entry { unsigned pc; void (*fn)(Machine&); }; constexpr Entry blocks[] = {')
    foreach($pc in $pcs){$writer.WriteLine("{$pc,run_$($pc.ToString('x'))},")}
    $writer.WriteLine('}; }')
    $writer.WriteLine('void (*palDispatch[0x480000/4])(Machine&) = {};')
    $writer.WriteLine('namespace { struct Init { Init(){ for(auto b:blocks) palDispatch[(b.pc-0x100000)/4]=b.fn; } } init; }')
}finally{$writer.Dispose()}
$path=[IO.Path]::GetFullPath($Output)
if(![IO.File]::Exists($path) -or [IO.File]::ReadAllText($path) -cne $writer.ToString()){
    [IO.File]::WriteAllText($path,$writer.ToString())
}
Write-Host "$($pcs.Count) static PAL entry points"

#requires -Version 7.0
<#
.SYNOPSIS
Comprueba sin arrancar el juego la rama del sondeo OSD de PAL.
No demuestra que otro programa o servicio OSD use la misma rama.
#>
param()
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$data=[IO.File]::ReadAllBytes((Join-Path $root 'build/core-local.bin'))
$flow=Get-Content -LiteralPath (Join-Path $root 'tests/flow.hpp') -Raw
function Read-PalInstruction([int]$pc){
    [BitConverter]::ToUInt32($data,$pc-0x100000+308)
}
function Assert-PalInstruction([int]$pc,[uint32]$expected){
    if((Read-PalInstruction $pc) -ne $expected){throw ('Revisar instrucción PAL {0:x}' -f $pc)}
}
foreach($pc in 0x50739c,0x5073c8){Assert-PalInstruction $pc (0x0c000000 -bor (0x4fe010 -shr 2))}
foreach($pc in 0x5073c0,0x5073d0){Assert-PalInstruction $pc (0x0c000000 -bor (0x4fe000 -shr 2))}
Assert-PalInstruction 0x4fe000 0x2403004a
Assert-PalInstruction 0x4fe010 0x2403004b
foreach($pc in 0x4fe004,0x4fe014){Assert-PalInstruction $pc 12}
foreach($service in 'require(r[3]==75);s.store(r[4],4,osd);break;', 'require(r[3]==74);osd=s.read(r[4],4);break;'){
    if(!$flow.Contains($service)){throw 'Revisar los servicios OSD del núcleo'}
}
# Comprobar la máscara, el valor de prueba y su relectura antes de restaurar OSD.
Assert-PalInstruction 0x5073a8 0x3c02ffff
Assert-PalInstruction 0x5073ac 0x34421fff
Assert-PalInstruction 0x5073b4 0x00621824
Assert-PalInstruction 0x5073bc 0x34632000
Assert-PalInstruction 0x5073c4 0xafa30004u
Assert-PalInstruction 0x5073d8 0x8fa20004u
Assert-PalInstruction 0x5073e0 0x00021342
Assert-PalInstruction 0x5073e8 0x30420007
Assert-PalInstruction 0x5073ec 0x2c420001
Assert-PalInstruction 0x507408 (0x0c000000 -bor (0x507390 -shr 2))
Assert-PalInstruction 0x507410 0x1040001e
$skip=0x507414+4*((Read-PalInstruction 0x507410) -band 65535)
if($skip -ne 0x50748c){throw 'Destino de rama inesperado'}
$mask=0xffff0000u -bor ((Read-PalInstruction 0x5073ac) -band 65535)
$test=(Read-PalInstruction 0x5073bc) -band 65535
foreach($bits in 0..7){
    $readback=(($bits -shl 13) -band $mask) -bor $test
    $v0=[int]((($readback -shr 13) -band 7) -lt 1)
    if($v0 -ne 0){throw "Se alcanza la copia para OSD $bits"}
}
Assert-PalInstruction 0x507434 0x3c048007
Assert-PalInstruction 0x507440 (0x0c000000 -bor (0x507338 -shr 2))
Assert-PalInstruction 0x507444 0x34844000
[pscustomobject]@{OSD='8/8';Branch='507410 -> 50748c';Copy='507440';Destination='80074000';ReachedFromProbe=$false}

#requires -Version 7.0
param([Parameter(Mandatory)][string]$Path)
# Diagnostic BMPs from writeFieldBmp are 640x512 BGRX. Reject stale, almost
# black boot text. A positive result does not prove a race or driving.
$data=[IO.File]::ReadAllBytes((Get-Item -LiteralPath $Path).FullName)
if($data.Length -ne 54+640*512*4 -or [BitConverter]::ToUInt16($data,0) -ne 0x4d42){
    throw "Formato de captura inesperado en $Path"
}
$visible=0
for($y=4;$y -lt 512;$y+=8){
    for($i=54+4*(640*$y+4);$i -lt 54+4*640*($y+1);$i+=32){
        if($data[$i] -gt 32 -or $data[$i+1] -gt 32 -or $data[$i+2] -gt 32){++$visible}
    }
}
return $visible -ge 52

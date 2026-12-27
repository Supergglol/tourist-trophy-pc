# Uso local tras TT_COMPARE_IPU=1 con guion hasta 1200. Solo se compara luminancia.
param([string]$Build='build')
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @'
using System;
using System.IO;
public static class CompareY{
public static void Run(string root){
var a=File.ReadAllBytes(root+"/ipu-check.bin");var b=File.ReadAllBytes(root+"/menu-y.raw");
// The menu uses 40 columns of 32 macroblocks. The first six frames
// include the transition and decoder preroll before the second open.
int size=1280*260;
if(a.Length%size!=0 || a.Length<114*size || b.Length<150*327680)
 throw new InvalidDataException("Captura incompleta");
double total=0;int peak=0;for(int i=6;i<a.Length/size;i++){
int best=999999,idx=0;
for(int j=Math.Max(0,i-8);j<Math.Min(i+9,150);j++){
int diff=0;
for(int k=0;k<1280;k++){
int p=i*size+k*260+4,q=j*327680+(k%32)*10240+k/32*16;
diff+=Math.Abs(a[p+68]-b[q+2564]);}
if(diff<best){best=diff;idx=j;}
}
if(idx!=i-6)throw new InvalidDataException($"Desfase en {i}, referencia {idx}");
int err=0,max=0;
for(int k=0;k<1280;k++){
int p=i*size+k*260+4,q=idx*327680+(k%32)*10240+k/32*16;
for(int r=0;r<256;r++){
int d=Math.Abs(a[p+r]-b[q+r/16*640+r%16]);err+=d;max=Math.Max(max,d);}
}
total+=err;peak=Math.Max(peak,max);if(i==107)Console.WriteLine($"{i} {BitConverter.ToInt32(a,i*size)} {idx} {err/327680.0:F2} {max}");
}
if(peak>4)throw new InvalidDataException($"Error máximo {peak}");
Console.WriteLine($"frames={a.Length/size-6} MAE={total/(a.Length/size-6)/327680:F4} max={peak}");}}
'@
[CompareY]::Run((Resolve-Path -LiteralPath $Build).Path)

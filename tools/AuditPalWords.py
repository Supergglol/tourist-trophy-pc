"""Classify unlabelled nonzero PAL words without counting them as translated."""
from InventoryPal import build, units
import collections
import re
import struct

data = (build/'core-local.bin').read_bytes()
words = memoryview(data)[308:308+0x47bf6c].cast('I')
marked = bytearray(len(words))
files = [build/(name+'.inc') for name in units] + list(build.glob('core_catalog.inc.*.cpp'))
if len(files) != len(units)+12:
    raise SystemExit('Build all catalog units first')
for path in files:
    for label in re.finditer(rb'^L(\d+):',path.read_bytes(),re.M):
        i = (int(label[1])-0x100000)//4
        if not 0 <= i < len(words):
            continue
        marked[i] = 1
        w = words[i]
        op = w>>26
        if (op in (2,3,4,5,6,7,20,21,22,23) or
            (op==1 and w>>16&30 != 24) or (op==0 and w&63 in (8,9)) or
            w>>18==0x1140 or w>>16==0x4100):
            if i+1 < len(words):
                marked[i+1] = 1
counts = collections.Counter()
ordinals = set()
for descriptor in range(0x5e0c80,0x5e0d00,32):
    offset = 4703980+descriptor-0x57c600
    signature,begin,end = struct.unpack_from('<8s16xII',data,offset)
    if signature!=b'ErXsTuB\0' or not 0x100000<=begin<end<=0x57bf6c or (end-begin)%8:
        raise SystemExit('Unexpected PAL import directory')
    for pc in range(begin,end-8,8):
        i = (pc-0x100000)//4
        if words[i]!=0x4d or words[i+1]>>16!=0x2400:
            raise SystemExit(f'Unexpected PAL import at {pc:x}')
        ordinals.add(i+1)
with (build/'pal-unmarked.tsv').open('w',encoding='ascii') as out:
    print('pc','word','category',sep='\t',file=out)
    for i,w in enumerate(words):
        if not w or marked[i]:
            continue
        pc = 0x100000+4*i
        category = 'unclassified'
        if i in ordinals and marked[i-1]:
            category = 'import-ordinal'
        elif 0x4fe7b0<=pc<0x4fe854 or 0x4fe8f0<=pc<0x4fe994:
            category = 'cache-sweep'
        counts[category]+=1
        print(f'{pc:06x}',f'{w:08x}',category,sep='\t',file=out)
print('nonzero',sum(bool(w) for w in words),'unmarked',sum(counts.values()),dict(counts))

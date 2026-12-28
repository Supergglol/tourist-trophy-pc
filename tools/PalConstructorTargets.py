"""Link consecutive constructor and consumer calls sharing a stack receiver.
Assumes the saved pointer and table field survive until the selected suffix.
"""
import csv
import hashlib
import sqlite3
import struct
from bisect import bisect_right
from collections import defaultdict
from InventoryPal import build,root
from ResolvePalIndirect import read,hx

core=(build/'core-local.bin').read_bytes()
db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
if db.execute("SELECT digest FROM image WHERE id='core'").fetchone()!=(hashlib.sha256(core).hexdigest(),):
    raise SystemExit('CORE mismatch')
funcs=sorted(f for f, in db.execute("SELECT addr FROM functions WHERE image='core'"))
entries=set(funcs)
code=memoryview(core)[308:308+0x47bf6c].cast('I')
def word(pc):
    return code[(pc-0x100000)//4]
def jal(pc):
    w=word(pc)
    return (w&0x3ffffff)*4 if w>>26==3 else None
def imm(w):
    return (w&65535)-((w&32768)<<1)
def field(addr):
    if not 0x57c600<=addr<0x61f37c or addr%4:
        raise ValueError('table address')
    return struct.unpack_from('<I',core,4703980+addr-0x57c600)[0]

# Match the SDK constructor suffix: LUI, LD ra, ADDIU, SW table(this),
# LD saved, JR ra. The parent's call delay slot saves the original a0.
def constructor(f):
    if not f or f not in entries:
        return
    for p in range(f+8,f+64,4):
        if not jal(p-8) or word(p-4)!=0x0080802d:
            continue
        a,b,c,d,e,g=[word(p+4*i) for i in range(6)]
        if (a>>16==0x3c03 and b>>16==0xdfbf and c>>16==0x2463 and
            d>>16==0xae03 and e>>16==0xdfb0 and g==0x03e00008):
            return ((a<<16)+imm(c))&0xffffffff,imm(d),p+12

calls=defaultdict(set)
for src,dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='UNCONDITIONAL_CALL'"):
    if not 0x100010<=src<0x57bf6c or jal(src)!=dst:
        continue
    for gap in (8,12,16):
        prev=src-gap
        ctor=constructor(jal(prev))
        if not ctor:
            continue
        slot=word(prev+4)
        reg=slot>>21&31
        if not (16<=reg<=23 or reg==30) or slot!=(reg<<21|0x202d) or word(src+4)!=slot:
            continue
        if any(word(j) for j in range(prev+8,src,4)):
            continue
        setup=next((q for q in range(prev-4,prev-24,-4) if word(q)>>16==0x27a0+reg),None)
        if not setup or any(word(q)>>26 not in (43,63) for q in range(setup+4,prev,4)):
            continue
        calls[dst].add((prev,src,*ctor))
snaps={name:(build/name).read_bytes()[-0x2000000:] for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin')}
reported=set()
with (build/'pal-constructor-targets.tsv').open('w',encoding='ascii',newline='') as f:
    out=csv.writer(f,delimiter='\t')
    out.writerow(('pc','start','target','constructor_call','callee_call','store','table','field','slot','saved_reg','origin','snapshot_matches'))
    # Do not consume the aggregate that can later include these results.
    for row in read(build/'pal-indirect-resolution.tsv'):
        if row['status']!='pending':
            continue
        pc=int(row['pc'],16)
        origin=funcs[bisect_right(funcs,pc)-1]
        for prev,src,writer_table,field_off,writer in sorted(calls.get(origin,())):
            for q in range(pc-4,max(pc-48,origin-4),-4):
                w=word(q)
                saved=w>>21&31
                if w>>26!=35 or imm(w)!=field_off or not 16<=saved<=23:
                    continue
                if not any(word(a)==(0x0080002d|saved<<11) for a in range(origin,q,4)):
                    continue
                base=w>>16&31
                disp=0
                target=None
                for a in range(q+4,pc,4):
                    v=word(a)
                    op,s,t=v>>26,v>>21&31,v>>16&31
                    if op==9 and s==base and t==base:
                        disp+=imm(v)
                    elif op==35 and s==base and t==word(pc)>>21&31:
                        target=disp+imm(v)
                    elif op in (35,33) and t!=base or op==0 and v&63 in (33,45):
                        continue
                    else:
                        target=None
                        break
                if target is None or target%8!=4:
                    continue
                addr=writer_table+target
                dst=field(addr)
                if dst not in entries or field(addr-4):
                    continue
                matches=sum(struct.unpack_from('<II',ram,addr-4)==(0,dst) for ram in snaps.values())
                out.writerow([*(f'{v:x}' for v in (pc,q,dst,prev,src,writer,writer_table,field_off,target)),saved,f'{origin:x}',matches])
                reported.add(pc)
                break
print(len(calls),'consumer functions;',len(reported),'conditional sites')

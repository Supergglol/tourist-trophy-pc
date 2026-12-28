"""Conditional virtual call targets from method tables and live RAM objects.
Assumes unadjusted this in a0, saved across calls. No proof of control flow.
"""
from bisect import bisect_right
from collections import defaultdict
import sqlite3, hashlib, csv, struct
from InventoryPal import build, root
from ResolvePalIndirect import read

data=(build/'core-local.bin').read_bytes()
db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
if db.execute("SELECT digest FROM image WHERE id='core'").fetchone()!=(hashlib.sha256(data).hexdigest(),):
    raise SystemExit('CORE mismatch')
funcs=sorted(f for f, in db.execute("SELECT addr FROM functions WHERE image='core'"))
entries=set(funcs)
code=memoryview(data)[308:308+0x47bf6c].cast('I')
def word(p):
    return code[(p-0x100000)//4]
def mem(b,a):
    return struct.unpack_from('<I',b,a)[0]

# Track direct saved-register copies of a0. Branches may skip intervening
# instructions, so all emitted inputs are conditional replay assumptions.
def path(f,p):
    aliases={4:0}
    start=None
    for q in range(f,p,4):
        w=word(q)
        op,rs,rt,rd,fn=w>>26,w>>21&31,w>>16&31,w>>11&31,w&63
        if op==0 and fn in (8,9) or 1<=op<=7 or 20<=op<=23:
            aliases={i:a for i,a in aliases.items() if 16<=i<=23 or i==30}
            start=None
        elif op==0:
            val=aliases.get(rs or rt) if fn in (33,37,45) and not (rs and rt) else None
            if rd:
                aliases.pop(rd,None)
                if val is not None:
                    aliases[rd]=val
        elif op in (35,39):
            if rs in aliases and 16<=rs<=23 and q>=p-48:
                start=(q,rs,aliases[rs]+(w&65535)-((w&32768)<<1),rt)
            aliases.pop(rt,None)
        elif op in (9,25):
            val=aliases.get(rs)
            aliases.pop(rt,None)
            if val is not None:
                aliases[rt]=val+(w&65535)-((w&32768)<<1)
        elif op not in (31,40,41,43,57,63):
            aliases.pop(rt,None)
    if not start:
        return
    q,rs,field,base=start
    off=0
    target=None
    for a in range(q+4,p,4):
        w=word(a)
        op,s,t,d=w>>26,w>>21&31,w>>16&31,w>>11&31
        k=(w&65535)-((w&32768)<<1)
        if op in (9,25) and s==base:
            base=t
            off+=k
        elif op==35 and s==base and t==(word(p)>>21&31):
            target=off+k
        elif op in (32,33,35,36,37,9,15) and t!=base and t!=(word(p)>>21&31):
            pass
        elif op==0 and w&63 in (33,37,45) and d!=base and d!=(word(p)>>21&31):
            pass
        else:
            return
    if target and target%8==4 and field>=0:
        return q,rs,field,target,(word(q)&65535)-((word(q)&32768)<<1)

tables=defaultdict(set)
for row in read(build/'pal-indirect-tables.tsv'):
    tables[int(row['expression'][7:].split('/')[0],16)].add(int(row['possible_table'],16))
sites={}
for row in read(build/'pal-indirect-remaining.tsv'):
    p=int(row['pc'],16)
    f=funcs[bisect_right(funcs,p)-1]
    result=path(f,p)
    if result:
        sites[p]=(f,*result)
callers=defaultdict(set)
for src,dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='UNCONDITIONAL_CALL'"):
    if 0x100000<=src<0x57bf6c and word(src)==(0xc000000|(dst>>2)):
        callers[dst].add(src)
seen=set()
with (build/'pal-caller-targets.tsv').open('w',encoding='ascii',newline='') as file:
    out=csv.writer(file,delimiter='\t')
    out.writerow(('pc','start','target','snapshot','reads','origin','table','caller_slot','object','registers','direct_callers'))
    for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
        ram=(build/name).read_bytes()[-0x2000000:]
        live={}
        want=set().union(*tables.values())
        for i,v in enumerate(memoryview(ram)[0x620000:].cast('I')):
            if v in want: live.setdefault(v,0x620000+4*i)
        for p,(f,q,rs,field,slot,k) in sites.items():
            for table in sorted(tables.get(field,())):
                dst=mem(ram,table+slot)
                if dst not in entries or mem(ram,table+slot-4):
                    continue
                addr=table+4
                while addr<table+4096 and mem(ram,addr-4)==0 and mem(ram,addr) in entries:
                    if mem(ram,addr)==f:
                        break
                    addr+=8
                if addr>=table+4096 or mem(ram,addr)!=f or mem(ram,addr-4):
                    addr=0
                if not callers[f] and not addr:
                    continue
                pos=live.get(table,-1)
                if pos<field:
                    continue
                if any(mem(ram,c)!=word(c) for c in callers[f]): continue
                if mem(ram,pos)!=table or mem(ram,table+slot)!=dst: raise ValueError('snapshot mismatch')
                seen.add(p)
                out.writerow((f'{p:x}',f'{q:x}',f'{dst:x}',name,f'{pos:x} {table+slot:x}',
                              f'{f:x}',f'{table:x}',f'{addr:x}',f'{pos-field:x}',f'{rs}={pos-k:x}',' '.join(f'{c:x}' for c in sorted(callers[f]))))
print(len(sites),'saved-register patterns;',len(seen),'candidate receiver fixtures only; direct callers do not prove receiver identity')

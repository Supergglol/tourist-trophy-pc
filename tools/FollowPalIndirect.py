"""Evaluate indirect targets under explicit ABI-preservation and RAM assumptions.

Calls in the prefix are not executed. Snapshot values are conditional on all
intervening calls returning with s0-s7/fp preserved and on unchanged RAM reads.
Only the straight-line suffix after the last call is a replay fixture.
"""
import csv
import hashlib
import sqlite3
from bisect import bisect_right
from InventoryPal import build, root
from ResolvePalIndirect import read, hx


def follow():
    data=(build/'core-local.bin').read_bytes()
    db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
    if db.execute("SELECT digest FROM image WHERE id='core'").fetchone()!=(hashlib.sha256(data).hexdigest(),):
        raise SystemExit('CORE digest mismatch')
    known={p for p, in db.execute("SELECT addr FROM blocks WHERE image='core'")}
    funcs=sorted(p for p, in db.execute("SELECT addr FROM functions WHERE image='core'"))
    db.close()
    code=memoryview(data)[308:308+0x47bf6c].cast('I')

    def word(pc):
        return code[(pc-0x100000)//4]

    def evaluate(pc, ram):
        index=bisect_right(funcs,pc)-1
        if index<0 or pc-funcs[index]>0x2000:
            return
        origin=funcs[index]
        vals={0:(0,())}
        calls=[]
        guards=[]
        start=None
        inputs={}
        returning=False
        delay=False
        for p in range(origin,pc,4):
            w=word(p)
            op,rs,rt,rd,fn=w>>26,w>>21&31,w>>16&31,w>>11&31,w&63
            k=(w&65535)-((w&32768)<<1)
            a,b=vals.get(rs),vals.get(rt)
            dest,v=rt,None
            if op==3 or (w&0xfc1fffff)==0xf809:
                if delay:
                    return
                calls.append(p)
                returning=delay=True
                vals.pop(31,None)
                continue
            if op in (4,5):
                if delay or not a or not b or ((a[0]==b[0])==(op==4)):
                    return
                guards.append(p)
                delay=True
                start=None
                continue
            if op==15:
                v=((w<<16)&0xffffffff,())
            elif op in (9,25,13) and a:
                value=a[0]|(w&65535) if op==13 else a[0]+k
                v=(value&0xffffffff,a[1])
            elif op in (35,39,55) and a:
                addr=(a[0]+k)&0xffffffff
                if addr and addr<=len(ram)-8 and not addr%(8 if op==55 else 4):
                    v=(int.from_bytes(ram[addr:addr+4],'little'),a[1]+(addr,))
            elif op==0 and fn not in (8,9,12,13):
                dest=rd
                if fn in (33,37,45) and a and b:
                    value=a[0]|b[0] if fn==37 else a[0]+b[0]
                    v=(value&0xffffffff,a[1]+b[1])
            elif op in (31,43,57,63) and rs==29:
                dest=0
            elif op not in (9,25,13,32,33,35,36,37,39,55,10,11,12,14,30):
                return
            if dest:
                vals[dest]=v
            if returning:
                vals={i:x for i,x in vals.items() if x and (16<=i<=23 or i in (0,30))}
                inputs=vals.copy()
                start=p+4
                returning=False
            delay=False
        if delay or not start or not calls or ram[origin:pc+8]!=data[308+origin-0x100000:308+pc+8-0x100000]:
            return
        x=vals.get(word(pc)>>21&31)
        if not x or x[0] not in known:
            return
        return (f'{pc:x}',f'{start:x}',f'{x[0]:x}',hx(x[1]),f'{origin:x}',
                hx(calls),hx(guards),' '.join(f'{i}={v[0]:x}' for i,v in inputs.items() if i))

    pending={int(r['pc'],16) for r in read(build/'pal-indirect-resolution.tsv') if r['status']=='pending'}
    pending.difference_update(int(r['source'],16) for r in read(build/'ee-field-local.edges.tsv'))
    for kind in ('snapshots','stack','branches'):
        pending.difference_update(int(r['pc'],16) for r in read(build/f'pal-indirect-{kind}.tsv'))
    seen=set()
    with (build/'pal-indirect-follow.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('pc','start','target','snapshot','reads','origin','calls','fallthrough','registers'))
        for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
            ram=memoryview((build/name).read_bytes())[-0x2000000:]
            for pc in sorted(pending):
                result=evaluate(pc,ram)
                if result:
                    seen.add(pc)
                    out.writerow((*result[:3],name,*result[3:]))
    print(len(pending),'pending;',len(seen),'conditional on preserved registers and snapshot memory')


if __name__=='__main__':
    follow()

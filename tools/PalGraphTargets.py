"""Conservative register propagation on local PAL control-flow graphs.
Snapshot RAM reads assume no aliasing writes. Calls preserve only ABI saved
registers. This predicts conditional target values, never execution frequency.
"""
from bisect import bisect_right
from collections import defaultdict,deque
import csv,sqlite3,hashlib
from InventoryPal import build,root,pcs,units
from ResolvePalIndirect import read

image=(build/'core-local.bin').read_bytes()
db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
if db.execute("SELECT digest FROM image WHERE id='core'").fetchone()!=(hashlib.sha256(image).hexdigest(),):
    raise SystemExit('CORE mismatch')
funcs=sorted(p for p, in db.execute("select addr from functions where image='core'"))
db.close()
code=memoryview(image)[308:308+0x47bf6c].cast('I')
def word(p):return code[(p-0x100000)//4]
def signed(w):return (w&65535)-((w&32768)<<1)
def op(w):return w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,w&63
mask=0xffffffff
def step(p,regs,ram):
    w=word(p)
    o,s,t,d,f=op(w)
    a,b=regs.get(s),regs.get(t)
    v=None
    k=signed(w)
    if o==0:
        t=d
        if a!=None and b!=None:
            if f in (33,45):v=a+b
            if f in (35,47):v=a-b
            if f==37:v=a|b
            if f==36:v=a&b
            if f==38:v=a^b
            if f==0:v=b<<((w>>6)&31)
        if f in (8,9,12,13):return {0:0}
    elif o==15:v=w<<16
    elif o in (9,25,12,13,14):
        if a!=None:
            v={9:a+k,25:a+k,12:a&w&65535,13:a|(w&65535),14:a^(w&65535)}[o]
    elif o in (32,33,35,36,37,39,55) and a!=None:
        addr=(a+k)&mask
        n={32:1,33:2,35:4,36:1,37:2,39:4,55:8}[o]
        if 0x100000<=addr<=len(ram)-n and not addr%n:
            v=int.from_bytes(ram[addr:addr+n],'little',signed=o in (32,33))
    elif o in (31,40,41,42,43,44,45,46,47,49,54,57,62,63):return regs
    elif o in (16,17,18):
        if s>=4:return regs
    elif o==28:t=d
    elif o not in (8,10,11,24,26,27,30,32,33,34,35,36,37,38,39,55):return {0:0}
    if not t:return regs
    out=regs.copy()
    if v is None:out.pop(t,None)
    else:out[t]=v&mask
    return out

def solve(start,end,ram):
    state={start:{0:0}}
    q=deque([start])
    def put(p,r):
        if p<start or p>=end or p&3:return
        old=state.get(p)
        if old is not None:
            r={i:v for i,v in old.items() if r.get(i)==v}
            if r==old:return
        state[p]=r
        q.append(p)
    while q:
        p=q.popleft()
        r=state[p]
        w=word(p)
        o,s,t,d,f=op(w)
        if o==3 or (not o and f==9 and d==31):
            x=step(p+4,{**r,31:p+8},ram)
            put(p+8,{i:v for i,v in x.items() if i==0 or 16<=i<=23 or i==30})
        elif o==2:put((w&0x3ffffff)*4,step(p+4,r,ram))
        elif (not o and f in (8,9,12,13)) or w==0x42000018:continue
        elif o in (4,5,6,7,20,21,22,23) or (o==1 and t in (0,1,2,3)) or (o in (16,17,18) and s==8):
            x=step(p+4,r,ram)
            if o not in (5,21) or s!=t:put(p+4+4*signed(w),x)
            if o not in (4,20) or s!=t:put(p+8,r if o>=20 or (o==1 and t>=2) or (o in (16,17,18) and t&2) else x)
        elif o!=1:put(p+4,step(p,r,ram))
    return state

def main():
    grouped=defaultdict(list)
    skip={int(r['source'],16) for r in read(build/'ee-field-local.edges.tsv')}
    for kind in ('snapshots','stack','branches','follow'):
        skip.update(int(r['pc'],16) for r in read(build/f'pal-indirect-{kind}.tsv'))
    for row in read(build/'pal-indirect-resolution.tsv'):
        pc=int(row['pc'],16)
        if row['status']!='pending' or pc in skip:continue
        grouped[bisect_right(funcs,pc)-1].append(pc)
    known=set().union(*(pcs(build/(u+'.inc')) for u in [*units,'core_catalog']))
    seen=set()
    with (build/'pal-cfg.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('pc','start','target','snapshot','origin','registers'))
        for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
            ram=memoryview((build/name).read_bytes())[-0x2000000:]
            for i,sites in grouped.items():
                origin=funcs[i]
                end=min(funcs[i+1] if i+1<len(funcs) else 0x57bf6c,0x57bf6c)
                if end-origin>0x10000:continue
                states=solve(origin,end,ram)
                for pc in sites:
                    dst=states.get(pc,{}).get(op(word(pc))[1])
                    if dst not in known:continue
                    if ram[origin:pc+8]!=image[308+origin-0x100000:308+pc+8-0x100000]:continue
                    start=pc
                    for p in range(pc-4,max(pc-48,origin-4),-4):
                        o,s,t,d,fn=op(word(p))
                        if p not in states or o not in (9,15,33,35,39):break
                        if o in (33,35,39) and t not in states[p+4]:break
                        start=p
                    # A branch-likely annuls its slot on fallthrough. Replay
                    # the two actual loads rather than injecting the target.
                    if start==pc and word(pc-8)>>26==20 and pc-16 in states:
                        start=pc-16
                    if start==pc:continue
                    regs=' '.join(f'{k}={v:x}' for k,v in sorted(states[start].items()) if k)
                    seen.add(pc)
                    out.writerow((f'{pc:x}',f'{start:x}',f'{dst:x}',name,f'{origin:x}',regs))
    print(len(seen),'sites with conditional targets')
if __name__=='__main__':main()

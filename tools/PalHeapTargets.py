"""Identify PAL heap receiver chains. This is path-conditional evidence only."""
from PalGraphTargets import funcs,word,op,signed,build,bisect_right,read,image,pcs,units,csv
import struct
from collections import defaultdict

def jal(p):
    w=word(p)
    return (w&0x3ffffff)*4 if w>>26==3 else None

def copyreg(p,src):
    o,s,t,d,f=op(word(p))
    if not o and f in (33,37,45) and {s,t}=={src,0}:return d

def assigns(p,reg):
    w=word(p)
    o,s,t,d,f=op(w)
    if o==0:return d==reg
    if o in (16,17,18):return s<4 and t==reg
    if o==28:return d==reg
    return o in (8,9,10,11,12,13,14,15,24,25,26,27,30,32,33,34,35,36,37,38,39,55) and t==reg

def writer(ctor):
    saved={4}
    vals={}
    limit=min(ctor+0x100,funcs[bisect_right(funcs,ctor)])
    for p in range(ctor,limit,4):
        w=word(p)
        o,s,t,d,f=op(w)
        if o==43 and s in saved and signed(w)==100 and t in vals:
            base=vals[t]
            if 0x57c600<=base<0x61f37c:return p,base
        if o in (1,2,4,5,6,7,20,21,22,23) or (not o and f in (8,9)):break
        cp=copyreg(p,4)
        is_saved=4 in saved
        saved={r for r in saved if not assigns(p,r)}
        if cp and is_saved:saved.add(cp)
        old=vals.get(s)
        vals={r:v for r,v in vals.items() if not assigns(p,r)}
        if o==15:vals[t]=(w&65535)<<16
        elif o==9 and old is not None:vals[t]=(old+signed(w))&0xffffffff
        if p>ctor and jal(p-4):
            saved={r for r in saved if 16<=r<=23 or r==30}
            vals={r:v for r,v in vals.items() if r in range(16,24) or r==30}

def resolve(pc,slot,argument=None):
    start=funcs[bisect_right(funcs,pc)-1]
    for load in ([pc] if argument else range(pc-4,max(pc-56,start-4),-4)):
        w=word(load)
        o,reg,t,_,_=op(w)
        if argument:reg=argument
        elif o!=35 or signed(w)!=100 or reg not in (*range(16,24),30):continue
        for p in range(load-4,start-4,-4):
            if not assigns(p,reg):continue
            if copyreg(p,2)!=reg:break
            alloc=next((x for x in range(p-8,max(p-24,start-4),-4) if jal(x)),None)
            if not alloc or jal(alloc)!=0x511758:break
            call=next((x for x in range(p+4,min(load,p+32),4) if jal(x)),None)
            if not call or copyreg(call+4,reg)!=4:break
            ctor=jal(call)
            if ctor not in entries:break
            info=writer(ctor)
            if not info:break
            store,table=info
            addr=table+slot
            if addr>=0x61f37c:break
            adj,dst=struct.unpack_from('<II',image,4703980+addr-4-0x57c600)
            if adj or dst not in indexed:break
            if not all(struct.unpack_from('<II',m,addr-4)==(0,dst) for m in snaps):break
            return load,dst,alloc,call,ctor,store,table,reg

entries=set(funcs)
indexed=set().union(*(pcs(build/(u+'.inc')) for u in [*units,'core_catalog']))
snaps=[memoryview((build/n).read_bytes())[-0x2000000:] for n in ('skin-ram.bin','novice5-local.bin','novice6-local.bin')]
groups=defaultdict(list)
incoming=defaultdict(list)
for p in range(0x100000,0x120000,4):
    if jal(p):incoming[jal(p)].append(p)

def paths(use,reg,slot,depth):
    # Follow the saved receiver back through a bounded number of helpers.
    # Require an unambiguous entry copy before any control transfer.
    entry=funcs[bisect_right(funcs,use)-1]
    for save in range(entry,min(entry+40,use),4):
        o,s,t,d,f=op(word(save))
        if o in (1,2,3,4,5,6,7,20,21,22,23) or (not o and f in (8,9)):return
        if assigns(save,reg):break
    else:return
    arg=next((x for x in range(4,8) if copyreg(save,x)==reg),None)
    if not arg or any(assigns(p,arg) for p in range(entry,save,4)):return
    for p in range(save+4,use,4):
        o,s,t,d,f=op(word(p))
        if assigns(p,reg) or (reg<16 and (o==3 or (not o and f==9))):return
    for caller in incoming[entry]:
        for move in (caller+4,caller-4,caller-8,caller-12):
            src=op(word(move))[1]
            if src not in range(16,24) or copyreg(move,src)!=arg:continue
            if any(assigns(p,arg) for p in range(move+4,caller+8,4)):continue
            if any(word(p)>>26 not in (0,9,15,43,63) for p in range(move+4,caller,4)):continue
            hop=(caller,move,src,save,arg,reg)
            source=resolve(move,slot,src)
            if source:
                yield source,[hop]
            elif depth>1:
                for source,chain in paths(move,src,slot,depth-1):
                    yield source,chain+[hop]

def forwarded(pc,slot):
    for load in (pc-16,pc-20):
        o,reg,t,_,_=op(word(load))
        if o!=35 or signed(word(load))!=100 or not 4<=reg<=23:continue
        if word(pc+4)!=(reg<<21)|0x42021:continue
        if word(pc-12)!=(9<<26)|(t<<21)|(t<<16)|(slot-4):continue
        for source,chain in paths(load,reg,slot,2):
            return (load,*source[1:-1],reg,*chain[-1][:3]),chain
with (build/'pal-heap-targets.tsv').open('w',encoding='ascii',newline='') as f:
    out=csv.writer(f,delimiter='\t')
    out.writerow(('pc','start','target','alloc','call','ctor','store','table','reg','caller','move','argument','path'))
    for row in read(build/'pal-indirect-resolution.tsv'):
        if row['status']!='pending':continue
        pc=int(row['pc'],16)
        if row['expression'].startswith('member:64/'):
            slot=int(row['expression'].split('/')[1],16)
        elif (row['expression']=='load:4' and word(pc-12)>>16==0x2442
              and word(pc-8)==0x84440000 and word(pc-4)&0xffe0ffff==0x8c400004
              and op(word(pc-4))[2]==op(word(pc))[1]):
            slot=signed(word(pc-12))+4
        else:continue
        result=resolve(pc,slot)
        chain=[]
        if not result and row['expression'].startswith('member:64/'):
            result,chain=forwarded(pc,slot) or (None,[])
        if result and row['expression']=='load:4':
            load=result[0]
            if pc-load not in (16,20,28):continue
            if pc-load==28 and (word(pc-32),word(pc-24),word(pc-20),word(pc-16))!=(
                    0x14620003,0x10000002,0x24050002,0x24050003):continue
            if word(load)>>16&31!=2 or op(word(pc+4))[1]!=result[-1]:continue
        if result:
            groups[result[4]].append(pc)
            path=' '.join(','.join(f'{v:x}' for v in hop) for hop in chain)
            out.writerow([f'{v:x}' for v in (pc,*result)]+['']*(11-len(result))+[path])
print('Heap candidates',sum(map(len,groups.values())),{hex(k):len(v) for k,v in groups.items()})

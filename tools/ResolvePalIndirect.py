"""Aggregate PAL transfer traces. Group offsets are hypotheses only."""
import argparse
import csv
import hashlib
import sqlite3
from collections import Counter, defaultdict
from pathlib import Path
from InventoryPal import build, root, session_cases


def read(path):
    with path.open(encoding='ascii') as f:
        yield from csv.DictReader(f, delimiter='\t')


def hx(xs):
    return ' '.join(f'{x:x}' for x in sorted(xs))


def analyze(files):
    data = (build/'core-local.bin').read_bytes()
    db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
    if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (hashlib.sha256(data).hexdigest(),):
        raise SystemExit('CORE digest mismatch')
    known = {x for x, in db.execute("SELECT addr FROM blocks WHERE image='core'")} | session_cases()
    starts = {x for x, in db.execute("SELECT addr FROM functions WHERE image='core'")}
    starts.update(x for x, in db.execute("SELECT DISTINCT dst FROM refs WHERE image='core' AND kind LIKE '%JUMP'"))
    db.close()
    code = memoryview(data)[308:308+0x47bf6c].cast('I')

    def word(pc):
        return code[(pc-0x100000)//4]

    # Reconstruct a local shape, never crossing a known jump entry or transfer.
    def classify(pc, reg):
        seq = []
        for p in range(pc-4, max(pc-100, 0xffffc), -4):
            w = word(p)
            op, fn = w >> 26, w & 63
            if (p+4 in starts or 1 <= op <= 7 or 20 <= op <= 23 or
                (op == 0 and fn in (8,9,12,13)) or
                (op in (16,17,18) and w >> 21 & 31 == 8)):
                break
            seq.append(w)
        vals = {0: ('imm', 0)}
        for w in reversed(seq):
            op, rs, rt, rd, fn = w>>26, w>>21&31, w>>16&31, w>>11&31, w&63
            imm = (w & 65535) - ((w & 32768) << 1)
            a, b = vals.get(rs), vals.get(rt)
            dest, v = rt, None
            if op == 15:
                v = ('imm', (w<<16)&0xffffffff)
            elif op in (9,25,13) and a:
                if a[0]=='imm':
                    v = ('imm', ((a[1] | (w&65535)) if op==13 else a[1]+imm)&0xffffffff)
                elif op!=13 and a[0] in ('load','member','address'):
                    v = ('base', a[-1], imm)
            elif op in (35,39,55):
                if a and a[0]=='imm':
                    v = ('address', (a[1]+imm)&0xffffffff)
                elif a and a[0]=='base':
                    v = ('member', a[1], a[2]+imm)
                elif a and a[0]=='load':
                    v = ('member', a[1], imm)
                else:
                    v = ('load', imm)
            elif op==0:
                dest=rd
                if fn in (33,37,45) and (not rs or not rt):
                    v = a if not rt else b
            elif op in (31,40,41,42,43,44,45,46,47,49,54,57,62,63):
                continue
            elif op in (16,17,18,28):
                vals = {0: ('imm',0)}
                continue
            if dest:
                vals[dest]=v
        x=vals.get(reg)
        return ':'.join([x[0], '/'.join(f'{n:x}' for n in x[1:])]) if x else 'register'

    edges=defaultdict(set)
    for path in files:
        for r in read(path):
            if r['kind'] in ('jr','jalr'):
                pc, dst=int(r['source'],16),int(r['target'],16)
                if dst not in known or (word(pc)&63)!=(9 if r['kind']=='jalr' else 8):
                    raise SystemExit(f'Check edge {pc:x}->{dst:x}')
                edges[pc].add(dst)
    sites={}
    groups=defaultdict(set)
    for row in read(build/'pal-indirect.tsv'):
        pc, reg = int(row['pc'],16),int(row['register'])
        if word(pc)>>21 != reg or word(pc)&63 != (9 if row['kind']=='jalr' else 8):
            raise SystemExit(f'Inventory mismatch {pc:x}')
        key=classify(pc,reg)
        sites[pc]=(row,key)
        if key.startswith('member:'):
            groups[key].update(edges.get(pc,()))
    # Enumerate constant pointer stores into possible receiver fields.
    # Record actual data words, never treat a matching offset as type identity.
    stores = defaultdict(set)
    for i,w in enumerate(code):
        if w>>26 != 15 or not 0x58 <= (w&65535) <= 0x62:
            continue
        r = w>>16&31
        if not r:
            continue
        vals={r:(w<<16)&0xffffffff}
        for j in range(i+1,min(i+19,len(code))):
            a=code[j]
            op,rs,rt,rd,fn=a>>26,a>>21&31,a>>16&31,a>>11&31,a&63
            k=(a&65535)-((a&32768)<<1)
            if op==43 and rt in vals and rs not in (0,29):
                val=vals[rt]
                if 0x57c600<=val<0x61f37c and not val%4:
                    stores[k].add((val,0x100000+4*j))
            elif op in (9,25,13) and rs in vals:
                vals[rt]=vals[rs]+k if op!=13 else vals[rs]|(a&65535)
            elif op in (31,40,41,42,43,44,45,46,47,49,54,57,62,63):
                continue
            elif op==0 and fn not in (8,9,12,13):
                vals.pop(rd,None)
            elif op in (15,32,33,35,36,37,39,55,9,25,13,12,10,11,14,30):
                vals.pop(rt,None)
            else:
                break
            vals.pop(0,None)
            if not vals:
                break

    def init(addr):
        off=4703980+addr-0x57c600
        if 4703980<=off<=4703980+0xa2d7c-4 and not addr%4:
            return int.from_bytes(data[off:off+4],'little')

    def short_leaf(dst):
        # Some vtables point at tiny accessors known only as blocks.
        # Keep these hypotheses separate from catalogued entry points.
        if dst not in known or dst in starts or dst%4 or not 0x100000<=dst<0x57bf60:
            return False
        def simple(w):
            op=w>>26
            return op in (9,12,13,15,25,32,33,35,36,37,39,40,41,43,49,57) or (
                not op and (w==0 or w&63 in (33,35,36,37,38,39,42,43,45)))
        for pc in range(dst,dst+12,4):
            if word(pc)==0x03e00008:
                return simple(word(pc+4))
            if not simple(word(pc)) or pc+4 in starts:
                return False
        return False

    tables=defaultdict(set)
    leaves=set()
    with (build/'pal-indirect-tables.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('expression','store_pc','possible_table','slot_address','initial_target'))
        for key in sorted({key for _,key in sites.values()}):
            if not key.startswith('member:'):
                continue
            field,slot=(int(v,16) for v in key[7:].split('/'))
            if slot<4 or slot%8!=4:
                continue
            for addr,writer in sorted(stores[field]):
                dst=init(addr+slot)
                if dst not in known or init(addr+slot-4)!=0:
                    continue
                # Require a second adjacent record with a known function.
                if not any(init(addr+slot+d) in known and init(addr+slot+d-4)==0
                           for d in (-8,8)):
                    continue
                if dst not in starts:
                    if short_leaf(dst):
                        leaves.add((key,writer,addr,addr+slot,dst))
                    continue
                tables[key].add(dst)
                out.writerow((key,f'{writer:x}',f'{addr:x}',f'{addr+slot:x}',f'{dst:x}'))
    with (build/'pal-indirect-leaves.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('expression','store_pc','possible_table','slot_address','initial_target'))
        for key,*values in sorted(leaves):
            out.writerow([key]+[f'{x:x}' for x in values])
    matched=Counter()
    for pc,dsts in edges.items():
        key=classify(pc,(word(pc)>>21)&31)
        if key.startswith('member:'):
            groups[key].update(dsts)
            for dst in dsts:
                matched['hit' if dst in tables.get(key,set()) else 'not_in_candidate_set']+=1
    print('observed member edges vs initial table candidates',dict(matched))
    # Replay straight-line constant loads on saved RAM, independently of
    # table heuristics. Require concrete source addresses for every operand
    # contributing to the target, and reject stores on the path.
    def snapshot_path(pc,reg,ram,allow_stack=False,fallthrough=False):
        seq=[]
        for p in range(pc-4,max(pc-132,0xffffc),-4):
            w=word(p)
            op,fn=w>>26,w&63
            if fallthrough and op in (4,5) and p+4 not in starts:
                seq.append((p,w))
                continue
            if (p+4 in starts or 1<=op<=7 or 20<=op<=23 or
                (op==0 and fn in (8,9,12,13)) or
                (op in (16,17,18) and w>>21&31==8)):
                break
            seq.append((p,w))
        guards=[]
        vals={0:(0,pc,())}
        for p,w in reversed(seq):
            op,rs,rt,rd,fn=w>>26,w>>21&31,w>>16&31,w>>11&31,w&63
            k=(w&65535)-((w&32768)<<1)
            a,b=vals.get(rs),vals.get(rt)
            dest,v=rt,None
            if op in (4,5):
                if not a or not b or ((a[0]==b[0])==(op==4)):
                    vals={0:(0,pc,())}
                    guards=[]
                else:
                    guards.append((p,min(a[1],b[1]),a[2]+b[2]))
                continue
            if op==15:
                v=((w<<16)&0xffffffff,p,())
            elif op in (9,25,13) and a:
                value=a[0]|(w&65535) if op==13 else a[0]+k
                v=(value&0xffffffff,min(p,a[1]),a[2])
            elif op in (35,39,55) and a:
                addr=(a[0]+k)&0xffffffff
                if addr and addr<=len(ram)-8 and not addr%(8 if op==55 else 4):
                    v=(int.from_bytes(ram[addr:addr+4],'little'),min(p,a[1]),a[2]+(addr,))
            elif op==0:
                dest=rd
                if fn in (33,37,45) and a and b:
                    value=a[0]|b[0] if fn==37 else a[0]+b[0]
                    v=(value&0xffffffff,min(p,a[1],b[1]),a[2]+b[2])
            elif allow_stack and op in (31,43,57,63) and rs==29:
                # Replay requires an isolated stack disjoint from recorded loads.
                continue
            elif op not in (9,25,13,32,33,35,36,37,39,55,10,11,12,14,30):
                vals={0:(0,pc,())}
                continue
            if dest:
                vals[dest]=v
        result=vals.get(reg)
        if result:
            dst,start,reads=result
            for branch,dep,extra in reversed(guards):
                if branch>=start:
                    start=min(start,dep)
                    reads=extra+reads
            return dst,start,reads

    for allow_stack,fallthrough in ((False,False),(True,False),(True,True)):
        report='pal-indirect-stack.tsv' if allow_stack else 'pal-indirect-snapshots.tsv'
        if fallthrough:
            report='pal-indirect-branches.tsv'
        snapshots=defaultdict(set)
        snap_checks=Counter()
        with (build/report).open('w',encoding='ascii',newline='') as f:
            out=csv.writer(f,delimiter='\t')
            out.writerow(('pc','start','target','snapshot','reads'))
            for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
                path=build/name
                if not path.exists():
                    continue
                ram=memoryview(path.read_bytes())[-0x2000000:]
                if len(ram)!=0x2000000:
                    raise SystemExit('Truncated snapshot '+name)
                for pc in sorted(sites.keys() | edges.keys()):
                    if allow_stack and snapshot_path(pc,word(pc)>>21&31,ram,fallthrough):
                        continue
                    x=snapshot_path(pc,word(pc)>>21&31,ram,allow_stack,fallthrough)
                    if not x or x[0] not in known:
                        continue
                    target,start,reads=x
                    if ram[start:pc+4]!=data[308+start-0x100000:308+pc+4-0x100000]:
                        continue
                    if pc in edges:
                        snap_checks['seen' if target in edges[pc] else 'unseen']+=1
                    if pc not in sites or sites[pc][0]['targets'] or pc in edges:
                        continue
                    snapshots[pc].add(target)
                    out.writerow((f'{pc:x}',f'{start:x}',f'{target:x}',name,
                                  ' '.join(f'{a:x}' for a in reads)))
        print(report,'snapshot candidates',len(snapshots),'trace comparison',dict(snap_checks))
    stats=Counter()
    counts=Counter()
    with (build/'pal-indirect-resolution.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('pc','kind','status','expression','observed','ghidra','peer_observations','table_candidates'))
        for pc,(row,key) in sorted(sites.items()):
            observed=edges.get(pc,set())
            status='ghidra' if row['targets'] else 'observed' if observed else 'pending'
            if key.startswith('imm:') and observed and observed!={int(key[4:],16)}:
                raise SystemExit(f'Constant disagrees with trace at {pc:x}')
            stats[status]+=1
            if status=='pending':
                counts[key]+=1
            out.writerow((f'{pc:x}',row['kind'],status,key,hx(observed),row['targets'],
                          hx(groups.get(key,set())-observed),hx(tables.get(key,set()))))
    totals=Counter()
    with (build/'pal-indirect-groups.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('expression','pending','peer_observations'))
        for key,n in counts.most_common():
            totals[key.split(':')[0]]+=n
            out.writerow((key,n,hx(groups.get(key,set()))))
    print(dict(stats),'pending classes',dict(totals), 'groups',len(counts),
          'with peer evidence',sum(n for key,n in counts.items() if groups.get(key)),
          'outside inventory',len(edges.keys()-sites.keys()),'with table candidates',sum(n for key,n in counts.items() if tables.get(key)), 'single candidate',sum(n for key,n in counts.items() if len(tables.get(key,set()))==1))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('edges',type=Path,nargs='+')
    analyze(parser.parse_args().edges)

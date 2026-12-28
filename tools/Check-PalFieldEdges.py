"""Recover a conservative subset of JALR edges from TT_TRACE_EE_FIELD rows."""
import argparse
import csv
import hashlib
import sqlite3
import struct
from collections import Counter
from pathlib import Path
from InventoryPal import build, root, session_cases


def barrier(w):
    op = w >> 26
    if op == 0:
        return (w & 63) in (8, 9, 12, 13, 48, 49, 50, 51, 52, 54)
    if op in (16, 17, 18):
        return (w >> 21 & 31) == 8 or op == 16 and (w >> 21 & 31) == 16
    return op in (1, 2, 3, 4, 5, 6, 7, 20, 21, 22, 23)


def recover(trace):
    core = (build/'core-local.bin').read_bytes()
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True) as db:
        if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (hashlib.sha256(core).hexdigest(),):
            raise SystemExit('CORE digest mismatch')
        known = {x for x, in db.execute("SELECT addr FROM blocks WHERE image='core'")}
    cases = session_cases()
    with (build/'pal-indirect.tsv').open(encoding='ascii') as f:
        sites = {int(r['pc'],16):r for r in csv.DictReader(f,delimiter='\t') if r['kind']=='jalr'}
    code = memoryview(core)[308:308+0x47bf6c].cast('I')
    def word(pc):
        return code[(pc-0x100000)//4]
    for pc,row in sites.items():
        if word(pc) != (int(row['register']) << 21 | 0xf809):
            raise SystemExit(f'Unexpected JALR at {pc:x}')
    # Each row starts a dispatch, not necessarily a single EE instruction.
    # A changed link register alone is insufficient if an intervening branch
    # could have skipped the call or the delay slot changed its source.
    data = trace.read_bytes()
    if len(data)<512 or len(data)%256:
        raise SystemExit('Expected complete 256-byte EE field rows')
    counts, rejected = Counter(), Counter()
    prev = None
    for row in struct.iter_unpack('<32I128x',data):
        old,prev = prev,row
        pc = row[31]-8
        if old is None or old[31]==row[31] or pc not in sites:
            continue
        start,dst = old[0],row[0]
        if not (0x100000<=start<=pc<start+2048) or start%4:
            continue
        if any(barrier(word(p)) for p in range(start,pc,4)):
            rejected['earlier transfer']+=1
            continue
        reg = int(sites[pc]['register'])
        slot = word(pc+4)
        if slot and not (slot>>26==0 and (slot&63) in (33,37,45) and (slot>>11&31) not in (31,reg)):
            rejected['unchecked delay slot']+=1
            continue
        if reg in (0,31) or row[reg]!=dst or dst==pc+8:
            rejected['target mismatch or fallthrough']+=1
            continue
        if dst not in known and dst not in cases:
            raise SystemExit(f'Unknown destination {pc:x}->{dst:x}')
        counts[pc,dst]+=1
    if not counts:
        raise SystemExit('No validated field edges')
    output = trace.with_suffix('.edges.tsv')
    with output.open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('source','target','kind','previously_unbound','target_class','hits'))
        for (pc,dst),hits in sorted(counts.items()):
            out.writerow((f'{pc:08x}',f'{dst:08x}','jalr',int(not sites[pc]['targets']),
                          'indexed' if dst in known else 'session',hits))
    print('rows',len(data)//256,'validated pairs',len(counts),'hits',sum(counts.values()),
          'rejected',dict(rejected),'output',output.name)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace',type=Path,nargs='?',default=build/'ee-field-local.bin')
    recover(parser.parse_args().trace)

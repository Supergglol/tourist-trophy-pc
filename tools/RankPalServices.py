"""Rank unresolved PAL syscall sites by static paths. Never infer execution."""
from collections import defaultdict, deque
import csv
import hashlib
import re
import sqlite3
from InventoryPal import build, root

db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
data = (build/'core-local.bin').read_bytes()
if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (hashlib.sha256(data).hexdigest(),):
    raise SystemExit('CORE and database differ')
words = memoryview(data)[308:308+0x47bf6c].cast('I')
indirect = defaultdict(set)
for src, dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind IN ('COMPUTED_JUMP','COMPUTED_CALL')"):
    indirect[src].add(dst)
names = dict(db.execute("SELECT addr,name FROM functions WHERE image='core'"))
from InventoryPal import session_cases
handlers = session_cases()

def graph(use_refs):
    # Follow direct control transfers, treating calls as possibly returning.
    # Delay slots cannot start another valid transfer. Ignore branch conditions
    # except unconditional BEQ. This is a ranking, not a proof of reachability.
    parent = {0x100008: None}
    todo = deque(parent)
    while todo:
        pc = todo.popleft()
        w = words[(pc-0x100000)//4]
        op, rs, rt, fn = w>>26, (w>>21)&31, (w>>16)&31, w&63
        if op in (2,3):
            targets = [(w&0x3ffffff)*4]
            if op == 3:
                targets.append(pc+8)
        elif op == 0 and fn in (8,9):
            targets = sorted(indirect.get(pc, ())) if use_refs else []
            if fn == 9 and (w>>11)&31:
                targets.append(pc+8)
        elif op in (4,5,6,7,20,21,22,23) or (op == 1 and rt in (0,1,2,3,16,17,18,19)) or (op in (16,17,18) and rs == 8):
            targets = [pc+4+4*((w&65535)-((w&32768)<<1))]
            if op not in (4,20) or rs != rt:
                targets.append(pc+8)
        elif op == 0 and fn == 13:
            targets = []
        else:
            targets = [pc+4]
        for dst in targets:
            if 0x100000 <= dst < 0x57bf6c and not dst%4 and dst not in parent:
                parent[dst] = pc
                todo.append(dst)
    return parent

direct, extended = graph(False), graph(True)
with (build/'pal-indirect.tsv').open('w', encoding='ascii', newline='') as f:
    out = csv.writer(f, delimiter='\t')
    out.writerow(('pc', 'kind', 'register', 'targets', 'session_case'))
    for pc in sorted(extended):
        w = words[(pc-0x100000)//4]
        rs = (w>>21)&31
        if w & 0xfc1f07ff == 9 or (w & 0xfc1fffff == 8 and rs != 31):
            out.writerow((f'{pc:06x}', 'jalr' if w&1 else 'jr', rs,
                          ' '.join(f'{v:x}' for v in sorted(indirect.get(pc, ()))), int(pc in handlers)))
rows = []
with (build/'pal-syscalls.tsv').open(encoding='ascii') as f:
    for service in csv.DictReader(f, delimiter='\t'):
        if service['session_case'] != '0' or not int(service['direct_calls']):
            continue
        if int(service['pc'],16) in handlers:
            raise SystemExit('Handler changed, refresh AuditPalRoutes.py')
        entry = int(service['pc'],16)-4
        for site in service['call_sites'].split(','):
            pc = int(site,16)
            if words[(pc-0x100000)//4] != 0x0c000000 | (entry>>2):
                raise SystemExit('Refresh AuditPalRoutes.py')
            rank = 0 if pc in direct else 1 if pc in extended else 2
            parent = direct if rank == 0 else extended
            path = []
            intercepted = []
            while pc in parent:
                if pc in handlers:
                    intercepted.append(f'{pc:06x}')
                if pc in names:
                    path.append(f'{pc:06x}')
                pc = parent[pc]
            rows.append((rank,service['pc'],names.get(entry,''),site,' '.join(reversed(path)),
                         ' '.join(reversed(intercepted))))
with (build/'pal-service-paths.tsv').open('w',encoding='utf-8',newline='') as f:
    out = csv.writer(f, delimiter='\t')
    out.writerow(('rank','syscall_pc','name','site','function_entries','flow_cases_on_path'))
    out.writerows(sorted(rows))
for rank, title in enumerate(('direct','computed refs','no path found')):
    group = [r for r in rows if r[0] == rank]
    print(title,len(group),'sites',sorted({r[1] for r in group}))

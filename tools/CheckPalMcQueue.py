"""Verify PAL card worker dispatch and separate queue candidates from traced edges."""
import csv
import struct
from collections import Counter, defaultdict
from AuditPalMcserv import build, clients

raw = (build/'core-local.bin').read_bytes()
code = memoryview(raw)[308:308+0x47bf6c].cast('I')
def word(pc):
    return code[(pc-0x100000)//4]

def verify(pc, *words):
    for i,expected in enumerate(words):
        if word(pc+4*i) != expected:
            raise ValueError(f'Unexpected PAL instruction at {pc+4*i:x}')

# Producer a0 -> s2 -> queue[0]. Worker reads the copied command and indexes
# the jump table only when the unsigned command is below 14.
verify(0x46a72c,0x0080902d)
verify(0x46a770,0xae720000)
verify(0x46a924,0x8e030000,0x2c62000e,0x10400089,0x00031080,0x3c030060,
       0x00621821,0x8c636df0,0x00600008,0)
table=struct.unpack_from('<14I',raw,4703980+0x606df0-0x57c600)
direct=defaultdict(list)
for i,w in enumerate(code):
    if w>>26 in (2,3):
        direct[(w&0x3ffffff)*4].append(0x100000+4*i)
producers=defaultdict(list)
for pc in direct[0x46a708]:
    # Nearby literals are candidates; no claim about indirect callers.
    literals=[word(a)&65535 for a in range(pc-64,pc+8,4) if word(a)>>16==0x2404]
    if len(literals)!=1: raise ValueError(f'Review a0 at {pc:x}')
    producers[literals[0]].append(pc)

observed=Counter()
files=0
for path in build.rglob('*.edges.tsv'):
    with path.open(encoding='utf-8-sig') as f:
        rows=csv.DictReader(f,delimiter='\t')
        if not {'source','target'}.issubset(rows.fieldnames or []): continue
        files+=1
        for row in rows:
            source=int(row['source'],16)
            if source in (0x46a940,0x478f6c):
                observed[source,int(row['target'],16)]+=1

routes={5:(16,0x46a9e8,0x46baf0,0x46bb60,0x48b320),
        7:(18,0x46aa30,0x46bf60,0x46bfe4,0x48b450),
        13:(17,0x46aaf8,0x46c598,0x46c608,0x48baa8)}
rpc=clients()
def pcs(items): return ' '.join(map(hex,items))
with (build/'pal-mcserv-queue.tsv').open('w',newline='') as f:
    out=csv.writer(f,delimiter='\t')
    out.writerow(('command','case','candidate_enqueue_jal','case_edges','selector','conditional_call_chain','other_direct_sites'))
    for cmd,target in enumerate(table):
        cols=[cmd,hex(target),pcs(producers.get(cmd,[])),observed[0x46a940,target]]
        if cmd in routes:
            op,first,fn,second,wrapper=routes[cmd]
            (site,client,refs),=rpc[op]
            if not (target<=first<target+32 and first in direct[fn] and second in direct[wrapper]
                    and len(refs)==1 and wrapper<=refs[0]<wrapper+128):
                raise ValueError(f'Check route for selector {op}')
            cols.extend([op,pcs([first,fn,second,wrapper,refs[0],client,site]),pcs(sorted(set(direct[fn])-{first}))])
        else: cols.extend(['','',''])
        out.writerow(cols)
print('edge files',files,'worker edges',observed[0x478f6c,0x46a7f8],
      'observed commands',[i for i,t in enumerate(table) if observed[0x46a940,t]],
      'candidate enqueue literals',sorted(producers))

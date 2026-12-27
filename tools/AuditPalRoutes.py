"""Rank PAL service call sites and archived stops without starting the game."""
from InventoryPal import root, build, pcs, units
import collections
import hashlib
import re
import sqlite3
import subprocess

data = (build/'core-local.bin').read_bytes()
db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (hashlib.sha256(data).hexdigest(),):
    raise SystemExit('CORE image and database differ')
words = memoryview(data)[308:308+0x47bf6c].cast('I')
handlers = (root/'tests/flow.hpp').read_text(encoding='utf-8').split('switch(s.pc){',1)[1]
handlers = set(int(s,16) for s in re.findall(r'case\s+0x([\da-fA-F]+):',handlers))
calls = collections.defaultdict(set)
for src,dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='UNCONDITIONAL_CALL'"):
    if 0x100000<=src<0x57bf6c and not src%4 and words[(src-0x100000)//4]==(0x0c000000 | (dst>>2)):
        calls[dst].add(src)
services = {}
for i,word in enumerate(words):
    if word==12 and i and words[i-1]>>16==0x2403:
        pc=0x100000+4*i
        services[pc]=(words[i-1]&65535)-((words[i-1]&32768)<<1)
pending = [pc for pc in services if pc not in handlers and calls[pc-4]]
with (build/'pal-syscalls.tsv').open('w',encoding='ascii') as out:
    print('pc','number','session_case','direct_calls','call_sites',sep='\t',file=out)
    for pc in sorted(services,key=lambda a:(a in handlers,-len(calls[a-4]),a)):
        sites=sorted(calls[pc-4])
        print(f'{pc:06x}',services[pc],int(pc in handlers),len(sites),
              ','.join(f'{a:06x}' for a in sites),sep='\t',file=out)
print('SYSCALL wrappers',len(services),'with explicit case',len(handlers & services.keys()),
      'without case and with JAL',len(pending),'sites',sum(len(calls[a-4]) for a in pending))
# Use actual generated dispatch cases, not just inferred labels. An old
# address now in the graph still needs a runtime check of its semantics.
known=set().union(*(pcs(build/(unit+'.inc')) for unit in [*units,'core_catalog']))
args=['rg','--no-heading','--no-filename','--no-messages','-g','*.log',
      '-o',r'^(?:Local step |untranslated PC |fault )[0-9a-fA-F]+',str(build)]
result=subprocess.run(args,capture_output=True,check=False)
if result.returncode not in (0,1):
    raise SystemExit('Unable to scan archived logs')
stops=collections.Counter()
for line in result.stdout.splitlines():
    kind,addr=line.rsplit(b' ',1)
    pc=int(addr,16)
    if 0x100000<=pc<0x57bf6c:
        stops[pc,kind.decode('ascii')]+=1
with (build/'pal-archived-stops.tsv').open('w',encoding='ascii') as out:
    print('pc','event','count','dispatch','session_case',sep='\t',file=out)
    for (pc,kind),count in stops.most_common():
        print(f'{pc:06x}',kind,count,int(pc in known),int(pc in handlers),sep='\t',file=out)
addresses={pc for pc,_ in stops}
print('Archived PCs',len(addresses),'no dispatch or case',len(addresses-known-handlers))

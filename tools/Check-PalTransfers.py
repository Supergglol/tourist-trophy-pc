"""Verify TT_TRACE_TRANSFERS logs against CORE and the current static index."""
import argparse
import csv
import re
from pathlib import Path
from InventoryPal import build, pcs, units, session_cases

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('log',type=Path)
args = parser.parse_args()
text = args.log.read_text(encoding='utf-8',errors='replace')
slots = re.findall(r'^PAL slot124 ([\da-f]{8})$',text,re.M)
installs = re.findall(r'^PAL install ([\da-f]{8}) (\d+) ([\da-f]{8})$',text,re.M)
edges = {(int(a,16),int(b,16)) for a,b in re.findall(
    r'^PAL edge ([\da-f]{8}) ([\da-f]{8})$',text,re.M)}
if not slots or not installs or not edges or 'CORE capture limit' not in text:
    raise SystemExit('Incomplete trace. Run InspectCore with TT_TRACE_TRANSFERS=1')
known = set().union(*(pcs(build/(unit+'.inc')) for unit in [*units,'core_catalog']))
cases = session_cases()
data = (build/'core-local.bin').read_bytes()
with (build/'pal-indirect.tsv').open(encoding='ascii') as f:
    unbound = {int(r['pc'],16) for r in csv.DictReader(f,delimiter='\t') if not r['targets']}
observed = set()
missing = set()
returns = set()
with args.log.with_suffix('.edges.tsv').open('w',encoding='ascii',newline='') as f:
    out = csv.writer(f,delimiter='\t')
    out.writerow(('source','target','kind','previously_unbound','target_class'))
    for pc,dst in sorted(edges):
        if not 0x100000<=pc<0x57bf6c:
            out.writerow((f'{pc:08x}',f'{dst:08x}','outside-core','','unchecked'))
            continue
        i = 308+pc-0x100000
        w = int.from_bytes(data[i:i+4],'little')
        if w>>26 or (w&63) not in (8,9):
            raise SystemExit(f'Unexpected instruction at {pc:x}')
        if w==0x03e00008:
            returns.add(pc)
            out.writerow((f'{pc:08x}',f'{dst:08x}','jr-ra',0,
                          'zero-return' if not dst else 'return'))
            continue
        observed.add(pc)
        kind = 'static' if dst in known else 'service' if dst in cases else 'review'
        if kind=='review': missing.add(dst)
        out.writerow((f'{pc:08x}',f'{dst:08x}','jalr' if w&1 else 'jr',int(pc in unbound),kind))
print('writes',len(installs),'IDs',sorted({int(r[1]) for r in installs}))
print('124 writes',[r for r in installs if r[1]=='124'],'final slot',slots)
print('all edges',len(edges),'CORE return sites',len(returns),'other CORE sites',len(observed),'without Ghidra refs now observed',
      len(observed & unbound),'remaining in graph',len(unbound-observed),'targets to review',len(missing))

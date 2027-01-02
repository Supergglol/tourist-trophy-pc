"""First excluded instruction for pending CORE entries, per synthetic ABI seed."""
import argparse
import csv
import hashlib
import json
import re
from DiffPal import snapshot_data, linked_leaves, HEAP
import sqlite3
from collections import Counter
from DiffPal import ARENA, BASE, CAP_END, END, LOCAL, Skip, build, initial, reference, root


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--prefixes',action='store_true',
                        help='Profile return failures for entries with prefix evidence only')
    args=parser.parse_args()
    raw=(build/'core-local.bin').read_bytes()
    code=memoryview(raw)[308:308+END-BASE].cast('I')
    captured=snapshot_data(build/'skin-ram.bin')
    expanded=captured+bytes(LOCAL-ARENA+0x4000)
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs={p:l for p,l in db.execute("select addr,last from functions where image='core'")
               if BASE<=p<END and not p%4}
    pending=set(funcs)
    prefixes=set()
    returned=set()
    native={int(m,16) for m in re.findall(rb'\?run_([a-f0-9]+)@@',(build/'pal_diff.map').read_bytes())}
    funcs.update(linked_leaves(code,funcs,native))
    for stem in ('pal-diff','pal-diff-calls','pal-diff-calls-2'):
        report=json.loads((build/(stem+'.json')).read_text())
        if (report['differences'] or report['exe_mtime']!=(build/'pal_diff.exe').stat().st_mtime_ns
                or report['flow_mtime']!=(build/'coretest.exe').stat().st_mtime_ns
                or report['core_sha256']!=hashlib.sha256(raw).hexdigest()
                or report['snapshot_sha256']!=hashlib.sha256(captured).hexdigest()):
            raise ValueError(f'Stale or failed {stem}')
        entries={int(k,16) for k in report['verified']}
        pending.difference_update(entries)
        (returned if stem=='pal-diff' else prefixes).update(entries)
    if args.prefixes: pending=prefixes-returned
    counts=Counter()
    locations=Counter()
    filename='pal-prefix-stops.tsv' if args.prefixes else 'pal-pending-stops.tsv'
    with (build/filename).open('w',newline='') as stream:
        out=csv.writer(stream,delimiter='\t')
        out.writerow(('entry','seed','instruction','reason','address','steps'))
        for pc in sorted(pending):
            unique=set()
            sites=set()
            for seed in range(12,16):
                trail=[]
                try:
                    reference(code,initial(pc,seed),funcs,False,expanded,trail,scenario=1+seed%3)
                except Skip as exc:
                    reason=str(exc)
                    at,w,addr=trail[-1] if trail else (pc,0,None)
                    if reason=='memory domain':
                        if addr<0x10000: reason='low address'
                        elif 0x70000000<=addr<0x70004000: reason='scratchpad'
                        elif CAP_END<=addr<HEAP: reason='outside capture window'
                    else:
                        addr=None
                        if reason.startswith('1c.'): reason+=f'/{w&2047:03x}'
                    out.writerow((f'{pc:x}',seed,f'{at:x}',reason,
                                  '' if addr is None else f'{addr:x}',len(trail)))
                    unique.add(reason)
                    sites.add((f'{at:x}',reason))
                else:
                    raise ValueError(f'Missing passing case {pc:x}/{seed}')
            counts.update(unique)
            locations.update(sites)
    print(len(pending),'entries. Overlapping exclusions',counts.most_common(10))
    print('Stops by distinct entries',locations.most_common(8))


if __name__=='__main__': main()

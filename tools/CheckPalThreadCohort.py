"""Reproduce the original 617 callers blocked at the GetThreadId wrapper."""
import csv
import re
import sqlite3
import subprocess
import tempfile
from collections import Counter
from pathlib import Path
from DiffPal import (ARENA, BASE, END, FMT, LOCAL, Skip, build, initial,
                     linked_leaves, reference, root, snapshot_data)


def main():
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument('--kernel',action='store_true')
    parser.add_argument('--cache-create',action='store_true')
    args=parser.parse_args()
    kernel=args.kernel or args.cache_create
    with (build/'pal-prefix-before32.tsv').open() as f:
        cohort=[(int(r['entry'],16),int(r['seed']),int(r['steps']))
                for r in csv.DictReader(f,delimiter='\t')
                if r['instruction']=='4fde54' and r['reason']=='00.0c']
    if len({pc for pc,_,_ in cohort})!=617 or len(cohort)!=1337:
        raise ValueError('Unexpected pre-service baseline')
    stops={}
    if kernel:
        cohort=[]
        batch,sites=(34,(0x4fe7c4,0x4fdf64)) if args.cache_create else (33,(0x4fddf4,0x4fde84,0x4fdfa4,0x4fdfb4,0x479e98))
        for kind in ('prefix','pending'):
            with (build/f'pal-{kind}-before{batch}.tsv').open() as f:
                for row in csv.DictReader(f,delimiter='\t'):
                    at=int(row['instruction'],16)
                    if at not in sites: continue
                    key=int(row['entry'],16),int(row['seed'])
                    stops[key]=at
                    cohort.append((*key,int(row['steps'])))
        if set(stops.values())!=set(sites): raise ValueError('Missing kernel baseline')
    code=memoryview((build/'core-local.bin').read_bytes())[308:308+END-BASE].cast('I')
    snapshot=build/'skin-ram.bin'
    expanded=snapshot_data(snapshot)+bytes(LOCAL-ARENA+0x4000)
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs=dict(db.execute("select addr,last from functions where image='core'"))
    native={int(m,16) for m in re.findall(rb'\?run_([a-f0-9]+)@@',(build/'pal_diff.map').read_bytes())}
    funcs.update(linked_leaves(code,funcs,native))
    cases=[]
    counts=Counter()
    report=[]
    for pc,seed,step in cohort:
        trail=[]
        scenario=1+seed%3
        data=initial(pc,seed)
        try:
            expected,ops=reference(code,data,funcs,False,expanded,trail,scenario)
        except Skip as exc:
            outcome=str(exc)
        else:
            state=list(FMT.unpack(data))
            if '00.0c' in ops: state[107]|=scenario<<8
            cases.append((pc,seed,FMT.pack(*state),expected))
            outcome='return'
        if len(trail)<step or trail[step-1][0]!=stops.get((pc,seed),0x4fde54):
            raise ValueError(f'Original stop changed for {pc:x}/{seed}')
        counts[outcome]+=1
        report.append((f'{pc:x}',seed,step,scenario,outcome,f'{trail[-1][0]:x}',len(trail)))
    if kernel: print('Historical returns',Counter(hex(stops[pc,seed]) for pc,seed,_,_ in cases))
    for flow in (False,True):
        subset=[c for c in cases if bool(FMT.unpack(c[2])[107]>>8)==flow]
        if subset: verify(subset,flow,snapshot)
    if kernel:
        print(len(cases),'native matches from',len(cohort),'inputs, entries',len({c[0] for c in cases}),dict(counts))
        if args.cache_create:
            with (build/'pal-cache-create.tsv').open('w',newline='') as f:
                w=csv.writer(f,delimiter='\t')
                w.writerow(('entry','seed','prior_step','scenario','outcome','last_pc','steps'))
                w.writerows(report)
            if sum(stops[pc,seed]==0x4fe7c4 for pc,seed,_,_ in cases)<50:
                raise ValueError('Cache regression')
        if not cases: raise ValueError('No verified kernel cases')
        return
    finish(cases,report,counts)


def verify(cases,flow,snapshot):
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked=[Path(temp)/name for name in ('input','output','linked')]
        inp.write_bytes(b''.join(c[2] for c in cases))
        cmd=[build/'coretest.exe','--pal-flow-diff'] if flow else [build/'pal_diff.exe']
        subprocess.run([*cmd,inp,out,linked,
                        build/'core-local.bin',snapshot],check=True,timeout=60)
        got=out.read_bytes()
        if len(got)!=len(cases)*FMT.size: raise ValueError('Bad result length')
        for i,(pc,seed,_,expected) in enumerate(cases):
            if got[i*FMT.size:(i+1)*FMT.size]!=expected:
                raise ValueError(f'Flow mismatch {pc:x}/{seed}')


def finish(cases,report,counts):
    returned=len({c[0] for c in cases})
    if returned<110 or len(cases)<215: raise ValueError('GetThreadId coverage regression')
    with (build/'pal-thread-cohort.tsv').open('w',newline='') as f:
        writer=csv.writer(f,delimiter='\t')
        writer.writerow(('entry','seed','prior_step','scenario','outcome','last_pc','steps'))
        writer.writerows(report)
    print('GetThreadId:',returned,'of 617 entries returned,',len(cases),
          'native matches. Other outcomes are reference exclusions.',dict(counts))


if __name__=='__main__': main()

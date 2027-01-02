"""Replay the stops before SIF 119, with no server response or IRQ inferred."""
import csv, re, sqlite3
from collections import Counter
from CheckPalThreadCohort import verify
from DiffPal import ARENA, BASE, END, FMT, LOCAL, Skip, build, initial, linked_leaves, reference, root, snapshot_data

def main():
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
    with (build/'pal-prefix-before35.tsv').open() as f:
        for row in csv.DictReader(f,delimiter='\t'):
            if row['instruction']!='4fe324': continue
            pc,seed=int(row['entry'],16),int(row['seed'])
            data=initial(pc,seed)
            scenario=1+seed%3
            trail=[]
            try:
                expected,_=reference(code,data,funcs,False,expanded,trail,scenario,sif=True)
            except Skip as exc:
                outcome=str(exc)
            else:
                if FMT.unpack(expected)[0]!=0x4fe324: raise ValueError('Missing submission')
                x=list(FMT.unpack(data))
                x[1]=0x4fe324
                x[107]|=scenario<<8
                cases.append((pc,seed,FMT.pack(*x),expected))
                outcome='submission'
            if len(trail)!=int(row['steps']) or trail[-1][:2]!=(0x4fe324,12):
                raise ValueError(f'Original stop changed {pc:x}/{seed}')
            report.append((row['entry'],seed,outcome))
            counts[outcome]+=1
    print(dict(counts),len(set(c[0] for c in cases)),'entries',flush=True)
    if len(report)!=709 or len(cases)<640: raise ValueError('SIF coverage regression')
    verify(cases,True,snapshot)
    with (build/'pal-sif-submission.tsv').open('w',newline='') as f:
        w=csv.writer(f,delimiter='\t')
        w.writerow(('entry','seed','outcome'))
        w.writerows(report)
    print(len(cases),'SIF submissions, 0 differences')

if __name__=='__main__': main()

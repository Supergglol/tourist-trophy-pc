"""Recheck the original PAL 768-step budget cohort without running gameplay."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re
import sqlite3
import subprocess
import tempfile
from DiffPal import (ARENA, BASE, END, FMT, LOCAL, Skip, build, initial,
                     linked_leaves, reference, root, snapshot_data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path, help='Prefix stops TSV before raising the 768-step ceiling')
    parser.add_argument('--seed', type=int, default=13)
    parser.add_argument('--native', action='store_true', help='Compare all successful references against pal_diff')
    args = parser.parse_args()
    with args.baseline.open(encoding='ascii') as stream:
        rows = list(csv.DictReader(stream,delimiter='\t'))
        cohort = {int(r['entry'],16) for r in rows
                  if r['reason']=='budget' and r['steps']=='768'
                  and r['instruction'] in ('507040','462e5c')}
        prior = {int(r['entry'],16):int(r['instruction'],16) for r in rows
                 if int(r['seed'])==args.seed and r['reason']=='budget' and r['steps']=='768'}
    if len(cohort)!=195:
        raise ValueError(f'Expected the historical 195 entries, found {len(cohort)}')
    raw = (build/'core-local.bin').read_bytes()
    code = memoryview(raw)[308:308+END-BASE].cast('I')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True) as db:
        funcs = {p:l for p,l in db.execute("select addr,last from functions where image='core'")
                 if BASE<=p<END and not p%4}
    native = {int(m,16) for m in re.findall(rb'\?run_([a-f0-9]+)@@',(build/'pal_diff.map').read_bytes())}
    if not cohort<=funcs.keys() or not cohort<=native:
        raise ValueError('Missing inventory or native entry')
    funcs.update(linked_leaves(code,funcs,native))
    expanded = snapshot_data(build/'skin-ram.bin')+bytes(LOCAL-ARENA+0x4000)
    paths = Counter()
    exclusions = Counter()
    fixtures = []
    for pc in sorted(cohort):
        trail = []
        data = initial(pc,args.seed)
        try:
            result,ops = reference(code,data,funcs,False,expanded,trail)
        except Skip as exc:
            exclusions[str(exc)] += 1
            continue
        if len(trail)<=768 or trail[767][0]!=prior.get(pc):
            raise ValueError(f'Changed path at entry {pc:x}, seed {args.seed}')
        x = FMT.unpack(result)
        if x[0]!=FMT.unpack(data)[1] or len(trail)!=len(ops):
            raise ValueError(f'Unexpected return at entry {pc:x}')
        paths[len(ops),sum(bool(v) for v in x[108:364])] += 1
        fixtures.append((pc,data,result))
    print('Reference only, seed',args.seed,'returned',sum(paths.values()),
          'of',len(cohort),'(steps, changed bytes)',dict(paths),'exclusions',dict(exclusions))
    if exclusions:
        raise SystemExit(1)
    if args.native:
        with tempfile.TemporaryDirectory(dir=build) as temp:
            inp,out,linked = [Path(temp)/p for p in ('in','out','linked')]
            inp.write_bytes(b''.join(data for _,data,_ in fixtures))
            subprocess.run([build/'pal_diff.exe',inp,out,linked,build/'core-local.bin',
                            build/'skin-ram.bin'],check=True,timeout=60)
            actual = out.read_bytes()
            if len(actual)!=len(fixtures)*FMT.size:
                raise ValueError('Native fixture ABI mismatch')
            for i,(pc,_,expected) in enumerate(fixtures):
                if actual[i*FMT.size:(i+1)*FMT.size]!=expected:
                    raise ValueError(f'Native mismatch at {pc:x}, reproduce DiffPal.py --pc {pc:x} --seed {args.seed}')
        print('Native budget regression:',len(fixtures),'vectors, 0 differences')


if __name__=='__main__':
    main()

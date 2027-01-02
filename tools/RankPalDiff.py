"""Prioritize incomplete return comparisons using distinct observed JALR sites."""
import argparse, csv, json
from collections import Counter, defaultdict
from pathlib import Path
from InventoryPal import build

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('edges',type=Path)
    parser.add_argument('--before',type=Path,help='Prior pal-diff-next.tsv for the same CORE inventory')
    args=parser.parse_args()
    if args.before and args.before.resolve()==(build/'pal-diff-next.tsv').resolve():
        parser.error('Preserve the prior TSV under a different name first')
    sites=defaultdict(set)
    with args.edges.open(encoding='utf-8-sig') as f:
        for row in csv.DictReader(f,delimiter='\t'):
            if row['kind']=='jalr':
                sites[f"{int(row['target'],16):x}"].add(int(row['source'],16))
    runs=[json.loads((build/(stem+'.json')).read_text()) for stem in ('pal-diff','pal-diff-calls','pal-diff-calls-2')]
    if any(r['differences'] or r['exe_mtime']!=(build/'pal_diff.exe').stat().st_mtime_ns
           or r['flow_mtime']!=(build/'coretest.exe').stat().st_mtime_ns
           for r in runs) or len({(r['core_sha256'],r['snapshot_sha256']) for r in runs})!=1 or [
               r['scope'] for r in runs]!=['return','first_call','call_2']:
        raise SystemExit('Refresh all three differential runs before ranking')
    with (build/'pal-diff-coverage.tsv').open() as f:
        rows=list(csv.DictReader(f,delimiter='\t'))
    if len(rows)!=runs[0]['identified']: raise ValueError('incomplete coverage table')
    todo=[]
    counts=Counter()
    observed=Counter()
    limits=Counter()
    for row in rows:
        pc=row['pc']
        if int(row['passing_vectors'])!=runs[0]['verified'].get(pc,0):
            raise ValueError('stale coverage table')
        status=('return' if pc in runs[0]['verified'] else 'second_call' if pc in runs[2]['verified']
                else 'prefix' if pc in runs[1]['verified'] else 'none')
        counts[status]+=1
        if sites.get(pc): observed[status]+=1
        if status=='return': continue
        reason=Counter(json.loads(row['excluded_vectors'])).most_common(1)[0][0]
        if sites.get(pc): limits[reason]+=1
        todo.append((pc,status,len(sites[pc]),reason,' '.join(f'{v:x}' for v in sorted(sites[pc]))))
    with (build/'pal-diff-next.tsv').open('w',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('pc','scope','unique_jalr_sites','primary_exclusion','sites'))
        out.writerows(sorted(todo,key=lambda row:(-row[2],row[1],row[0])))
    print('All',dict(counts),'JALR targets in inventory',dict(observed),'main exclusions',limits.most_common(5))
    if args.before:
        with args.before.open() as f:
            baseline=list(csv.DictReader(f,delimiter='\t'))
        old={r['pc']:r['scope'] for r in baseline}
        current={row[0]:row[1] for row in todo}
        if len(old)!=len(baseline) or old.keys()-{r['pc'] for r in rows}:
            raise ValueError('Different inventory or duplicate baseline')
        transitions=Counter()
        for r in rows:
            pc=r['pc']
            transitions[old.get(pc,'return'),current.get(pc,'return')]+=1
        print('Scope transitions',dict(transitions))

if __name__=='__main__': main()

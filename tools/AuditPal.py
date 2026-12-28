"""Refresh local PAL technical evidence after generation. No gameplay inference."""
from collections import Counter
import argparse, csv, json, re, subprocess, sys
import os
from InventoryPal import root, build

def rows(name):
    with (build/f'{name}.tsv').open(encoding='utf-8') as f:
        return list(csv.DictReader(f, delimiter='\t'))

def review():
    rules = {
        'explicit_gap':r'\b(TODO|FIXME|unsupported|unimplemented|untranslated|unhandled|hardcoded|stub)\b',
        'exception_path':r'\b(exception|eret|tlbwr|breakpoint|syscall)\b',
        'guard':r'\b(throw|require|assert)\b',
        'limit':r'\b(budget|timeout|limit|watchdog|maxSteps)\b',
        'sequence_guard':r'\brequire\(.*\b(installed|copies|flushes|semas|dates|fieldsDelivered|steps|frame)\s*[<>=!]',
        'content_condition':r'\b(if|require|while)\s*\(.*(circuit|course|bike|menu|license|track|garage|race)',
        'address_condition':r'\b(if|while)\s*\(.*0x[\da-f]{6,8}',
        'constant_return':r'\breturn\s+(true|false|-?\d+)\s*;',
        'development_dependency':r'\b(ghidra|python|ninja|cmake|pcsx2)\b',
    }
    counts = Counter()
    with (build/'pal-review.tsv').open('w',encoding='utf-8',newline='') as f:
        out = csv.writer(f,delimiter='\t')
        out.writerow(('category','file','line','excerpt'))
        patterns = [(k,re.compile(v,re.I)) for k,v in rules.items()]
        for directory in ('src','tests'):
            for path in sorted((root/directory).rglob('*')):
                if path.suffix not in ('.hpp','.h','.cpp','.inc'): continue
                for n,line in enumerate(path.read_text(encoding='utf-8',errors='replace').splitlines(),1):
                    for key,pattern in patterns:
                        if pattern.search(line):
                            counts[key]+=1
                            out.writerow((key,path.relative_to(root),n,line.strip()[:200]))
    return counts

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Run compiled service and temporary card tests')
    parser.add_argument('--edges',help='Baseline boot .edges.tsv for optional indirect and snapshot checks')
    parser.add_argument('--heap-logs',nargs='+',help='Directories or logs from Test-PalHeap.ps1')
    args = parser.parse_args()
    tests = {}
    if args.check:
        for name,cmd in [('card-check',['card_test.exe']),('services',['coretest.exe','--pal-services'])]:
            with (build/f'audit-{name}.log').open('wb') as log:
                tests[name] = subprocess.run([str(build/cmd[0]),*cmd[1:]],cwd=build,
                                             stdout=log,stderr=subprocess.STDOUT).returncode
    evidence = {}
    for script in ('InventoryPal','AuditPalWords','AuditPalRoutes','RankPalServices','Check-PalKernelCopies','AuditPalKernelFlow','Check-PalParts'):
        evidence[script] = subprocess.check_output(
            [sys.executable,'-B',str(root/'tools'/f'{script}.py')], cwd=root, text=True).splitlines()
    batch = {}
    if args.edges:
        for script,params in [('Check-PalFieldEdges',[]),('ResolvePalIndirect',[args.edges]),
                              ('FollowPalIndirect',[]),('PalGraphTargets',[]),
                              ('PalConstructorTargets',[]),('PalHeapTargets',[]),('GeneratePalIndirectTests',[])]:
            evidence[script]=subprocess.check_output([sys.executable,'-B',str(root/'tools'/f'{script}.py'),*params],
                                                    cwd=root,text=True).splitlines()
        pending = {int(r['pc'],16):r for r in rows('pal-indirect-resolution') if r['status']=='pending'}
        history = {int(r['source'],16) for r in rows('ee-field-local.edges')} & pending.keys()
        snapshots = {int(r['pc'],16) for name in ('snapshots','stack','branches')
                     for r in rows('pal-indirect-'+name)}
        conditional = {int(r['pc'],16) for r in rows('pal-indirect-follow')}
        remaining = pending.keys()-history-snapshots-conditional
        receivers = rows('pal-table-fixtures')
        table_sites = {int(r['pc'],16) for r in receivers}
        if not table_sites <= remaining:
            raise SystemExit('Stale table fixtures')
        caller_edges = {}
        if args.check:
            log_path = build/'audit-callers.log'
            with log_path.open('wb') as output:
                tests['callers']=subprocess.run([str(build/'coretest.exe'),'--pal-caller'],cwd=build,
                    env={**os.environ,'TT_TRACE_TRANSFERS':'1'},stdout=output,stderr=subprocess.STDOUT).returncode
            trace=log_path.read_text(encoding='ascii')
            factory_returns=trace.count('factory ctor 274248 table 5bd880 OK')
            if (tests['callers'] or len(re.findall(r'^\S+\.bin count ',trace,re.M))!=9
                    or len(re.findall(r'^\S+\.bin ctor ',trace,re.M))!=9):
                raise SystemExit('Incomplete caller suite, inspect audit-callers.log')
            for a,b in re.findall(r'^PAL edge ([0-9a-f]{8}) ([0-9a-f]{8})$',trace,re.M):
                pc=int(a,16)
                if pc in remaining:
                    caller_edges.setdefault(f'{pc:x}',[]).append(f'{int(b,16):x}')
            expected={0x1060f8:0x101c60,0x106170:0x101c60,0x106294:0x101d40,
                      0x109914:0x531c90,0x10993c:0x531c90,0x10a75c:0x531c90,0x10a784:0x531c90,
                      0x10995c:0x2711a0,0x109984:0x278ab0,0x10a7a4:0x2711a0,
                      0x10a7cc:0x271128,0x10d278:0x271128}
            if any(f'{dst:x}' not in caller_edges.get(f'{pc:x}',[]) for pc,dst in expected.items() if pc in remaining):
                raise SystemExit('Check caller traces against baseline inventory')
            remaining-=set(int(p,16) for p in caller_edges)
        graph={int(r['pc'],16) for r in rows('pal-cfg')}
        constructors={int(r['pc'],16) for r in rows('pal-constructor-targets')}
        if not graph <= remaining:
            raise SystemExit('Graph targets overlap prior evidence')
        # Only the separate native caller run can confirm constructor edges.
        remaining-=graph
        heap_sites=set()
        if args.heap_logs:
            from pathlib import Path
            installed=set()
            for value in args.heap_logs:
                path=Path(value)
                for log in (path.glob('[0-9].log') if path.is_dir() else [path]):
                    trace=log.read_text(encoding='utf-8',errors='replace')
                    if 'CORE capture limit 420' not in trace or re.search(r'^(?:fault |Local step |untranslated PC )',trace,re.M):
                        raise SystemExit(f'Invalid heap evidence {log}')
                    for ctor,table in re.findall(r'^PAL heap ([0-9a-f]+) PC [0-9a-f]+ table ([0-9a-f]+) OK$',trace,re.M):
                        installed.add((ctor,table))
            heap_sites={int(r['pc'],16) for r in rows('pal-heap-targets')
                        if (r['ctor'],r['table']) in installed} & remaining
            evidence['heap_logs']=args.heap_logs
            if args.check:
                remaining-=heap_sites
        chains=rows('pal-chains')
        counts=Counter(r['kind'] for r in chains)
        from pathlib import Path
        edge_log=Path(args.edges).with_suffix('').with_suffix('.log')
        stream_hits=Counter()
        if edge_log.exists():
            with edge_log.open(encoding='ascii',errors='replace') as f:
                for line in f:
                    hit=re.fullmatch(r'PAL stream ([0-9a-f]{8}) 00584180 005d9f40',line.strip())
                    if hit:stream_hits[hit[1]]+=1
        if args.check:
            test = build/'indirect_test.exe'
            if not test.exists() or test.stat().st_mtime_ns < (build/'pal_indirect_test.inc').stat().st_mtime_ns:
                raise SystemExit('Rebuild indirect_test after generating the current fixtures')
            evidence['indirect_test']=subprocess.check_output([str(test)],cwd=build,text=True).splitlines()
            summary=(f"{counts['accessor']} accessor chains, {counts['stream']} stream callbacks, "
                     f"{counts['factory']} factory calls, {counts['formatter']} formatter callbacks, "
                     f"{counts['object']} object calls, {counts['lookup']} lookup calls, "
                     f"{counts['paired']} paired calls")
            if summary not in evidence['indirect_test'] or factory_returns!=3:
                raise SystemExit('Missing native checks for current call chains')
            tests['indirect']=0
            remaining.difference_update(int(r['pc'],16) for r in chains
                                        if r['kind']!='stream' or stream_hits)
        batch = dict(baseline=len(pending),historical=len(history),snapshot_sites=len(snapshots),
                     conditional_chains={k:len({r['pc'] for r in chains if r['kind']==k}) for k in counts},
                     stream_receiver_observations=stream_hits,
                     heap_table_conditional=len(heap_sites),heap_suffix_test_requested=args.check,
                     graph_conditional=len(graph),constructor_hypotheses=len(constructors & remaining),
                     isolated_caller_edges=caller_edges,
                     conditional_table_sites=len(table_sites),table_fixtures=len(receivers),
                     overlap=len(history & snapshots),conditional_suffixes=len(conditional),
                     without_observed_target=len(pending)-len(history),without_concrete_target=len(remaining),
                     with_table_hypotheses=sum(bool(pending[p]['table_candidates']) for p in remaining))
        with (build/'pal-indirect-remaining.tsv').open('w',encoding='ascii',newline='') as f:
            out=csv.DictWriter(f,fieldnames=['pc','kind','expression','table_candidates'],delimiter='\t',extrasaction='ignore')
            out.writeheader()
            out.writerows(pending[p] for p in sorted(remaining))
    inventory = {}
    for line in evidence['InventoryPal']:
        m = re.fullmatch(r'(\w+) (\d+) missing before \d+ after (\d+)',line)
        if m:
            total, missing = map(int,m.groups()[1:])
            inventory[m[1]] = dict(total=total,indexed=total-missing,missing=missing)
    if len(inventory)!=5: raise ValueError('InventoryPal output changed')
    services = rows('pal-syscalls')
    unresolved = [r for r in services if r['session_case']=='0']
    indirect = rows('pal-indirect')
    copies = rows('pal-kernel-copies')
    table_ids = {i for r in copies if r['inside']=='1' for i in r['ids'].split(',') if i}
    stops = rows('pal-archived-stops')
    log = build/'audit-services.log'
    exe = build/'coretest.exe'
    checks = None
    if log.exists() and exe.exists() and log.stat().st_mtime_ns >= exe.stat().st_mtime_ns:
        m = re.search(r'(\d+) service checks, (\d+) differences',log.read_text(encoding='utf-8'))
        if m: checks = dict(comparisons=int(m[1]),differences=int(m[2]))
    matrix = build/'pal-matrix.json'
    historical = json.loads(matrix.read_text(encoding='utf-8-sig')) if matrix.exists() else {}
    report = dict(static_entries=inventory,test_exit_codes=tests,indirect_batch=batch,
        historical_matrix={k:historical.get(k) for k in ('UTC','Current','Fast','MissingRoots')},
        unresolved_with_copied_id=[r['number'] for r in unresolved if r['number'] in table_ids],
        unresolved_direct_without_copied_id=[r['number'] for r in unresolved
                                            if int(r['direct_calls']) and r['number'] not in table_ids],
        word_categories=Counter(r['category'] for r in rows('pal-unmarked')),
        syscall_wrappers=len(services),without_case=len(unresolved),
        direct_without_case=[r for r in unresolved if int(r['direct_calls'])],
        indirect_sites=len(indirect),
        without_computed_ref=Counter(r['kind'] for r in indirect if not r['targets']),
        relocated_functions=sum(r['function']=='1' for r in copies),
        missing_relocated=[r for r in copies if r['inside']=='1' and '0' in (r['label'],r['dispatch'])],
        archived_pcs=len(stops),archived_missing=sum(r['dispatch']==r['session_case']=='0' for r in stops),
        review_candidates_only=review(),service_log=checks,
        binaries={p.name:p.stat().st_mtime_ns if p.exists() else None for p in (exe,build/'card_test.exe',root/'Tourist Trophy.exe')},
        limitations=['124 retail without debugger transport; aligned packet send unsupported',
                     'TLBWR requires an external CP0.Random sample',
                     'BREAK delivery tested separately from other exception types'],
        candidate='Unverified. Static entry coverage does not establish semantic equivalence or gameplay.',
        evidence=evidence)
    (build/'pal-audit.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k not in ('evidence','binaries')}))
    if args.check and (any(tests.values()) or not checks or checks['differences']
                       or '_InitTLB slots 1..47 OK' not in log.read_text(encoding='utf-8')):
        raise SystemExit('Incomplete or failed checks, inspect build/audit-*.log')

if __name__=='__main__':
    main()

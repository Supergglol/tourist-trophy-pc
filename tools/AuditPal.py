"""Refresh local PAL technical evidence after generation. No gameplay inference."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse, csv, json, re, subprocess, sys
import os
from InventoryPal import root, build

def rows(name):
    with (build/f'{name}.tsv').open(encoding='utf-8') as f:
        return list(csv.DictReader(f, delimiter='\t'))

def guard_samples(text):
    samples={}
    for line in text.splitlines():
        if not line.startswith('PAL guard '):
            continue
        site,block,address,value=(int(x,16) for x in line.split()[2:])
        samples.setdefault(site,[]).append((block,address,value))
    return samples

def guard_report(remaining,trace,edges):
    isolated=guard_samples(trace)
    path=Path(edges)
    boot=None
    if path.name.endswith('.edges.tsv'):
        log=path.with_name(path.name[:-10]+'.log')
        if log.is_file():
            boot=guard_samples(log.read_text(encoding='utf-8',errors='replace'))
    result={}
    minimum={0x2cbf60:12,0x32cac4:39,0x337b10:779,0x33c390:64,
             0x489138:21,0x50d368:435,0x5117d8:3,0x53ef68:3}
    for site in sorted(remaining & minimum.keys()):
        checks=isolated.get(site,[])
        if len(checks)<minimum[site]:
            raise SystemExit(f'Insufficient guard coverage at {site:x}')
        # The list insertion compares the stack sentinel with node+8.
        # All other monitored conditions test a pointer against zero.
        def permits(row):
            _,address,value=row
            return address==value if site==0x337b10 else value!=0
        if any(map(permits,checks)):
            raise SystemExit(f'Unexpected positive guard at {site:x}, inspect audit-callers.log')
        addresses={addr for _,addr,_ in checks}
        if site==0x50d368 and len(addresses)!=28:
            raise SystemExit('Exception selector coverage changed')
        if site==0x489138 and addresses!={0x59b1a4+12*i for i in range(7)}:
            raise SystemExit('Manager callback slot coverage changed')
        actual=boot.get(site,[]) if boot else []
        result[f'{site:x}']=dict(isolated_checks=len(checks),boot_checks=len(actual),
                                boot_candidates=sum(map(permits,actual)))
        if not boot:  # Older traces did not instrument the branches.
            result[f'{site:x}'].update(boot_checks=None,boot_candidates=None)
    return result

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
        'provisional':r'\b(temporary|placeholder|approximation|workaround|partial|fake|mock|hack)\b',
        'ignored':r'\b(ignored?|noop|no.op|discarded|skipped)\b',
        'empty_body':r'\b\w+\s*\([^;{}]*\)\s*(?:const\s*)?\{\s*\}',
    }
    counts = Counter()
    with (build/'pal-review.tsv').open('w',encoding='utf-8',newline='') as f:
        out = csv.writer(f,delimiter='\t')
        out.writerow(('category','file','line','excerpt'))
        patterns = [(k,re.compile(v,re.I)) for k,v in rules.items()]
        for directory in ('src','tests','tools'):
            for path in sorted((root/directory).rglob('*')):
                if path.suffix not in ('.hpp','.h','.cpp','.inc','.py','.ps1') or path==Path(__file__): continue
                for n,line in enumerate(path.read_text(encoding='utf-8',errors='replace').splitlines(),1):
                    for key,pattern in patterns:
                        if pattern.search(line):
                            counts[key]+=1
                            out.writerow((key,path.relative_to(root),n,line.strip()[:200]))
    return counts

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--diff',action='store_true',help='Run independent CORE differential fixtures and EE/MMI checks')
    parser.add_argument('--check',action='store_true',help='Run compiled service and temporary card tests')
    parser.add_argument('--edges',help='Baseline boot .edges.tsv for optional indirect and snapshot checks')
    parser.add_argument('--disc-strb', action='store_true',help='Verify original PAL disc STRB relocation with --check --edges')
    parser.add_argument('--heap-logs',nargs='+',help='Directories or logs from Test-PalHeap.ps1')
    args = parser.parse_args()
    if args.disc_strb and not (args.check and args.edges):
        parser.error('--disc-strb requires --check and --edges')
    tests = {}
    differential=None
    mcserv=None
    if args.diff:
        jobs=[('core-diff',[sys.executable,'-B',str(root/'tools/DiffPal.py')]),
                         ('first-jal',[sys.executable,'-B',str(root/'tools/DiffPal.py'),'--calls']+
                            (['--edges',str(Path(args.edges).resolve())] if args.edges else [])),
                         ('second-jal',[sys.executable,'-B',str(root/'tools/DiffPal.py'),'--calls','2']),
                         ('cp0-status',[sys.executable,'-B',str(root/'tools/PalCp0Oracle.py')]),
                         ('thread-id',[sys.executable,'-B',str(root/'tools/TestPalThreadId.py')]),
                         ('create-sema',[sys.executable,'-B',str(root/'tools/TestPalCreateSema.py')]),
                         ('sif-submission',[sys.executable,'-B',str(root/'tools/TestPalSifSubmission.py')]),
                         ('cache-aliases',[sys.executable,'-B',str(root/'tools/TestPalCacheAliases.py')]),
                         ('budget-paths',[sys.executable,'-B',str(root/'tools/PalBudgetPaths.py'),
                                          str(build/'pal-prefix-before32.tsv'),'--native']),
                         ('mmi-oracle',[sys.executable,'-B',str(root/'tools/PalMmiOracle.py')]),
                         ('fp-oracle',[sys.executable,'-B',str(root/'tools/PalFpOracle.py')]),
                         ('diff-bounds',[sys.executable,'-B',str(root/'tools/TestPalDiffBounds.py')]),
                         ('license-gates',[sys.executable,'-B',str(root/'tools/TestPalLicenseGates.py')]),
                         ('unaligned',[str(build/'unaligned_test.exe')]),
                         ('mmi-diff',[str(build/'catalog_ops_test.exe')]),
                         ('allocation-edges',[sys.executable,'-B',str(root/'tools/CheckPalAllocationEdges.py')]),
                         ('mcserv-matrix',[sys.executable,'-B',str(root/'tools/AuditPalMcserv.py')]),
                         ('fp-high',[sys.executable,'-B',str(root/'tools/TestPalFpHigh.py')]),
                         ('mcserv-queue',[sys.executable,'-B',str(root/'tools/CheckPalMcQueue.py')])]
        def run_check(job):
            name,cmd=job
            with (build/f'audit-{name}.log').open('wb') as log:
                return name,subprocess.run(cmd,cwd=root,stdout=log,stderr=subprocess.STDOUT).returncode
        # The three scopes use private temp dirs and distinct result files.
        with ThreadPoolExecutor(max_workers=3) as pool:
            tests.update(pool.map(run_check,jobs[:3]))
        for job in jobs[3:]:
            name,rc=run_check(job)
            tests[name]=rc
        for name,rc in tests.items():
            if rc: raise SystemExit(f'Failed {name}, inspect build/audit-{name}.log')
        data=json.loads((build/'pal-diff.json').read_text())
        matrix=rows('pal-mcserv-matrix')
        mcserv=dict(selectors=len(matrix),missing=[int(r['op']) for r in matrix if r['static_evidence']=='missing'])
        differential={k:v for k,v in data.items() if k not in ('verified','failures','receivers','virtual_sites','thread_cases','member_sites')}
        covered=set(data['verified'])
        for suffix,scope,key in [('', 'first_call','prefix_comparisons'),('-2','call_2','second_call')]:
            prefix=build/f'pal-diff-calls{suffix}.json'
            calls=json.loads(prefix.read_text())
            if (calls.get('scope')!=scope or calls.get('exe_mtime')!=data['exe_mtime']
                    or calls.get('flow_mtime')!=data['flow_mtime'] or data['flow_mtime']!=(build/'coretest.exe').stat().st_mtime_ns
                    or calls.get('snapshot_sha256')!=data['snapshot_sha256']
                    or calls.get('core_sha256')!=data['core_sha256'] or calls['differences']):
                raise SystemExit(f'Inspect {prefix}')
            differential[key]=dict(entries=len(calls['verified']),
                thread_vectors=calls['thread_vectors'],conditional_member_vectors=calls['conditional_member_vectors'],
                jalr_vectors=calls['jalr_vectors'],conditional_virtual_vectors=calls['conditional_virtual_vectors'],
                snapshot_entries=calls['snapshot_entries'],receiver_vectors=calls['receiver_vectors'],
                prefix_only=len(calls['verified'].keys()-data['verified'].keys()),
                additional=len(calls['verified'].keys()-covered),
                vectors=calls['passing_vectors'],differences=calls['differences'])
            covered.update(calls['verified'])
        differential['without_comparison']=data['identified']-len(covered)
        if data['identified']!=data['linked_entries'] or data['identified']!=data['generated_entries']:
            raise SystemExit('Missing CORE definitions or linked entries')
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
        if args.check:
            scripts=['CheckPalGuardSources','CheckPalButtons','CheckPalCallbackWrites']
            if args.disc_strb:
                scripts.extend(('CheckPalDiscStrb','CheckPalActionContexts'))
            for script in scripts:
                evidence[script]=subprocess.check_output(
                    [sys.executable,'-B',str(root/'tools'/f'{script}.py')],cwd=root,text=True).splitlines()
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
            env={**os.environ,'TT_TRACE_TRANSFERS':'1'}
            env.pop('TT_DISC_STRB',None)
            if args.disc_strb:
                env['TT_DISC_STRB']='pal-disc-strb-local.bin'
            with log_path.open('wb') as output:
                tests['callers']=subprocess.run([str(build/'coretest.exe'),'--pal-caller'],cwd=build,
                    env=env,stdout=output,stderr=subprocess.STDOUT).returncode
            trace=log_path.read_text(encoding='ascii')
            if args.disc_strb and trace.count('PAL disc STRB OK 67 resources 1459 programs 564 states')!=1:
                raise SystemExit('Incomplete original STRB relocation suite')
            evidence['CheckPalListAlias']=subprocess.check_output(
                [sys.executable,'-B',str(root/'tools'/'CheckPalListAlias.py')],cwd=root,text=True).splitlines()
            factory_returns=trace.count('factory ctor 274248 table 5bd880 OK')
            if trace.count('PAL owner release suffixes OK')!=3:
                raise SystemExit('Missing owner release suffixes')
            if trace.count('PAL handle lookup, accessor and release suffixes OK')!=1:
                raise SystemExit('Missing captured handle dispatches')
            if (trace.count('PAL callback dispatch checks OK')!=3 or
                trace.count('PAL constructor callback suffixes OK')!=3):
                raise SystemExit('Missing callback checks')
            if (trace.count('PAL registry 19 pairs and miss OK')!=3 or
                trace.count('PAL list constructor, insert and release dispatch OK')!=3):
                raise SystemExit('Missing registry or container checks in audit-callers.log')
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
                      0x10a7cc:0x271128,0x10d278:0x271128,
                      0x274394:0x26daf8,0x26e994:0x26da60,0x26e9b8:0x26d9d8,
                      0x275038:0x26da60,0x275058:0x26d9d8,0x26ea00:0x26ae30,
                      0x274474:0x2f2d60,0x27461c:0x264990,0x2744f4:0x1d67b8,
                      0x3381b0:0x3351e8,0x332e48:0x3378a0,
                      0x332fa4:0x3378a0,0x3330cc:0x3378a0,0x33319c:0x3378a0,
                      0x3374cc:0x337508,0x3374ec:0x3376f0,0x32cdb8:0x337808,
                      0x1ce2c8:0x541e70,0x32ca48:0x541e70,
                      0x33c3ec:0x541e70,0x33c494:0x541e70,
                      0x1d81c8:0x1d89b8,0x529de8:0x1cb520,0x529e44:0x1cb540,
                      0x524e48:0x1a0170,0x4f98bc:0x4fab30,0x4fac90:0x4faf10,
                      0x4f8944:0x4faf78,0x4e9cc0:0x4f1368,0x4ebba4:0x4f13c8,
                      0x4ebb6c:0x4f13c8,0x4e85f8:0x4f1308,0x4e826c:0x4f13c8,
                      0x4f870c:0x3a0ad0,0x42c8b8:0x42c8d0,
                      0x38f250:0x3548f8,0x38f318:0x3548f8,0x2dcf28:0x2e8e18,
                      0x2dcf48:0x2e8e48,0x2dcf68:0x2e8e78,
                      0x1a198c:0x2742e8,0x1a1eac:0x2742e8}
            for pc in ('258ee8','258f00'):
                if len(set(caller_edges.get(pc,[])))!=19:
                    raise SystemExit('Incomplete registry dispatch at '+pc)
            if any({f'{dst:x}'}!=set(caller_edges.get(f'{pc:x}',[])) for pc,dst in expected.items() if pc in remaining):
                raise SystemExit('Check caller traces against baseline inventory')
            if trace.count('PAL captured backlink OK')!=3:
                raise SystemExit('Missing captured receiver tests')
            if trace.count('PAL paired owner OK')!=3:
                raise SystemExit('Missing paired owner tests')
            for label in ('component fragments','filtered traversal','getter and object suffixes',
                          'message receiver and 5 dispatches','nested arrays','list predicates','serialization registry',
                          'pool acquisitions and three dispatches','predicate wrappers','embedded stream',
                          'listener and vectors','family60','free dispatch','indexed vector',
                          'global accessors','storage receivers','obj35','tree35','record access',
                          'callback pairs','output and release','pending guards',
                          'expression dispatch','exception guards','empty handle guards',
                          'exception resume','link8 allocations','registry guards','captured child scripts'):
                if trace.count('PAL '+label+' OK')!=3:
                    raise SystemExit('Incomplete caller suite: '+label)
            runs=re.findall(r'^PAL root ([0-9a-f]+) frame [0-9a-f]+ action ([0-9a-f]+) at 32cd58 link 32caf8 scripts 1 steps [0-9]+$',trace,re.M)
            expected_runs={(handle,i) for handle,start,end in [(0x1a7e490,1,18),(0x1a7e780,0,16)]
                      for i in range(start,end)}
            if (trace.count('PAL root scripts OK')!=1 or len(runs)!=len(expected_runs)
                    or {(int(h,16),int(i,16)) for h,i in runs}!=expected_runs):
                raise SystemExit('Missing or duplicated root script execution')
            evidence['root_actions_checked']=len(runs)
            if trace.count('PAL child action frame 39 program 16 OK')!=1:
                raise SystemExit('Missing or duplicated captured child action')
            evidence['child_action_frame_39']=True
            linked={0x42c8a0:{0x430d28,0x42c9c8},
                    0x1a157c:{0x1d2a28},0x1a1e84:{0x1d7290},0x1a1edc:{0x1d18f8},
                    0x27519c:{0x278de0,0x284a30},0x275234:{0x259280,0x284560},
                    0x27527c:{0x52fd48},0x1067e8:{0x2592b0}}
            for a,b,targets in [(0x1076b4,0x106afc,{0x33ffd0,0x285520}),
                                (0x1076f8,0x106b24,{0x278e20,0x284e18}),
                                (0x107758,0x106b84,{0x1d6b70}),
                                (0x258f84,0x258f60,{0x258a00,0x271ba8})]:
                linked[a]=linked[b]=targets
            groups=[
                ((0x337a70,),{0x3350c8,0x3376f0,0x33c8b8}),
                ((0x338150,),{0x3351d8,0x330c98,0x3381d0}),
                ((0x38f29c,0x38f364),{0x3548f8}),
                ((0x3f6ca0,0x3f6cdc,0x3f6db4,0x3f7164,0x3f7194,0x3f7218,0x3f7244,
                  0x3f7354,0x3f73d8,0x3f7e78),{0x436e98}),
                ((0x3f6cfc,0x3f7264),{0x451d18}),
                ((0x3f6dd0,0x3f71b0,0x3f7370,0x3f73f4,0x3f7e94),{0x440810}),
                ((0x3f73ac,),{0x56d5b8}),
                ((0x53e634,0x53e658),{0x53e818}),
                ((0x5776b8,0x577670,0x2ce5d8),{0x487ac0}),
                ((0x2cc9a8,0x4887b4),{0x488380}),
                ((0x39e350,0x39e418,0x39e598),{0x348080,0x3950f0}),
                ((0x39faf0,),{0x377190,0x3950f8}),
                ((0x50ffe8,),{0x510308,0x510a20}),
                ((0x54f8ac,),{0x54abb8,0x54ad28}),
                ((0x1987f4,),{0x19c1e0,0x19dca8}),
                ((0x19c5c8,),{0x19db58,0x19dbe0}),
                ((0x19c61c,),{0x2cfc80}),
                ((0x31d334,),{0x311570,0x311150}),
                ((0x31d428,),{0x3115f8,0x3111e0}),
                ((0x310f50,0x24f184),{0x310e30}),
                ((0x26b204,),{0x1acde0}),
                ((0x10e0e8,0x10e248,0x111634),{0x303690}),
                ((0x108970,),{0x3042a0}),
                ((0x2cfd3c,),{0x27afd0,0x27b250,0x27ad88}),
                ((0x2cb6a4,),{0x530c28}),
                ((0x27c15c,),{0x27c1d0,0x27d368,0x27e4d0}),
                ((0x27c178,),{0x532a50,0x532ba8,0x532cf8}),
                ((0x27e434,),{0x27d358,0x27e4c0}),
                ((0x27a1e4,),{0x1d73d8}),((0x255538,),{0x238bf8}),
                ((0x35b5ec,),{0x44f820}),((0x35b624,),{0x369bb8}),
                ((0x54f8fc,),{0x3bb848}),
                ((0x2c78a0,),{0x205770,0x2a10e0}),
                ((0x2f3c38,),{0x2f5100}),((0x2f3c60,),{0x2f5a40}),
                ((0x2bfb64,),{0x2c1118}),((0x48ed34,),{0x48ec38}),
                ((0x338924,),{0x1ec068}),((0x33895c,),{0x1ce390,0x276118,0x277e90,0x27bc20}),
                ((0x47e180,),{0x47e0e0}),
                ((0x431a50,0x431f20),{0x44aa20}),((0x431f44,),{0x451fc0}),
                ((0x2e4f04,),{0x266120}),((0x2e4f8c,),{0x266090}),
                ((0x25d124,),{0x276b58}),((0x25d150,),{0x276c00}),
                ((0x1b9f74,0x1c10a0),{0x1c6208}),
                ((0x1c105c,),{0x1c61e8}),((0x1c107c,),{0x1c61f8}),
                ((0x1a4bc8,),{0x2586f0,0x284d10}),
                ((0x1a52b8,),{0x1009d8}),((0x1a52d0,),{0x33ffd0}),
                ((0x1d1644,),{0x1e60a0}),((0x1d1674,),{0x1e60c0}),
                ((0x1a51d0,0x1d0f0c,0x1abd38),{0x1acc70}),
                ((0x1accac,),{0x279388}),((0x1accd0,),{0x1adbd8}),
                ((0x1ae17c,),{0x1ac2d8}),((0x1abca8,),{0x1abe08}),
                ((0x1e566c,),{0x1acde0}),  # Second item present only in skin-ram.
                ((0x1ce068,),{0x1cd300,0x28f8c8}),
                ((0x1e55d4,),{0x278ab0}),((0x1e55f0,),{0x2711a0}),
                ((0x2cfe58,),{0x27b310,0x27b1a0,0x27aed8,0x27ac90,0x2cfaa8,0x2d59f8}),
                ((0x2cfe98,),{0x27b300,0x27b190,0x27aec8,0x27ac80}),
                ((0x2cfea8,),{0x27b320,0x27b1b0,0x27aee8,0x27aca0}),
                ((0x22a9c4,),{0x2a9be0}),((0x22a9e0,),{0x237960}),
                ((0x22aa40,),{0x237778}),((0x22aa60,),{0x237980}),
                ((0x2f8b24,0x2f8c6c,0x2f8cec,0x2f8d6c,0x2f8ea0),{0x53bd60})]
            for sites,targets in groups:
                for site in sites:
                    if site in linked or site in expected:
                        raise SystemExit(f'Duplicate caller site {site:x}')
                    linked[site]=targets
            for pc,targets in linked.items():
                if pc in remaining and {int(x,16) for x in caller_edges.get(f'{pc:x}',[])}!=targets:
                    raise SystemExit(f'Check linked object dispatches at {pc:x}')
            verified=set(expected)|{0x258ee8,0x258f00}|set(linked)
            caller_edges={pc:v for pc,v in caller_edges.items() if int(pc,16) in verified}
            remaining-=verified
        graph={int(r['pc'],16) for r in rows('pal-cfg')}
        constructors={int(r['pc'],16) for r in rows('pal-constructor-targets')}
        if not graph <= remaining:
            raise SystemExit('Graph targets overlap prior evidence')
        # Only the separate native caller run can confirm constructor edges.
        remaining-=graph
        heap_sites=set()
        if args.heap_logs:
            installed=set()
            for value in args.heap_logs:
                path=Path(value)
                for log in (path.glob('[0-9].log') if path.is_dir() else [path]):
                    heap_trace=log.read_text(encoding='utf-8',errors='replace')
                    if 'CORE capture limit 420' not in heap_trace or re.search(r'^(?:fault |Local step |untranslated PC )',heap_trace,re.M):
                        raise SystemExit(f'Invalid heap evidence {log}')
                    for ctor,table in re.findall(r'^PAL heap ([0-9a-f]+) PC [0-9a-f]+ table ([0-9a-f]+) OK$',heap_trace,re.M):
                        installed.add((ctor,table))
            heap_sites={int(r['pc'],16) for r in rows('pal-heap-targets')
                        if (r['ctor'],r['table']) in installed} & remaining
            evidence['heap_logs']=args.heap_logs
            if args.check:
                remaining-=heap_sites
        chains=rows('pal-chains')
        counts=Counter(r['kind'] for r in chains)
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
                     f"{counts['paired']} paired calls, {counts['receiver']} receiver calls")
            if summary not in evidence['indirect_test'] or factory_returns!=3:
                raise SystemExit('Missing native checks for current call chains')
            bounded=f"{counts['switch']} bounded entries, {counts['embedded']} embedded calls"
            if bounded not in evidence['indirect_test'] or not counts['switch']:
                raise SystemExit('Missing native checks for bounded tables')
            if f"{counts['array']} array sites across snapshots" not in evidence['indirect_test']:
                raise SystemExit('Missing native array chain checks')
            tests['indirect']=0
            remaining.difference_update(int(r['pc'],16) for r in chains
                                        if r['kind']!='stream' or stream_hits)
        # Compare known dispatches against the secondary leaf inventory.
        # Never subtract a site for matching a table shape alone.
        leaves={(r['expression'],r['initial_target']) for r in rows('pal-indirect-leaves')}
        leaf_hits={}
        for pc,targets in caller_edges.items():
            site=pending[int(pc,16)]
            extra=set(targets)-set(site['table_candidates'].split())
            matched=sorted(t for t in extra if (site['expression'],t) in leaves)
            if matched:leaf_hits[pc]=matched
        # Negative observations are scoped to the fixtures. Keep these
        # sites pending even when every tested path bypassed the call.
        guarded={}
        if args.check:
            reasons={
                0x2cbf60:'null callback in both direct callers',
                0x489138:'seven empty callback slots in captured manager',
                0x337b10:'new node differs from stack sentinel',
                0x32cac4:'empty after constructor including 33 isolated original root actions',
                0x33c390:'empty after child construction, no actions in captured button states',
                0x50d368:'28 exception intervals with null selector',
                0x5117d8:'null allocation handler at 5a81b8',
                0x53ef68:'null allocation handler at 57c60c',
            }
            for pc in sorted(remaining & reasons.keys()):
                if re.search(rf'^PAL edge {pc:08x} ',trace,re.M):
                    raise SystemExit(f'New caller edge for guarded site {pc:x}, review target')
                guarded[f'{pc:x}']=reasons[pc]
        batch = dict(baseline=len(pending),historical=len(history),snapshot_sites=len(snapshots),
                     pending_guard_observations=guarded,
                     pending_guard_counts=guard_report(remaining,trace,args.edges) if args.check else {},
                     isolated_leaf_matches=leaf_hits,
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
        review_candidates_only=review(),service_log=checks,differential=differential,mcserv_static=mcserv,
        pending_categories={f'{p:x}':('5_exceptional' if p in (0x50d368,0x5117d8,0x53ef68)
                                      else '6_unknown') for p in sorted(remaining)} if batch else None,
        binaries={p.name:p.stat().st_mtime_ns if p.exists() else None for p in (exe,build/'card_test.exe',root/'Tourist Trophy.exe')},
        limitations=['124 retail without debugger transport; aligned packet send unsupported',
                     'TLBWR requires an external CP0.Random sample',
                     'BREAK delivery tested separately from other exception types'],
        candidate='Unverified. Static entry coverage does not establish semantic equivalence or gameplay.',
        evidence=evidence)
    (build/'pal-audit.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k not in ('evidence','binaries')}))
    if args.check and (any(tests.values()) or not checks or checks['differences']
                       or 'PAL GetThreadId priority/sleep/wake OK' not in log.read_text(encoding='utf-8')
                       or '_InitTLB slots 1..47 OK' not in log.read_text(encoding='utf-8')):
        raise SystemExit('Incomplete or failed checks, inspect build/audit-*.log')

if __name__=='__main__':
    main()

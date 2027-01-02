"""Static MCSERV endpoint matrix. Does not establish use by CORE or equivalence."""
import csv
import re
import struct
import sqlite3
from collections import defaultdict
from pathlib import Path

root = Path(__file__).resolve().parents[1]
build = root / 'build'


def original():
    # Reuse the local Ghidra analysis. Verify every handler JAL against the IRX.
    text = (build / 'mcserv-analysis.txt').read_text(encoding='utf-8')
    body = text.split('// 00000324', 1)[1].split('// 000006a4', 1)[0]
    # The outer branch has already excluded every value below 15.
    if body.count('if (param_1 < 0xf)') != 1 or body.count('if (param_1 < 0x10)') != 1:
        raise ValueError('Review selector 15 lower and upper bounds')
    body = body.replace('if (param_1 < 0x10)', 'if (param_1 == 15)')
    operations = {}
    for selector, target in re.findall(
            r'if \(param_1 == (0x[0-9a-f]+|\d+)\)\s*\{\s*'
            r'DAT_00001380 = FUN_([0-9a-f]+)\(&DAT_00003390\);', body):
        operations[int(selector, 0)] = int(target, 16)
    irx = (build / 'MCSERV.IRX').read_bytes()
    offset, address = struct.unpack_from('<II', irx, 0x58)
    if irx[:6] != b'\x7fELF\x01\x01' or address != 0:
        raise ValueError('Unexpected IRX layout')
    calls = {}
    for pc in range(0x324, 0x6a4, 4):
        word, = struct.unpack_from('<I', irx, offset + pc)
        target = (word & 0x3ffffff) << 2
        if word >> 26 == 3 and 0x6a4 <= target < 0x1074:
            calls[target] = pc
    if len(operations) != 20 or set(operations.values()) != set(calls):
        raise ValueError('Review MCSERV dispatcher and local analysis')
    return operations, calls


def bridge():
    text = (root / 'tests/flow.hpp').read_text(encoding='utf-8')
    start = text.index('serverToken+13*128 && s.read(src+32,4)==1)')
    stop = text.index('cardInitialized=true;', start)
    lines = {}
    for match in re.finditer(r'\b(?:op|s\.read\(src\+32,4\))\s*==\s*(0x[\da-f]+|\d+)\b',
                             text[start:stop]):
        op = int(match[1], 0)
        lines.setdefault(op, text.count('\n', 0, start + match.start()) + 1)
    return lines


def clients():
    # PAL client range. Only attribute nearby function starts, never a
    # distant overlapping Ghidra body. JAL sites are not execution evidence.
    code = memoryview((build/'core-local.bin').read_bytes())[308:308+0x47bf6c].cast('I')
    db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
    callers = defaultdict(list)
    for i,w in enumerate(code):
        if w>>26 == 3:
            callers[(w&0x3ffffff)*4].append(0x100000+4*i)
    found = defaultdict(list)
    for site in callers[0x501c70]:
        if not 0x4df300<=site<0x4e1400:
            continue
        n=(site-0x100000)//4
        # addiu a1,zero,selector; reject a subsequent write or branch.
        candidates=[j for j in range(n-6,n) if code[j]>>16==0x2405]
        if not candidates: raise ValueError(f'Check selector at {site:x}')
        j=candidates[-1]
        for k in range(j+1,n+2):
            if k==n: continue
            w=code[k]
            op=w>>26
            if op==0 and w&63 in (0,33,37,45) and (w>>11&31)!=5: continue
            if op in (9,13,15,25,35,39,55) and (w>>16&31)!=5: continue
            if op in (40,41,43,63): continue
            raise ValueError(f'Check a1 near {site:x} at {k*4+0x100000:x}')
        matches=db.execute("select addr from functions where image='core' and addr between ? and ? and last>=?",
                           (site-0x300,site,site)).fetchall()
        entry=matches[0][0] if len(matches)==1 else None
        found[code[j]&65535].append((site,entry,callers.get(entry,[])))
    db.close()
    return found

if __name__ == '__main__':
    ops, calls = original()
    branches = bridge()
    client=clients()
    with (build/'pal-mcserv-clients.tsv').open('w',encoding='utf-8',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('op','rpc_jal','candidate_entry','direct_callers','irx_selector','bridge_comparison'))
        for op,sites in sorted(client.items()):
            for pc,entry,refs in sites:
                out.writerow((op,hex(pc),hex(entry) if entry else '',
                              ' '.join(map(hex,refs)),int(op in ops),int(op in branches)))
    print('Client JAL sites',sum(map(len,client.values())), 'selectors outside IRX',sorted(client.keys()-ops.keys()))
    if branches.keys() - ops.keys():
        raise ValueError('Unexpected bridge selector, review extraction')
    with (build / 'pal-mcserv-matrix.tsv').open('w', encoding='utf-8', newline='') as f:
        out = csv.writer(f, delimiter='\t')
        out.writerow(('op', 'irx_jal_pc', 'irx_handler', 'flow_line', 'static_evidence'))
        for op, target in sorted(ops.items()):
            out.writerow((op, hex(calls[target]), hex(target), branches.get(op, ''),
                          'comparison' if op in branches else 'missing'))
    print(f'MCSERV selectors {len(ops)}, bridge comparisons {len(branches)}, '
          f'missing {sorted(ops.keys() - branches.keys())}')

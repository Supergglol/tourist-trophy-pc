"""Verify previously uncovered PAL call prefixes with conditional object graphs.

The observed edge constrains the dispatch, not the argument values. Stop
after the delay slot and never invoke the method on a synthetic object.
"""
import csv
import hashlib
import sqlite3
import struct
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path

from DiffPal import (ARENA, BASE, END, FMT, LOCAL, Skip, build, initial,
                     reference, root, snapshot_data)


def rows(path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        yield from csv.DictReader(stream, delimiter='\t')


def inventory(funcs):
    tested = set()
    for suffix in ('', '-calls', '-calls-2'):
        report = list(rows(build / f'pal-diff{suffix}-coverage.tsv'))
        if len(report) != len(funcs) or {int(r['pc'], 16) for r in report} != funcs.keys():
            raise ValueError(f'Coverage inventory mismatch {suffix}')
        for r in report:
            if int(r['failed_vectors']):
                raise ValueError(f"Existing mismatch {r['pc']}")
            if int(r['passing_vectors']):
                tested.add(int(r['pc'], 16))
    edges = defaultdict(set)
    for path in sorted(build.rglob('*.edges.tsv')):
        for r in rows(path):
            if r['kind'] == 'jalr':
                edges[int(r['source'], 16)].add(int(r['target'], 16))
    return tested, edges


def candidates(raw, code, captured, targets):
    # Require an indexed SW at the given member offset and the same
    # adjustment and method in the original image and the RAM snapshot.
    tables = set()
    for row in rows(build / 'pal-indirect-tables.tsv'):
        field = int(row['expression'][7:].split('/')[0], 16)
        store = code[(int(row['store_pc'], 16)-BASE)//4]
        if store >> 26 == 43 and store & 65535 == field and 0 <= field < 384 and not field % 4:
            tables.add((int(row['possible_table'], 16), field))
    result = defaultdict(list)
    bases = {table for table, _ in tables}
    # Short three-slot tables not included in the larger table inventory.
    # Check the LUI, ADDIU and SW in each actual PAL constructor.
    for hi, lo, sw, base, field in (
        (0x377f78, 0x377f80, 0x377f84, 29, 0),
        (0x464d0c, 0x464d18, 0x464d20, 16, 0x38),
        (0x468d7c, 0x468d84, 0x468d8c, 16, 0x38),
        (0x4686ec, 0x4686f8, 0x468700, 16, 0x38),
    ):
        a, b, c = (code[(p-BASE)//4] for p in (hi, lo, sw))
        reg = (a >> 16) & 31
        if (a >> 21 != 15 << 5 or b >> 16 != (9 << 10 | reg << 5 | reg)
                or c != (43 << 26 | base << 21 | reg << 16 | field)):
            raise ValueError(f'Unexpected PAL store at {sw:x}')
        table = ((a & 65535) << 16) + ((b & 65535) ^ 32768) - 32768
        tables.add((table, field))
        bases.add(table)
    for table, field in sorted(tables):
        if table % 4 or not 0x57c600 <= table < 0x61f37c:
            continue
        for slot in range(table, min(table+0x800, 0x61f37c-7), 8):
            pos = slot-0x57c600
            pair = struct.unpack_from('<II', captured, pos)
            if slot != table and slot in bases:
                break
            if (pair != struct.unpack_from('<II', raw, 4703980+pos) or pair[0]
                    or not BASE <= pair[1] < END or pair[1] % 4):
                break
            if pair[1] in targets:
                result[pair[1]].append((table, field, slot))
    return result


def probe(entry, site, target, tables, code, funcs, memory):
    words = code[(entry-BASE)//4:(site-BASE)//4]
    offsets = {0} | {w & 65535 for w in words if w >> 26 in (9, 25)}
    # Methods with a hidden return buffer pass 'this' in a1.
    delay = code[(site-BASE)//4+1]
    receiver = (delay >> 11) & 31
    if delay & 0xfc00003f not in (0x21, 0x2d) or receiver not in (4, 5):
        return
    vm_stack = any(w >> 26 == 35 and w & 65535 == 0x2c for w in words)
    modes = ('nested', 'direct', 'stack') if vm_stack else ('nested', 'direct')
    for table, field, slot in tables:
        if slot-table not in offsets:
            continue
        for reg in range(4, 12):
            for mode in modes:
                if mode == 'stack' and reg != 5:
                    continue
                obj = LOCAL+512
                state = list(FMT.unpack(initial(entry, 12)))
                state[2+reg] = obj if mode == 'direct' else LOCAL+64
                buf = bytearray(1024)
                if mode == 'stack':
                    # The script context owns a stack at +2c. +8 points to
                    # the slots and +14 holds the number of active values.
                    struct.pack_into('<I', buf, 64+0x2c, LOCAL+192)
                    struct.pack_into('<I', buf, 192+8, LOCAL+320)
                    struct.pack_into('<I', buf, 192+0x14, 2)
                    struct.pack_into('<II', buf, 320, obj, obj)
                elif mode == 'nested':
                    for off in range(64, 448, 4):
                        struct.pack_into('<I', buf, off, obj)
                if entry in (0x551368, 0x5516a8):
                    # Negative signed slot selects the non-virtual adjustment.
                    state[6] = LOCAL+928
                    struct.pack_into('<hh', buf, 928+0x18, 0, -1)
                struct.pack_into('<I', buf, obj-LOCAL+field, table)
                state[-1] = bytes(buf)
                data = FMT.pack(*state)
                trail = []
                try:
                    expected, ops = reference(code, data, funcs, 1, memory, trail)
                except Skip:
                    continue
                res = FMT.unpack(expected)
                if (res[0], res[33]-8, res[2+receiver]) != (target, site, obj) or '00.0c' in ops:
                    continue
                if [pc for pc, _, _ in trail[-2:]] != [site, site+4]:
                    continue
                reads = [(w >> 26, addr) for _, w, addr in trail[:-2]]
                outer = [addr-LOCAL-64 for op, addr in reads
                         if op == 35 and LOCAL+64 <= addr < LOCAL+448]
                if mode != 'direct' and not outer:
                    continue
                chain = [(35, obj+field), (33, slot), (35, slot+4)]
                if mode == 'stack':
                    chain[:0] = [(35, LOCAL+64+0x2c), (35, LOCAL+192+8)]
                it = iter(reads)
                if all(load in it for load in chain):
                    return (data[:4]+expected[4:8]+data[8:], expected,
                            (entry, site, target, reg, mode, receiver, outer, field, table, slot))


def other_prefixes(missing, edges, code, paths, memory, raw):
    # The descriptor's -1 index selects a direct member pointer. Use
    # the complete PAL descriptor in place, never patch the destination.
    entry, site = 0x5515b8, 0x551624
    for ptr in (0x5fede8, 0x5fee00, 0x5fee18, 0x5fee30):
        pos = ptr-0x57c600
        pair = struct.unpack_from('<II', memory, pos)
        if pair != struct.unpack_from('<II', raw, 4703980+pos) or pair[0] != 0xffff0000:
            raise ValueError('Changed PAL member descriptor')
        target = pair[1]
        if entry not in missing or target not in edges[site]:
            continue
        state = list(FMT.unpack(initial(entry, 12)))
        state[6:9] = [ptr-16, LOCAL+192, LOCAL+256]
        buf = bytearray(1024)
        struct.pack_into('<I', buf, 256, LOCAL+320)
        state[-1] = bytes(buf)
        data, trail = FMT.pack(*state), []
        expected, _ = reference(code, data, paths, 1, memory, trail)
        res = FMT.unpack(expected)
        if ((res[0], res[33]-8, res[6]) != (target, site, LOCAL+320)
                or (35, ptr+4) not in [(w >> 26, addr) for _, w, addr in trail]
                or trail[-1][0] != site+4):
            raise ValueError('Member dispatch mismatch')
        yield (data[:4]+expected[4:8]+data[8:], expected,
               (entry, site, target, 4, 'member', 4, [], 16, ptr-16, ptr))
    # An empty collection points back to its sentinel. Verify the
    # diagnostic branch up to the direct call, without running it.
    entry, site, target = 0x355578, 0x3556f8, 0x5470d0
    if entry in missing:
        state = list(FMT.unpack(initial(entry, 12)))
        state[6:10] = [LOCAL-0x400, LOCAL+192, LOCAL+512, LOCAL+576]
        buf = bytearray(1024)
        for off, value in ((0x64, LOCAL+256), (264, LOCAL+256), (192, LOCAL+384)):
            struct.pack_into('<I', buf, off, value)
        state[-1] = bytes(buf)
        data, trail = FMT.pack(*state), []
        expected, _ = reference(code, data, {target:target} | paths, 1, memory, trail)
        res = FMT.unpack(expected)
        if (res[0], res[33]-8, res[8], trail[-1][0]) != (target, site, 0xfb, site+4):
            raise ValueError('Empty collection mismatch')
        yield (data[:4]+expected[4:8]+data[8:], expected,
               (entry, site, target, 4, 'empty', '', [], 0x464, 0, 0))


def main():
    raw = (build/'core-local.bin').read_bytes()
    code = memoryview(raw)[308:308+END-BASE].cast('I')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True) as db:
        if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (hashlib.sha256(raw).hexdigest(),):
            raise ValueError('CORE digest mismatch')
        funcs = {p: end for p, end in db.execute("SELECT addr,last FROM functions WHERE image='core'")
                 if BASE <= p < END and not p % 4}
    tested, edges = inventory(funcs)
    missing = funcs.keys()-tested
    reached = missing.intersection(set().union(*edges.values()))
    snapshot = build/'skin-ram.bin'
    memory = snapshot_data(snapshot)+bytes(LOCAL-ARENA+0x4000)
    pending = [(entry, site, target) for entry in sorted(missing)
               for site in range(entry, min(entry+1024, funcs[entry]+1), 4)
               if site in edges and code[(site-BASE)//4] & 0xfc1fffff == 0xf809
               for target in sorted(edges[site]) if BASE <= target < END and target % 4 == 0]
    # Some observed methods are stubs between indexed functions. They
    # are stop addresses only, never counted or interpreted as new bodies.
    stops = {t for _, _, t in pending}
    paths = {t: t for t in stops} | funcs
    tables = candidates(raw, code, memory, stops)
    jobs = list(other_prefixes(missing, edges, code, paths, memory, raw))
    for entry, site, target in pending:
        job = probe(entry, site, target, tables[target], code, paths, memory)
        if job:
            jobs.append(job)
    if not jobs:
        raise ValueError('No eligible observed calls')
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp, out, linked = [Path(temp)/p for p in ('in', 'out', 'linked')]
        inp.write_bytes(b''.join(data for data, _, _ in jobs))
        subprocess.run([build/'pal_diff.exe', inp, out, linked, build/'core-local.bin', snapshot],
                       check=True, timeout=60)
        result = out.read_bytes()
        if len(result) != FMT.size*len(jobs):
            raise ValueError('Result size mismatch')
        for index, (_, expected, meta) in enumerate(jobs):
            if result[index*FMT.size:(index+1)*FMT.size] != expected:
                raise ValueError(f'Native prefix mismatch {meta[0]:x} -> {meta[2]:x}')
    verified = {meta[0] for _, _, meta in jobs}
    with (build/'pal-nested-calls.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t')
        writer.writerow(['entry','site','target','argument_register','mode','receiver_register','outer_reads','field','table','slot'])
        for _, _, (entry, site, target, reg, mode, receiver, outer, field, table, slot) in jobs:
            writer.writerow([f'{entry:x}',f'{site:x}',f'{target:x}',reg,mode,receiver,','.join(map(str,outer)),
                             f'{field:x}',f'{table:x}',f'{slot:x}'])
    with (build/'pal-prefix-gaps.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t')
        writer.writerow(['entry','observed_jalr_target'])
        for pc in sorted(missing-verified):
            writer.writerow([f'{pc:x}', int(pc in reached)])
    print(f'Historical vectors {len(tested)}/{len(funcs)}, missing {len(missing)}, JALR targets {len(reached)}')
    print(f'Conditional prefixes {len(jobs)} in {len(verified)} entries, including {len(reached & verified)} JALR targets')
    print(f'Without a passing vector {len(missing-verified)}. No full-path or gameplay claim.')


if __name__ == '__main__':
    main()

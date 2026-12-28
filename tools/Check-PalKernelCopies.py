"""Verify three PAL relocation sites, source images and generated dispatch.

Run after InventoryPal.py. A matching copy is not a translated function.
The last pointer in the 0x80075000 image points *past* the copied bytes.
"""
import csv
import hashlib
import re
import sqlite3
import struct
from InventoryPal import build, root


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def check():
    core = (build/'core-local.bin').read_bytes()
    sces = (build/'SCES_533.72').read_bytes()
    db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
    digest, = db.execute("SELECT digest FROM image WHERE id='core'").fetchone()
    require(hashlib.sha256(core).hexdigest() == digest, 'CORE digest mismatch')
    require(struct.unpack_from('<3I', sces, 0x54) == (1, 4096, 0x1000000), 'SCES ELF layout')
    functions = dict(db.execute("SELECT addr,last FROM functions WHERE image='core' AND addr>=0x57c600"))
    db.close()
    with (build/'catalog-relocations.tsv').open(encoding='ascii') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    manifest = {(int(r['source'], 16), int(r['runtime'], 16), int(r['copy_call'], 16))
                for r in rows}
    require(len(manifest) == len(rows) == len(functions) == 9, 'Unexpected relocation count')
    emitted = (build/'blocks.inc').read_bytes()
    dispatch = {int(case, 0) for case, routine in re.findall(
        rb'case\s+(0x[\da-fA-F]+|\d+):run_([\da-fA-F]+)\(s\);', emitted)
        if int(case, 0) == int(routine, 16)}
    labels = {int(pc) for pc in re.findall(rb'^L(\d+):', emitted, re.M)}
    # copy JAL, wrapper, SCES source, base, size, dispatch table offset, rows
    layouts = [
        (0x507440, 0x507338, 0x1036e68, 0x80074000, 0x7a8, 0x780, 5),
        (0x509c28, 0x509b80, 0x1037e00, 0x80075000, 0x330, 0x300, 6),
        (0x507808, 0x507758, 0x1037630, 0x80076000, 0x740, 0x710, 6),
    ]
    verified, report = set(), []
    previous_end = 0
    for call, wrapper, elf, base, size, table, count in layouts:
        seq = struct.unpack_from('<6I', core, call-16-0x100000+308)
        require(seq[:2] == (0x3c05005a, 0x3c048007) and seq[4] == 0x0c000000 | (wrapper >> 2),
                f'Copy call changed at {call:x}')
        args = {w>>16: w&0xffff for w in (seq[2], seq[3], seq[5])}
        require(set(args) == {0x24a5, 0x3484, 0x2406}, f'Copy arguments at {call:x}')
        source = 0x5a0000 + args[0x24a5] - ((args[0x24a5] & 0x8000) << 1)
        require(base == 0x80070000 | args[0x3484] and size == args[0x2406] and
                previous_end <= base and table + 8*count == size, f'Copy bounds at {call:x}')
        previous_end = base + size
        require(0x57c600 <= source <= 0x57c600+0xa2d7c-size, 'CORE data bounds')
        off = 4703980 + source - 0x57c600
        image = core[off:off+size]
        require(len(image) == size and image == sces[elf-0xfff000:elf-0xfff000+size],
                f'SCES and CORE differ for {base:x}')
        pointers = {}
        for key, target in struct.iter_unpack('<iI', image[table:]):
            boundary = key == 3 and target == base+size == 0x80075330
            require(boundary or (base <= target < base+table and target%4 == 0),
                    f'Table target {target:x} outside code')
            pointers.setdefault(target, []).append(str(key))
        targets = {base, *pointers}
        for pc, last in functions.items():
            if source <= pc < source+size:
                require(pc <= last < source+table and pc%4 == 0, f'Function {pc:x} overlaps table')
                target = base+pc-source
                verified.add((pc, target, call))
                targets.add(target)
        for target in sorted(targets):
            within = target < base+size
            pc = source+target-base
            report.append((f'{call:06x}', f'{base:08x}', f'{target:08x}', f'{pc:06x}' if within else '-',
                           ','.join(pointers.get(target, [])), int(within), int(within and pc in functions),
                           int(target in labels), int(target in dispatch)))
    require(verified == manifest, 'Refresh InventoryPal.py and inspect relocation differences')
    with (build/'pal-kernel-copies.tsv').open('w', encoding='ascii', newline='') as f:
        out = csv.writer(f, delimiter='\t')
        out.writerow(('call', 'base', 'target', 'source', 'ids', 'inside', 'function', 'label', 'dispatch'))
        out.writerows(report)
    require(all(row[7] and row[8] for row in report if row[5]),
            'Missing translated PAL kernel target, see pal-kernel-copies.tsv')
    require(not any(row[8] for row in report if not row[5]),
            'Dispatch past the copied PAL kernel image')
    print('SCES/CORE copies 3/3, mapped functions 9/9, blocks.inc dispatch for functions',
          sum(row[-1] for row in report if row[6]), '/ 9, table boundary 80075330 excluded')


if __name__ == '__main__':
    check()

"""Verify PAL callback sources in the original CORE and the RAM fixtures.

The scope is direct control transfers, literal pointers, bounded LUI pairs
and known exception records. Computed targets and mutable aliases remain open.
No new target is credited by this check.
"""
import struct
from InventoryPal import build


def require(condition, detail):
    if not condition:
        raise SystemExit(f'PAL guard sources changed: {detail}')


def occurrences(blob, pattern):
    pos = blob.find(pattern)
    while pos >= 0:
        if not pos % 4:
            yield pos
        pos = blob.find(pattern, pos + 1)


def word(blob, offset):
    return struct.unpack_from('<I', blob, offset)[0]


def check_pairs(text, targets):
    # A proximity scan, not data flow. Report even a possible match if
    # the base register was reused between LUI and a low-half instruction.
    seen = set()
    high = {h for t in targets for h in (t >> 16, (t+0x8000) >> 16)}
    for i, (x,) in enumerate(struct.iter_unpack('<I', text)):
        if x >> 26 != 15 or x & 65535 not in high:
            continue
        for j in range(4*i+4, min(len(text), 4*i+68), 4):
            y = word(text, j)
            op = y >> 26
            if op not in (8,9,13,24,25,32,33,35,37,39,40,41,43,55,63):
                continue
            if (y >> 21 & 31) != (x >> 16 & 31):
                continue
            lo = y & 65535
            addr = ((x & 65535)<<16) + (lo if op == 13 else (lo^32768)-32768)
            if addr in targets:
                seen.add((0x100000+4*i, 0x100000+j, addr))
    require(seen == {(0x511740,0x511744,0x5a81b8),
                     (0x51178c,0x511798,0x5a81b8),
                     (0x53ef20,0x53ef40,0x57c60c)}, f'local address pairs {seen}')


def check():
    core = (build/'core-local.bin').read_bytes()
    start, size = struct.unpack_from('<II', core, 4703980-8)
    require((start, size) == (0x57c600, 0xa2d7c), 'data segment')
    data = core[4703980:4703980+size]
    text = core[308:308+0x47bf6c]
    require(len(data) == size, 'short CORE')
    callers = {
        0x2cbef8: [0x2cb878, 0x2cc694],
        0x4890b0: [0x2ce2b8],
        0x50d290: [0x50d67c, 0x50d6a0],
        0x511740: [],
    }
    for target, expected in callers.items():
        found = []
        for opcode in (2, 3):
            jump = struct.pack('<I', opcode << 26 | target >> 2)
            found.extend(0x100000+i for i in occurrences(text, jump))
        require(sorted(found) == expected, f'{target:x} direct references {found}')
        for pc in range(target-0x20000, target+0x20000, 4):
            x = word(text, pc-0x100000)
            op = x >> 26
            if (op in (4,5,6,7,20,21,22,23)
                    or (op == 1 and x >> 16 & 31 in (0,1,2,3,16,17,18,19))
                    or (op in (16,17,18) and x >> 21 & 31 == 8)):
                offset = ((x & 65535)^32768)-32768
                require(pc+4+4*offset != target, f'branch {pc:x} to {target:x}')

    slots = [0x59b150+0x54+12*i for i in range(7)]
    globals_ = [0x5a81b8, 0x57c60c]
    for address in slots + globals_:
        require(not word(data, address-start), f'nonzero CORE slot {address:x}')
    literals = [0x511740, 0x2cbef8, 0x4890b0, *slots, *globals_]
    check_pairs(text, set(literals))
    for address in literals:
        require(struct.pack('<I', address) not in core, f'CORE literal {address:x}')

    # Identify the legacy "eh" common information entries by their
    # length, CIE id, version and augmentation; follow each table pointer.
    cie = struct.pack('<III', 20, 0, 0x00686501)
    refs = {start+i+12: word(data, i+12) for i in occurrences(data, cie)}
    header = struct.pack('<II', 0xfffffffe, 0x10004)
    tables = {start+i for i in occurrences(data, header)}
    require(len(refs) == 5 and set(refs.values()) == tables, 'CIE/table inventory')
    ranges = []
    intervals = 0
    for ref, table in refs.items():
        cursor = table-start+8
        while cursor+4 <= size and word(data, cursor) != 0xffffffff:
            require(cursor+16 <= size, 'truncated exception interval')
            lo, hi, landing, selector = struct.unpack_from('<4I', data, cursor)
            require(0x100000 <= lo < hi <= 0x57bf6c and
                    0x100000 <= landing < 0x57bf6c and not selector,
                    f'interval or selector at {start+cursor:x}')
            intervals += 1
            cursor += 16
        require(cursor+4 <= size, 'missing exception terminator')
        ranges.extend([(ref, ref+4), (table, start+cursor+4)])
    require(intervals == 28, 'interval count')
    for name in ('skin-ram.bin', 'novice5-local.bin', 'novice6-local.bin'):
        with (build/name).open('rb') as f:
            f.seek(-0x2000000, 2)
            ram = f.read()
        for lo, hi in ranges:
            require(ram[lo:hi] == data[lo-start:hi-start], f'{name} exception data at {lo:x}')
        for address in slots + globals_:
            require(not word(ram, address), f'{name} slot {address:x}')
        for address in literals:
            require(struct.pack('<I', address) not in ram, f'{name} literal {address:x}')
    print(f'PAL guard sources: {len(tables)} CORE tables, {intervals} null selectors, '
          f'{len(slots)+len(globals_)} empty slots, 3 RAM checks, no target credited')


if __name__ == '__main__':
    check()

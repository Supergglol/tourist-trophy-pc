"""Static R5900 successor audit for the three PAL copies. Run after lift."""
import csv
import re
import struct
from InventoryPal import build


def audit():
    elf = (build / 'SCES_533.72').read_bytes()
    generated = (build / 'blocks.inc').read_text(encoding='ascii')
    dispatch = {int(pc, 16) for pc, fn in re.findall(
        r'case 0x(8007[0-9a-f]{4}):run_([0-9a-f]+)\(s\);', generated) if pc == fn}
    bodies = {int(pc): body for pc, body in re.findall(
        r'^L(\d+): \{\n(.*?)^\}', generated, re.M | re.S)}
    images = [(0x80074000, 0x1036e68, 0x67c),
              (0x80075000, 0x1037e00, 0x2d8),
              (0x80076000, 0x1037630, 0x6e8)]
    rows = []
    gaps = []
    adds = 0
    for base, source, size in images:
        delay = None
        for pc in range(base, base+size, 4):
            if 0x80076668 <= pc < 0x80076680 or pc == 0x800766bc:
                continue  # alignment and inline data
            w, = struct.unpack_from('<I', elf, source-0xfff000+pc-base)
            op = w >> 26
            owner = delay if delay is not None else pc
            if owner not in bodies:
                gaps.append(pc)
                continue
            body = bodies[owner]
            if w == 0x42000006 and ('s.palTlbOperation(6);' not in body or pc not in dispatch):
                raise SystemExit(f'Missing TLBWR at {pc:08x}')
            if op == 9:
                adds += 1
                rs, rt = (w >> 21) & 31, (w >> 16) & 31
                imm = (w & 65535) - ((w & 32768) << 1)
                expected = f's.lo[{rt}]=sx(uint32_t(s.lo[{rs}])+({imm}));'
                if expected not in body:
                    raise SystemExit(f'Check ADDIU operands or address remapping at {pc:08x}')
            if delay is not None:
                delay = None
                continue
            if op in (2, 3):
                dst = ((pc+4) & 0xf0000000) | ((w & 0x3ffffff) << 2)
                kind = 'jal' if op == 3 else 'j'
            elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23):
                dst = pc + 4 + 4 * ((w & 65535) - ((w & 32768) << 1))
                kind = 'branch'
            elif not op and w & 63 in (8, 9):
                dst = None
                kind = 'jalr' if w & 63 == 9 else 'jr'
            else:
                continue
            delay = pc
            if dst is None:
                reg = (w >> 21) & 31
                variable = 'target' if kind == 'jr' else 'dest'
                ok = (f'auto {variable}=uint32_t(s.lo[{reg}]);' in body and
                      f's.pc={variable};' in body)
            else:
                ok = dst in dispatch and (f's.pc={dst};' in body or f'goto L{dst};' in body)
            if kind in ('jal', 'jalr'):
                ok &= f'sx({pc+8}u)' in body and pc+8 in dispatch
            if kind == 'branch':
                ok &= pc+8 in dispatch
            rows.append((f'{pc:08x}', kind, '-' if dst is None else f'{dst:08x}', int(ok)))
    with (build / 'pal-kernel-flow.tsv').open('w', newline='', encoding='ascii') as out:
        writer = csv.writer(out, delimiter='\t')
        writer.writerow(('pc', 'kind', 'destination', 'emission_matches'))
        writer.writerows(rows)
    indirect = sum(r[2] == '-' for r in rows)
    print(f'{len(rows)-indirect} direct, {indirect} dynamic (destinations unverified), '
          f'{adds} ADDIU, {sum(not r[3] for r in rows)} mismatches, '
          f'gaps: {" ".join(f"{p:08x}" for p in gaps)}')
    print('TLBWR requires CP0.Random sample. No live Random clock verified.')
    if gaps or not all(r[3] for r in rows):
        raise SystemExit('Inspect pal-kernel-flow.tsv and untranslated PCs')


if __name__ == '__main__':
    audit()

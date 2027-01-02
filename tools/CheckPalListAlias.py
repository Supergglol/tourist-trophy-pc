"""Verify the conditional non-alias argument at PAL 337b10.

Assume aligned SP, ordinary call preservation, successful allocation, valid
list links, and no unrelated stores into the live local. The trace samples
the addresses before insertion, not the values read by the final BNE.
This does not resolve a target or rule out malformed states / alternate entry.
"""
import re
import struct
from InventoryPal import build


def require(ok, detail):
    if not ok:
        raise SystemExit(f'PAL list alias: {detail}')


def check():
    core = (build / 'core-local.bin').read_bytes()

    def word(pc):
        return struct.unpack_from('<I', core, 308 + pc - 0x100000)[0]

    def verify(pc, *ops):
        for i, op in enumerate(ops):
            addr = pc + i * 4
            require(word(addr) == op, f'unexpected instruction at {addr:x}')

    def jump(pc, dest, link=True):
        verify(pc, ((3 if link else 2) << 26) | (dest >> 2))

    # 337968 frame, temporary in s0, two links initialized to &temporary.
    verify(0x337968, 0x27bdff40)
    verify(0x337a44, 0x27b00060)
    verify(0x337a54, 0xafb00064, 0xafb00068)
    verify(0x337a78, 0x24040010, 0x8fa20000, 0x24050014)
    jump(0x337a84, 0x4766d8)
    # a0 (alignment) -> a2 -> s5, raised to 16 if smaller.
    verify(0x4766dc, 0x0080302d)
    jump(0x4766f0, 0x47a030, False)
    verify(0x47a034, 0x24030010, 0xffb50038, 0x00c0a82d, 0x2ea20010)
    verify(0x47a050, 0x0062a80b)
    jump(0x47a128, 0x479c30)
    verify(0x47a12c, 0x02a0302d)
    verify(0x479c40, 0x26300010, 0xffb20010, 0x0080902d, 0x00c0282d)
    jump(0x479c54, 0x569010)
    verify(0x479c58, 0x0200202d)
    jump(0x56901c, 0x523c18, False)
    # align_up(header + 16, alignment), including the jr delay slot.
    verify(0x523c18, 0x24a2ffff, 0x00822021, 0x00021027, 0x03e00008, 0x00821024)
    verify(0x479c5c, 0x0040182d, 0x0220102d, 0x1203001b, 0x00703023, 0x2cc20020)
    verify(0x479c7c, 0x2470fff0)
    jump(0x479cb8, 0x479d20)
    verify(0x479d24, 0x00a62021)
    verify(0x479d34, 0x0080102d)
    verify(0x479ccc, 0x0040802d, 0x0200102d)
    verify(0x47a134, 0x0040a02d)
    verify(0x47a17c, 0x26820010, 0x0014100a)

    # Alignment depends only on low bits. Include both realignment paths
    # (split for a large gap, or shift the header for a small gap).
    align = word(0x337a78) & 0xffff
    local = (-0xc0 + 0x60) % align
    for header in range(align):
        payload = header + 16
        aligned = (payload + align - 1) & -align
        gap = aligned - payload
        new_header = header + gap if gap < 32 else aligned - 16
        node = new_header + 16
        require(node % align == 0 and (node + 8) % align != local, 'alias possible')

    # node+8 cannot be zero. Store it into sp+68 then compare sp+64/sp+68.
    verify(0x337a8c, 0x0040282d, 0x24a40008, 0x10800008)
    verify(0x337ab0, 0xafa40068)
    verify(0x337ae4, 0x8fa40064, 0x8fa30068, 0x1483000c, 0xaea20000)
    verify(0x337b10, 0x0060f809)
    require(0x337af0 + 4 * (word(0x337aec) & 0xffff) == 0x337b20, 'branch exit')

    trace = (build / 'audit-callers.log').read_text(encoding='ascii')
    pairs = re.findall(r'^PAL guard 00337b10 00337a8c ([0-9a-f]{8}) ([0-9a-f]{8})$', trace, re.M)
    require(pairs and len(pairs) == trace.count('PAL guard 00337b10 '), 'missing samples')
    for a, b in pairs:
        temp, link = int(a, 16), int(b, 16)
        require(temp % align == local and link % align == 8, f'unexpected residues {a} {b}')
        require(8 < link < 0x2000000 and 0 < temp < 0x2000000, 'not a RAM allocation')
    print(f'PAL 337b10: {len(pairs)} observations, {len(set(pairs))} distinct pairs, '
          f'temporary +0 vs link +8 mod {align} under valid list and aligned stack assumptions')


if __name__ == '__main__':
    check()

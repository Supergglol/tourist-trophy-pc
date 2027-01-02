"""Verify PAL registration writes and direct relocation callers against CORE.

Only the selected straight-line fragments and initialization loop are evaluated.
Other stores through aliases and indirect entries remain outside this proof.
"""
import struct
from InventoryPal import build


def require(ok, detail):
    if not ok:
        raise SystemExit(f'PAL callback evidence changed: {detail}')


def check():
    code = (build/'core-local.bin').read_bytes()[308:308+0x47bf6c]

    def word(pc):
        return struct.unpack_from('<I', code, pc-0x100000)[0]

    def exact(pc, *words):
        for i, expected in enumerate(words):
            require(word(pc+4*i) == expected, f'instruction {pc+4*i:x}')

    manager = 0x59b150
    # 489db0 supplies a0 in the delay slot. 48a830 saves it in s1.
    exact(0x489dac, 0x3c04005a, 0x0c122a0c, 0x2484b150)
    exact(0x48a83c, 0x0080882d)
    exact(0x48a884, 0x2630004c, 0x24120006, 0x2413ffff,
          0x0200202d, 0, 0x2610000c, 0x0c1225c8, 0x2652ffff,
          0x1653fffc, 0x0200202d)
    # The leaf clears the third and first words, then the second on return.
    exact(0x489720, 0xac800008, 0xac800000, 0x03e00008, 0xac800004)
    slots = [manager+0x54+12*i for i in range(7)]
    cleared = {manager+0x4c+12*i+j for i in range(7) for j in (8, 0, 4)}
    require(len(cleared) == 21 and set(slots) <= cleared, 'manager initialization')

    # Resolve each actual SW including JAL delay slots. The 48fea0 callee
    # stores its arguments in a separate array, not the manager.
    exact(0x48fea0, 0x000420c0, 0x3c01005a, 0x2421e7f0, 0x00242021,
          0xac860004, 0x03e00008, 0xac850000)
    writes = {}
    for start, call in [(0x485e7c, 0x485e98), (0x486cbc, 0x486cd8),
                        (0x488b1c, 0x488b40), (0x489c28, 0x489c40)]:
        exact(call, 0x0c123fa8)
        regs = {0: 0}
        for pc in range(start, call+8, 4):
            x = word(pc)
            op, rs, rt = x>>26, (x>>21)&31, (x>>16)&31
            imm = ((x & 65535)^32768)-32768
            if x in (0x27bdfff0, 0xffbf0000):
                continue  # stack frame and link save
            if op == 15:
                regs[rt] = (x & 65535) << 16
            elif op == 9:
                regs[rt] = regs[rs]+imm
            elif op == 0 and x & 2047 == 0x2d:
                regs[(x>>11)&31] = regs[rs]+regs[rt]
            elif op == 43:
                address = regs[rs]+imm
                require(address not in writes, f'duplicate write at {pc:x}')
                writes[address] = regs[rt]
            elif pc != call:
                raise SystemExit(f'unknown instruction {pc:x}')
        require(0 <= regs[4] < 4 and 0x59e7f0+8*regs[4] > max(cleared),
                f'registration index at {call:x}')
    require(writes == {manager+0x50+12*i: f for i, f in
                       [(1, 0x488ab8), (2, 0x488ab8), (4, 0x485db0), (5, 0x486c68)]},
            'handler writes')
    exact(0x48911c, 0x26100054, 0x24120006, 0x0200882d, 0x8e020000,
          0x10400004, 0x2610000c, 0x8e220000, 0x0040f809, 0x0260202d)
    for name in ('skin-ram.bin', 'novice5-local.bin', 'novice6-local.bin'):
        with (build/name).open('rb') as f:
            f.seek(manager+0x4c-0x2000000, 2)
            rows = list(struct.iter_unpack('<III', f.read(84)))
        require(len(rows) == 7 and all(a == writes.get(slots[i]-4, 0) and b == 0
                                       for i, (_, a, b) in enumerate(rows)), name)

    # Direct callers clear a1. Check for jumps into the sequence bypassing
    # that assignment. The sole inner branch is the group loop back edge.
    exact(0x2cb868, 0x282d, 0x8fb00080, 0x302d, 0x882d, 0x0c0b2fbe, 0x0200202d)
    exact(0x2cc67c, 0x282d, 0x8fb30110, 0x302d, 0xb02d, 0x26620004,
          0x0260202d, 0x0c0b2fbe, 0xafa20120)
    exact(0x2cbf08, 0x00a0902d)
    exact(0x2cbf4c, 0x0c0b2f9a, 0x02a0302d, 0x0200202d, 0x12400003,
          0x26100008, 0x0240f809)
    exact(0x2cbe74, 0xffb20010)
    exact(0x2cbee0, 0xdfb20010)
    incoming = []
    for i, (x,) in enumerate(struct.iter_unpack('<I', code)):
        pc, op = 0x100000+4*i, x>>26
        if op in (2, 3):
            dst = (x & 0x3ffffff)*4
        elif (op in (4,5,6,7,20,21,22,23)
              or op == 1 and (x>>16)&31 in (0,1,2,3,16,17,18,19)
              or op in (16,17,18) and (x>>21)&31 == 8):
            dst = pc+4+4*(((x & 65535)^32768)-32768)
        else:
            continue
        if (0x2cb868 < dst <= 0x2cb878 or 0x2cc67c < dst <= 0x2cc694
                or 0x2cbef8 <= dst <= 0x2cbf60):
            incoming.append((pc, dst))
    require(incoming == [(0x2cb878, 0x2cbef8), (0x2cbf74, 0x2cbf48),
                         (0x2cc694, 0x2cbef8)], f'direct entries {incoming}')
    print('PAL callbacks: 21 words cleared, 4 adjacent handlers, 7 empty slots x 3 RAM, '
          '2 null relocation callers, no direct bypass, indirect aliases open')


if __name__ == '__main__':
    check()

"""Verify caller-side allocation failure guards, including likely delay slots.

The proof is limited to direct control flow, ordinary ABI returns and a
non-returning guest Exit. It cannot exclude mutable aliases or indirect entry.
"""
import struct
from collections import defaultdict
from InventoryPal import build


def check():
    code = memoryview((build/'core-local.bin').read_bytes())[308:308+0x47bf6c].cast('I')
    edges = defaultdict(list)

    def word(pc):
        return code[(pc-0x100000)//4]

    def require(ok, pc):
        if not ok:
            raise SystemExit(f'Allocation control flow changed at {pc:x}')

    def exact(pc, *words):
        for i, w in enumerate(words):
            require(word(pc+4*i) == w, pc+4*i)

    for i, w in enumerate(code):
        pc = 0x100000+i*4
        op = w >> 26
        if op in (2, 3):
            target = 4*(w & 0x3ffffff)
        elif (op in (4,5,6,7,20,21,22,23)
              or op == 1 and (w >> 16 & 31) in (0,1,2,3,16,17,18,19)
              or op in (16,17,18) and w >> 21 & 31 == 8):
            target = pc+4+4*(((w & 65535)^32768)-32768)
        else:
            continue
        if 0x511740 <= target < 0x5117e0 or 0x53ef00 <= target < 0x53ef70:
            edges[target].append(pc)
        elif any(a-12 <= target <= a+4 for a in callers):
            edges[target].append(pc)

    require(edges.pop(0x53ef08, []) == list(callers), 0x53ef08)
    for pc, reg in callers.items():
        # JAL malloc, BNE[L] v0,zero,success, JAL fallback. The one ordinary
        # BNE delay slot sets a2, the other sets s1. Neither changes size.
        exact(pc-16, 0x0c11d990)
        move = reg << 21 | 0x202d
        exact(pc-12, 0xae80c600 if pc == 0x53f130 else move)
        if pc == 0x53f130:
            exact(pc-20, move)
        branch = word(pc-8)
        require(branch >> 16 in (0x1440,0x5440) and 3 <= branch & 65535 < 128, pc-8)
        if branch >> 16 == 0x1440:
            exact(pc-4, 0x2671c608 if pc == 0x53f130 else 0x0040302d)
        exact(pc, 0x0c14fbc2, move)
    direct = edges.pop(0x511758, [])
    require(len(direct) == 206 and all(word(p) == 0x0c1445d6 for p in direct), 0x511758)
    require(edges == {0x53ef40:[0x53ef78], 0x5117a0:[0x5117e8],
                      0x53ef68:[0x53ef44], 0x5117d8:[0x5117a0]}, 0x511740)
    exact(0x511778, 0x0c11d990, 0x0200202d, 0x54400035, 0xdfb00020)
    exact(0x511798, 0x8e2281b8, 0, 0x1440000d, 0)
    exact(0x5117d8, 0x0040f809, 0, 0x0c11d990, 0x0200202d, 0x5040ffed, 0x8e2281b8)
    exact(0x53ef40, 0x8e22c60c, 0x14400008, 0x2645ad80)
    exact(0x53ef5c, 0x0c13e1ae, 0x24040001, 0, 0x0040f809, 0,
          0x0c11d990, 0x0200202d, 0x1040fff1, 0xdfbf0028)
    # Null path after callbacks and cleanup: tail jumps ending in Exit(1).
    exact(0x4f875c, 0x08040088, 0x27bd0030)
    exact(0x100220, 0x08141db4, 0)
    exact(0x5076f0, 0x0813f6e0, 0x27bd0020)
    exact(0x4fdb80, 0x24030004, 0x0000000c)
    print('PAL allocation: 206 direct 511758 calls, 6/6 direct 53ef08 calls '
          'guarded by malloc failure, two retry edges, null fallback reaches '
          'Exit if cleanup returns. No target credited.')


callers = {0x422be8:18, 0x422de4:18, 0x53ece0:16, 0x53f130:16, 0x5401a4:17, 0x5682e4:19}
if __name__ == '__main__':
    check()

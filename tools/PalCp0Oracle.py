"""Restricted CP0 model for synchronous, interrupt-free PAL kernel fixtures.

The only visible CP0 state here is Status.  No MTC0, timer, TLB, exception
dispatch, syscall or interrupt delivery is inferred.  The caller must pass
the updated status between instructions and compare it with native output.
"""
EIE = 1 << 16


def apply(w, r, status):
    """Return next Status or None for an instruction outside this domain."""
    # Kernel mode fixtures. Reject other KSU combinations, even if an
    # exception bit would enable kernel-mode access on the hardware.
    if not 0 <= status <= 0xffffffff or status & 0x18:
        return None
    if w & 0xffe0ffff == 0x40006000:  # MFC0 rt, Status
        rt = (w >> 16) & 31
        if rt:
            r[rt] = status | (0xffffffff00000000 if status & 0x80000000 else 0)
    elif w == 0x42000038:  # EI
        return status | EIE
    elif w == 0x42000039:  # DI
        return status & ~EIE
    elif w not in (0x0f, 0x40f):  # SYNC.L / SYNC.P, no concurrent writers
        return None
    return status


def check():
    from InventoryPal import build
    from collections import Counter

    raw = (build/'core-local.bin').read_bytes()
    words = memoryview(raw)[308:308+0x47bf6c].cast('I')

    def at(pc):
        return words[(pc-0x100000)//4]

    def jump(pc, target, link=True):
        if at(pc) != ((3 if link else 2) << 26 | target >> 2):
            raise ValueError(f'Unexpected PAL jump at {pc:x}')

    jump(0x445800, 0x452e80)
    jump(0x452e98, 0x4600f0, False)
    jump(0x460124, 0x476db0)
    jump(0x476dcc, 0x476a40)
    jump(0x476a6c, 0x4fde50)
    for pc, expected in {
        0x476db8:0x40026000, 0x476dbc:0x21403, 0x476dc0:0x30420001,
        0x476dc4:0x10400003, 0x476dc8:0x282d,
        0x4fde50:0x2403002f, 0x4fde54:0xc, 0x4fde58:0x03e00008, 0x4fde5c:0,
        0x507030:0x42000039, 0x507034:0x40f, 0x507038:0x40026000,
    }.items():
        if at(pc) != expected:
            raise ValueError(f'Unexpected PAL word at {pc:x}')
    counts = Counter()
    for st in (1, 0x10001, 0x80000001, 0x80010001):
        for rt in range(32):
            regs = [0]+[0x5a]*31
            expected = regs.copy()
            if rt:
                expected[rt] = int.from_bytes(st.to_bytes(4, 'little'), 'little', signed=True) % (1<<64)
            if apply(0x40006000 | rt<<16, regs, st) != st or regs!=expected:
                raise ValueError('MFC0 Status sign extension')
            counts['mfc0'] += 1
        regs = [0]*32
        if apply(at(0x476db8), regs, st)!=st:
            raise ValueError('MFC0 rejected')
        counts['EIE branch to GetThreadId' if (regs[2]>>16)&1 else 'EIE bypass'] += 1
        for w in (0x42000038, 0x42000039, 0x0f, 0x40f):
            result = apply(w, regs, st)
            if result is None or result^st not in (0,EIE) or apply(w, regs, result)!=result:
                raise ValueError('Unstable CP0 operation')
            if w==0x42000038 and not result&EIE or w==0x42000039 and result&EIE:
                raise ValueError('Unexpected interrupt mask')
            counts['mask/sync'] += 1
    for w in (0xc, 0x40826000, 0x42000018, 0x40024800):
        if apply(w,regs,1) is not None:
            raise ValueError('Unsupported instruction accepted')
    print('PAL 4457f0 -> 476db8, conditional syscall 47 at 4fde54.',dict(counts))


if __name__ == '__main__':
    check()

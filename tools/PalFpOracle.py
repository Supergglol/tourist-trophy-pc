"""Independent integer model of selected R5900 COP1 effects for DiffPal.

Do not pass through host floating point. Exponent 255 remains finite.
Omit rounding-dependent results and MAX/MIN ties with distinct encodings.
"""

FP, CONTROL, COND = 70, 104, 105
SIGN = 1 << 31
HIDDEN = 1 << 23


def units(word):
    """Signed multiple of 2**-149; the EE flushes exponent-zero inputs."""
    e = word >> 23 & 255
    if not e:
        return 0
    value = (HIDDEN + (word % HIDDEN)) << (e - 1)
    return -value if word & SIGN else value


def exact_word(value):
    """Encode an exactly representable nonzero integer multiple of 2**-149."""
    n = abs(value)
    shift = n.bit_length() - 24
    if not 0 <= shift <= 254 or (n >> shift) << shift != n:
        return None
    return (SIGN if value < 0 else 0) | (shift << 23) + (n >> shift)


def exact_muldiv(a, b, divide):
    """Normal operands or signed zero, no saturation, flushing or rounding."""
    if any(0 < (word & (SIGN - 1)) < HIDDEN for word in (a, b)):
        return None
    lhs, rhs = units(a), units(b)
    if divide and not rhs:
        return None
    if not lhs or not rhs:
        return (a ^ b) & SIGN
    if divide:
        result, remainder = divmod(lhs << 149, rhs)
    else:
        # A mathematically exact product can still lose a low-column
        # carry on the EE. Require all eight low radix-4 digits of Ft
        # to be zero. Do not commute operands to satisfy this condition.
        if b & 0xffff:
            return None
        result, remainder = divmod(lhs * rhs, 1 << 149)
    return None if remainder else exact_word(result)


def apply(w, x, r):
    """Return false without mutation when the operation is outside the model."""
    if w >> 26 != 17:
        return False
    fmt, ft, fs, fd, op = w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w >> 6 & 31, w & 63
    a, b = x[FP + fs], x[FP + ft]
    if fmt in (0, 4) and not (w & 2047):
        if fmt == 4:
            x[FP + fs] = r[ft] & 0xffffffff
        elif ft:
            r[ft] = a | (0xffffffff00000000 if a & SIGN else 0)
        return True
    if fmt == 20 and op == 32 and not ft:  # CVT.S.W
        if a == 0:
            result = 0
        else:
            result = exact_word((a - (1 << 32) if a & SIGN else a) << 149)
    elif fmt != 16:
        return False
    elif op in (5, 6, 7) and not ft:  # ABS, MOV, NEG
        result = (a & (SIGN - 1), a, a ^ SIGN)[op - 5]
    elif op in (50, 52, 54) and not fd:
        lhs, rhs = units(a), units(b)
        x[COND] = int({50: lhs == rhs, 52: lhs < rhs, 54: lhs <= rhs}[op])
        return True
    elif op in (40, 41):  # MAX, MIN
        lhs, rhs = units(a), units(b)
        if lhs == rhs and a != b:
            return False
        result = a if (lhs > rhs if op == 40 else lhs < rhs) else b
    elif op == 36 and not ft:  # CVT.W.S toward zero, signed saturation
        n = units(a)
        magnitude = abs(n) >> 149
        result = max(-SIGN, min(SIGN - 1, -magnitude if n < 0 else magnitude)) & 0xffffffff
    elif op in (0, 1):  # Exact ADD/SUB only. Avoid cancellation and denormals.
        if any(not (bits >> 23 & 255) and bits % HIDDEN for bits in (a, b)):
            return False
        result = exact_word(units(a) + (units(b) if op == 0 else -units(b)))
    elif op in (2, 3):  # MUL.S, DIV.S with clean exception flags only
        if x[CONTROL] & 0x3c000:
            return False
        result = exact_muldiv(a, b, op == 3)
    else:
        return False
    if result is None:
        return False
    x[FP + fd] = result
    return True


if __name__ == '__main__':
    import random
    import struct
    # Cross-check ordinary single precision against host unpacking only for
    # the self-test, plus explicit vectors outside IEEE's finite domain.
    rng = random.Random(53372)
    x, r = [0] * 106, [0] * 32
    for _ in range(4096):
        a = rng.randrange(0x00800000, 0x7f800000) | (rng.getrandbits(1) << 31)
        x[FP + 1] = a
        value = struct.unpack('<f', struct.pack('<I', a))[0]
        assert exact_word(units(a)) == a
        assert apply(0x46000824, x, r)
        assert x[FP] == max(-SIGN, min(SIGN - 1, int(value))) & 0xffffffff
    x[FP + 1], x[FP + 2] = 0xffffffff, 0xff800000
    assert apply(0x46020834, x, r) and x[COND]
    x[FP + 1], x[FP + 2] = 0x80000001, 0
    assert apply(0x46020832, x, r) and x[COND]
    old = x.copy()
    assert not apply(0x46020828, x, r) and x == old
    x[FP + 1], x[FP + 2] = 0x3f800000, 0x40000000
    assert apply(0x46020800, x, r) and x[FP] == 0x40400000
    assert apply(0x46020801, x, r) and x[FP] == 0xbf800000
    assert apply(0x46000807, x, r) and x[FP] == 0xbf800000
    assert apply(0x44020000, x, r) and r[2] == 0xffffffffbf800000
    for _ in range(4096):
        a = rng.randrange(0x10800000, 0x6f800000) | (rng.getrandbits(1) << 31)
        b = (rng.randint(97, 157) << 23) | (rng.getrandbits(1) << 31)
        lhs, rhs = struct.unpack('<ff', struct.pack('<II', a, b))
        for op, expected in ((2, lhs * rhs), (3, lhs / rhs)):
            x[FP + 1], x[FP + 2] = a, b
            assert apply(0x46020840 | op, x, r)  # Fd aliases Fs
            assert struct.pack('<I', x[FP + 1]) == struct.pack('<f', expected)
    for a, b, op, expected in (
        (0x7f000000, 0x40000000, 2, 0x7f800000),
        (0xffffffff, 0xc0000000, 3, 0x7f7fffff),
        (0x3fc00000, 0x3fc00000, 2, 0x40100000),
        (0x3fc00000, 0xbfc00000, 3, 0xbf800000),
        (0x80000000, 0x3f800000, 3, SIGN),
        (0x3f800000, SIGN, 2, SIGN),
    ):
        x[FP + 1], x[FP + 2] = a, b
        assert apply(0x46020800 | op, x, r) and x[FP] == expected
    for a, b, op, flags in (
        (0x3f800000, 0x40400000, 3, 0),  # 1/3
        (0x3f800000, SIGN, 3, 0),
        (0x3f800000, 0x3f800001, 2, 0),
        (0x7fffffff, 0x40000000, 2, 0),
        (HIDDEN, 0x40000000, 3, 0),
        (1, 0x40000000, 2, 0),
        (0x3f800000, 0x40000000, 3, 0x10000),
    ):
        x[FP + 1], x[FP + 2], x[CONTROL] = a, b, flags
        old = x.copy()
        assert not apply(0x46020800 | op, x, r) and x == old
    print('COP1 independent checks: 4096 conversions, 8192 MUL/DIV and edge vectors passed')

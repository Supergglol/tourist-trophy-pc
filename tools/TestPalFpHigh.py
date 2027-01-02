"""Compare exact high-exponent ADD.S/SUB.S paths in two linked PAL leaves."""
import argparse
import sqlite3
import struct
import subprocess
import tempfile
from pathlib import Path

from DiffPal import BASE, END, FIELDS, FMT, RAM, build, initial, reference, root
from PalFpOracle import FP, SIGN, exact_word, units


ADD = 0x47b790  # memory + f12, result also stored by the JR delay slot
SUB = 0x1efcd0  # pointer at a0+16, SUB.S in the JR delay slot


def operands():
    # Include both sides of the binary32 boundary, the largest EE
    # significand and cancellation into an ordinary exponent.
    values = [0, SIGN]
    for sign in (0, SIGN):
        for exponent in (231, 232, 247, 252, 253, 254, 255):
            for mantissa in (0, 1, 0x200000, 0x400000, 0x600000, 0x7ffffe, 0x7fffff):
                values.append(sign | exponent << 23 | mantissa)
    for a in values:
        for b in values:
            result = exact_word(units(a) + units(b))
            if result is not None and any((v >> 23 & 255) == 255 for v in (a, b, result)):
                yield a, b, result


def fixture(pc, a, b):
    x = list(FMT.unpack(initial(pc, 0)))
    mem = bytearray(x[-1])
    base = x[6] - RAM
    if pc == ADD:
        struct.pack_into('<I', mem, base, a)
        x[FP + 12] = b
    else:
        struct.pack_into('<I', mem, base + 16, RAM + 128)
        struct.pack_into('<I', mem, 128 + 4, a)
        struct.pack_into('<I', mem, 128 + 80, b)
    x[-1] = bytes(mem)
    return FMT.pack(*x)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--case', type=int, help='Reproduce a single numbered vector')
    args = parser.parse_args()
    raw = (build/'core-local.bin').read_bytes()
    code = memoryview(raw)[308:308+END-BASE].cast('I')
    db = sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro', uri=True)
    funcs = dict(db.execute("select addr,last from functions where image='core' and addr in (?,?)",
                            (ADD, SUB)))
    db.close()
    jobs = []
    for i, (a, b, result) in enumerate(operands()):
        for offset, (pc, rhs) in enumerate(((ADD, b), (SUB, b ^ SIGN))):
            index = 2*i + offset
            if args.case is not None and args.case != index:
                continue
            data = fixture(pc, a, rhs)
            expected, _ = reference(code, data, funcs)
            if FMT.unpack(expected)[FP] != result:
                raise ValueError(f'Unexpected PAL operand layout at {pc:x}')
            jobs.append((index, pc, a, rhs, data, expected))
    if not jobs:
        parser.error('unknown case')
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp, out, linked = (Path(temp)/name for name in ('input', 'output', 'linked'))
        inp.write_bytes(b''.join(job[4] for job in jobs))
        subprocess.run([build/'pal_diff.exe', inp, out, linked, build/'core-local.bin'], check=True, timeout=60)
        results = out.read_bytes()
    if len(results) != FMT.size*len(jobs):
        raise RuntimeError('invalid native response size')
    for n, (index, pc, a, b, _, expected) in enumerate(jobs):
        got = results[n*FMT.size:(n+1)*FMT.size]
        if got == expected:
            continue
        for field, lhs, rhs in zip(FIELDS, FMT.unpack(expected), FMT.unpack(got)):
            if lhs != rhs:
                if field == 'memory':
                    pos = next(i for i, (x, y) in enumerate(zip(lhs, rhs)) if x != y)
                    field, lhs, rhs = f'ram+{pos:x}', lhs[pos], rhs[pos]
                raise SystemExit(f'--case {index} pc={pc:x} a={a:08x} b={b:08x} '
                                 f'{field} expected={lhs:x} actual={rhs:x}')
    print(f'PAL high exponent ADD.S/SUB.S: {len(jobs)} cases, 0 differences')


if __name__ == '__main__':
    main()

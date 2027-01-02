"""Check the direct CORE CreateSema wrapper against a dense Flow context."""
from pathlib import Path
import struct
import subprocess
import tempfile

from DiffPal import ARENA, BASE, END, FMT, LOCAL, Skip, build, initial, reference, snapshot_data


PC = 0x4fdf60


def fixture(limit, count, addr=LOCAL, attr=0):
    x = list(FMT.unpack(initial(PC, 12)))
    x[6] = addr
    data = bytearray(len(x[-1]))
    if LOCAL <= addr <= LOCAL + len(data) - 20:
        struct.pack_into('<5I', data, addr-LOCAL, 0, limit, count, attr, 0)
    x[-1] = bytes(data)
    return x


def cases():
    raw = (build/'core-local.bin').read_bytes()
    code = memoryview(raw)[308:308+END-BASE].cast('I')
    off = (PC-BASE)//4
    if tuple(code[off:off+4]) != (0x24030040, 12, 0x03e00008, 0):
        raise ValueError('Unexpected CORE CreateSema wrapper')
    expanded = snapshot_data(build/'skin-ram.bin') + bytes(LOCAL-ARENA+0x4000)

    def model(x, scenario):
        return reference(code, FMT.pack(*x), {PC:PC+12}, False, expanded, scenario=scenario)[0]

    # In each scenario slots 3..31 are allocated and no waiters exist.
    # Reconstruct the entire expected record without using the instruction model.
    jobs = []
    for scenario, (active, priorities) in enumerate(((1,(10,60,61)), (3,(50,10,61)), (4,(50,60,10))), 1):
        for limit, count in ((1,0), (1,1), (255,0), (255,255), (7,3)):
            for addr in (LOCAL, LOCAL+1004):
                x = fixture(limit, count, addr)
                expected = x.copy()
                expected[0] = x[1]
                expected[4:6] = [32,64]
                expected[107] |= (active<<4) | (scenario<<8) | (1<<16)
                expected[364] = int.from_bytes(bytes((*priorities,1)), 'little')
                expected[365] = 0 if scenario==3 else 0xfffffff0
                expected[495:498] = [1,limit,count]
                result = FMT.pack(*expected)
                key = (scenario,limit,count,addr)
                if model(x,scenario)!=result:
                    raise ValueError(f'CreateSema oracle mismatch {key}')
                x[107] |= scenario<<8
                jobs.append((key,FMT.pack(*x),result))
    # These are model exclusions, not invented OS return codes.
    rejected = [(fixture(1,0),0,'00.0c')]
    for args in ((0,0), (1,2), (256,1), (1,0,LOCAL,1)):
        rejected.append((fixture(*args),1,'semaphore bounds'))
    rejected.append((fixture(1,0,LOCAL+1008),1,'memory domain'))
    for addr in (0,LOCAL+2,0xfffffff0):
        rejected.append((fixture(1,0,addr),1,'semaphore descriptor'))
    for x,scenario,reason in rejected:
        try:
            model(x,scenario)
        except Skip as exc:
            if str(exc)!=reason: raise
        else:
            raise ValueError(f'CreateSema accepted excluded input {reason}')
    return jobs,len(rejected)


def main():
    jobs,rejected = cases()
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked = [Path(temp)/name for name in ('input','output','linked')]
        inp.write_bytes(b''.join(data for _,data,_ in jobs))
        subprocess.run([build/'coretest.exe','--pal-flow-diff',inp,out,linked,
                        build/'core-local.bin',build/'skin-ram.bin'],check=True,timeout=30)
        got = out.read_bytes()
        if len(got)!=len(jobs)*FMT.size: raise ValueError('Invalid Flow batch length')
        for n,(key,_,expected) in enumerate(jobs):
            if got[n*FMT.size:(n+1)*FMT.size]!=expected:
                raise ValueError(f'CreateSema Flow mismatch {key}')
    print(f'CreateSema {len(jobs)} direct cases, {rejected} exclusions, 0 differences')


if __name__=='__main__': main()

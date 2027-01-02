"""Exercise the private batch harness with a PAL store in a JR delay slot."""
import subprocess
from DiffPal import snapshot_data,HEAP,TOP
import tempfile
from pathlib import Path
from DiffPal import BASE, END, FMT, RAM, ARENA, LOCAL, CAP_END, build, initial, reference


def main():
    pc=0x1d3500
    raw=(build/'core-local.bin').read_bytes()
    code=memoryview(raw)[308:308+END-BASE].cast('I')
    offset=(pc-BASE)//4
    if tuple(code[offset:offset+2])!=(0x03e00008,0xac850000):
        raise ValueError('Expected JR ra with SW a1,0(a0)')
    globals_data=raw[4703980:4703980+0xa2d7c]
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked=[Path(temp)/name for name in ('input','output','linked')]
        cmd=[build/'pal_diff.exe',inp,out,linked,build/'core-local.bin']
        def fixture(address,value,seed=0):
            x=list(FMT.unpack(initial(pc,seed)))
            x[6:8]=address,value
            return FMT.pack(*x)
        # A second identical write must still report changes after rollback.
        cases=[fixture(p,v) for p in (RAM,RAM+1020,0x57c600,0x57c600+len(globals_data)-4)
               for v in (0,0,0x12345678)]
        expected=b''.join(reference(code,data,{pc:pc+4},False,globals_data)[0] for data in cases)
        inp.write_bytes(b''.join(cases))
        subprocess.run(cmd,check=True,timeout=10)
        if out.read_bytes()!=expected:
            raise ValueError('Boundary store or rollback mismatch')
        for p in (0x57c600-4,0x57c600+len(globals_data),RAM-4,RAM+1024):
            inp.write_bytes(fixture(p,0))
            if subprocess.run(cmd,timeout=10).returncode!=6:
                raise ValueError(f'Unexpected stray-write result at {p:x}')
        snap=build/'skin-ram.bin'
        captured=snapshot_data(snap)+bytes(LOCAL-ARENA+0x4000)
        cases=[fixture(p,v,12) for p in (0x57c600,CAP_END-4,ARENA,LOCAL-4,LOCAL,LOCAL+1020,0x70000000,0x70003ffc,HEAP,ARENA-4,TOP,0x1fffffc)
               for v in (0x12345678,0x12345678,0)]
        expected=b''.join(reference(code,data,{pc:pc+4},False,captured)[0] for data in cases)
        inp.write_bytes(b''.join(cases))
        if subprocess.run(cmd,timeout=10).returncode!=8:
            raise ValueError('Snapshot accepted without the capture')
        subprocess.run(cmd+[snap],check=True,timeout=10)
        if out.read_bytes()!=expected: raise ValueError('Snapshot rollback mismatch')
        for p in (CAP_END,HEAP-4,RAM,RAM+1024):
            inp.write_bytes(fixture(p,0,12))
            if subprocess.run(cmd+[snap],timeout=10).returncode!=6:
                raise ValueError(f'Snapshot stray write at {p:x}')
    print('48 boundary writes, 8 stray writes and 1 mode mismatch detected')


if __name__=='__main__': main()

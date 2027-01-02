"""Clean-cache sweeps and uncached copies, with independent end-state checks."""
import sqlite3
from CheckPalThreadCohort import verify
from DiffPal import ARENA, BASE, END, FMT, LOCAL, build, initial, reference, root, snapshot_data


def main():
    snapshot=build/'skin-ram.bin'
    expanded=snapshot_data(snapshot)+bytes(LOCAL-ARENA+0x4000)
    code=memoryview((build/'core-local.bin').read_bytes())[308:308+END-BASE].cast('I')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs=dict(db.execute("select addr,last from functions where image='core'"))
    cases=[]
    for pc in (0x4fe7b0,0x4fe8f0):
        for start,end in ((0x1fc0,0x2000),(0x1000,0x1fc0),(0x3000,0x4000)):
            x=list(FMT.unpack(initial(pc,12)))
            x[6:8]=start,end
            data=FMT.pack(*x)
            expected,_=reference(code,data,funcs,False,expanded)
            out=FMT.unpack(expected)
            tags=tuple(0 if start<=base+offset<=end else base
                       for offset in range(0,4096,64) for base in (4096,8192))
            if out[367:495]!=tags or out[366]!=8192:
                raise ValueError(f'Cache metadata mismatch {pc:x}/{start:x}')
            cases.append((pc,start,data,expected))
    for dest,src in ((0,0x20000000),(0x20000000,0),(0x20000000,0x20000000)):
        pc=0x4f9bec
        x=list(FMT.unpack(initial(pc,12)))
        x[6:9]=LOCAL+dest+512,LOCAL+src+64,32
        x[-1]=bytes(range(256))*4
        data=FMT.pack(*x)
        expected,_=reference(code,data,funcs,False,expanded)
        if FMT.unpack(expected)[-1]!=x[-1][:512]+x[-1][64:96]+x[-1][544:]:
            raise ValueError('RAM mirror copy mismatch')
        cases.append((pc,len(cases),data,expected))
    verify(cases,False,snapshot)
    print('6 cache sweeps and 3 RAM mirror copies, 0 differences')


if __name__=='__main__': main()

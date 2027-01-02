"""Compare the CORE GetThreadId wrapper and nested callers with Flow scheduling."""
from pathlib import Path
import re
import sqlite3
import subprocess
import tempfile
from DiffPal import (ARENA, BASE, END, FMT, LOCAL, Skip, build, initial,
                     linked_leaves, reference, root, snapshot_data)


def main():
    raw=(build/'core-local.bin').read_bytes()
    code=memoryview(raw)[308:308+END-BASE].cast('I')
    start=(0x4fde50-BASE)//4
    if tuple(code[start:start+4])!=(0x2403002f,12,0x03e00008,0):
        raise ValueError('Unexpected CORE GetThreadId wrapper')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs=dict(db.execute("select addr,last from functions where image='core'"))
    native={int(m,16) for m in re.findall(rb'\?run_([a-f0-9]+)@@',(build/'pal_diff.map').read_bytes())}
    funcs.update(linked_leaves(code,funcs,native))
    snapshot=build/'skin-ram.bin'
    expanded=snapshot_data(snapshot)+bytes(LOCAL-ARENA+0x4000)
    cases=[]
    total=0
    # Keep registers and memory identical while changing only the ready queue.
    for pc,expected_traps in ((0x4fde50,1),(0x100290,4),(0x111c38,2)):
        data=initial(pc,12)
        for scenario,winner in enumerate((1,3,4),1):
            out,ops=reference(code,data,funcs,False,expanded,scenario=scenario)
            traps=ops.count('00.0c')
            if (traps!=expected_traps or (FMT.unpack(out)[107]>>4)&15!=winner
                    or (pc==0x4fde50 and FMT.unpack(out)[4]!=winner)):
                raise ValueError(f'Unexpected scheduler reference at {pc:x}')
            x=list(FMT.unpack(data))
            x[107]|=scenario<<8
            cases.append((pc,scenario,FMT.pack(*x),out))
            total+=traps
    thread_cases=len(cases)
    for pc,arg in ((0x4fddf0,None),(0x4fde80,0),(0x4fdfa0,6),(0x4fdfb0,25),(0x4fdf80,15)):
        for scenario,winner in enumerate((1,3,4),1):
            x=list(FMT.unpack(initial(pc,12)))
            x[6:8]=[winner if arg is None else arg,1]
            blocked=(pc==0x4fdfa0 and scenario==3) or (pc==0x4fdf80 and scenario!=3)
            try: out,ops=reference(code,FMT.pack(*x),funcs,False,expanded,scenario=scenario)
            except Skip as exc:
                if blocked and str(exc) in ('blocking wait','full semaphore'): continue
                raise
            if blocked or ops.count('00.0c')!=1: raise ValueError('Invalid kernel transition')
            x[107]|=scenario<<8
            cases.append((pc,scenario,FMT.pack(*x),out))
    for pc in (0x4fde50,0x4fdfa0):
        # Without a scheduled context no service can be inferred.
        try: reference(code,initial(pc,12),funcs,False,expanded)
        except Skip as exc:
            if str(exc)!='00.0c': raise
        else: raise ValueError('Unexpected unscheduled service')
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked=[Path(temp)/name for name in ('input','output','linked')]
        inp.write_bytes(b''.join(c[2] for c in cases))
        subprocess.run([build/'coretest.exe','--pal-flow-diff',inp,out,linked,
                        build/'core-local.bin',snapshot],check=True,timeout=30)
        got=out.read_bytes()
        if len(got)!=len(cases)*FMT.size: raise ValueError('Invalid Flow batch length')
        for n,(pc,scenario,_,expected) in enumerate(cases):
            if got[n*FMT.size:(n+1)*FMT.size]!=expected:
                raise ValueError(f'Flow mismatch {pc:x} scenario {scenario}')
    print(f'{thread_cases} scheduled cases, {total} GetThreadId traps, 0 differences')
    print(f'{len(cases)-thread_cases} priority, sleep and semaphore cases, 0 differences')


if __name__=='__main__': main()

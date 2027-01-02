"""Verify PAL license bindings and their per-record predicates without a save."""
import csv, sqlite3, subprocess, tempfile
from pathlib import Path
from DiffPal import BASE, END, FMT, RAM, initial, reference, build, root

# registration JAL, script name, wrapper, race record helper, loop, leaf
ROUTES = [
    (0x162fe8,'isLicensePerfect',0x1628d0,0x2fac68,0x2fa998,0x2fa550),
    (0x163010,'isLicenseAllSilver',0x1629a0,0x2fac90,0x2faa48,0x2fa5b8),
    (0x163038,'isLicenseAllBronze',0x162a70,0x2fad10,0x2faba8,0x2fa620),
    (0x163060,'isLicensePassed',0x162b40,0x2facb8,0x2faaf8,0x2fa648),
    (0x163088,'canTryLastLicense',0x162c10,0x2face0,0x2faba8,0x2fa620),
]

def main():
    raw=(build/'core-local.bin').read_bytes()
    code=memoryview(raw)[308:308+END-BASE].cast('I')
    db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
    funcs=dict(db.execute("SELECT addr,last FROM functions WHERE image='core'"))
    db.close()
    def word(pc):
        return code[(pc-BASE)//4]
    def check(pc,expected):
        if word(pc)!=expected: raise ValueError(f'Unexpected PAL instruction at {pc:x}')
    def edge(start,stop,op,target):
        matches=[pc for pc in range(start,stop,4) if word(pc)==(op<<26)|(target>>2)]
        if len(matches)!=1: raise ValueError(f'Check {start:x} -> {target:x}')
        return matches[0]
    jobs=[]
    for pc,name,wrapper,helper,loop,leaf in ROUTES:
        check(pc,0x0c000000|(0x447838>>2))
        check(pc-20,0x3c06005e)
        check(pc-16,0x3c070016)
        check(pc-12,0x03a0202d)
        check(pc-8,0x24c60000|(raw.index(name.encode()+b'\0',4703980)-4703980+0x57c600)&65535)
        check(pc-4,0x24e70000|(wrapper&65535))
        call=edge(wrapper,wrapper+0xd0,3,helper)
        edge(helper,helper+0x28,2,loop)
        edge(loop,loop+0xb0,3,leaf)
        if name=='isLicenseAllBronze': check(call-4,0x2406000b)
        if name=='canTryLastLicense':
            check(helper+16,0x2407000b)
            check(helper+20,0x24080001)
            check(helper+24,0x8c890c04)
            check(helper+32,0x2529ffff)
        for value in range(256):
            x=list(FMT.unpack(initial(leaf,value%8)))
            mem=bytearray(x[-1])
            mem[x[6]-RAM]=value
            x[-1]=bytes(mem)
            if leaf==0x2fa620: x[7]=11
            data=FMT.pack(*x)
            expected,_=reference(code,data,funcs)
            kind,grade=value&15,value>>4
            wanted={0x2fa550:grade==9 if kind==1 else kind in (2,3) and grade==0,
                    0x2fa5b8:grade<=10 if kind==1 else kind in (2,3) and grade<=1,
                    0x2fa648:grade<=12 if kind==1 else kind in (2,3) and grade==0,
                    0x2fa620:grade<=11}[leaf]
            if FMT.unpack(expected)[4]!=wanted: raise ValueError(f'Oracle disagreement {name} {value:02x}')
            jobs.append((name,value,data,expected))
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked=[Path(temp)/p for p in ('in','out','linked')]
        inp.write_bytes(b''.join(j[2] for j in jobs))
        subprocess.run([build/'pal_diff.exe',inp,out,linked,build/'core-local.bin'],check=True,timeout=60)
        result=out.read_bytes()
        if len(result)!=len(jobs)*FMT.size: raise ValueError('Truncated response')
        for i,(name,value,_,expected) in enumerate(jobs):
            if result[i*FMT.size:(i+1)*FMT.size]!=expected:
                raise ValueError(f'PAL mismatch {name} byte={value:02x}')
    with (build/'pal-license-gates.tsv').open('w',newline='') as stream:
        out=csv.writer(stream,delimiter='\t')
        out.writerow(('registration','name','wrapper','helper','loop','predicate','vectors'))
        for pc,name,*addresses in ROUTES:
            out.writerow((hex(pc),name,*map(hex,addresses),256))
    print(f'{len(ROUTES)} bindings, 4 distinct predicates, {len(jobs)} byte vectors, 0 differences')

if __name__=='__main__': main()

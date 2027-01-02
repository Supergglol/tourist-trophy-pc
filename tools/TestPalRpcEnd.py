"""Replay captured RPC_END messages with isolated nonblocking EE clients."""
import sqlite3
import struct
from CheckPalRpcDelivery import EVENT, BIND, read_events, verify as verify_capture
from CheckPalThreadCohort import verify
from DiffPal import ARENA, BASE, END, FMT, LOCAL, build, initial, reference, root, snapshot_data

def main():
    raw=read_events(build/'rpc-irq37.bin')
    verify_capture(raw)
    snapshot=build/'skin-ram.bin'
    expanded=snapshot_data(snapshot)+bytes(LOCAL-ARENA+0x4000)
    code=memoryview((build/'core-local.bin').read_bytes())[308:308+END-BASE].cast('I')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs=dict(db.execute("select addr,last from functions where image='core'"))
    pc=0x5015e8
    cases=[]
    base=list(FMT.unpack(initial(pc,12)))
    for i,e in enumerate(EVENT.iter_unpack(raw)):
        # Relocate the reply, client and packet into disjoint fixture ranges.
        # No callback or client semaphore. Real signals are checked separately.
        buf=bytearray(1024)
        struct.pack_into('<16I',buf,64,*e[24:40])
        struct.pack_into('<I',buf,64+28,LOCAL+256)
        struct.pack_into('<I',buf,64+20,LOCAL+512)
        struct.pack_into('<III',buf,256,LOCAL+512,0,0xffffffff)
        if e[10]!=BIND:
            struct.pack_into('<I',buf,256+36,e[21])
            struct.pack_into('<I',buf,256+20,0x12000+16*(e[21]-0x11000))
        struct.pack_into('<16I',buf,512,*e[8:24])
        struct.pack_into('<I',buf,512+28,LOCAL+256)
        struct.pack_into('<I',buf,512+20,LOCAL+512)
        x=base.copy()
        x[6]=LOCAL+64
        x[-1]=bytes(buf)
        data=FMT.pack(*x)
        expected,ops=reference(code,data,funcs,False,expanded)
        out=FMT.unpack(expected)
        struct.pack_into('<I',buf,256,0)
        struct.pack_into('<I',buf,256+36,e[45])
        struct.pack_into('<I',buf,256+20,e[46])
        struct.pack_into('<I',buf,512+16,e[49])
        struct.pack_into('<I',buf,512+24,e[50])
        if out[-1]!=buf or out[0]!=x[1] or '00.0c' in ops:
            raise ValueError(f'RPC_END effect mismatch at {i}')
        cases.append((pc,i,data,expected))
    verify(cases,False,snapshot)
    print(len(cases),'isolated RPC_END returns, 0 differences')

if __name__=='__main__': main()

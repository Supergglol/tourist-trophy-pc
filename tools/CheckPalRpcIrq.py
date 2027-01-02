"""Replay captured RPC_END dispatch, callbacks and semaphore effects."""
import sqlite3
import struct
from CheckPalRpcDelivery import EVENT, BIND, verify
from DiffPal import ARENA, BASE, END, FMT, LOCAL, build, initial, reference, root, snapshot_data, signed

class Interrupt:
    def __init__(self):
        self.armed=False
        self.signal=None
        self.normal=[]

    def trap(self,pc,r):
        if pc==0x4fe354 and signed(r[3])==-120 and not self.armed:
            self.armed=True
        elif pc==0x4fdf94 and signed(r[3])==-67 and self.armed and self.signal is None:
            self.signal=r[4]
            r[2]=r[4]
        elif pc==0x4fdf84 and r[3]==66 and self.armed and len(self.normal)<2:
            self.normal.append(r[4])
            r[2]=r[4]
        else:
            raise ValueError(f'Unexpected IRQ service at {pc:x}')

def main():
    raw=(build/'rpc-irq37.bin').read_bytes()
    record=struct.Struct('<72I')
    verify(b''.join(EVENT.pack(*e[:52]) for e in record.iter_unpack(raw)))
    ram=bytearray(snapshot_data(build/'skin-ram.bin'))+bytes(LOCAL-ARENA+0x4000)
    code=memoryview((build/'core-local.bin').read_bytes())[308:308+END-BASE].cast('I')
    with sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True) as db:
        funcs=dict(db.execute("select addr,last from functions where image='core'"))
    # Auxiliary callback outside the DB inventory. Check the linked entry,
    # tail jump to iSignalSema and delay slot before allowing this range.
    tail=(0x4dff30-BASE)//4
    if (b'?run_4dfee0@@' not in (build/'pal_diff.map').read_bytes() or
        tuple(code[tail:tail+2])!=(0x0813f7e4,0x8c4445b8) or 0x4dff38 not in funcs):
        raise ValueError('MCSERV callback boundary')
    funcs[0x4dfee0]=0x4dff34
    offset=0x57c600
    if (struct.unpack_from('<I',ram,0x790058-offset)[0]!=0x2078ff80 or
        struct.unpack_from('<I',ram,0x7900e0-offset)[0]!=0x5015e8):
        raise ValueError('Incompatible handler table')
    counts=[0,0,0]
    for i,e in enumerate(record.iter_unpack(raw)):
        asynchronous=e[41]>=0x80000000
        normal=asynchronous and e[54]==0x478c08
        client=e[15]-offset
        packet=(e[13]&0x1fffffff)-offset
        inbox=e[1]-offset
        if not 0<=client<=0x960000-offset-64: raise ValueError('client domain')
        # Replay asynchronous objects with per-event fields. Synchronous
        # cases continue to isolate the direct signal path.
        original=ram[client:client+64]
        restore=[]
        if normal:
            obj=e[55]-offset
            if obj+4!=client or not 0<=obj<=len(ram)-0x400:
                raise ValueError(f'Event {i}: invalid object')
            for pos,v in ((obj,e[56]),(obj+52,e[57]),(obj+56,e[58]),(obj+60,e[59]),
                          (obj+64,e[60]),(obj+0x3f8,e[61]),
                          (0x779d18-offset+4*(e[56]&255),e[62]),
                          (0x779d18-offset+4*(e[60]&255),e[63])):
                restore.append((pos,ram[pos:pos+4]))
                struct.pack_into('<I',ram,pos,v)
            struct.pack_into('<II',ram,client+28,*e[54:56])
        elif asynchronous:
            if struct.unpack_from('<II',original,28)!=(0x4dfee0,0x7871c0):
                raise ValueError('Missing MCSERV callback in RAM snapshot')
        else:
            ram[client:client+64]=bytes(64)
        struct.pack_into('<III',ram,client,e[40],0,e[41])
        struct.pack_into('<16I',ram,packet,*e[8:24])
        struct.pack_into('<16I',ram,inbox,*e[24:40])
        x=list(FMT.unpack(initial(e[0],12)))
        x[6]=5
        # Replay handler effects in the oracle's kernel fixture, preserving
        # the caller's IE/EIE. The actual privilege transition is not modeled.
        if e[52]!=0x10011: raise ValueError(f'Unexpected interrupted status {e[52]:x}')
        x[106]=e[52]&0x10001
        irq=Interrupt()
        trail=[]
        try:
            result,_=reference(code,FMT.pack(*x),funcs,False,ram,trail,irq=irq)
        except Exception as exc:
            raise ValueError(f'Event {i} at {trail[-1][0]:x}: {exc}') from exc
        y=FMT.unpack(result)
        changes={ (v>>8)-1:v&255 for v in y[108:364] if v }
        def word(pos):
            return int.from_bytes(bytes(changes.get(j,ram[j]) for j in range(pos,pos+4)),'little')
        if (not irq.armed or irq.signal!=(e[48] if e[47] else None) or y[0]!=x[1] or y[4]!=0 or
                word(inbox)&255 or word(client)!=e[44] or word(packet+16)!=e[49] or
                word(packet+24)!=e[50] or not any(pc==0x5015e8 for pc,_,_ in trail)):
            raise ValueError(f'Event {i}: IRQ completion')
        if e[10]==BIND and (word(client+36),word(client+20))!=e[45:47]:
            raise ValueError(f'Event {i}: BIND')
        if len(irq.normal)!=e[64] or (irq.normal and irq.normal[-1]!=e[65]):
            raise ValueError(f'Event {i}: SignalSema')
        if normal and (word(obj+52),word(obj+60),word(obj+0x3f8))!=e[66:69]:
            raise ValueError(f'Event {i}: callback state')
        if asynchronous and not any(pc==e[54] for pc,_,_ in trail):
            raise ValueError(f'Event {i}: missing callback')
        for pos,prior in reversed(restore): ram[pos:pos+4]=prior
        ram[client:client+64]=original
        counts[2 if normal else int(asynchronous)]+=1
    if any(n<minimum for n,minimum in zip(counts,(1432,66,300))): raise ValueError('Short IRQ cohort')
    print(counts,'direct, MCSERV and SignalSema IRQ paths, 0 observed effect differences')

if __name__=='__main__': main()

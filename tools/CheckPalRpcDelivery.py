"""Verify the defined SIF RPC_END fields and the effects of the EE IRQ.

The host address map is a port ABI, not a physical IOP address. The reply
pool's unspecified words and the service payload are outside this check.
"""
import argparse
from collections import Counter
from pathlib import Path
import struct
from InventoryPal import build

EVENT=struct.Struct('<52I')
EXTENDED=struct.Struct('<72I')

def read_events(path):
    raw=path.read_bytes()
    if path.name=='rpc-irq37.bin':
        return b''.join(EVENT.pack(*e[:52]) for e in EXTENDED.iter_unpack(raw))
    return raw
BIND,CALL,END=0x80000009,0x8000000a,0x80000008
# PAL boot registrations. Dynamic USB endpoints are checked for consistency
# instead of assuming a fixed load order.
SLOTS={0x80000592:0,0x80000593:2,0x80000006:8,0x80001300:9,
       0x8000131c:10,0x8000131e:11,0x8000131f:12,0x80000400:13,
       0x50434456:14,0x50636476:15,0x53545250:16,0x564f4943:17,
       0x5042474d:18,0x62737550:19,0x42535550:20,0x50555354:21,
       0x4d504731:22,0x4d504732:23,0x53505550:24,0x53505554:25}

def verify(data):
    if not data or len(data)%EVENT.size: raise ValueError('Incomplete RPC event')
    counts=Counter()
    bound={}
    previous=-1
    for i,x in enumerate(EVENT.iter_unpack(data)):
        def check(ok,field):
            if not ok:
                raise ValueError(f'RPC event {i}, offset {i*EVENT.size}, client {x[15]:x}: {field}')
        check(x[0]==0x5010f0 and x[1]==0x78ff80 and x[4]==0x4fe324,'PAL IRQ context')
        check(x[2]>previous and x[5:8]==(1,1,15) and x[51]&0x200000,'DMA rearm/context')
        previous=x[2]
        cmd=x[10]
        check(cmd in (BIND,CALL) and x[8]&255==64,'request')
        check(x[24]==64 and x[26]==END and x[32]==cmd,'RPC_END')
        check(x[29]==x[13] and x[31]==x[15],'request/client echo')
        check(x[40]==x[13] and not x[44] and x[49]==x[43]&~0x10001 and not x[50],
              'packet release')
        if cmd==BIND:
            sid=x[16]
            token=x[33]
            check(token>=0x11000 and token%128==0,'server alignment')
            slot=(token-0x11000)//128
            check(slot==SLOTS[sid] if sid in SLOTS else
                  sid in (0x534d5550,0x424b5550) and slot in (26,27),'registered endpoint')
            check(bound.setdefault(token,sid)==sid,'server alias')
            check(x[34]==0x12000+slot*2048 and x[45:47]==x[33:35],'bind writeback')
            counts['bind']+=1
        else:
            token=x[21]
            check(token in bound and x[45]==token and x[46]==0x12000+16*(token-0x11000),
                  'call endpoint')
            counts['call']+=1
        if x[41]<0x80000000:
            check(x[47]==1 and x[48]==x[41],'client semaphore')
            counts['direct']+=1
        elif x[47]:
            # A callback may signal a different semaphore. Its identity
            # needs callback state, not the negative client semaphore.
            check(x[47]==1 and cmd==CALL and bound[token]==0x80000400 and x[16]==1,
                  'unexpected asynchronous signal')
            counts['async_mc']+=1
        else: counts['async_without_iSignalSema']+=1
    if counts['bind']<23 or counts['call']<1775: raise ValueError('Short PAL boot capture')
    return counts

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('capture',type=Path,nargs='?',default=build/'rpc-irq37.bin')
    data=read_events(parser.parse_args().capture)
    counts=verify(data)
    for word in (0,5,6,7,26,29,31,32,33,34,44,45,46,49,50):
        broken=bytearray(data)
        broken[word*4]^=1
        try: verify(broken)
        except ValueError as exc:
            if 'RPC event 0,' not in str(exc): raise
        else: raise ValueError(f'Missed corruption at word {word}')
    print(dict(counts),'15 corruptions caught at event 0')

if __name__=='__main__': main()

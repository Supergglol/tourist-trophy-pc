"""Batch oracle for bounded CORE paths including direct calls and delay slots."""
import argparse, csv, hashlib, json, random, re, sqlite3, struct, subprocess, tempfile
from collections import Counter
from functools import lru_cache
from pathlib import Path
from PalHeapWindows import SIZE,heap_offset,heap_windows
from InventoryPal import root, build
from PalFpOracle import apply as apply_fp
from PalCp0Oracle import apply as apply_cp0
from PalMmiOracle import apply as apply_mmi
from PalSnapshotReceivers import collect
from PalExtraFixtures import extra as extra_fixture, EXTRA_SEEDS

SNAP_SEEDS=(12,13,14,15,16,17,18,19,20,21,22,23,*EXTRA_SEEDS,30,31,32,33)
ARENA=0x1be0000
LOCAL=ARENA+0xfc00
CAP_END=0x960000
HEAP=0x1900000
TOP=ARENA+65536
PACKED=SIZE+CAP_END-0x57c600+ARENA-HEAP+0x2000000-TOP
assert PACKED+65536+0x4000 < 1<<24

def snapshot_data(snapshot):
    ram=snapshot.read_bytes()
    if len(ram)!=0x2000000 or any(ram[ARENA:TOP]): raise ValueError('Snapshot size or arena')
    captured=ram[0x57c600:CAP_END]+ram[HEAP:ARENA]+ram[TOP:]
    if any(ARENA<=v<TOP for v in memoryview(captured).cast('I')):
        raise ValueError('Potential snapshot arena alias')
    return captured+heap_windows(ram,ARENA,TOP)

def linked_leaves(code,funcs,native):
    # Auxiliary entries do not enlarge the function inventory. Admit only
    # bounded straight-line fragments terminated by JR ra and a delay slot.
    leaves={}
    for pc in native-funcs.keys():
        if not BASE<=pc<END-4 or pc%4: continue
        for at in range(pc,min(pc+128,END-4),4):
            w=code[(at-BASE)//4]
            if w==0x03e00008:
                leaves[pc]=at+4
                break
            if w>>26 in (1,2,3,4,5,6,7,16,17,18,20,21,22,23) or (w>>26==0 and w&63 in (8,9,12,13)):
                break
    return leaves

def ram_address(addr):
    # Single CPU, no asynchronous DMA. Only the 32 MiB uncached RAM mirror.
    return addr-0x20000000 if 0x20000000<=addr<0x22000000 else addr

def static_offset(addr,n,extended):
    if extended:
        if 0x70000000<=addr<=0x70004000-n:
            return PACKED+LOCAL-ARENA+addr-0x70000000
        if ARENA<=addr<=LOCAL-n: return PACKED+addr-ARENA
        if HEAP<=addr<=ARENA-n: return CAP_END-0x57c600+addr-HEAP
        if TOP<=addr<=0x2000000-n: return PACKED-SIZE-0x2000000+addr
        if addr>=CAP_END:
            offset=heap_offset(addr,n,PACKED-SIZE)
            if offset is not None: return offset
        if addr+n>CAP_END: raise Skip('memory domain')
    return addr-0x57c600

BASE, END, RAM = 0x100000, 0x57bf6c, 0x1000000
MASK = (1<<64)-1
FMT = struct.Struct('<II68Q38I420I96s1024s')
FIELDS = ['pc','end']+[f'{k}{i}' for k,n in [('lo',32),('hi',32),('special',4),('fp',32)] for i in range(n)]+['sa','acc','control','cond','status','fixture_flags']+[f'global{i}' for i in range(256)]+['priorities','permits','tagLo']+[f'tag{i}' for i in range(128)]+['created']+[f'lock{i}' for i in range(32)]+['sif_submission','memory']

class Skip(Exception): pass

def signed(x,n=64):
    sign=1<<(n-1)
    return ((x & (2*sign-1))^sign)-sign

def initial(pc,seed):
    rng=random.Random((pc<<16)+seed)
    edge=[0,1,MASK,0x7fffffff,0xffffffff80000000,1<<63]
    r=[0]+[edge[seed] if seed<len(edge) else rng.getrandbits(64) for _ in range(31)]
    for i in (4,5,6,7,28,29,30):
        r[i]=RAM+512+((i%4)*64 if seed%2 else 0)
    if seed in (8,9):
        # Synthetic pointer-rich objects, separated from the stack.
        for i in range(1,31): r[i]=RAM+64+(i%4)*64
        r[29]=RAM+928
    r[31]=0x100008
    if pc==r[31]: r[31]=0x100000
    high=[rng.getrandbits(64) for _ in range(35)]
    fp=[rng.getrandbits(32) for _ in range(32)]
    mem=rng.randbytes(1024)
    if seed in (8,9):
        fp=[(0,0x3f800000,0xbf800000,0x40000000)[i%4] for i in range(32)]
        mem=struct.pack('<256I',*(RAM+128+(j%4)*64 if seed==8 else 0 for j in range(256)))
    if seed in (10,11):
        # Exponent 255 is finite on the EE. Cover a carry into it and
        # subtraction back into exponent 254, also for memory operands.
        lhs,rhs=((0x7f400000,0x7f400000),(0x7f800000,0xff000000))[seed-10]
        fp=[rhs]*32
        mem=struct.pack('<I',lhs)*256
    if seed in SNAP_SEEDS:
        # Captured static storage, ABI GP, synthetic stack and arguments.
        r[1:28]=[0]*27
        r[4:8]=[ARENA+0x1000+j*0x2000 for j in range(4)]
        if seed==13: r[4:8]=[LOCAL+64,LOCAL+128,LOCAL+192,LOCAL+256]
        if seed==14: r[5:8]=[0,1,0]
        if seed==15: r[4:8]=[0,0,0,0]
        r[28:31]=[0x627370,ARENA+0xf800,ARENA+0xf800]
        fp=[0x3f800000]*32
        mem=struct.pack('<I',ARENA+0x1000)*256
        if seed==19:
            r[4:8]=[LOCAL+j*192 for j in range(4)]
            mem=struct.pack('<256I',*(LOCAL+768 if j<192 else ARENA+0x1000 for j in range(256)))
        if seed==20:
            fp=[0x40000000 if j%2 else 0x3f000000 for j in range(32)]
            r[4:8]=[LOCAL+64,LOCAL+256,1,1]
            mem=struct.pack('<I',0x3f800000)*256
        if seed==21:
            # Separate two object layers from the final zero-filled data.
            r[4:8]=[LOCAL+64+j*128 for j in range(4)]
            mem=struct.pack('<256I',*(LOCAL+576 if j<144 else LOCAL+832 if j<208
                                     else ARENA+0x2000 for j in range(256)))
        if seed==22:
            # Exact, normal, unequal powers of two in adjacent FP lanes.
            fp=[(125+j%6)<<23 for j in range(32)]
            r[4:8]=[LOCAL+64+j*192 for j in range(4)]
            mem=struct.pack('<256I',*((126+j%4)<<23 for j in range(256)))
        if seed==23:
            r[4:8]=[LOCAL+64,0,0,0]
            mem=struct.pack('<I',ARENA+0x2000)*256
        if seed==32: r[4:8]=[6,1,0,0]
        if seed==33: r[4:8]=[1,32,0,0]
        if seed in (17,31):
            # Conditional ABI fixture. Only the pre-call path is eligible.
            r[5]=LOCAL+64
            buf=bytearray(1024)
            struct.pack_into('<II',buf,64+40,0x5c8a38,0x5a81d0)
            mem=bytes(buf)
        if seed in EXTRA_SEEDS: mem=extra_fixture(seed,r,fp,LOCAL,ARENA)
    return FMT.pack(pc,r[31],*r,0,*high,*fp,0,0,0,0,1 if seed%2 else 0x10001,int(seed in SNAP_SEEDS),*([0]*259),*([0x1000,0x2000]*64 if seed in SNAP_SEEDS else [0]*128),*([0]*33),bytes(96),mem)

@lru_cache(maxsize=65536)
def decode_word(w):
    op,s,t,d,h,f=w>>26,w>>21&31,w>>16&31,w>>11&31,w>>6&31,w&63
    tag=f'{op:02x}'+(f'.{f:02x}' if op in (0,28) else
                     f'.{s:02x}.{t if s==8 else f:02x}' if op==17 else '')
    return op,s,t,d,h,f,((w&65535)^32768)-32768,tag

def reference(code,data,funcs,until_call=False,globals_data=b'',trail=None,scenario=0,sif=False,irq=None):
    x=list(FMT.unpack(data))
    local=LOCAL if x[107] else RAM
    start,ret=x[:2]
    r=x[2:34]
    mem=bytearray(x[-1])
    changed={}
    pc=start
    owner=start
    stack=[]
    target=None
    returning=False
    ops=[]
    visited=set()
    calls=0
    table_load=None
    traps=0
    def finish(nxt):
        x[0],x[2:34],x[-1]=nxt,r,bytes(mem)
        if traps or sif:
            x[107]|=winner<<4 | scenario<<8 | traps<<16
            x[364]=priority[1]|priority[3]<<8|priority[4]<<16|pending<<24
            x[365]=permits
        if len(changed)>256: raise Skip('global write budget')
        for j,(offset,v) in enumerate(sorted(changed.items())):
            x[108+j]=((offset+1)<<8)|v
        return FMT.pack(*x),ops

    def read_packet(addr,size):
        addr=ram_address(addr)
        if local<=addr<=local+len(mem)-size: return bytes(mem[addr-local:addr-local+size])
        pos=static_offset(addr,size,True)
        if pos<0 or pos+size>len(globals_data): raise Skip('packet domain')
        return bytes(changed.get(j,globals_data[j]) for j in range(pos,pos+size))

    budget=2048 if x[107] else 64
    for step in range(6144):
        if step>=budget: break
        if until_call: visited.add(pc)
        if not owner<=pc<=min(funcs[owner],END-4): raise Skip('outside function')
        w=code[(pc-BASE)//4]
        op,s,t,d,h,f,i,tag=decode_word(w)
        a,b=r[s],r[t]
        if trail is not None: trail.append((pc,w,(a+i)&0xffffffff))
        nxt=pc+4
        delay=target is not None
        ops.append(tag)
        if w==12 and irq is not None:
            if delay or scenario or sif: raise Skip('mixed IRQ context')
            irq.trap(pc,r)
        elif w==12 and scenario:
            nr={0x4fdf64:64,0x4fde54:47,0x4fddf4:41,0x4fde84:50,0x4fdfa4:68,0x4fdfb4:69,0x4fdf84:66}.get(pc)
            if sif and pc==0x4fe324: nr=119
            if not nr or delay or not x[107] or r[3]!=nr or scenario not in (1,2,3):
                raise Skip('00.0c')
            if not traps:
                priority=dict(zip((1,3,4),((10,60,61),(50,10,61),(50,60,10))[scenario-1]))
                winner=min(priority,key=priority.get)
                pending=1
                permits=0xfffffff0 if scenario!=3 else 0
            key=r[4]
            if nr==119:
                if r[5] not in (1,2) or key%4: raise Skip('descriptor count')
                desc=read_packet(key,16*r[5])
                src,dst,size,attr=struct.unpack('<4I',desc[-16:])
                if (dst,size,attr)!=(0x10000,64,0x44): raise Skip('command descriptor')
                packet=read_packet(src,size)
                length,target,cmd=struct.unpack_from('<3I',packet)
                if length&255!=size or cmd not in (0x80000009,0x8000000a):
                    raise Skip('command header')
                if r[5]==2:
                    source,dest,n,flags=struct.unpack_from('<4I',desc)
                    token=struct.unpack_from('<I',packet,52)[0]
                    if (flags or not n or n>0xffffff or ram_address(source)+n>0x2000000
                            or token<0x11000 or token%128 or dest!=0x12000+(token-0x11000)*16
                            or n!=struct.unpack_from('<I',packet,36)[0]
                            or dest!=target or n!=length>>8 or cmd!=0x8000000a):
                        raise Skip('payload descriptor')
                elif length>>8: raise Skip('missing payload')
                x[-2]=desc.ljust(32,b'\0')+packet
                x[1]=pc
                return finish(pc)
            if nr==47: r[2]=winner
            elif nr==64:
                key=ram_address(key)
                if key%4 or key>0xffffffff-19 or x[495]>=16: raise Skip('semaphore descriptor')
                if local<=key<=local+len(mem)-20:
                    limit,count,attr=struct.unpack_from('<III',mem,key-local+4)
                else:
                    pos=static_offset(key,20,True)
                    if pos<0 or pos+20>len(globals_data): raise Skip('semaphore descriptor')
                    limit,count,attr=struct.unpack('<III',bytes(changed.get(j,globals_data[j]) for j in range(pos+4,pos+16)))
                if attr or not 0<=count<=limit<=255 or not limit: raise Skip('semaphore bounds')
                r[2]=32+x[495]
                index=496+2*x[495]
                x[index:index+2]=limit,count
                x[495]+=1
            elif nr==41:
                if key not in priority or not 1<=r[5]<=127: raise Skip('priority domain')
                r[2],priority[key]=priority[key],r[5]
                if any(v<=priority[winner] for k,v in priority.items() if k!=winner):
                    raise Skip('reschedule')
            elif nr==50:
                if not pending or r[31]==0x4ca6e8: raise Skip('sleep context')
                pending=0
                r[2]=0
            elif 32<=key<32+x[495]:
                index=496+2*(key-32)
                r[2]=key
                if nr==66:
                    if x[index+1]==x[index]: raise Skip('full semaphore')
                    x[index+1]+=1
                elif x[index+1]: x[index+1]-=1
                elif nr==68: raise Skip('blocking wait')
                else: r[2]=MASK
            else:
                if not 4<=key<=31: raise Skip('semaphore domain')
                bit=1<<key
                r[2]=key
                if nr==66:
                    if permits&bit: raise Skip('full semaphore')
                    permits|=bit
                elif permits&bit: permits^=bit
                elif nr==68: raise Skip('blocking wait')
                else: r[2]=MASK
            traps+=1
        elif w==0x03e00008:
            if delay: raise Skip('return')
            if stack:
                resume,next_owner=stack.pop()
                if a!=resume: raise Skip('return')
            else:
                if a!=ret: raise Skip('return')
                if until_call: raise Skip('no call')
                returning=True
            target=a
        elif w&0xfc1fffff==8:
            # Only an adjacent LW from the CORE data window with no
            # outstanding writes to that word by this fixture.
            # The target has to stay in the same bounded function body.
            if (delay or not s or table_load!=(pc-4,s,a) or
                    not owner<=a<=min(funcs[owner],END-4) or a%4):
                raise Skip('unresolved JR')
            target=a
            next_owner=owner
        elif op in (2,3) or w&0xfc1fffff==0xf809:
            if delay: raise Skip('jump in delay')
            target=(w&0x3ffffff)*4 if op else a&0xffffffff
            if op!=2:
                if not op and (s==31 or target not in funcs): raise Skip('unresolved JALR')
                if target not in funcs: raise Skip('unknown call')
                r[31]=pc+8
                stack.append((pc+8,owner))
                calls+=1
                if calls==until_call:
                    if target in visited or target==pc+4: raise Skip('ambiguous stop')
                    x[1]=target
                    returning=True
            next_owner=target if target in funcs else owner
        elif (op==1 and t<4) or (op==17 and s==8 and t<4):
            if delay: raise Skip('branch')
            test=signed(a)>=0 if op==1 else bool(x[105])
            if test==bool(t&1): target=nxt+i*4
            elif t&2: nxt+=4
            else: target=nxt+4
            next_owner=owner
        elif op in (4,5,6,7,20,21,22,23):
            if delay or (op%16 in (6,7) and t): raise Skip('branch')
            take=(a==b,a!=b,signed(a)<=0,signed(a)>0)[op%16-4]
            if take: target=nxt+i*4
            elif op>=20: nxt+=4
            else: target=nxt+4
            next_owner=owner
        elif op==47 and t==24 and x[107] and not x[106]&0x18:
            # Hit invalidation on a provable miss. No DMA, fills or dirty data
            # in this fixture. A possible hit needs a separate cache model.
            line=ram_address((a+i)&0xffffffff)&~63
            if not 0x57c600<=line<0x2000000: raise Skip('cache line domain')
            slot=367+2*((line%4096)//64)
            if any(tag&0xfffff000==line&0xfffff000 for tag in x[slot:slot+2]):
                raise Skip('possible cache hit')
        elif op==47 and t in (16,20,22) and x[107] and not x[106]&0x18:
            # Clean indexed metadata only, no concurrent DMA or dirty data.
            address=(a+i)&0xffffffff
            slot=367+2*((address%4096)//64)+address%2
            if t==16: x[366]=x[slot]
            else: x[slot]=0
            budget=6144
        elif w&0xffe0ffff==0x4000e000 and t and x[107] and not x[106]&0x18:
            r[t]=signed(x[366],32)&MASK
        elif op==16 or w in (0x0f,0x40f):
            status=apply_cp0(w,r,x[106])
            if status is None: raise Skip(f'cp0.{w:08x}')
            x[106]=status
        elif op in (0,28) and f in (16,17,18,19,24,25,26,27) and h==0:
            pair=66+(2 if op else 0)
            if f in (16,18): r[d]=x[pair+(f==18)]
            elif f in (17,19): x[pair+(f==19)]=a
            else:
                num,den=(a&0xffffffff,b&0xffffffff) if f&1 else (signed(a,32),signed(b,32))
                if f in (24,25):
                    product=num*den
                    hi,lo=product>>32,product
                else:
                    if den:
                        lo=abs(num)//abs(den)
                        if (num<0)!=(den<0): lo=-lo
                    else: lo=1 if num<0 else -1
                    hi=num-den*lo
                x[pair:pair+2]=[signed(v,32)&MASK for v in (hi,lo)]
                if f in (24,25) and d: r[d]=x[pair+1]
        elif op in (8,24) or (op==0 and not h and f in (32,34,44,46)):
            bits=64 if op==24 or (op==0 and f>=44) else 32
            rhs=i if op else signed(b,bits)
            result=signed(a,bits)+(-rhs if op==0 and f in (34,46) else rhs)
            if signed(result,bits)!=result: raise Skip('signed overflow exception')
            r[t if op else d]=result&MASK
        elif op==0:
            if f in (0,2,3,4,6,7):
                shift=h if f<4 else a&31
                v=((b<<shift),0,(b&0xffffffff)>>shift,signed(b,32)>>shift)[f&3]
                r[d]=signed(v,32)&MASK
            elif f in (56,58,59,60,62,63,20,22,23):
                shift=(a&63) if f<24 else h+(32 if f>=60 else 0)
                r[d]=((b<<shift),0,b>>shift,signed(b)>>shift)[f&3]&MASK
            elif f in (10,11):
                if bool(b)==(f==11): r[d]=a
            elif f in (33,35,36,37,38,39,42,43,45,47):
                r[d]={33:signed(a+b,32),35:signed(a-b,32),36:a&b,37:a|b,38:a^b,
                      39:~(a|b),42:int(signed(a)<signed(b)),43:int(a<b),45:a+b,47:a-b}[f]&MASK
            else: raise Skip(ops[-1])
        elif op in (9,10,11,12,13,14,15,25):
            u=w&65535
            r[t]={9:signed(a+i,32),10:int(signed(a)<i),11:int(a<(i&MASK)),
                  12:a&u,13:a|u,14:a^u,15:i<<16,25:a+i}[op]&MASK
        elif op==28 and ((w&2047) in (0x2a8,0x389,0x3a9,0x488,0x4a8,0x688,0x6a8,0x6c8)
                         or (not s and (w&2047)==0x6e9)):
            # Snapshot both operands before a possibly aliasing write.
            lhs=struct.pack('<QQ',a,x[34+s])
            rhs=struct.pack('<QQ',b,x[34+t])
            sub=w&2047
            if sub==0x2a8: result=bytes(255 if l==v else 0 for l,v in zip(lhs,rhs))
            elif sub==0x389: result=rhs[:8]+lhs[:8]
            elif sub==0x3a9: result=lhs[8:]+rhs[8:]
            elif sub==0x6e9: result=rhs[:2]*4+rhs[8:10]*4
            elif sub==0x6c8: result=rhs[::2]+lhs[::2]
            else:
                start=8 if sub in (0x4a8,0x6a8) else 0
                width=4 if sub in (0x488,0x4a8) else 1
                result=b''.join(rhs[j:j+width]+lhs[j:j+width] for j in range(start,start+8,width))
            if d: r[d],x[34+d]=struct.unpack('<QQ',result)
        elif op==28 and (w&2047) in (0x4a9,0x4e9,0x489,0x4c9):
            left=a|(x[34+s]<<64)
            right=b|(x[34+t]<<64)
            v={0x4a9:left|right,0x4e9:~(left|right),0x489:left&right,0x4c9:left^right}[w&2047]
            if d: r[d],x[34+d]=v&MASK,(v>>64)&MASK
        elif op==28 and w&2047==4 and not t:
            # PLZCW counts repetitions after the sign bit in each word.
            words=struct.unpack('<ii',a.to_bytes(8,'little'))
            r[d]=sum((31-(~v if v<0 else v).bit_length())<<(32*j) for j,v in enumerate(words))
        elif op==28 and apply_mmi(w,x,r): pass
        elif op in (30,31):
            p=ram_address((a+i)&0xfffffff0)-local
            if 0<=p<=len(mem)-16:
                if op==31: struct.pack_into('<QQ',mem,p,b,x[34+t])
                elif t: r[t],x[34+t]=struct.unpack_from('<QQ',mem,p)
            else:
                p=static_offset(p+local,16,x[107])
                if not 0<=p<=len(globals_data)-16: raise Skip('memory domain')
                if op==31:
                    for j,v in enumerate(struct.pack('<QQ',b,x[34+t]),p):
                        if v==globals_data[j]: changed.pop(j,None)
                        else: changed[j]=v
                elif t:
                    payload=bytes(changed.get(j,globals_data[j]) for j in range(p,p+16))
                    r[t],x[34+t]=struct.unpack('<QQ',payload)
        elif op in (26,27,34,38,42,44,45,46):
            width=8 if op in (26,27,44,45) else 4
            p=ram_address((a+i)&0xffffffff)-local
            outside=not 0<=p<len(mem)
            if outside:
                p=static_offset((p+local)&-width,width,x[107])+p%width
                if not 0<=p<=len(globals_data)-1 or (p|width-1)>=len(globals_data): raise Skip('memory domain')
            left=op in (26,34,42,44)
            off=p%width
            lane=bytearray(b.to_bytes(8,'little'))
            for j in (range(off+1) if left else range(off,width)):
                k=j-off+(width-1 if left else 0)
                pos=p-off+j
                if op>=40:
                    if not outside: mem[pos]=lane[k]
                    elif lane[k]==globals_data[pos]: changed.pop(pos,None)
                    else: changed[pos]=lane[k]
                else: lane[k]=changed.get(pos,globals_data[pos]) if outside else mem[pos]
            if op<40: r[t]=signed(int.from_bytes(lane,'little'),8*width)&MASK
        elif op in (32,33,35,36,37,39,40,41,43,49,55,57,63):
            n={32:1,33:2,35:4,36:1,37:2,39:4,40:1,41:2,43:4,49:4,55:8,57:4,63:8}[op]
            p=ram_address((a+i)&0xffffffff)-local
            region=mem
            if p<0 or p+n>len(mem):
                p=static_offset(p+local,n,x[107])
                region=globals_data
            if p<0 or p+n>len(region) or p%n: raise Skip('memory domain')
            if op in (40,41,43,57,63):
                payload=(x[70+t] if op==57 else b).to_bytes(8,'little')[:n]
                if region is mem: mem[p:p+n]=payload
                else:
                    for j,v in enumerate(payload,p):
                        if v==region[j]: changed.pop(j,None)
                        else: changed[j]=v
            else:
                payload=region[p:p+n]
                if region is globals_data and changed:
                    payload=bytes(changed.get(j,region[j]) for j in range(p,p+n))
                v=int.from_bytes(payload,'little',signed=op in (32,33,35))
                if op==35 and region is globals_data and p+4<=0xa2d7c and (
                        not changed or not any(j in changed for j in range(p,p+4))):
                    table_load=(pc,t,v&MASK)
                if op==49: x[70+t]=v
                else: r[t]=v&MASK
        elif op==17 and apply_fp(w,x,r): pass
        else: raise Skip(ops[-1])
        r[0]=0
        if delay:
            nxt,target=target,None
            if returning:
                return finish(nxt)
            owner=next_owner
        pc=nxt
    raise Skip('budget')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pc',type=lambda x:int(x,16))
    parser.add_argument('--seed',type=int)
    parser.add_argument('--edges',type=Path,help='Historical JALR evidence for conditional receiver fixtures')
    parser.add_argument('--calls',nargs='?',const=1,default=0,type=int,choices=range(1,33),
                        help='Stop after the Nth dynamic JAL or resolved JALR delay slot (default 1)')
    args=parser.parse_args()
    exe=build/'pal_diff.exe'
    raw=(build/'core-local.bin').read_bytes()
    if struct.unpack_from('<II',raw,4703972)!=(0x57c600,0xa2d7c): raise ValueError('CORE data segment')
    globals_data=memoryview(raw)[4703980:4703980+0xa2d7c]
    snapshot=build/'skin-ram.bin'
    captured=snapshot_data(snapshot)
    expanded=captured+bytes(LOCAL-ARENA+0x4000)
    sites=set()
    if args.edges and args.calls==1:
        with args.edges.open(encoding='utf-8-sig') as f:
            sites={int(e['source'],16) for e in csv.DictReader(f,delimiter='\t')
                   if e['kind']=='jalr' and int(e['target'],16)==0x383800}
        # Check the LUI/ADDIU/SW sequence, slot adjustment and original table.
        for pc,word in ((0x38370c,0x3c03005d),(0x383714,0x24638a38),(0x38371c,0xae030028),
                        (0x383710,0x3c02005b),(0x383718,0x244581c0),(0x383720,0x24a30010),
                        (0x38374c,0xae230000)):
            if struct.unpack_from('<I',raw,308+pc-BASE)[0]!=word: raise ValueError(f'constructor {pc:x}')
        for region in (captured,globals_data):
            if struct.unpack_from('<II',region,0x5c8a48-0x57c600)!=(0,0x383800):
                raise ValueError('Receiver slot changed')
    if args.seed==17 and not sites: parser.error('seed 17 requires --calls and --edges')
    code=memoryview(raw)[308:308+END-BASE].cast('I')
    db=sqlite3.connect((root/'FUNCTIONS.db').as_uri()+'?mode=ro',uri=True)
    funcs={p:l for p,l in db.execute("select addr,last from functions where image='core' order by addr")
           if BASE<=p<END and not p%4}
    definitions=set()
    receivers={}
    for pc,obj,*_ in collect(set(funcs),0x2000000):
        if obj<CAP_END or obj>=HEAP: receivers.setdefault(pc,obj)
    for path in [*build.glob('core*.inc'),*build.glob('core*.inc.*.cpp')]:
        definitions.update(int(m,16) for m in re.findall(rb'\bvoid run_([0-9a-f]+)\(Machine& \w+\)\s*\{',path.read_bytes()))
    skipped=Counter()
    tested=Counter()
    instructions=Counter()
    exclusions={}
    failures=[]
    with tempfile.TemporaryDirectory(dir=build) as temp:
        inp,out,linked=[Path(temp)/name for name in ('input','output','linked')]
        inp.touch()
        cmd=[exe,inp,out,linked,build/'core-local.bin']
        subprocess.run(cmd,check=True)
        fast={int(v,16) for v in linked.read_text().split()}
        native={int(v,16) for v in re.findall(rb'\?run_([a-f0-9]+)@@', (build/'pal_diff.map').read_bytes())}
        if not fast<=native: raise RuntimeError('invalid linker map')
        paths=funcs | linked_leaves(code,funcs,native)
        fixtures={}
        members={}
        if sites:
            from PalVirtualFixtures import generate
            from PalExtraFixtures import generate_members
            fixtures=generate(args.edges,code,funcs,expanded)
            members=generate_members(args.edges,code,funcs,expanded)
        if args.pc is not None and args.pc not in funcs: parser.error('unknown CORE function')
        queues=[[],[],[]]
        thread_cases=Counter()
        extra=Counter()
        indirect=Counter()
        receiver_hits={}
        virtual_hits={}
        member_hits={}
        siblings={}
        signatures=set()
        if sites and args.calls==1:
            for site in sites:
                i=(site-BASE)//4
                signatures.add(tuple(code[i-2:i+2]))
        def batch(jobs):
            use_snapshot=jobs[0][1] in SNAP_SEEDS
            flow='00.0c' in jobs[0][4]
            runner=[build/'coretest.exe','--pal-flow-diff',*cmd[1:]] if flow else cmd
            payload=b''.join(j[2] for j in jobs)
            inp.write_bytes(payload)
            try:
                subprocess.run(runner+([snapshot] if use_snapshot else []),check=True,timeout=60)
            except (subprocess.CalledProcessError,subprocess.TimeoutExpired) as exc:
                before=len(failures)
                if len(jobs)>1:
                    mid=len(jobs)//2
                    batch(jobs[:mid])
                    batch(jobs[mid:])
                if len(failures)==before:
                    pc,seed=jobs[0][:2]
                    path=build/('pal-repro-'+hashlib.sha256(payload).hexdigest()+'.bin')
                    if not path.exists(): path.write_bytes(payload)
                    failures.append(dict(pc=f'{pc:x}',seed=seed,error=type(exc).__name__,
                        exit_code=getattr(exc,'returncode',None),vectors=len(jobs),replay=path.name,snapshot=use_snapshot,flow=flow))
                jobs.clear()
                return
            results=out.read_bytes()
            if len(results)!=len(jobs)*FMT.size: raise RuntimeError('invalid output size')
            for idx,(pc,seed,data,expected,ops) in enumerate(jobs):
                got=results[idx*FMT.size:(idx+1)*FMT.size]
                if got!=expected:
                    for field,a,b in zip(FIELDS,FMT.unpack(expected),FMT.unpack(got)):
                        if a!=b:
                            if field=='memory':
                                pos=next(i for i in range(1024) if a[i]!=b[i])
                                field,a,b=f'ram+{pos:x}',a[pos],b[pos]
                            failures.append(dict(pc=f'{pc:x}',seed=seed,field=field,expected=a,actual=b))
                            break
                else:
                    tested[f'{pc:x}']+=1
                    if use_snapshot: extra[f'{pc:x}']+=1
                    if flow: thread_cases[f'{pc:x}']+=1
                    if '00.09' in ops: indirect[f'{pc:x}']+=1
                    if seed==16: receiver_hits[f'{pc:x}']=hex(receivers[pc])
                    if seed in (17,18): virtual_hits[f'{pc:x}']=hex(FMT.unpack(expected)[33]-8)
                    if seed==30: member_hits[f'{pc:x}']=hex(FMT.unpack(expected)[33]-8)
                    if seed==31: siblings[f'{pc:x}']=hex(FMT.unpack(expected)[33]-8)
                    instructions.update(ops)
            jobs.clear()
        for pc in ([args.pc] if args.pc is not None else funcs):
            reasons=Counter()
            seeds=(0,7,8,9) if args.calls else range(12 if pc==0x47b790 else 10)
            baseline=False
            matched_virtual=False
            snapshot_pass=False
            for seed in ([args.seed] if args.seed is not None else (*seeds,*SNAP_SEEDS)):
                extended=seed in SNAP_SEEDS
                if extended and baseline: break
                if seed>=21 and snapshot_pass: break
                if seed==30 and pc not in members: continue
                if seed==31 and not signatures: continue
                if seed==17 and (not sites or not any(pc<=site<=funcs[pc] for site in sites)): continue
                if seed==18 and (pc not in fixtures or matched_virtual): continue
                if pc not in native: reasons['absent dispatch']+=1; continue
                try:
                    data=initial(pc,seed)
                    if seed==16:
                        if pc not in receivers: raise Skip('no receiver candidate')
                        state=list(FMT.unpack(data))
                        state[6]=receivers[pc]
                        data=FMT.pack(*state)
                    if seed==18: data=fixtures[pc][0]
                    if seed==30: data=members[pc][0]
                    scenario=1+seed%3 if extended else 0
                    trail=[] if seed==31 else None
                    expected,ops=reference(code,data,paths,args.calls,expanded if extended else globals_data,trail,scenario)
                    if seed==31:
                        res=FMT.unpack(expected)
                        site=res[33]-8
                        if (site in sites or res[0]!=0x383800 or res[6]!=LOCAL+64 or
                            len(trail)<5 or trail[-2][0]!=site or
                            tuple(w for _,w,_ in trail[-4:]) not in signatures or
                            trail[-4][2]!=0x5c8a48 or trail[-3][2]!=0x5c8a4c or
                            not any(w>>26==35 and addr==LOCAL+104 for _,w,addr in trail[:-4])):
                            raise Skip('conditional receiver mismatch')
                    if '00.0c' in ops:
                        state=list(FMT.unpack(data))
                        state[107]|=scenario<<8
                        data=FMT.pack(*state)
                    if seed==18:
                        result=FMT.unpack(expected)
                        if (result[33]-8,result[0],result[6])!=fixtures[pc][1:]: raise Skip('receiver mismatch')
                    if seed==30:
                        result=FMT.unpack(expected)
                        if (result[33]-8,result[0],result[6])!=members[pc][1:]: raise Skip('member mismatch')
                    if seed==17:
                        result=FMT.unpack(expected)
                        if result[33]-8 not in sites or result[0]!=0x383800 or result[6]!=LOCAL+64:
                            raise Skip('unmatched receiver')
                    if args.calls: data=data[:4]+expected[4:8]+data[8:]
                except Skip as e:
                    reasons[str(e)]+=1
                    continue
                if not extended: baseline=True
                else: snapshot_pass=True
                if seed==17: matched_virtual=True
                jobs=queues[2 if '00.0c' in ops else extended]
                jobs.append((pc,seed,data,expected,ops))
                if len(jobs)==4096: batch(jobs)
            skipped.update(reasons)
            if reasons: exclusions[f'{pc:x}']=reasons
        for jobs in queues:
            if jobs: batch(jobs)
    for f in failures: tested.pop(f['pc'],None)
    report=dict(identified=len(funcs),fast_entries=len(fast.intersection(funcs)),generated_entries=len(definitions.intersection(funcs)),
                linked_entries=len(native.intersection(funcs)),verified_entries=len(tested),
                pending=len(funcs)-len(tested),passing_vectors=sum(tested.values()),differences=len(failures),
                core_sha256=hashlib.sha256(raw).hexdigest(),exe_mtime=exe.stat().st_mtime_ns)
    report['scope']=f'call_{args.calls}' if args.calls>1 else 'first_call' if args.calls else 'return'
    report.update(snapshot_sha256=hashlib.sha256(captured).hexdigest(),
                  flow_mtime=(build/'coretest.exe').stat().st_mtime_ns,
                  thread_entries=len(thread_cases),thread_vectors=sum(thread_cases.values()),
                  conditional_virtual_vectors=len(virtual_hits),
                  conditional_member_vectors=len(member_hits),
                  conditional_sibling_vectors=len(siblings),
                  receiver_vectors=len(receiver_hits),jalr_vectors=sum(indirect.values()),
                  snapshot_entries=len(extra.keys() & tested.keys()),snapshot_vectors=sum(extra.values()))
    if args.pc is not None: print('excluded:',dict(skipped))
    print(json.dumps(report))
    if failures: print(failures[0])
    if args.pc is None and args.seed is None:
        stem='pal-diff-calls' if args.calls else 'pal-diff'
        if args.calls>1: stem+=f'-{args.calls}'
        with (build/(stem+'-coverage.tsv')).open('w') as stream:
            print('pc','definition','linked','passing_vectors','excluded_vectors','failed_vectors',sep='\t',file=stream)
            failed=Counter(f['pc'] for f in failures)
            for p in funcs:
                key=f'{p:x}'
                print(key,int(p in definitions),int(p in native),tested[key],
                      json.dumps(exclusions.get(key,{})),failed[key],sep='\t',file=stream)
        (build/(stem+'.json')).write_text(json.dumps(dict(**report,verified=tested,failures=failures,receivers=receiver_hits,virtual_sites=virtual_hits,
            thread_cases=thread_cases,member_sites=member_hits,sibling_sites=siblings,skipped_vectors=skipped,instructions=instructions),indent=2))
    if failures or not tested: raise SystemExit(1)

if __name__=='__main__': main()

"""Additional conditional ABI vectors for the PAL differential runner.

These are synthetic arguments. The runner must still reject unsupported
addresses and instruction paths, and they imply no game-level object validity.
"""
import csv
import struct

EXTRA_SEEDS = (24,25,26,27,28,29,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,
               50,51,52,53,54)


def extra(seed,r,fp,local,arena):
    """Initialize a0..a3, t0..t3 and one private KiB, retaining GP and SP."""
    if seed not in EXTRA_SEEDS:
        raise ValueError('Unknown PAL fixture')
    fp[:] = [(123+i%10)<<23 for i in range(32)]
    r[4:12] = [local+offset for offset in (64,256,448,640,832,864,896,928)]
    if seed==24:
        # A shared pointee inside the local buffer, including repeated links.
        return struct.pack('<I',local+512)*256
    if seed in (50,51):
        # A sign-extended -1 argument exercises negative scalar checks.
        # It is never mapped as guest memory. Any dereference is excluded.
        r[4:12]=[0]*8
        if seed==51: r[4]=local+64
        r[4+seed-50]=(1<<64)-1
        return struct.pack('<I',local+512)*256
    if seed==52:
        # A nullable leading field followed by links to the next record.
        return struct.pack('<256I',*(local+((4*i+32)%1024) if i%4 else 0
                                    for i in range(256)))
    if seed in (53,54):
        # Alternating signed unit registers against repeated vector inputs.
        fp[:] = [0xbf800000 if j%2 else 0x3f800000 for j in range(32)]
        if seed==53:
            return struct.pack('<4I',0xbf800000,0x3f800000,0x3f800000,0x3f800000)*64
        return struct.pack('<I',0x40000000)*256
    if seed==25:
        # Independent powers of two throughout the argument data.
        return struct.pack('<256I',*((128+i%5)<<23 for i in range(256)))
    if seed in (26,27):
        # Adjacent 32-bit pointer and scalar fields, both possible orders.
        r[6:8] = [0,0]
        r[8:12] = [local+640,local+832,0,0]
        pair = (arena+0x1000,0) if seed==26 else (0,arena+0x1000)
        return struct.pack('<2I',*pair)*128
    if seed==28:
        r[5:12] = [0]*7
    if seed==29:
        r[4:12] = [local+512]+[1]*7
    if seed==34:
        # Eight independent zero-initialized pages, including t0..t3.
        r[4:12] = [arena+0x1000+i*0x1000 for i in range(8)]
        return bytes(1024)
    if seed==35:
        # One pointer at +4 in each 16-byte record.
        return struct.pack('<4I',0,local+512,0,0)*64
    if seed==40:
        # A ring of 32-byte records. Each word points to the same field
        # in the following record; the last links back to the first.
        return struct.pack('<256I',*(local+((4*i+32)%1024) for i in range(256)))
    if seed==41:
        return struct.pack('<4I',local+512,0,0,0)*64
    if seed==42:
        r[4:12]=[0,local+256,local+448,local+640,0,0,0,0]
    if seed==43:
        r[4:12]=[local+64,0,local+128,0,local+384,local+512,0,0]
    if seed in (44,45,46):
        # Dyadic fractions and exact powers of two. Pairwise sign changes
        # avoid forcing equal or cancelling operands in every FP lane.
        phase = seed-44
        fp[:] = [((125+(j*3+phase)%7)<<23) | (((j+phase)%2)<<31) for j in range(32)]
        return struct.pack('<256I',*(((125+(j+phase)%7)<<23) | (((j//2)%2)<<31)
                                    for j in range(256)))
    if seed in (47,48,49):
        # Null optional arguments surrounding an array or record pointer.
        r[4:12] = {
            47: [local+64,0,local+256,local+448,0,0,0,0],
            48: [0,0,local+256,0,0,0,0,0],
            49: [local+64,arena+0x1000,0,arena+0x3000,0,0,0,0],
        }[seed]
        return struct.pack('<I',arena+0x4000)*256
    if seed in (36,37,38,39):
        # Mixed nullable, scalar and pointer arguments. All indirections
        # remain in the local fixture, and may refer back to a shared node.
        r[4:12] = {
            36: [local+64,0,1,1,local+256,1,0,0],
            37: [local+64,local+256,0,0,0,0,0,0],
            38: [0,local+64,0,local+256,local+512,local+640,0,0],
            39: [local+64,1,local+128,0,local+384,local+512,0,0],
        }[seed]
        return struct.pack('<I',local+512)*256
    return struct.pack('<I',arena+0x1000)*256


def generate_members(edges,code,funcs,expanded):
    """Direct C++ member descriptors from CORE, up to the JALR delay slot.

    Intersect observed edges with the original negative-index descriptor
    format. Reject nonzero receiver adjustments, indirect slots and changed
    records. The remaining receiver is synthetic. Never call its method.
    """
    from DiffPal import BASE, FMT, Skip, build, initial, reference
    observed={}
    with edges.open(encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream,delimiter='\t'):
            if row['kind']!='jalr':
                continue
            site,target=(int(row[k],16) for k in ('source','target'))
            pc=site-0x60
            if pc not in funcs or target not in funcs or site+4>funcs[pc]:
                continue
            # Move a1 to a3, load signed index, branch if negative.
            # The direct branch reads target then adjustment from a3.
            expected={4:0x00a0382d,0x10:0x84e80006,0x14:0x0500000a,
                      0x40:0x8ce60008,0x44:0x84e30004,
                      0x60:0x00c0f809,0x64:0x00822021}
            if all(code[(pc-BASE+k)//4]==word for k,word in expected.items()):
                observed.setdefault(target,set()).add(pc)
    if not observed:
        return {}
    raw=(build/'core-local.bin').read_bytes()
    data=memoryview(raw)[4703980:4703980+0xa2d7c]
    fixtures={}
    for pos in range(0,len(data)-11,4):
        adj,index,target=struct.unpack_from('<hhI',data,pos+4)
        if target not in observed or adj or index!=-1 or data[pos:pos+12]!=expanded[pos:pos+12]:
            continue
        ptr=0x57c600+pos
        for pc in sorted(observed[target]):
            if pc in fixtures:
                continue
            state=list(FMT.unpack(initial(pc,12)))
            state[7]=ptr
            blob=FMT.pack(*state)
            trail=[]
            try:
                out,_=reference(code,blob,funcs,1,expanded,trail)
            except Skip:
                continue
            result=FMT.unpack(out)
            site=pc+0x60
            if (result[0],result[33]-8,result[6])!=(target,site,state[6]):
                continue
            reads=[(at-pc,addr) for at,w,addr in trail if w>>26 in (33,35)]
            if reads!=[(0x10,ptr+6),(0x40,ptr+8),(0x44,ptr+4)]:
                continue
            if [step[0] for step in trail[-2:]]==[site,site+4]:
                fixtures[pc]=blob,site,target,state[6]
    return fixtures

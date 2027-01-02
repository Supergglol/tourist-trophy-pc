"""Build isolated native checks from the generated PAL labels. Run after ResolvePalIndirect."""
from pathlib import Path
import csv, re, struct
from InventoryPal import build,units

def rows(name):
    with (build/(name+'.tsv')).open(encoding='ascii') as f:
        return list(csv.DictReader(f,delimiter='\t'))

pending={int(r['pc'],16) for r in rows('pal-indirect-resolution') if r['status']=='pending'}
fixtures=rows('pal-indirect-snapshots')+rows('pal-indirect-stack')+rows('pal-indirect-branches')+rows('pal-indirect-follow')
image=(build/'core-local.bin').read_bytes()
graph=rows('pal-cfg')
constructors=rows('pal-constructor-targets')
heap=rows('pal-heap-targets')
for r in heap:
    prev=int(r['start'],16)-4
    branch=struct.unpack_from('<I',image,308+prev-0x100000)[0]
    if branch>>26 in (4,5):
        # Enter the translated branch with explicit fallthrough inputs.
        rs,rt=branch>>21&31,branch>>16&31
        if not rs or int(r['reg'],16) in (rs,rt):raise ValueError(r)
        r['start']=f'{prev:x}'
        r['guard']=f's.lo[{rs}]={int(branch>>26==4)};'
        if branch==0x14620003 and prev+32==int(r['pc'],16):
            r['fork']=True
def sequence(r):
    p=int(r['start'],16)
    if p==0x10c5fc: p-=4 # BEQ and its LUI delay slot are emitted together
    while p<=int(r['pc'],16):
        yield p
        w=struct.unpack_from('<I',image,308+p-0x100000)[0]
        p+=8 if w>>26 in (4,5,20) else 4
need=pending.copy()
def word(pc):
    return struct.unpack_from('<I',image,308+pc-0x100000)[0]

# Chain an accessor returning an embedded object into the next virtual call.
# Require the original accessor and both delay slots, not a computed return.
chain={}
streams={}
factory={}
for row in rows('pal-indirect-resolution'):
    pc=int(row['pc'],16)
    if pc not in pending:continue
    if row['expression']=='member:0/44' and word(pc-28)==0x0040f809:
        if [word(pc+i) for i in range(-20,8,4)]!=[
            0x0040282d,0x8ca30000,0x24630040,0x84640000,0x8c620004,0x0040f809,0x00a42021]:continue
        if word(0x303690)!=0x03e00008 or word(0x303694)!=0x24822b80:raise ValueError('accessor')
        chain[pc-28]=pc
        need.add(0x303690)
        need.update(range(pc-20,pc+4,4))
    if row['expression']=='member:30/14':
        reg=(word(pc-44)>>21)&31
        if reg not in (16,18) or word(pc-44)!=(0x8c020030|(reg<<21)):continue
        if word(pc+4)!=(0x42021|(reg<<21)):continue
        streams[pc]=reg
        need.update(range(pc-44,pc+4,4))
    if row['expression']=='member:974/c':
        reg=(word(pc+4)>>21)&31
        if not 16<=reg<=23:continue
        # Find the saved copy of the factory result, including copies in
        # another JAL's delay slot. Intervening callees must preserve it.
        source=next((p for p in range(pc-4,pc-0x1000,-4)
                     if word(p)==(0x0040002d|(reg<<11))),None)
        if source is None:continue
        call=next((p for p in range(source-8,source-32,-4)
                   if word(p)==(0x0c000000|(0x26e748>>2))),None)
        if call is None:continue
        if any(word(p)>>26==3 for p in range(call+8,source-4,4)):continue
        if word(0x26e7bc)!=(0x0c000000|(0x274248>>2)) or word(0x26ea38)!=0x0240102d:raise ValueError('factory')
        start=pc-20 if word(pc-20)==(0x8c020974|(reg<<21)) else pc-16
        if word(start)!=(0x8c020974|(reg<<21)) or word(pc+4)!=(0x42021|(reg<<21)):continue
        if word(pc-20)!=0x24050003 and word(pc-16)!=0x24050003:continue
        factory[pc]=(reg,start)
        need.update(range(start,pc+4,4))
from PalTableFixtures import collect
excluded={int(r['pc'],16) for r in fixtures}|{int(r['source'],16) for r in rows('ee-field-local.edges')}
table_tests=collect(rows,image,pending-excluded)
for _,pc in table_tests:
    need.update(range(pc-16,pc+4,4))
for r in fixtures:
    need.update(sequence(r))
for r in graph+constructors+heap:
    need.update(sequence(r))
for r in heap:
    r['hops']=[tuple(int(v,16) for v in h.split(',')) for h in r['path'].split()]
    for c,m,src,save,arg,reg in r['hops']:
        need.update((c,save))
        need.update(range(m,c,4))
# Formatter stores the callback argument in its own frame. One additional
# caller forwards a dynamic a0, so these constants are not exhaustive.
formats={}
origins=[(0x500934,0x50093c,0x500944),(0x500970,0x50097c,0x50098c),
         (0x5009c4,0x5009d0,0x5009e0),(0x500a48,0x500a54,0x500a64),
         (0x500ac8,0x500ad4,0x500ae4)]
for hi,lo,call in origins:
    if word(hi)!=0x3c040050 or word(lo)>>16!=0x2484 or word(call)!=0x0c13fec4:
        raise ValueError('formatter origin')
    dst=0x500000+(word(lo)&65535)
    if dst not in (0x500828,0x500880,0x5008a8):raise ValueError(dst)
    formats[dst]=(hi,lo,0x4ffb4c)
if word(0x4ffb4c)!=0xafa40044:raise ValueError('callback spill')
for seq in formats.values():need.update(seq)
tails={}
for pc in sorted(pending):
    if 0x5003b0<=pc<=0x5007e8 and word(pc)==0x0060f809:
        start=pc-4 if word(pc-4)==0x8fa30044 else pc-8
        if word(start)!=0x8fa30044 or (start==pc-8 and word(pc-4)!=0x7fa70060):
            raise ValueError(pc)
        tails[pc]=list(range(start,pc+4,4))
        need.update(tails[pc])
# Object array at owner + 0x170 + row*0x1b4. The consumer keeps
# owner + row*0x1b4 + 0x10 in s0. Check the constructor call order
# and the vptr materialization independently of the dispatch suffix.
objects={}
calls=[p for p in range(0x224cc0,0x224eb0,4)
       if word(p)>>26==3 and word(p)!=0x0c1445d6]
tables=(0x6b00,0x6c90,0x6de8,0x70d8,0x7388,0x7230,0x74e0,
        0x78e8,0x7638,0x6f40,0x7790,0x7a40,0x7b98,0x7cf0)
for i,(call,low) in enumerate(zip(calls,tables,strict=True)):
    pc=0x225548+28*i
    ctor=word(call)*4&0xfffffff
    seq=[next(p for p in range(ctor,ctor+64,4) if word(p)==op)
         for op in (0x3c03005b,0x24630000|low,0xae030000)]
    if seq!=sorted(seq) or word(pc-20)!=0x8e050160+i*4:raise ValueError(pc)
    if word(seq[-1]-4)>>26==3:seq[-1]-=4 # store in JAL delay slot
    if pc in pending:
        objects[pc]=(seq,0x5b0000+low,0x160+i*4)
        need.update(seq)
        need.update(range(pc-20,pc+4,4))
# Name lookup wrappers return a matching record or zero. Derive the
# record width from the end-pointer calculation inside each wrapper.
lookups={}
for pc in sorted(pending):
    if not 0x332e0c<=pc<=0x33cf3c or word(pc)!=0x0040f809:continue
    offsets=[word(p)&65535 for p in (pc-4,pc-8) if word(p) in (0x8c420004,0x8c420008)]
    if len(offsets)!=1:continue
    offset=offsets[0]
    calls=[p for p in range(pc-40,pc,4) if word(p)>>26==3 and word(p-4)==0x3c050058]
    if len(calls)!=1:continue
    call=calls[0]
    fn=word(call)*4&0xfffffff
    if word(call+4)>>16!=0x24a5 or word(fn+12) not in (0x68040,0x680c0):continue
    stride=12 if word(fn+12)==0x68040 else 8
    if stride==12 and (word(fn+16),word(fn+24))!=(0x02068021,0x108080):raise ValueError(fn)
    if stride==8 and word(fn+16)!=0x00508021:raise ValueError(fn)
    count,=[word(p)&65535 for p in range(call-52,call-8,4) if word(p)>>16==0x2406]
    base=0x580000+(word(call+4)&65535)
    guard,=[p for p in range(call+8,pc,4) if word(p)>>16==0x1040]
    seq=[guard,*range(guard+8,pc+4,4)]
    if not 1<=count<=32 or offset>=stride or (0x8c420000|offset) not in map(word,seq):raise ValueError(pc)
    lookups[pc]=(seq,range(base,base+stride*count,stride),offset)
    need.update(seq)
# Two receivers in the same caller. Track their saved aliases, including
# the argument forwarded to a helper. Only test the non-null allocation path.
paired={}
def pair(pc,field,reg,extra=()):
    if pc not in pending:return
    if field==0x134:
        table=0x5bb118
        setup=[0x10df2c,0x10df30,0x262e84,0x262ea0,0x262ea8,0x262eac]
    else:
        table=0x5bac10
        setup=[0x10dfac,0x10dfb8,0x263e44,0x263e68,0x263e78,0x263e7c,0x10dfc4]
    start=next((p for p in range(pc-16,pc-28,-4)
                if word(p)&0xffe0ffff==0x8c000000|(reg<<21)|field),None)
    if not start or word(pc+4)!=(reg<<21)|0x42021:raise ValueError(pc)
    slot=(word(pc-12)&65535)+4
    seq=setup+list(extra)+list(range(start,pc+4,4))
    if word(start-4)==0x10400008:seq[seq.index(start)]=start-4
    paired[pc]=(table,field,reg,slot,seq)
    need.update(seq)
for pc in sorted(pending):
    if 0x10dfd8<=pc<=0x10e784 and word(pc-16)==0x8e630134:pair(pc,0x134,19)
    if 0x26e748<=pc<=0x26ea38 and word(pc+4)==0x02242021:
        pair(pc,0x134,17,(0x10df5c,0x26e750))
for pc in (0x10e04c,0x10e3a8,0x10e3ec):pair(pc,100,22)
for pc in (0x10e148,0x10e164,0x10e1ec,0x10e2a0,0x10e2bc,0x10e354,0x10e598,0x10e73c):pair(pc,100,18)
pair(0x10e440,100,16,(0x10e398,))
pair(0x10e998,100,16,(0x10e070,0x10e944))
def continuation(pc,slot,path,source=0x10dfd8):
    table,field,reg,_,origin=paired[source]
    seq=origin[:6 if field==0x134 else 7]+path
    paired[pc]=(table,field,reg,slot,seq)
    need.update(seq)
continuation(0x10e784,12,[0x10e76c,*range(0x10e774,0x10e788,4)])
continuation(0x10e5e8,0x34c,[0x10e5c4,0x10e5c8,*range(0x10e5dc,0x10e5ec,4)],0x10e164)
need.update((0x10e5d0,0x10e5d8))
for pc,start in [(0x10ea7c,0x10ea68),(0x10eab0,0x10ea94),(0x10eaf4,0x10eae4)]:
    continuation(pc,0x14 if pc==0x10eaf4 else 0x64,[0x10e058,0x10e05c,0x10e9d0,*range(start,pc+4,4)])
for pc in (0x10f268,0x10f32c):
    continuation(pc,0x64,[0x10e174,0x10eda8,0x10edec,0x10ee18,0x10f0a8,*range(pc-20,pc+4,4)])
for pc in (0x10f4c4,0x10f5fc,0x10f6bc):
    path=[0x10e174,0x10eda8,0x10f064,0x10f068,0x10f3d8]
    if pc!=0x10f4c4:path.extend((0x10f420,0x10f550))
    continuation(pc,0x64,path+list(range(pc-28,pc+4,4)))
# Stack objects passed from a constructor to a helper. Keep the actual
# stack address calculations, JAL delay slots and vptr installation.
stack_paths={}
def stack_object(call,save,sites):
    ctor_call=call-12 if word(call-4)==0x27a30010 else call-8
    ctor=(word(ctor_call)&0x3ffffff)*4
    if word(ctor_call)>>26!=3 or word(ctor+20)!=0x3c03005c or word(ctor+28)>>16!=0x2463:
        raise ValueError(call)
    table=0x5b0000+(word(ctor+28)&65535)
    prefix=[ctor_call-4,ctor_call,ctor+12,ctor+20,ctor+28,ctor+32]
    if ctor_call==call-12:
        if word(ctor_call-4)!=0x27a20010:prefix[0]-=4
        prefix.append(call-4)
    prefix.extend([call,save])
    for pc,start,slot in sites:
        if pc not in pending:continue
        seq=prefix+list(range(start,pc+4,4))
        if start==0x10b550:seq[seq.index(start)]=start-4
        stack_paths[pc]=(table,slot,seq)
        need.update(seq)
stack_object(0x10af64,0x10b534,[(0x10b560,0x10b550,0x9c),(0x10b584,0x10b574,0x5c),
                               (0x10b5a0,0x10b58c,0x1c),(0x10b5d0,0x10b5b4,0x54)])
stack_object(0x10d81c,0x10dbf0,[(0x10dc28,0x10dc0c,0x9c),(0x10dc50,0x10dc40,0x9c),
                               (0x10dc70,0x10dc5c,0x54),(0x10dc98,0x10dc84,0x24)])
stack_object(0x10f7bc,0x10fdc4,[(0x10fdfc,0x10fdec,0x9c),(0x10fe24,0x10fe10,0x54)])
stack_object(0x1100b8,0x1103e8,[(0x110410,0x110400,0x9c)])
stack_object(0x110a74,0x1110c8,[(0x1110f0,0x1110e0,0x9c),(0x111110,0x111100,0x9c)])
stack_object(0x1114c8,0x111800,[(0x111828,0x111818,0x9c)])
import PalStackReceivers
import PalBoundedTables
import PalArrayPaths
array_paths=PalArrayPaths.collect(need)
bounded=PalBoundedTables.collect(word,pending,image,need)
receiver_paths=PalStackReceivers.collect(word,pending,need)
# Ctor installation and transport through stack slots / saved registers.
# Omitted helper calls must respect the ABI and preserve the table.
def owner_paths(table,setup,cases):
    for pc,offset,tail in cases:
        if pc not in pending:continue
        seq=setup+tail
        paired[pc]=(table,100,0,offset,seq)
        need.update(seq)
manager=[0x1a1870,0x1a187c,0x1a1880,0x1d09f8,0x1d0a30,0x1d0a40,0x1d0a44,0x1a1888]
handoff=[0x1a1924,0x1a1928,0x1d1298]
owner_paths(0x5b48c0,manager,[
    (0x1a19d4,12,[0x1a19b8,0x1a19bc,*range(0x1a19c4,0x1a19d8,4)]),
    (0x1d12f4,20,handoff+list(range(0x1d12b0,0x1d12f8,4))),
    (0x1d130c,36,handoff+list(range(0x1d12fc,0x1d1310,4))),
    (0x1d1324,0x2d4,handoff+list(range(0x1d1314,0x1d1328,4)))])
owner_paths(0x5b1318,[0x1a1b94,0x1a1b9c,0x1a1ba0,0x1a48f0,0x1a4930,0x1a4934,0x1a493c,0x1a1bb0],[
    (0x1a1c40,12,[0x1a1c24,0x1a1c28,*range(0x1a1c30,0x1a1c44,4)])])
owner_paths(0x5bbf68,[0x10f830,0x10f834,0x27075c,0x270780,0x270790,0x270794],[
    (0x10fb50,0x34c,[0x10fb10,0x10fb14,*range(0x10fb40,0x10fb54,4)])])
labels={}
for unit in [*units,'core_catalog']:
    path=build/(unit+'.inc')
    with path.open('rb') as f:
        split=re.match(rb'// PAL parts (\d+)',f.readline())
    files=[build/f'{unit}.inc.{i}.cpp' for i in range(int(split[1]))] if split else [path]
    for path in files:
        data=path.read_bytes().replace(b'\r\n',b'\n')
        for m in re.finditer(rb'^L(\d+): \{\n(.*?)^\}',data,re.M|re.S):
            pc=int(m[1])
            if pc in need:
                body=m[2].decode('ascii')
                if pc in labels and body!=labels[pc]:
                    raise SystemExit(f'Conflicting labels {pc:x}')
                labels[pc]=body
if need-labels.keys():
    raise SystemExit(f'Missing {len(need-labels.keys())} labels: {sorted(need-labels.keys())[:5]}')
result=[]
for pc in sorted(pending):
    op,slot=struct.unpack_from('<II',image,308+pc-0x100000)
    if op>>26 or op&63 not in (8,9): raise SystemExit(f'Not indirect {pc:x}')
    result.append(f'check({pc}u,{op}u,{slot}u,[](Machine& s){{\n{labels[pc]}}});\n')
for r in heap:
    for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
        fixtures.append(dict(r,snapshot=name))
for r in constructors:
    for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
        fixtures.append(dict(r,snapshot=name))
accessors={}
for r in sorted(fixtures+graph,key=lambda x:x['snapshot']):
    start,pc,dst=[int(r[k],16) for k in ('start','pc','target')]
    name=r['snapshot']
    if not re.fullmatch(r'[\w-]+\.bin',name) or not 0<=pc-start<=256: raise SystemExit('Bad snapshot')
    body=''.join('{\n'+labels[p]+'}\n' for p in sequence(r))
    if 'alloc' in r:
        reg=int(r['reg'],16)
        if not 16<=reg<=23 and not r['hops']:raise ValueError(reg)
        table=int(r['table'],16)
        if r.get('fork'):
            # Run both branches and their delay slots. The taken BNE lands
            # at pc-16, the unconditional BEQ skips that assignment.
            tail=''.join('{\n'+labels[p]+'}\n' for p in range(pc-12,pc+4,4))
            for value in (1,2):
                body=(f's.lo[{reg}]=0x1d00000;s.store(0x1d00064,4,{table});'
                      f's.lo[2]=1;s.lo[3]={value};s.pc={start};'
                      f'[&](){{{labels[start]}s.pc={pc-24};}}();'
                      f'if(s.pc=={pc-24}){{[&](){{{labels[pc-24]}}}();require(s.pc=={pc-12});}}'
                      f'else{{require(s.pc=={pc-16});{labels[pc-16]}}}'
                      f'require(s.lo[5]=={value+1});'+tail)
                result.append(f'replay("{name}",{start}u,{pc}u,{dst}u,[](Machine& s){{\n{body}}});\n')
            continue
        if r['hops']:
            src=r['hops'][0][2]
            prefix=f's.lo[{src}]=0x1d00000;s.store(0x1d00064,4,{table});\n'
            for c,m,src,save,arg,saved in r['hops']:
                entry=(word(c)&0x3ffffff)*4
                prefix+=f'require(s.lo[{src}]==0x1d00000);s.pc={min(c,m)};\n'
                prefix+=''.join('{\n'+labels[p]+'}\n' for p in range(m,c,4))
                prefix+=('[](Machine& s){\n'+labels[c]+'}(s);\n'
                         +f'require(s.pc=={entry} && s.lo[31]=={c+8} && s.lo[{arg}]==0x1d00000);\n'
                         +f's.lo[{saved}]=0;\n'+labels[save]
                         +f'require(s.lo[{saved}]==0x1d00000);\n')
            body=prefix+r.get('guard','')+f's.pc={start};\n'+body
        else:
            body=r.get('guard','')+f's.lo[{reg}]=0x1d00000;s.store(0x1d00064,4,{table});\n'+body
    elif 'constructor_call' in r:
        reg=int(r['saved_reg'])
        if not 16<=reg<=23:raise ValueError(reg)
        field=int(r['field'],16)
        table=int(r['table'],16)
        body=f's.lo[{reg}]=0x1f00000;s.store(0x1f00000+{field},4,{table});\n'+body
    elif 'registers' in r:
        # Isolated RAM for incidental loads from a previous return value.
        setup='s.lo[2]=0x1f00000;s.store(0x1f00060,4,0x1f00100);s.store(0x1f00108,4,0x1f00200);\n'
        if r in graph:setup=''
        for pair in r['registers'].split():
            idx,val=pair.split('=')
            if not (1<=int(idx)<32):raise ValueError(pair)
            setup+=f's.lo[{int(idx)}]=sx({int(val,16)}u);\n'
        body=setup+body
    if pc in chain:accessors[name,pc]=body
    result.append(f'replay("{name}",{start}u,{pc}u,{dst}u,[](Machine& s){{\n{body}}});\n')
result.append('#ifndef PAL_FUZZ\n')
results=[]
for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
    ram=memoryview((build/name).read_bytes())[-0x2000000:]
    def rd(a):return struct.unpack_from('<I',ram,a)[0]
    root=rd(0x5818d4)
    if rd(rd(root)+0x4c)!=0x303690 or rd(rd(root+0x2b80)+0x44)!=0x304280:
        raise ValueError('Changed accessor tables in '+name)
    for r in fixtures+graph:
        first=int(r['pc'],16)
        if r['snapshot']!=name or first not in chain or int(r['target'],16)!=0x303690:continue
        pc=chain[first]
        # Reuse the exact input and translated first stage of the existing test.
        key=(name,first)
        first_body=accessors[key]
        tail=''.join('{\n'+labels[p]+'}\n' for p in range(pc-20,pc+4,4))
        result.append(f'chainCheck("{name}",{pc}u,{root}u,[](Machine& s){{\n{first_body}}},'
                      f'[](Machine& s){{\n{labels[0x303690]}}},[](Machine& s){{\n{tail}}});\n')
        results.append((pc,name,'accessor',0x304280))
    if rd(0x5841b0)!=0x5d9f40 or rd(0x5d9f54)!=0x42d250:raise ValueError('Changed stream table')
    PalStackReceivers.emit(receiver_paths,word,rd,labels,result,results,name)
    PalBoundedTables.emit(bounded,word,bytes(ram),rd,labels,result,results,name)
    PalArrayPaths.emit(array_paths,word,bytes(ram),rd,labels,result,results,name)
    for pc,(table,slot,seq) in stack_paths.items():
        target=rd(table+slot)
        if rd(table+slot-4) or rd(target)!=word(target):raise ValueError(pc)
        body='s.lo[29]=0x1cffff0;s.lo[18]=0x1d02000;s.store(0x1d02000,4,0x1d03000);'
        for p in seq:
            if rd(p)!=word(p) or rd(p+4)!=word(p+4):raise ValueError(p)
            if p==0x10b54c:body+='s.lo[2]=1;'
            if word(p)>>26==3:
                body+='[](Machine& s){\n'+labels[p]+'}(s);\n'
                body+=f'require(s.pc=={(word(p)&0x3ffffff)*4} && s.lo[31]=={p+8});'
            else:body+='{\n'+labels[p]+'}\n'
        result.append(f'pairedCheck("{name}",{pc}u,{table}u,308u,{target}u,[](Machine& s){{\n{body}}});\n')
        results.append((pc,name,'paired',target))
    for pc,(table,field,reg,slot,seq) in paired.items():
        target=rd(table+slot)
        if rd(table+slot-4) or rd(target)!=word(target):raise ValueError(pc)
        body='s.lo[2]=0x1d00000;s.lo[29]=0x1d01000;'
        for p in seq:
            if rd(p)!=word(p) or rd(p+4)!=word(p+4):raise ValueError(p)
            if p==0x10dfc4:body+='s.lo[18]=0;'
            if p==0x10df5c:body+='s.lo[17]=0;'
            if p==0x10fb14:
                body+='s.lo[3]=0;[](Machine& s){'+labels[p]+'}(s);require(s.pc==0x10fb40);'
                continue
            if p==0x1d12b0:body+='s.lo[17]=0x1234;'
            if p==0x1d12f4:
                body+='require(s.read(0x1d447a8,4)==0x1234 && s.read(0x1d447b0,4)==2 && !s.read(0x1d447ac,4) && !s.read(0x1d38b00,4));'
            if p in (0x10e9d0,0x10eda8,0x10f0a8):body+='s.lo[19]=0;'
            if p==0x10ea94:body+='s.lo[2]=0x1d02000;s.lo[17]=0;s.store(0x1d02008,4,0x1d03000);'
            if p in (0x10f3d8,0x10f550):body+='s.lo[17]=s.lo[18]=0x1d02000;'
            if p==0x10e76c:
                body+='s.lo[19]=0;[](Machine& s){'+labels[p]+'}(s);require(s.pc==0x10e78c && s.lo[5]==3);s.lo[19]=0x1d00000;'
            if p==0x10e5c4:body+='for(unsigned v:{1u,2u}){s.lo[3]=v;'
            if p==0x10e5c8:
                body+=('[](Machine& s){'+labels[p]+'}(s);'
                       'if(v==1){[](Machine& s){'+labels[0x10e5d0]+'}(s);require(s.pc==0x10e5dc);}'
                       'else{require(s.pc==0x10e5d8);'+labels[0x10e5d8]+'}require(s.lo[5]==v+1);')
                continue
            if word(p)>>26 in (2,3) or pc==0x10e5e8 and p==pc:
                body+='[](Machine& s){\n'+labels[p]+'}(s);\n'
                if p==pc:
                    body+=f'require(s.pc=={target} && s.lo[31]=={p+8} && s.lo[4]==0x1d00000);}}'
                else:
                    body+=f'require(s.pc=={(word(p)&0x3ffffff)*4});'
                    if word(p)>>26==3:body+=f'require(s.lo[31]=={p+8});'
            else:body+='{\n'+labels[p]+'}\n'
        result.append(f'pairedCheck("{name}",{pc}u,{table}u,{field}u,{target}u,[](Machine& s){{\n{body}}});\n')
        results.append((pc,name,'paired',target))
    for pc,(seq,records,offset) in lookups.items():
        guard=seq[0]
        if any(rd(p)!=word(p) for p in range(guard,pc+8,4)):raise ValueError(pc)
        body=''.join('{\n'+labels[p]+'}\n' for p in seq)
        pairs=[]
        for rec in records:
            target=rd(rec+offset)
            if not (0x100000<=target<0x580000 and not target%4 and rd(target)==word(target)
                    and 0x580000<=rd(rec)<0x680000):raise ValueError((pc,rec,target))
            pairs.append(f'{{{rec}u,{target}u}}')
            results.append((pc,name,'lookup',target))
        miss=guard+4+4*(word(guard)&65535)
        result.append(f'lookupCheck("{name}",{pc}u,{miss}u,{{'+','.join(pairs)+'},[](Machine& s){\n'+body+'});\n')
    for pc,(stores,table,offset) in objects.items():
        target=rd(table+92)
        if rd(table+88)!=0 or target not in (0x22c870,0x22f120,0x22b858):raise ValueError(table)
        suffix=list(range(pc-20,pc+4,4))
        if any(rd(p)!=word(p) for p in [*stores,*suffix,pc+4,stores[-1]+4,target]):raise ValueError(pc)
        def fragment(seq):
            return ''.join('{\n'+labels[p]+'}\n' for p in seq)
        result.append(f'objectCheck("{name}",{pc}u,{table}u,{offset}u,{target}u,'
                      f'[](Machine& s){{\n{fragment(stores)}}},[](Machine& s){{\n{fragment(suffix)}}});\n')
        results.append((pc,name,'object',target))
    for pc,suffix in tails.items():
        for dst,source in formats.items():
            seq=[*source,*suffix]
            if any(rd(p)!=word(p) for p in [*seq,pc+4,dst]):raise ValueError(pc)
            body=''.join('{\n'+labels[p]+'}\n' for p in seq)
            result.append(f'formatCheck("{name}",{pc}u,{dst}u,{word(pc+4)}u,[](Machine& s){{\n{body}}});\n')
            results.append((pc,name,'formatter',dst))
    for pc,reg in streams.items():
        if ram[pc-44:pc+8]!=image[308+pc-0x100000-44:308+pc-0x100000+8]:raise ValueError(name)
        body=''.join('{\n'+labels[p]+'}\n' for p in range(pc-44,pc+4,4))
        result.append(f'streamCheck("{name}",{pc}u,{reg}u,[](Machine& s){{\n{body}}});\n')
        results.append((pc,name,'stream',0x42d250))
    for pc,(reg,start) in factory.items():
        if rd(0x5bd88c)!=0x2742e8 or rd(0x5bd888)!=0:raise ValueError('factory table')
        if ram[start:pc+8]!=image[308+start-0x100000:308+pc+8-0x100000]:raise ValueError(name)
        body=''.join('{\n'+labels[p]+'}\n' for p in range(start,pc+4,4))
        result.append(f'factoryCheck("{name}",{pc}u,{reg}u,[](Machine& s){{\n{body}}});\n')
        results.append((pc,name,'factory',0x2742e8))
with (build/'pal-chains.tsv').open('w',encoding='ascii',newline='') as f:
    outcsv=csv.writer(f,delimiter='\t')
    outcsv.writerow(('pc','snapshot','kind','target'))
    for pc,name,kind,dst in results:outcsv.writerow((f'{pc:x}',name,kind,f'{dst:x}'))
print(len(chain),'accessors,',len(streams),'stream calls,',len(results),'checks')
for (name,pc),cases in sorted(table_tests.items()):
    body=''.join('{\n'+labels[p]+'}\n' for p in range(pc-16,pc+4,4))
    inputs=','.join('{%d,%d,%d,%d}'%c for c in cases)
    result.append(f'tableCheck("{name}",{pc}u,{{{inputs}}},[](Machine& s){{\n{body}}});\n')
result.append('#endif\n')
out=build/'pal_indirect_test.inc'
text=''.join(result)
if not out.exists() or out.read_text()!=text: out.write_text(text,encoding='ascii')
print(len(pending),'indirect sites,',sum(s.startswith('replay(') for s in result),'snapshot sequences')

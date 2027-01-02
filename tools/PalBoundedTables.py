"""Cross-check bounded PAL JR tables and their downstream virtual calls."""
import struct

# PC of JR, first instruction, unsigned guard, source register, bias, records, base
tables=(
    (0x24bf7c,0x24bf60,0x24bf64,5,0,11,0x5ef2d0),
    (0x2f335c,0x2f3340,0x2f3344,5,0,6,0x5f6cd0),
    (0x31c134,0x31c118,0x31c11c,5,0,20,0x5fa5d0),
    (0x31c1fc,0x31c1e0,0x31c1e4,5,0,20,0x5fa620),
    (0x4fcde4,0x4fcdc4,0x4fcdcc,16,43,78,0x61b1f0),
    (0x4ffbc4,0x4ffb98,0x4ffba8,5,32,89,0x61b550),
)
# Return-value copies in a subsequent JAL delay slot include the JAL itself.
# The resulting call is checked for its register transfer only.
consumers=(
    (0x251780,0x25177c,0x251778,0x25178c,(0x2517b0,)),
    (0x2518ac,0x2518a8,0x2518a4,0x2518b8,(0x2518dc,)),
    (0x251d64,0x251d60,0x251d5c,None,(0x251d84,)),
    (0x251f3c,0x251f20,0x251f24,0x251f4c,(0x251f94,0x2520f4,0x252228)),
    (0x251f4c,0x251f48,0x251f44,0x251f5c,(0x25225c,0x2522b0)),
    (0x251f5c,0x251f58,0x251f54,0x251f6c,(0x2522cc,)),
    (0x2524e0,0x252468,0x252470,0x2524f0,(0x252538,0x2526a4,0x2527c0)),
    (0x2524f0,0x2524ec,0x2524e8,0x252500,(0x2527f4,0x252848)),
    (0x252500,0x2524fc,0x2524f8,0x252510,(0x252864,)),
    (0x252d0c,0x252d08,0x252d04,0x252d18,(0x252d3c,)),
    (0x252f74,0x252f70,0x252f6c,0x252f80,(0x252fa4,)),
)

def collect(word,pending,image,need):
    switches={}
    for pc,start,guard,reg,bias,count,base in tables:
        if pc not in pending:raise ValueError(hex(pc))
        if word(guard-4)&65535!=count or word(guard)>>26!=4:raise ValueError(hex(guard))
        seq=tuple(range(start,guard+4,4))+tuple(range(guard+8,pc+4,4))
        targets=struct.unpack_from(f'<{count}I',image,4703980+base-0x57c600)
        if any(t&3 or not pc<t<pc+0x1000 for t in targets):raise ValueError(hex(base))
        need.update(seq)
        need.update(targets)
        switches[pc]=(seq,targets)
    paths=[]
    targets=switches[0x31c134][1]
    for call,index,arg,copy,sites in consumers:
        if word(call)!=0x0c0c7046 or word(index)>>16!=0x2405 or word(arg)!=0x0260202d:raise ValueError(hex(call))
        n=word(index)&65535
        ret=targets[n]
        if word(ret)!=0x03e00008 or word(ret+4)>>16!=0x2482:raise ValueError(hex(ret))
        setup=(index,arg,call)+switches[0x31c134][0]+(ret,)+((copy,) if copy else ())
        for pc in sites:
            if pc not in pending:continue
            load=next(p for p in range(pc-16,pc-36,-4) if word(p)&0xfc00ffff==0x8c000020)
            offset,=[word(p)&65535 for p in range(load+4,pc,4) if word(p)>>16 in (0x2442,0x2463)]
            if offset not in (8,32):raise ValueError(hex(pc))
            tail=tuple(range(load,pc+4,4))
            need.update(setup+tail)
            paths.append((pc,setup,tail,call,ret,offset))
    return switches,paths

def emit(data,word,ram,rd,labels,result,results,name):
    switches,paths=data
    def block(p):
        if rd(p)!=word(p) or rd(p+4)!=word(p+4):raise ValueError(hex(p))
        return '{\n'+labels[p]+'}\n'
    for pc,start,guard,reg,bias,count,base in tables:
        seq,targets=switches[pc]
        for i,t in enumerate(targets):
            if rd(base+4*i)!=t or rd(t)!=word(t):raise ValueError(hex(t))
            results.append((pc,name,'switch',t))
        fallback=guard+4+4*(word(guard)&65535)
        body=''.join(map(block,seq))
        values=','.join(str(t)+'u' for t in targets)
        result.append(f'switchCheck("{name}",{pc}u,{reg}u,{bias}u,{fallback}u,{{{values}}},[](Machine& s){{\n{body}}});\n')
    # Require the full 20-element layout, not a single candidate table.
    # These are conditional RAM witnesses, not observations of the caller.
    offsets=[word(t+4)&65535 for t in switches[0x31c134][1][1:]]
    roots=[]
    for table in (0x5c3708,0x5c3758):
        pattern=struct.pack('<I',table)
        pos=0x620000
        while (pos:=ram.find(pattern,pos))!=-1:
            root=pos-32
            if not root%16 and root+0x658<=len(ram) and all(rd(root+k+32) in (0x5c3708,0x5c3758) for k in offsets):
                roots.append(root)
            pos+=4
    if not roots:raise ValueError('No complete embedded receiver layout in '+name)
    print(name,len(roots),'complete layouts')
    for pc,setup,tail,call,ret,offset in paths:
        body=''
        for p in setup:
            if p==0x31c11c:
                body+=block(p)
            elif word(p)>>26==3 or p in (0x31c134,ret):
                dest=ret if p==0x31c134 else call+8 if p==ret else (word(p)&0x3ffffff)*4
                body+='[](Machine& s)'+block(p)+'(s);'+f'require(s.pc=={dest}u);'
            else:body+=block(p)
        body+=''.join(map(block,tail))
        delta=word(ret+4)&65535
        target=0x310d80 if offset==8 else 0x310e30
        for root in roots:
            entry=rd(root+delta+32)+offset
            if rd(entry)!=0 or rd(entry+4)!=target or rd(target)!=word(target):raise ValueError(hex(entry))
        values=','.join(str(t)+'u' for t in roots)
        result.append(f'embeddedCheck("{name}",{pc}u,{delta}u,{target}u,{{{values}}},[](Machine& s){{\n{body}}});\n')
        results.append((pc,name,'embedded',target))

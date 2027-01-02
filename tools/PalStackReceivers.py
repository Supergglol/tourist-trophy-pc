"""Verify isolated stack receivers and dispatch suffixes using local PAL labels."""
callbacks={
    0x5c1130:(0x2bb1a4,0x2be520,0x2be534,0x2be53c,0x2be544,0x2bb1b0,0x2bb1b8),
    0x5c0ff0:(0x2bb304,0x2be664,0x2be674,0x2be678,0x2be680,0x2bb32c),
    0x5c1ab8:(0x2bb708,0x2bb710,0x2bb718,0x2bb71c,0x2bb720),
}
writers={
    0x5de790:(0x46612c,0x466148,0x465fe0,0x465ffc,0x466004,0x466010,0x466150,0x466158),
    0x5de7c0:(0x4662c0,0x4662d0,0x4661c8,0x4661dc,0x4661e4,0x4661ec,0x4662d8,0x4662e0),
    0x5de858:(0x466388,0x466398,0x467640,0x467654,0x46765c,0x467664,0x4663a0,0x4663a8),
}

def collect(word,pending,need):
    paths=[]
    for pc in sorted(pending):
        if 0x2bee38<=pc<=0x2bfa68:
            receivers,field,link=callbacks,4,(0x2bfbd0,0x2bfbdc,0x2bfbec,0x2bed10,0x2bed20,0x2bed28)
        elif 0x466bec<=pc<=0x467490:
            receivers,field,link=writers,28,(0x4664a0,0x4664a8)
        else:continue
        load=next(p for p in range(pc-4,pc-100,-4) if word(p)&0xffe0ffff==0x8e400000|field)
        reg=word(load)>>16&31
        add=next(p for p in range(load+4,pc,4) if word(p)>>16==0x2400+reg*33)
        offset=word(add)&65535
        if offset%8 or offset>0x118 or word(pc)&0xfc1fffff!=0xf809:raise ValueError(hex(pc))
        length=0
        if field==4 and any(word(p)>>16 in (0xae62,0xae63,0xae64) for p in range(load,pc,4)):
            # Variable strings take an isolated length result of three.
            length=4 if word(load-4)==0x8e630000 else 2 if offset in (0xd8,0xe0,0xe8,0xf0,0xf8) else 1
            if word(load-4) not in (0x8e630000,0x8e620000):raise ValueError(hex(pc))
            load-=4
        variants=[(offset,tuple(range(load,pc+4,4)))]
        if pc==0x2bee38:
            variants.extend([(24,(0x2bee08,0x2bee0c,0x2bee10,0x2bee30,0x2bee34,pc)),
                             (32,(0x2bee18,0x2bee1c,0x2bee30,0x2bee34,pc))])
        for off,seq in variants:
            for table,code in receivers.items():
                need.update(code+link+seq)
                paths.append((pc,off,table,field,code+link,seq,length))
    return paths

def emit(paths,word,rd,labels,result,results,name):
    def fragment(seq):
        code=''
        for p in seq:
            op=word(p)>>26
            if rd(p)!=word(p) or rd(p+4)!=word(p+4):raise ValueError(hex(p))
            if op in (2,3,4):
                target=(p+4+4*(word(p)&65535)) if op==4 else (word(p)&0x3ffffff)*4
                code+='[](Machine& s){\n'+labels[p]+'}(s);\n'
                code+=f'require(s.pc=={target}u);'
                if op==3:code+=f'require(s.lo[31]=={p+8}u);'
            else:code+='{\n'+labels[p]+'}\n'
        return '[](Machine& s){\n'+code+'}'
    for pc,offset,table,field,setup,seq,length in paths:
        entry=table+offset
        target=rd(entry+4)
        if rd(entry) or not 0x100000<=target<0x580000 or target%4 or rd(target)!=word(target):
            raise ValueError((hex(pc),hex(entry),hex(target)))
        if pc==0x2bee38 and rd(0x5f22e0+4*(offset//8-2))!=seq[0]:raise ValueError('switch table')
        result.append(f'receiverCheck("{name}",{pc}u,{field}u,{table}u,{target}u,{length}u,'
                      +fragment(setup)+','+fragment(seq)+');\n')
        results.append((pc,name,'receiver',target))

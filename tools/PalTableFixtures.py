"""Find table dispatches testable with concrete RAM. Receiver identity stays conditional."""
from collections import defaultdict
import csv
import struct
from InventoryPal import build,pcs,units

def collect(rows,image,sites):
    indexed=set().union(*(pcs(build/(u+'.inc')) for u in [*units,'core_catalog']))
    tables=defaultdict(set)
    for r in rows('pal-indirect-tables'):
        t,d=map(lambda k:int(r[k],16),('possible_table','initial_target'))
        if d in indexed:
            tables[r['expression']].add((t,d))
    patterns={}
    for r in rows('pal-indirect-resolution'):
        pc=int(r['pc'],16)
        if pc not in sites or not tables[r['expression']]:continue
        a,b,c,d,j,s=struct.unpack_from('<6I',image,308+pc-0x100000-16)
        if [x>>26 for x in (a,b,c,d)]!=[35,9,33,35]:continue
        rs=lambda w:w>>21&31
        rt=lambda w:w>>16&31
        imm=lambda w:(w&65535)-((w&32768)<<1)
        reg=rs(a)
        field,offset=[int(k,16) for k in r['expression'][7:].split('/')]
        if not (reg and imm(a)==field and rs(b)==rt(a) and imm(b)==offset-4
                and rs(c)==rs(d)==rt(b) and imm(c)==0 and imm(d)==4
                and rt(c)==4 and rt(d)==rs(j) and (j&0xfc1fffff)==0xf809
                and (s&0xfc00ffff)==0x2021 and {rs(s),rt(s)}=={reg,4}
                and reg not in (4,31,rt(a),rt(b),rt(d))):continue
        patterns[pc]=(reg,field,offset,r['expression'])
    result=defaultdict(list)
    wanted={t for _,_,_,key in patterns.values() for t,_ in tables[key]}
    with (build/'pal-table-fixtures.tsv').open('w',encoding='ascii',newline='') as f:
        out=csv.writer(f,delimiter='\t')
        out.writerow(('pc','snapshot','receiver_candidate','table','target'))
        for name in ('skin-ram.bin','novice5-local.bin','novice6-local.bin'):
            ram=memoryview((build/name).read_bytes())[-0x2000000:]
            ptr={}
            for i,v in enumerate(ram.cast('I')):
                if v in wanted and i*4>=0x620000:
                    ptr.setdefault(v,i*4)
            for pc,(reg,field,offset,key) in patterns.items():
                if ram[pc-16:pc+8]!=image[308+pc-0x100000-16:308+pc-0x100000+8]:continue
                for t,dst in sorted(tables[key]):
                    if t not in ptr:continue
                    adj,addr=struct.unpack_from('<h2xI',ram,t+offset-4)
                    if addr!=dst:continue
                    base=ptr[t]-field
                    result[name,pc].append((reg,base,dst,adj))
                    out.writerow((f'{pc:x}',name,f'{base:x}',f'{t:x}',f'{dst:x}'))
    print(len(patterns),'matching load sequences,',len({pc for _,pc in result}),
          'sites with RAM candidate,',sum(map(len,result.values())),'conditional checks')
    return result

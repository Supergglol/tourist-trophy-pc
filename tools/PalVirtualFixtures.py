"""Conditional PAL vtable fixtures for the prefix through one observed JALR."""
from collections import defaultdict
import csv
import struct
from InventoryPal import build
from PalSnapshotReceivers import rows


def generate(edges,code,funcs,expanded):
    """Map entry -> (input, callsite, observed target, receiver). Never call the method."""
    from DiffPal import FMT, BASE, LOCAL, CAP_END, Skip, initial, reference
    observed = defaultdict(set)
    with edges.open(encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream,delimiter='\t'):
            if row['kind']!='jalr':
                continue
            pc,target = int(row['source'],16),int(row['target'],16)
            if target in funcs and BASE <= pc < BASE+4*len(code) and not pc%4:
                if code[(pc-BASE)//4]&0xfc1fffff==0xf809:
                    observed[pc].add(target)
    stores = defaultdict(set)
    for row in rows(build/'pal-indirect-tables.tsv'):
        table,pc = (int(row[k],16) for k in ('possible_table','store_pc'))
        field = int(row['expression'][7:].split('/')[0],16)
        word = code[(pc-BASE)//4]
        if word>>26==43 and word&65535==field and 0<=field<960 and not field%4:
            stores[table].add(field)
    raw = (build/'core-local.bin').read_bytes()
    slots = defaultdict(list)
    targets = set().union(*observed.values())
    for table,fields in sorted(stores.items()):
        if table%4 or not 0x57c600<=table<0x61f37c:
            continue
        for pos in range(table,min(table+0x800,0x61f37c-7),8):
            if pos!=table and pos in stores:
                break
            adj,target = struct.unpack_from('<II',expanded,pos-0x57c600)
            if adj or not BASE<=target<0x57bf6c or target%8:
                break
            if (adj,target)!=struct.unpack_from('<II',raw,4703980+pos-0x57c600):
                break
            if target in targets:
                for field in sorted(fields):
                    slots[target].append((table,field,pos+4))
    # Prefer snapshot objects. For unavailable receivers use only a private
    # table-bearing argument, and accept no execution beyond the delay slot.
    objects = {}
    for i,(table,) in enumerate(struct.iter_unpack('<I',memoryview(expanded)[0x620000-0x57c600:CAP_END-0x57c600])):
        if table in stores:
            objects.setdefault(table,0x620000+i*4)
    fixtures = {}
    for entry,end in funcs.items():
        relevant = [pc for pc in range(entry,min(entry+1024,end+4),4) if pc in observed]
        if not relevant:
            continue
        fixture = None
        for site in relevant:
            for target in sorted(observed[site]):
                for table,field,slot in slots[target]:
                    for obj in ([objects[table]-field] if table in objects else [])+[LOCAL+64]:
                        for reg in (4,5,6,7):
                            state = list(FMT.unpack(initial(entry,12)))
                            state[2+reg] = obj
                            if obj==LOCAL+64:
                                buf = bytearray(1024)
                                struct.pack_into('<I',buf,64+field,table)
                                state[-1] = bytes(buf)
                            data = FMT.pack(*state)
                            trail = []
                            try:
                                out,_ = reference(code,data,funcs,1,expanded,trail)
                            except Skip:
                                continue
                            result = FMT.unpack(out)
                            if (result[0],result[33]-8,result[6])!=(target,site,obj):
                                continue
                            # Require actual loads from this member, signed
                            # adjustment and slot, in order before the jump.
                            reads = [(w>>26,addr) for _,w,addr in trail[:-2]]
                            expected = [(35,obj+field),(33,slot-4),(35,slot)]
                            if trail[-2][0]!=site or trail[-1][0]!=site+4:
                                continue
                            it = iter(reads)
                            if all(item in it for item in expected):
                                fixture = data,site,target,obj
                                break
                        if fixture: break
                    if fixture: break
                if fixture: break
            if fixture: break
        if fixture:
            fixtures[entry] = fixture
    return fixtures

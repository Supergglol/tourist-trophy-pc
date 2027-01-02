"""Conditional PAL receiver candidates from real RAM and bounded CORE vtables."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
import struct
from InventoryPal import build

BASE = 0x57c600
START = 0x620000
END = 0x7aa7fc


def rows(path):
    with path.open(encoding='ascii') as f:
        yield from csv.DictReader(f,delimiter='\t')


def collect(report, limit=END):
    wanted = report if isinstance(report,set) else {int(r['pc'],16) for r in rows(report) if r['scope']=='none'}
    ram = (build/'skin-ram.bin').read_bytes()
    core = (build/'core-local.bin').read_bytes()
    if len(ram)!=0x2000000 or struct.unpack_from('<II',core,4703972)!=(BASE,0xa2d7c):
        raise ValueError('Snapshot or CORE segment mismatch')
    stores = defaultdict(dict)
    for row in rows(build/'pal-indirect-tables.tsv'):
        table,pc = (int(row[k],16) for k in ('possible_table','store_pc'))
        field = int(row['expression'][7:].split('/')[0],16)
        word = struct.unpack_from('<I',ram,pc)[0]
        if (word>>26 == 43 and word&65535 == field and 0 <= field < 4096 and
                struct.unpack_from('<I',core,308+pc-0x100000)[0] == word):
            stores[table].setdefault(field,pc)
    # A contiguous run must stop before any competing constant table base.
    methods = {}
    for table, fields in stores.items():
        if len(fields)!=1 or table%4 or not BASE <= table < BASE+0xa2d7c:
            continue
        targets = []
        for pos in range(table,min(table+0x800,BASE+0xa2d7c-7),8):
            if pos!=table and pos in stores:
                break
            adj,pc = struct.unpack_from('<II',ram,pos)
            if adj or not 0x100000<=pc<0x57bf6c or pc%8:
                break
            if (adj,pc)!=struct.unpack_from('<II',core,4703980+pos-BASE):
                break
            targets.append(pc)
        if len(targets)>=3 and len(set(targets))>=2 and wanted.intersection(targets):
            methods[table] = targets
    hits = set()
    for ptr,(table,) in enumerate(struct.iter_unpack('<I',memoryview(ram)[START:limit]),START//4):
        if table not in methods:
            continue
        field,writer = next(iter(stores[table].items()))
        base = 4*ptr-field
        # Exclude any object crossing DiffPal's synthetic stack or test RAM.
        if base%4 or base<START or (base<0x1bf0000 and 4*ptr>=0x1be0000):
            continue
        for index,pc in enumerate(methods[table]):
            if pc in wanted:
                hits.add((pc,base,field,table,index*8+4,writer))
    return sorted(hits)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report',type=Path)
    parser.add_argument('--out',type=Path,help='New local TSV only')
    parser.add_argument('--heap',action='store_true',help='Include candidates outside DiffPal snapshot bounds')
    args = parser.parse_args()
    hits = collect(args.report,0x2000000 if args.heap else END)
    selected = {}
    for row in hits:
        selected.setdefault(row[0],row[1])
    print(len(hits),'conditional candidates',len(selected),'entry points')
    if args.out:
        with args.out.open('x',encoding='ascii',newline='') as f:
            writer = csv.writer(f,delimiter='\t')
            writer.writerow(('pc','a0_candidate','field','table','slot','store_pc'))
            writer.writerows([f'{v:x}' for v in row] for row in hits)

"""Inventory PAL CORE entry points offline. Never infer playability from this report."""
import argparse
import collections
import hashlib
from pathlib import Path
import re
import sqlite3
import struct

root = Path(__file__).resolve().parents[1]
build = root / 'build'
units = ['core', 'core_paths', 'core_extra', 'core_live', 'core_menu', 'core_race']
manifest = root / 'src/recompiler/core_catalog.txt'

def session_cases():
    flow = (root/'tests/flow.hpp').read_text(encoding='utf-8').split('switch(s.pc){', 1)[1]
    for name in re.findall(r'^\s*#include\s+"([^"]+\.inc)"', flow, re.M):
        flow += (root/'tests'/name).read_text(encoding='utf-8')
    return {int(pc, 16) for pc in re.findall(r'case\s+0x([\da-fA-F]+):', flow)}

def pcs(path):
    return {int(m[1]) for m in re.finditer(rb'^case ([0-9]+):run_', path.read_bytes(), re.M)}

def methods(data, functions):
    # 1b2b5c loads a signed object adjustment and an indirect target at +4.
    # Only use consecutive zero-adjustment records with two known function
    # anchors. Do not treat arbitrary aligned words in CORE as instructions.
    size = 0xa2d7c
    if struct.unpack_from('<II', data, 4703980-8) != (0x57c600, size):
        raise ValueError('Unexpected CORE data segment')
    words = struct.unpack_from(f'<{size//4}I', data, 4703980)
    entries = set()
    for parity in (0,1):
        run = []
        for i in range(parity, len(words)+1, 2):
            if i+1 < len(words) and words[i] == 0:
                target = words[i+1]
                if 0x100000 <= target < 0x57bf6c and target%8 == 0:
                    run.append(target)
                    continue
            if len(run) >= 3 and len(set(run) & functions) >= 2:
                entries.update(run)
            run.clear()
    return entries

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--seed', action='store_true', help='Refresh local CORE catalog roots')
    args = parser.parse_args()
    data = (build / 'core-local.bin').read_bytes()
    db = sqlite3.connect((root / 'FUNCTIONS.db').as_uri() + '?mode=ro', uri=True)
    digest = hashlib.sha256(data).hexdigest()
    if db.execute("SELECT digest FROM image WHERE id='core'").fetchone() != (digest,):
        raise SystemExit('CORE and FUNCTIONS.db do not match')
    def word(pc):
        return struct.unpack_from('<I', data, pc - 0x100000 + 308)[0]
    def valid(pc):
        return 0x100000 <= pc < 0x57bf6c and not pc % 4
    # Each ErXsTuB descriptor gives a library, version and half-open
    # interval of import pairs. The final zero pair is a terminator.
    imports = {}
    def data_offset(addr):
        if not 0x57c600 <= addr < 0x57c600+0xa2d7c:
            raise SystemExit('Import pointer outside PAL data')
        return 4703980+addr-0x57c600
    for desc in range(0x5e0c80,0x5e0d00,32):
        sig,_,name,version,begin,end = struct.unpack_from('<8sQ4I',data,data_offset(desc))
        if sig!=b'ErXsTuB\0' or not valid(begin) or not valid(end) or not 8<=end-begin<=4096 or (end-begin)%8:
            raise SystemExit(f'Invalid import descriptor {desc:x}')
        start = data_offset(name)
        library = data[start:data.index(b'\0',start,start+32)].decode('ascii')
        if not library.isalnum() or word(end-8) or word(end-4):
            raise SystemExit(f'Invalid import terminator {desc:x}')
        for pc in range(begin,end-8,8):
            if pc in imports or word(pc)!=0x4d or word(pc+4)>>16!=0x2400:
                raise SystemExit(f'Invalid import pair {pc:x}')
            imports[pc]=(library,version,word(pc+4)&65535)
    known = set()
    for name in units:
        block = pcs(build / (name + '.inc'))
        if not block:
            raise SystemExit('Empty graph ' + name)
        known.update(block)
    detected = {a for a, in db.execute("SELECT addr FROM functions WHERE image='core'")}
    functions = {pc for pc in detected if valid(pc)}
    # Distinguish the host-service exclusions from real translation failures.
    exclusions = (root / 'src/recompiler/paths.cpp').read_text(encoding='utf-8')
    reserved = re.search(r'set<unsigned> known\{([^}]+)\}', exclusions)
    if not reserved:
        raise SystemExit('Missing reserved entry list')
    services = {int(word, 16) for word in reserved[1].split(',')}
    jumps = set()
    for src, dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='COMPUTED_JUMP'"):
        if valid(src) and valid(dst) and (word(src) & 0xfc00003f) == 8:
            jumps.add(dst)
    branches = set()
    for src, dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind IN ('CONDITIONAL_JUMP','UNCONDITIONAL_JUMP')"):
        if not valid(src) or not valid(dst):
            continue
        w = word(src)
        if w >> 26 == 2:
            target = (w & 0x03ffffff) << 2
        elif w >> 26 in (1,4,5,6,7,20,21,22,23) or w >> 18 == 0x1140 or w >> 16 == 0x4100:
            target = src + 4 + 4 * ((w & 0x7fff) - (w & 0x8000))
        else:
            continue
        if target == dst:
            branches.add(dst)
    # Require direct call encoding in the original image, not just an inferred reference.
    direct = {dst for src,dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='UNCONDITIONAL_CALL'")
              if valid(src) and valid(dst) and word(src) == (0x0c000000 | (dst >> 2))}
    callbacks = methods(data, functions)
    # Find leaf methods missed by the disassembler, including isolated
    # entries in the original data segment and conventional stack frames.
    code = memoryview(data)[308:308+0x47bf6c].cast('I')
    pointers = {v for v, in struct.iter_unpack('<I', data[4703980:])
                if valid(v) and not v % 8}
    frames = set()
    for i, op in enumerate(code):
        if i % 2 or op >> 16 not in (0x27bd, 0x67bd):
            continue
        size = 0x10000 - (op & 65535)
        if not (16 <= size <= 8192 and size % 16 == 0):
            continue
        pc = 0x100000 + i*4
        # Require a matching save of RA within the allocated frame.
        if any(v >> 16 in (0xffbf,0xafbf,0x7fbf) and (v & 65535) < size
               for v in code[i+1:i+9]):
            frames.add(pc)
    calls = {(op & 0x03ffffff)*4 for op in code if op >> 26 == 3}
    inferred = frames | {pc for pc in calls if valid(pc) and pc in pointers}
    # Reconstruct the coverage of the stable graph only. Including catalog
    # labels here would make --seed drop its own roots on the next run.
    covered = bytearray(len(code))
    for name in units:
        for match in re.finditer(rb'^L(\d+):', (build / (name+'.inc')).read_bytes(), re.M):
            i = (int(match[1])-0x100000)//4
            if not 0 <= i < len(code):
                continue
            covered[i] = 1
            w = code[i]
            op = w >> 26
            if (op in (2,3,4,5,6,7,20,21,22,23) or
                (op == 1 and (w >> 16 & 30) != 24) or
                (op == 0 and w & 63 in (8,9)) or w >> 18 == 0x1140 or w >> 16 == 0x4100):
                if i+1 < len(code):
                    covered[i+1] = 1
    for pc in services:
        row = db.execute("SELECT last FROM functions WHERE image='core' AND addr=?", (pc,)).fetchone()
        if row and valid(row[0] & ~3):
            start, end = (pc-0x100000)//4, (row[0]-0x100000)//4+1
            covered[start:end] = bytes([1])*(end-start)
    # Short leaf functions are often consecutive, separated only by JR RA,
    # its delay slot and alignment padding. Require a return, a known call
    # or a data pointer. Ignore unanchored sequences and lone delay slots.
    leaves = set()
    for gap in re.finditer(b'\x00+', covered):
        begin = gap.start()
        for i in range(begin,gap.end()):
            if code[i] != 0x03e00008 or i+1 >= gap.end():
                continue
            while begin < i and not code[begin]:
                begin += 1
            if begin <= i and not begin%2:
                leaves.add(0x100000+begin*4)
            begin = i+2
        while begin < gap.end() and not code[begin]:
            begin += 1
        pc = 0x100000+begin*4
        if begin+1 < gap.end() and not begin%2 and (pc in pointers or any(
                v >> 26 == 3 and (v & 0x3ffffff)*4 in functions for v in code[begin:gap.end()])):
            leaves.add(pc)
    # A switch arm can be embedded inside a larger catalog gap. Look for
    # pointers after a non-fallthrough delay slot, allowing zero padding.
    arms = set()
    for pc in pointers:
        i = (pc-0x100000)//4
        if covered[i] or not code[i] or code[i] & 0xfc00003f == 13:
            continue
        for j in range(i-2, max(-1,i-10), -1):
            v = code[j]
            if v >> 26 == 2 or v >> 16 == 0x1000 or v & 0xfc1fffff == 8:
                arms.add(pc)
                break
            if code[j+1]:
                break
    roots = functions | jumps | direct | callbacks | branches | inferred | leaves | arms
    # PAL residual straight-line blocks and short return thunks. Validate
    # against the pinned CORE before reusing the reviewed offsets.
    if digest == 'ccc1b57d0ba14b35393257c64a9ec33a4df8353e3db1fafe1a8f488168dd9587':
        roots.update(int(pc,16) for pc in """
            100228 107864 107884 107904 107954 15f220 42ac58 4663d8
            46d1f0 46d260 46d308 480e70 489cb0 4cfff8 4df2b0 4e0308
            4e3200 4e45dc 4ea650 4ff0f4 4ffbcc 4ffc2c 4ffcb4 4ffdb4
            4ffe74 4fff8c 5000b4 5012e4 50cf90 50d0f0 529a48 52dbd8
            52de70 52e178 5309c8 530b70 531680 5316a0 5322d8 536048
            5360b8 5381b8 5386a0 538980 538cc0 5499f8 549f28 55de80
            566510 569f88 56a368 578a78 57a130 57a6f0
            107914 107924 107934 4764cc 4764dc 4ffbd4 4ffbdc 4ffcbc
            4ffcc4 4ffccc 4ffcd4 509fc0 50a0c0 50a100 50a200 50a2fc
            4de308 4ffbe4
        """.split())
        roots.update(imports)
    if args.seed:
        content = '# CORE SHA256 ' + digest + '\n' + ''.join(f'{pc:x}\n' for pc in sorted(roots-known))
        if not manifest.exists() or manifest.read_text() != content:
            manifest.write_text(content, encoding='ascii')
    extra = build / 'core_catalog.inc'
    catalog = pcs(extra) if extra.exists() else set()
    base = known.copy()
    known.update(catalog)
    print(f'baseline {len(base)} supplemental {len(catalog-base)} indexed {len(known)}')
    print(f'outside text {len(detected-functions)}')
    for name,group in [('functions', functions),('jal', direct),('jr', jumps),('table',callbacks),('branch',branches)]:
        print(f'{name} {len(group)} missing before {len(group-base)} after {len(group-known)}')
    if not extra.exists():
        return
    gaps = {}
    for unit in units[1:] + ['core_catalog']:
        for line in (build / (unit + '.inc.gaps')).read_text().splitlines():
            start, end = [int(x,16) for x in line.split()[0].split('..')]
            if start not in known:
                gaps[start] = end
    counts = collections.Counter()
    with (build / 'catalog-issues.tsv').open('w', encoding='ascii') as out:
        print('entry','stop','opcode','type','status',sep='\t',file=out)
        for pc in sorted((roots-known) | gaps.keys() | (detected-functions)):
            end = gaps.get(pc)
            tag = 'function' if pc in functions else 'jump' if pc in jumps else 'table' if pc in callbacks else 'branch' if pc in branches else 'successor'
            code = f'{word(end):08x}' if end and valid(end) else '-'
            if not valid(pc):
                tag, status = 'function', 'outside-text'
            elif pc in services:
                status = 'host-service'
            elif end and valid(end) and word(end) >> 26 == 47 and (
                    0x4fe7b0 <= pc <= 0x4fe853 or 0x4fe8f0 <= pc <= 0x4fe993):
                status = 'cache-service-interior'
            elif end and valid(end) and (word(end) & 0xfc00003f) == 13:
                status = 'break'
            else:
                status = 'unsupported' if end else 'missing'
            counts[status] += 1
            print(f'{pc:06x}',f'{end:06x}' if end else '-',code,tag,status,sep='\t',file=out)
    print('pending',dict(counts))
    print('reserved entries with catalog copies',len(services & catalog),'of',len(services))
    # Kernel routines are copied from CORE's data segment. Their J/JAL
    # targets must use the runtime PC, not the address of the source bytes.
    copies = []
    for pc in (0x507430,0x5077f8,0x509c18):
        seq = [word(pc+4*i) for i in range(6)]
        if (seq[:2] != [0x3c05005a,0x3c048007] or
                seq[4]>>26 != 3):
            raise SystemExit(f'Unexpected PAL copy setup at {pc:x}')
        def immediate(prefix):
            values = [v&65535 for v in seq if v>>16 == prefix]
            if len(values)!=1:
                raise SystemExit(f'Invalid copy argument at {pc:x}')
            return values[0]
        source = 0x5a0000+immediate(0x24a5)
        dest = 0x80070000+immediate(0x3484)
        size = immediate(0x2406)
        copies.append((source,source+size,dest,pc+16))
    with (build/'catalog-relocations.tsv').open('w',encoding='ascii') as out:
        print('source','runtime','copy_call','status',sep='\t',file=out)
        for pc in sorted(detected-functions):
            last = db.execute("SELECT last FROM functions WHERE image='core' AND addr=?", (pc,)).fetchone()[0]
            for start,limit,dest,call in copies:
                if start<=pc<=last<limit:
                    print(f'{pc:06x}',f'{dest+pc-start:08x}',f'{call:06x}','candidate',sep='\t',file=out)
                    break
    # Keep BREAK visible even if a runtime link may replace it.
    stops = sorted(pc for pc in known if valid(pc) and word(pc)&0xfc00003f==13)
    callers = collections.defaultdict(set)
    for src,dst in db.execute("SELECT src,dst FROM refs WHERE image='core' AND kind='UNCONDITIONAL_CALL'"):
        if valid(src) and dst in known and word(src)==0x0c000000 | (dst>>2):
            callers[dst].add(src)
    with (build/'catalog-traps.tsv').open('w',encoding='ascii') as out:
        print('entry','break_code','next_word','direct_calls','call_sites',sep='\t',file=out)
        for pc in stops:
            sites = sorted(callers[pc])
            print(f'{pc:06x}',word(pc)>>6,f'{word(pc+4):08x}',len(sites),
                  ','.join(f'{a:06x}' for a in sites),sep='\t',file=out)
    print('BREAK entries before runtime linking',len(stops))
    with (build/'catalog-imports.tsv').open('w',encoding='ascii') as out:
        print('library','version','ordinal','pc','direct_calls',sep='\t',file=out)
        for pc,(library,version,ordinal) in sorted(imports.items()):
            print(library,f'{version:04x}',ordinal,f'{pc:06x}',len(callers[pc]),sep='\t',file=out)
    print('import pairs',dict(collections.Counter(v[0] for v in imports.values())))
    print('BREAK with JAL',sum(bool(callers[pc]) for pc in stops),
          'sites',sum(len(callers[pc]) for pc in stops))

if __name__ == '__main__':
    main()

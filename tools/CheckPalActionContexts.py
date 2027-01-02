"""Join STRB programs to descriptor actions and captured objects without replay."""
import argparse
from collections import defaultdict, Counter
import csv
from hashlib import sha256
from pathlib import Path
import re
import struct
from CheckPalButtons import BASELINE, RAM
from CheckPalDiscStrb import build, word


def parse(data, base):
    size = word(data,base+8)

    def table(pos, stride):
        start, count = struct.unpack_from('<II',data,pos)
        if count and not base <= start <= start+stride*count <= base+size <= len(data):
            raise ValueError(f'Outside STRB {base:x} at {pos:x}')
        return range(start,start+stride*count,stride)

    programs = []
    for pos in table(base+168,8):
        ptr, length = struct.unpack_from('<II',data,pos)
        if not base <= ptr <= ptr+length <= base+size:
            raise ValueError(f'Bad program at {pos:x}')
        programs.append(data[ptr:ptr+length])
    actions = []
    for i,desc in enumerate(table(base+48,36)):
        for pos in table(desc+8,4):
            frame, idx = struct.unpack_from('<HH',data,pos)
            if frame >= word(data,desc+32) or idx >= len(programs):
                raise ValueError(f'Invalid action at {pos:x}')
            actions.append((i,frame,idx))
    return size, tuple(programs), tuple(actions)


def captured():
    # Match the exact two roots exercised in pal_root_script_tests.inc.
    roots = {0x1a7e490:17, 0x1a7e780:16}
    seen = set()
    tested = []
    objects = defaultdict(list)
    for name in BASELINE:
        with (build/name).open('rb') as stream:
            stream.seek(-RAM,2)
            ram = stream.read(RAM)
        for match in re.finditer(b'STRB',ram):
            base = match.start()
            if base % 4 or base+16 > RAM or word(ram,base+12) != base:
                continue
            key = parse(ram,base)
            _, programs, actions = key
            desc = word(ram,base+48)
            for ref in re.finditer(re.escape(struct.pack('<I',base)),ram):
                obj = ref.start()
                if obj % 4 or obj+100 > RAM or word(ram,obj+92) != 0x5c39b8:
                    continue
                i, remainder = divmod(word(ram,obj+96)-desc,36)
                if remainder or not 0 <= i < word(ram,base+52):
                    continue
                objects[key,i].append(f'{name}@{obj:x}')
                if i or name != 'skin-ram.bin':
                    continue
                for handle,count in roots.items():
                    if struct.unpack_from('<4I',ram,handle) != (obj,handle,handle,base):
                        continue
                    if word(ram,desc+12) != count:
                        raise ValueError('Root action count changed')
                    seen.add(handle)
                    tested.extend(programs[idx] for j,_,idx in actions if not j)
    if seen != set(roots) or len(tested) != 33:
        raise ValueError('Missing historical root fixture')
    return objects, set(tested)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,help='New local TSV, never overwrite')
    args = parser.parse_args()
    objects, tested = captured()
    data = (build/'pal-disc-strb-local.bin').read_bytes()
    offset = resource = entries = 0
    links = defaultdict(list)
    counts = Counter()
    while offset < len(data):
        size = word(data,offset)
        raw = data[offset+4:offset+4+size]
        if len(raw) != size or raw[:4] != b'STRB' or word(raw,12):
            raise ValueError(f'Invalid resource {resource}')
        key = parse(raw,0)
        if key[0] != size:
            raise ValueError('Mismatched size')
        _, programs, actions = key
        entries += len(programs)
        for code in programs:
            links.setdefault(code,[])
        for i,frame,idx in actions:
            counts['child' if i else 'root'] += 1
            links[programs[idx]].append((resource,idx,i,frame,','.join(objects.get((key,i),[]))))
        offset += size+4
        resource += 1
    if (resource,entries,len(links),counts['root']) != (67,1459,93,137) or not tested <= links.keys():
        raise ValueError('Disc and capture do not match baseline')
    groups = Counter()
    rows = []
    child_candidate = False
    for code,refs in links.items():
        group = ('prior-root-bytes' if code in tested else
                 'object-candidate' if any(r[-1] for r in refs) else
                 'other-root' if any(not r[2] for r in refs) else
                 'child-only' if refs else 'no-descriptor')
        groups[group] += 1
        for ref in refs or [('',)*5]:
            if group == 'object-candidate' and ref == (56,16,1,39,'skin-ram.bin@1a7e9f0'):
                child_candidate = len(code) == 34
            rows.append((group,sha256(code).hexdigest(),len(code),*ref))
    if not child_candidate or counts['child'] != 979 or len(tested) != 12:
        raise ValueError('Historical root coverage or child fixture changed')
    print('Actions',dict(counts),'Distinct byte sequences',dict(groups))
    if args.out:
        with args.out.open('x',encoding='utf-8',newline='') as stream:
            writer = csv.writer(stream,delimiter='\t')
            writer.writerow(('group','sha256','size','resource','program','descriptor','frame','candidate'))
            writer.writerows(sorted(rows))


if __name__ == '__main__':
    main()

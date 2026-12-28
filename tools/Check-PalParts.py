"""Verify split block membership and optional local pre-split fingerprints."""
import argparse
import hashlib
import json
import re
from InventoryPal import build, pcs

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--baseline', action='store_true', help='Compare local pre-split .baseline.json files')
args = parser.parse_args()
for unit in ('core_extra','core_live','core_menu','core_catalog'):
    path = build / (unit+'.inc')
    with path.open('rb') as f:
        match = re.match(rb'// PAL parts (\d+)',f.readline())
    if not match:
        raise SystemExit(f'Regenerate {unit}')
    count = int(match[1])
    found = {}
    for i in range(count):
        data = (build/f'{unit}.inc.{i}.cpp').read_bytes()
        for body in data.split(b'__declspec(noinline) void run_')[1:]:
            pc = int(body.split(b'(',1)[0],16)
            if pc in found or (pc>>4)%count != i:
                raise SystemExit(f'Duplicate or misplaced {pc:x}')
            found[pc] = hashlib.sha256(body.strip()).hexdigest()
    if found.keys() != pcs(path):
        raise SystemExit(f'Dispatch mismatch in {unit}')
    if args.baseline and unit!='core_catalog':
        before = json.loads((build/f'{unit}.baseline.json').read_text())
        changed = [pc for pc in found if before.get(f'{pc:x}') != found[pc]]
        if changed or len(before)!=len(found):
            raise SystemExit(f'{unit} changed {len(changed)}, first {changed[:3]}')
    print(unit, count, 'parts,',len(found),'unique entries')

"""Scan raw sectors and sector-aligned compressed records, local PAL only."""
import mmap
import os
from pathlib import Path
import re
import struct
import zlib
from InventoryPal import build, root


def word(data, pos):
    return struct.unpack_from('<I', data, pos)[0]


def records(disc):
    count = 0
    for pos in range(0, len(disc), 2048):
        if disc[pos:pos+4] != bytes.fromhex('c5eef7ff'):
            continue
        size = 2**32 - word(disc, pos+4)
        if not 0 < size <= 0x2000000:
            raise ValueError(f'Unexpected sector size at {pos//2048}')
        dec = zlib.decompressobj(-15)
        data = dec.decompress(disc[pos+8:pos+size+2048], size+1)
        if not dec.eof or len(data) != size:
            raise ValueError(f'Incomplete sector record at {pos//2048}')
        count += 1
        yield pos//2048, data
    if count != 7026:
        raise ValueError(f'Unexpected PAL record count {count}')
    yield -1, disc


def scan(disc):
    payload = bytearray()
    totals = [0]*6
    for sector, data in records(disc):
        for match in re.finditer(b'STRB', data):
            start = match.start()
            if start+208 > len(data) or word(data,start+12) or word(data,start+48)!=208:
                continue
            size = word(data,start+8)
            if not 208 <= size <= min(len(data)-start,0x200000):
                raise ValueError(f'Bad resource at {sector}/{start}')
            resource = data[start:start+size]
            frames, buttons, programs = [word(resource,p) for p in (52,164,172)]
            for off, count, stride in [(48,frames,36),(160,buttons,20),(168,programs,8)]:
                if word(resource,off)+count*stride > size:
                    raise ValueError(f'Bad table {off} at {sector}/{start}')
            states = 0
            for j in range(buttons):
                for index in struct.unpack_from('<4h', resource,word(resource,160)+20*j):
                    if index == -1:
                        continue
                    if not 0 <= index < frames or word(resource,208+36*index+12):
                        raise ValueError(f'Inspect state {index} at {sector}/{start}')
                    states += 1
            totals = [a+b for a,b in zip(totals,(1,frames,buttons,states,programs,sector==-1))]
            payload.extend(struct.pack('<I',size))
            payload.extend(resource)
    if totals != [67,1658,151,564,1459,5]:
        raise ValueError(f'Unexpected STRB inventory {totals}')
    return payload


if __name__ == '__main__':
    iso = Path(os.environ.get('TT_DISC') or root/'Tourist Trophy TRRS.iso')
    with iso.open('rb') as stream, mmap.mmap(stream.fileno(),0,access=mmap.ACCESS_READ) as disc:
        payload = scan(disc)
    path = build/'pal-disc-strb-local.bin'
    if path.exists():
        if path.read_bytes()!=payload:
            raise ValueError('Existing private fixture differs from disc')
    else:
        with path.open('xb') as out:
            out.write(payload)
    print('PAL disc: 7026 records, 62 compressed + 5 raw STRB, 1658 descriptors, '
          '151 buttons, 564 populated states without actions, 1459 programs')

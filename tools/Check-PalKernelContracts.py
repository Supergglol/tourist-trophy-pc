"""Recheck local EUR 2.20 kernel evidence. Offline only, no BIOS output."""
from hashlib import sha256
from pathlib import Path
from struct import unpack_from

root = Path(__file__).resolve().parents[1]
rom = (root / '.tt-local/reference/bios/SCPH-77004_BIOS_V15_EUR_220.ROM0').read_bytes()
core = (root / 'build/core-local.bin').read_bytes()


def check(ok, label):
    if not ok:
        raise SystemExit('Reinspect ' + label)


def kernel(va):
    return 0x392ef0 + va - 0x80000000


def data(va):
    return 4703980 + va - 0x57c600


# Reject other revisions before applying the findings from disassembly.
for service, offset in [(115, 0x1588), (124, 0x1564), (126, 0xbc0), (130, 0x5c30)]:
    target, = unpack_from('<I', rom, kernel(0x80015500 + 4*service))
    check(target == 0x80000000 + offset, f'syscall {service}')
for offset, size, digest in [
    (0x29c, 144, '70730fa0b4953b94d8b9b8a1dd90961917e1bf74d276a8e739fbd241184da398'),
    (0x32c, 76, 'a38edbf4df81e1244124744576c8d44378616ee0ec84ea5e20391ed90a319c0d'),
    (0x180, 40, '414248873a32a8d76f2e7a55ed9a125661247bf334c7dd5b241e3d270840eed3'),
    (0xa00, 44, '16b927d11a0063068af694b1b4c7aec458c83661a66ca73aa3ba38e49c028111'),
    (0x280, 28, '9d31c63f702b4f5d69c0b630913ad1884096ca35c28c724e8e774df860b35702'),
    (0x147f4, 132, 'c43bd7af4f57bde59b4b20b2a1fc8571493fbf45f19a3b558c155480e790ced1'),
    (0xee58, 0x6b8, '2ee3128762f07f1c48c651b6ac29eebb54ccb9c369731d72bdf509a059cbf367'),
    (0x13fb8, 0xf0, 'ee33d4ff6da014a76ddeed23cb3f57e3df0b36669a400eed48cb02c4017135a3'),
    (0x142b8, 0x1e0, '9d90915af416d1701221995b23835bb730f2bcfcdb5fb93d8c5eae17118e6279'),
    (0xff08, 0xb0, '6dc7bcfdfdadcf1a262e0004a476bc31841f85b8370380c5498dad5e89a53a41'),
    (0x16a20, 64, 'c3543ce8c176e9c94b202d54026ec498b704d4a8f43b714927744e908c6d88c3'),
    (0x1588, 24, 'f714c52bbbe41e41e566cddf0cdf97e415e8c090ce34f8202bf68ad9a223b2df'),
    (0x1654, 76, 'b07c8dc4aef5e8f320906a0fb82733f82e78aa22218e848bc7095fcf90fa8f7e'),
    (0x1564, 20, '8ca0beffe5a58114bf5b18aacefb65f4e8701d7429c4ca18c17f453ab8707e22'),
    (0xbc0, 12, '39aeafcedb1550230fbe006db82f53614e5b9474fffc5d9070d79f71ec993e1a'),
    (0x1010, 16, '0bfee9f0c19f040b659d32e4b061f6e4b4b192d05d6e68fc719466919ce8dd68'),
    (0x5c08, 528, 'a7058e1a3612ee8e43370d348c73d0e1ed17c584105cf7900f46c104fbbd4589'),
]:
    p = kernel(0x80000000 + offset)
    check(sha256(rom[p:p+size]).hexdigest() == digest, f'kernel {offset:x}')
check(rom[0x1f8:0x1fc] == bytes(4), 'MachineType')
sces = (root / 'build/SCES_533.72').read_bytes()
check(unpack_from('<4I', sces, 0x102c4f8-0xfff000) ==
      unpack_from('<4I', core, 308+0x509cd0-0x100000) ==
      (0x24030056, 12, 0x03e00008, 0), 'SCES/CORE SetTLBEntry wrapper')
for number, pc in enumerate((0x509cc0,0x509d10,0x509d30,0x509d50),85):
    wrapper=unpack_from('<4I',core,308+pc-0x100000)
    check(wrapper==(0x24030000|(-number&65535),12,0x03e00008,0), f'negative wrapper {number}')
print('Negative TLB wrappers 4/4 and EUR interrupt return verified')
check(b'undefined' in rom[kernel(0x80015a49):][:25], 'Deci2Call fallback')
# 124 never reaches the standard table. The exception veneer compares
# the syscall number and jumps directly into the DECI2 service.
def jump(offset):
    word, = unpack_from('<I', rom, kernel(0x80000000 + offset))
    check(word >> 26 in (2, 3), 'J/JAL at %x' % offset)
    return (word & 0x3ffffff) << 2


check(jump(0x294) == 0x147f4 and jump(0x14834) == jump(0x14864) == 0xf2c0,
      'DECI2 dispatch')
check(jump(0x106c) == 0xf510 and jump(0xf5c4) == 0xf488, 'DECI2 startup')
check(tuple(unpack_from('<H', rom, kernel(0x8000f4d8 + i*4))[0] for i in range(4))
      == (1, 0x201, 0x21f, 0x230), 'DECI2 reserved protocols')
print('EUR 2.20: 115 one-shot INTC2, 124 dedicated DECI2 vector, 126 retail 0')
print('DECI2 startup protocols 0001,0201,021f,0230. No live transport verified.')

reference = unpack_from('<7I', rom, kernel(0x80015ef8))
guest = unpack_from('<7I', core, data(0x5a80e0))
check(reference[:3] == guest[:3] == (13, 18, 8), 'TLB counts')
h = 14695981039346656037
for group, count in enumerate(reference[:3]):
    begin = kernel(reference[group+4])
    src = data(guest[group+4])
    check(src == data(0x5a7e70 + 16 * sum(guest[:group])), 'TLB layout')
    block = rom[begin:begin+16*count]
    check(len(block) == 16*count and block == core[src:src+16*count], 'TLB descriptors')
    for byte in block:
        h = ((h ^ byte) * 1099511628211) & 0xffffffffffffffff
check(h == 0x4396d915b2702866, 'TLB fingerprint')
print('130: 39/39 descriptors match CORE. Slot 0 preserved, Wired 31, next 39.')

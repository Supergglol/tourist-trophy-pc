"""Independent integer-lane EE MMI reference for DiffPal. No C++ emitter calls."""
import struct


def apply(w, x, r):
    """Return False without mutation outside the supported packed operations."""
    if w >> 26 != 28:
        return False
    s, t, d = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    sub, fn, shift = w & 2047, w & 63, (w >> 6) & 31
    # Snapshot before writing. Packed operations overwrite all 128 bits.
    lhs = struct.pack('<QQ',r[s],x[34+s])
    rhs = struct.pack('<QQ',r[t],x[34+t])
    if sub in (0x588,0x5a8):
        start = 8 if sub == 0x5a8 else 0
        out = b''.join(rhs[i:i+2]+lhs[i:i+2] for i in range(start,start+8,2))
    elif sub == 0x5c8:
        out = b''.join(v[i:i+2] for v in (rhs,lhs) for i in range(0,16,4))
    elif sub == 0x6c9 and not s:
        out = b''.join(rhs[i:i+2] for i in (6,4,2,0,14,12,10,8))
    elif sub == 0x7c8 and not s:
        out = b''.join(((red>>3) | ((green>>3)<<5) | ((blue>>3)<<10) |
                        ((alpha>>7)<<15)).to_bytes(4,'little')
                       for red,green,blue,alpha in struct.iter_unpack('4B',rhs))
    elif fn in (52,54,55,60,62,63) and not s:
        bits = 16 if fn < 60 else 32
        mask = (1<<bits)-1
        amount = shift % bits
        width = bits//8
        values = (int.from_bytes(rhs[j:j+width],'little',signed=fn in (55,63))
                  for j in range(0,16,width))
        out = b''.join(((a<<amount if fn in (52,60) else a>>amount)&mask).to_bytes(width,'little')
                       for a in values)
    elif sub in (0x108,0x148,0x1c8,0x1e8,0x248,0x608,0x428,0xc8):
        bits = 8 if sub in (0x248,0x608) else 32 if sub in (0x428,0xc8) else 16
        width = bits//8
        mask = (1<<bits)-1
        out = bytearray()
        for i in range(0,16,width):
            a,b = (int.from_bytes(v[i:i+width],'little',signed=sub!=0x428) for v in (lhs,rhs))
            if sub == 0x108: value = a+b
            elif sub in (0x148,0x248): value = a-b
            elif sub in (0x1c8,0xc8): value = max(a,b)
            elif sub == 0x1e8: value = min(a,b)
            elif sub == 0x608: value = max(-128,min(127,a+b))
            else: value = min(mask,a+b)
            out.extend((value&mask).to_bytes(width,'little'))
    else:
        return False
    if d:
        r[d],x[34+d] = struct.unpack('<QQ',out)
    return True


if __name__ == '__main__':
    cases = 0

    def check(sub, bits, a, b, expected, unary=False):
        global cases
        def pack(seq):
            return sum((n&((1<<bits)-1))<<(bits*i) for i,n in enumerate(seq*(128//bits//len(seq))))
        for dest in (0,1,2,3):
            r,x = [0]*32,[0]*108
            for i,seq in enumerate((a,b),1):
                value = pack(seq)
                r[i],x[34+i] = value&((1<<64)-1),value>>64
            before = r[:],x[:]
            word = (28<<26) | ((not unary)<<21) | (2<<16) | (dest<<11) | sub
            if not apply(word,x,r):
                raise ValueError(hex(word))
            if dest:
                value = pack(expected)
                before[0][dest],before[1][34+dest] = value&((1<<64)-1),value>>64
            if (r,x)!=before:
                raise ValueError(hex(word))
            cases += 1

    check(0x108,16,[32767,-1],[1,1],[-32768,0])
    check(0x148,16,[-32768,0],[1,1],[32767,-1])
    check(0x1c8,16,[1,-3],[-1,-2],[1,-2])
    check(0x1e8,16,[1,-3],[-1,-2],[-1,-3])
    check(0x248,8,[-128,0],[1,1],[127,-1])
    check(0x608,8,[127,-127,50,-40],[1,-2,-60,60],[127,-128,-10,20])
    check(0x428,32,[-1,0],[1,1],[-1,1])
    check(0xc8,32,[-1,-2],[1,-3],[1,-2])
    check(0x7c8,32,[0],[0xffffffff,0xff,0xff00,0xff0000],[65535,31,992,31744],True)
    check(0x6c9,16,[0],list(range(8)),[3,2,1,0,7,6,5,4],True)
    check(0x588,16,list(range(8)),list(range(10,18)),[10,0,11,1,12,2,13,3])
    check(0x5a8,16,list(range(8)),list(range(10,18)),[14,4,15,5,16,6,17,7])
    check(0x5c8,16,list(range(8)),list(range(10,18)),[10,12,14,16,0,2,4,6])
    for bits,fn in ((16,52),(32,60)):
        top=1<<(bits-1)
        check(fn|((bits-1)<<6),bits,[0],[3,2],[top,0],True)
        check((fn+2)|(1<<6),bits,[0],[-1,2],[top-1,1],True)
        check((fn+3)|(1<<6),bits,[0],[-1,2],[-1,1],True)
    print('PAL MMI oracle OK',cases,'cases')

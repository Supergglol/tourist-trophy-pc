"""Sparse captured EE heap windows for allocator paths beyond the static image."""

WINDOWS = ((0x96d000,0x96e000),(0x977000,0x97a000))
SIZE = sum(end-start for start,end in WINDOWS)


def heap_windows(ram,arena,arena_end):
    """Pack in ascending guest order; input is the full skin-ram capture."""
    data = b''.join(ram[start:end] for start,end in WINDOWS)
    if len(data)!=SIZE:
        raise ValueError('Short PAL heap window')
    if any(arena<=v<arena_end for v in memoryview(data).cast('I')):
        raise ValueError('Potential synthetic arena alias in heap window')
    return data


def heap_offset(addr,n,base):
    """Return a packed offset or None, rejecting accesses crossing a gap."""
    for start,end in WINDOWS:
        if start<=addr<=end-n:
            return base+addr-start
        base+=end-start
    return None


if __name__=='__main__':
    from InventoryPal import build
    data=heap_windows((build/'skin-ram.bin').read_bytes(),0x1be0000,0x1bf0000)
    for start,end in WINDOWS:
        for width in (1,2,4,8,16):
            assert heap_offset(start-width,width,0) is None
            assert heap_offset(end,width,0) is None
            assert heap_offset(start,width,0) is not None
            assert heap_offset(end-width,width,0) is not None
            assert heap_offset(end-width+1,width,0) is None
    print('Heap window checks passed,',len(data),'captured bytes')

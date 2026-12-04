r"""Prints the EXE entries of Windows' compatibility database (C:\Windows\apppatch\sysmain.sdb, read-only) for an exe
name, and optionally a layer's shims.

Usage: python tools/sdb.py adsanguo.exe [WinXPSp2_GW]"""
import struct
import sys

d = open(r'C:\Windows\apppatch\sysmain.sdb', 'rb').read()
want = sys.argv[1].lower()


def walk(pos, end, depth, out):
    while pos < end:
        tag = struct.unpack_from('<H', d, pos)[0]
        t = tag & 0xF000
        if t == 0x1000: out.append((depth, tag, None, pos)); pos += 2
        elif t == 0x2000: out.append((depth, tag, d[pos + 2], pos)); pos += 3
        elif t == 0x3000: out.append((depth, tag, struct.unpack_from('<H', d, pos + 2)[0], pos)); pos += 4
        elif t in (0x4000, 0x6000): out.append((depth, tag, struct.unpack_from('<I', d, pos + 2)[0], pos)); pos += 6
        elif t == 0x5000: out.append((depth, tag, struct.unpack_from('<Q', d, pos + 2)[0], pos)); pos += 10
        elif t == 0x7000:
            n = struct.unpack_from('<I', d, pos + 2)[0]
            out.append((depth, tag, n, pos))
            walk(pos + 6, pos + 6 + n, depth + 1, out)
            pos += 6 + n
        elif t in (0x8000, 0x9000):
            n = struct.unpack_from('<I', d, pos + 2)[0]
            out.append((depth, tag, d[pos + 6:pos + 6 + n], pos)); pos += 6 + n
        else:
            raise ValueError(f'tag {tag:#x} at {pos:#x}')
    return out


tags = walk(12, len(d), 0, [])
st = next(p for dep, tag, v, p in tags if tag == 0x7801)


def sref(off):
    p = st + off
    n = struct.unpack_from('<I', d, p + 2)[0]
    return d[p + 6:p + 6 + n].decode('utf-16-le').rstrip('\0')


def show(i):
    dep0 = tags[i][0]
    j = i
    while True:
        dep, tag, v, p = tags[j]
        if j > i and dep <= dep0: break
        if tag & 0xF000 == 0x6000: v = repr(sref(v))
        elif tag & 0xF000 == 0x8000: v = repr(v.decode('utf-16-le').rstrip('\0'))
        elif tag & 0xF000 == 0x9000: v = v.hex()[:64]
        elif isinstance(v, int): v = hex(v)
        print('  ' * (dep - dep0) + f'{tag:#06x} {v}')
        j += 1


for i, (dep, tag, v, p) in enumerate(tags):
    if tag == 0x7007:
        k = i + 1
        name = next((sref(tags[x][2]) for x in range(k, k + 4) if tags[x][1] == 0x6001), '')
        if name.lower() == want:
            show(i)
            print()

if len(sys.argv) > 2:
    for i, (dep, tag, v, p) in enumerate(tags):
        if tag == 0x700b and tags[i + 1][1] == 0x6001 and sref(tags[i + 1][2]).lower() == sys.argv[2].lower() and dep <= 2:
            show(i)

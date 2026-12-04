"""Lists or extracts an InstallShield 6 cabinet set (data1.hdr + data1.cab, data2.cab, ...), as on the Dragon Throne
disc.

Usage: python tools/is6cab.py <dir with data1.hdr>          list
       python tools/is6cab.py <dir with data1.hdr> outdir   extract into outdir/<file group>/<directories>

Format (as read by unshield): every file starts with a 20-byte common header ('ISc(', version, volume info,
descriptor offset, size). In data1.hdr the cabinet descriptor holds the file table offset, the directory and file
counts; the file table is directory_count offsets to directory names; the file descriptors (0x57 bytes each) follow
at file_table_offset2. Each data<N>.cab has a volume header after the common header: the first and last file it
holds and, for files split between volumes, where their pieces lie. Compressed files are a run of chunks, each a
16-bit length then raw deflate data; a split file is the concatenation of its pieces."""
import pathlib
import struct
import sys
import zlib

FILE_SPLIT, FILE_OBFUSCATED, FILE_COMPRESSED, FILE_INVALID = 1, 2, 4, 8


def u32(d, p): return struct.unpack_from('<I', d, p)[0]
def cstr(d, p): return d[p:d.index(b'\0', p)].decode('latin1')


class Volume:
    def __init__(self, path):
        self.d = path.read_bytes()
        assert self.d[:4] == b'ISc(', f'{path}: not an InstallShield cabinet'
        f = struct.unpack_from('<IIII' + 'II' * 6, self.d, 20)
        self.first, self.last = f[2], f[3]
        lo = lambda i: f[4 + 2 * i] | f[5 + 2 * i] << 32
        self.first_off, self.first_size, self.first_csize = lo(0), lo(1), lo(2)
        self.last_off, self.last_size, self.last_csize = lo(3), lo(4), lo(5)


def entries(hdr):
    d = hdr.read_bytes()
    assert d[:4] == b'ISc(', 'not an InstallShield header'
    desc = u32(d, 12)
    table = desc + u32(d, desc + 0xc)
    ndirs, nfiles, off2 = u32(d, desc + 0x1c), u32(d, desc + 0x28), u32(d, desc + 0x2c)
    dirs = [cstr(d, table + u32(d, table + 4 * i)) for i in range(ndirs)]
    for i in range(nfiles):
        p = table + off2 + i * 0x57
        flags, size, csize, data_off = struct.unpack_from('<HQQQ', d, p)
        name_off, dir_index = struct.unpack_from('<IH', d, p + 2 + 24 + 32)
        volume = struct.unpack_from('<H', d, p + 0x55)[0]
        if flags & FILE_INVALID or not name_off: continue
        yield i, dirs[dir_index], cstr(d, table + name_off), flags, size, csize, data_off, volume


def groups(hdr):
    """{file index: file group name}; the descriptor lists 71 hash chains of file groups"""
    d = hdr.read_bytes()
    desc = u32(d, 12)
    out = {}
    for i in range(71):
        off = u32(d, desc + 0x3e + 4 * i)
        while off:
            _, group, off = struct.unpack_from('<III', d, desc + off)
            name = cstr(d, desc + u32(d, desc + group))
            first, last = struct.unpack_from('<II', d, desc + group + 0x16)
            out.update(dict.fromkeys(range(first, last + 1), name))
    return out


def raw_data(vols, index, flags, csize, off, volume):
    """the stored bytes of a file, joined across volumes when it is split"""
    out = bytearray()
    while True:
        v = vols[volume]
        if index == v.last and flags & FILE_SPLIT and len(out) == 0:
            n = v.last_csize if flags & FILE_COMPRESSED else v.last_size
            out += v.d[off:off + n]
        elif len(out):
            n = v.first_csize if flags & FILE_COMPRESSED else v.first_size
            out += v.d[v.first_off:v.first_off + n]
        else:
            out += v.d[off:off + csize]
        if len(out) >= csize: return bytes(out[:csize])
        volume += 1


def unpack(raw, flags, size):
    assert not flags & FILE_OBFUSCATED, 'obfuscated files are not supported'
    if not flags & FILE_COMPRESSED: return raw
    out, p = bytearray(), 0
    while p < len(raw) and len(out) < size:
        n = struct.unpack_from('<H', raw, p)[0]; p += 2
        out += zlib.decompressobj(-15).decompress(raw[p:p + n]); p += n
    assert len(out) == size, 'size mismatch'
    return bytes(out)


def main():
    src = pathlib.Path(sys.argv[1])
    out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else None
    vols = {int(p.stem[4:]): Volume(p) for p in src.glob('data*.cab')}
    group = groups(src / 'data1.hdr')
    for index, folder, name, flags, size, csize, off, volume in entries(src / 'data1.hdr'):
        rel = (folder + '\\' + name).lstrip('\\')
        g = group.get(index, 'nogroup').replace('<', '').replace('>', '_')
        if out is None:
            print(f'{size:>10} {csize:>10} v{volume} f{flags:x} {g}: {rel}')
            continue
        dst = out / g / pathlib.PureWindowsPath(rel)
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(unpack(raw_data(vols, index, flags, csize, off, volume), flags, size))


if __name__ == '__main__':
    main()

"""LEGO Racers 2 GAMEDATA.GTC extractor.

Archive layout (reverse engineered from LEGO Racers 2.exe, cFileCat @ 0x4a2560.., decompressor @ 0x4e7bb0):

  FILELIST.INF  records of 0x88 bytes: char name[0x80]; u32 offset; u32 size;
                offsets address a virtual uncompressed image ("GameData.Dat"), 0x800 aligned.
  COMPRESS.INF  records of 20 bytes, one per 0x20000-byte chunk of the virtual image:
                u32 gtcOffset; u32 compSize; u32 paddedSize; u32 unkA; u32 unkB;
                If paddedSize >= 0x20000 the chunk is stored raw. Otherwise the compressed
                bytes are RIGHT-aligned inside the padded slot (the game reads the slot to the
                end of its buffer and decompresses in place).
  GAMEDATA.GTC  the chunk slots, back to back.

usage:
  gtc.py list    <install dir>
  gtc.py extract <install dir> <out dir> [name substring filter]
"""
import os, struct, sys

CHUNK = 0x20000


def decompress(src: bytes) -> bytearray:
    """Port of the routine at 0x4e7bb0. LZ with a 32-bit LSB-first control word."""
    out = bytearray()
    pos = 4
    bits = int.from_bytes(src[0:4], 'little')
    nbits = 32

    def consume():
        nonlocal bits, nbits, pos
        bits >>= 1
        nbits -= 1
        if nbits == 0:
            bits = int.from_bytes(src[pos:pos + 4], 'little')
            pos += 4
            nbits = 32

    while True:
        if not bits & 1:                      # 0: literal
            out.append(src[pos]); pos += 1
            consume()
            continue
        consume()
        if bits & 1:                          # 11: long match, 13-bit distance
            w = src[pos] | (src[pos + 1] << 8); pos += 2
            length = w & 7
            dist = 0x2000 - (w >> 3)
            if length == 0:
                b = src[pos]; pos += 1
                if b & 0x80:
                    dist += 0x2000
                b &= 0x7f
                if b == 1:                    # end of stream
                    return out
                if b == 0:
                    length = src[pos] | (src[pos + 1] << 8); pos += 2
                else:
                    length = b + 2
            else:
                length += 2
        else:                                 # 10: short match, 8-bit distance, length 2..5
            dist = 0x100 - src[pos]; pos += 1
            length = 2
            consume()
            if bits & 1:
                length += 2
            consume()
            if bits & 1:
                length += 1
        start = len(out) - dist
        if dist >= length:
            out += out[start:start + length]
        else:
            for i in range(length):
                out.append(out[start + i])
        consume()


def read_index(root):
    def find(name):
        for f in os.listdir(root):
            if f.lower() == name.lower():
                return os.path.join(root, f)
        raise FileNotFoundError(name)
    c = open(find('COMPRESS.INF'), 'rb').read()
    chunks = [struct.unpack_from('<5I', c, i) for i in range(0, len(c), 20)]
    f = open(find('FILELIST.INF'), 'rb').read()
    files = []
    for i in range(0, len(f), 0x88):
        name = f[i:i + 0x80].split(b'\0')[0].decode('latin1')
        off, size = struct.unpack_from('<II', f, i + 0x80)
        files.append((name, off, size))
    return find('GAMEDATA.GTC'), chunks, files


class Archive:
    def __init__(self, root):
        gtc, self.chunks, self.files = read_index(root)
        self.f = open(gtc, 'rb')
        self.cache = {}

    def chunk(self, n):
        if n not in self.cache:
            if len(self.cache) > 8:
                self.cache.clear()
            off, comp, padded, _, _ = self.chunks[n]
            self.f.seek(off)
            slot = self.f.read(padded)
            if padded >= CHUNK:
                data = slot
            else:
                data = bytes(decompress(slot[padded - comp:]))
            self.cache[n] = data
        return self.cache[n]

    def read(self, off, size):
        out = bytearray()
        while size > 0:
            n, o = divmod(off, CHUNK)
            part = self.chunk(n)[o:o + size]
            if not part:
                raise EOFError(f'chunk {n} short at {off:#x}')
            out += part; off += len(part); size -= len(part)
        return bytes(out)


def main():
    cmd, root = sys.argv[1], sys.argv[2]
    ar = Archive(root)
    if cmd == 'list':
        for name, off, size in ar.files:
            print(f'{off:08x} {size:9d} {name}')
    elif cmd == 'extract':
        out = sys.argv[3]
        flt = sys.argv[4].upper() if len(sys.argv) > 4 else ''
        n = 0
        for name, off, size in sorted(ar.files, key=lambda t: t[1]):
            if flt not in name.upper():
                continue
            path = os.path.join(out, *name.split('\\'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as fh:
                fh.write(ar.read(off, size))
            n += 1
            if n % 500 == 0:
                print(n, 'files...', flush=True)
        print('extracted', n, 'files to', out)


if __name__ == '__main__':
    main()

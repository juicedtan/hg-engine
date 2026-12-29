# Makes the volcanic ash particles from the sandstorm in your own ROM while the game builds, so none of the original art is in this repo.
# 9_546 = gray ash, 9_547 = a few orange embers
import os, struct, sys
SAND, ASH, EMBER = '9_220', '9_546', '9_547'
BLOCKS = [(8, 12), (9, 12), (10, 8), (11, 12), (16, 20), (24, 8), (25, 8), (26, 16), (27, 4), (28, 8), (29, 16)]  # flag bit, size

def split(c): return c & 31, c >> 5 & 31, c >> 10 & 31
def join(r, g, b): return min(31, int(r + .5)) | min(31, int(g + .5)) << 5 | min(31, int(b + .5)) << 10
def light(c): r, g, b = split(c); return .3 * r + .59 * g + .11 * b

def recolor(data, tint, amount):
    d = bytearray(data)
    if d[:4] != b' APS': raise ValueError('not a particle file')
    emitters, textures = struct.unpack_from('<HH', d, 8)
    tex = struct.unpack_from('<I', d, 24)[0]
    spots, p = [], 32
    for _ in range(emitters):
        flags = struct.unpack_from('<I', d, p)[0]
        count = struct.unpack_from('<i', d, p + 16)[0]
        if count > 4096: struct.pack_into('<i', d, p + 16, max(4096, int(count * amount)))
        spots.append(p + 34)
        p += 88
        for bit, size in BLOCKS:
            if flags >> bit & 1:
                if bit == 9: spots += [p, p + 2]   # color change over time
                if bit == 16: spots.append(p + 10)  # color of smaller particles
                p += size
    if p != tex: raise ValueError('unexpected particle layout')
    for s in spots:
        c = struct.unpack_from('<H', d, s)[0]; l = light(c) / 31
        struct.pack_into('<H', d, s, join(*[x * l for x in tint]) | c & 0x8000)
    for _ in range(textures):  # the pictures lose their own color, so only the tint shows
        if d[p:p + 4] != b' TPS': raise ValueError('unexpected picture layout')
        kind, size, pal, palsize, _a, _b, total = struct.unpack_from('<7I', d, p + 4)
        a, n = (p + 32, size) if kind & 15 == 7 else (p + pal, palsize)
        for i in range(a, a + n, 2):
            c = struct.unpack_from('<H', d, i)[0]; l = light(c)
            struct.pack_into('<H', d, i, join(l, l, l) | c & 0x8000)
        p += total
    return bytes(d)

if __name__ == '__main__':
    folder = sys.argv[1]
    path = lambda n: os.path.join(folder, n)
    sand = open(path(SAND), 'rb').read()
    for name, tint, amount in ((ASH, (27, 26, 25), 1), (EMBER, (31, 15, 3), .2)):
        try: out = recolor(sand, tint, amount)
        except (ValueError, struct.error) as e:
            print('ash_particles: %s, so the ash keeps the sandstorm colors' % e); out = sand
        open(path(name), 'wb').write(out)

#!/usr/bin/env python3
"""Big battle sprites: cuts a picture of up to 96x96 into a normal 160x80 sprite file (see src/big_sprites.c).

usage: python3 scripts/bigsprite.py FOLDER front.png back.png
FOLDER is a folder in data/graphics/sprites, like mega_tinkaton. Both pictures need the same 16 colors in the same
order, color 0 is the background. The colors of front.png are the normal ones, those of back.png the shiny ones.
"""
import os, sys
from PIL import Image

MARK = (5, 10, 3, 12, 15, 1, 8, 14)
PIECES = ((8, 16, 80, 80, 0, 0), (0, 16, 8, 80, 80, 0), (88, 16, 8, 80, 88, 0), (0, 0, 64, 16, 96, 0), (64, 0, 32, 16, 96, 16))


def cut(path):
    a = Image.open(path)
    if a.mode != 'P' or a.width > 96 or a.height > 96 or max(a.tobytes()) > 15:
        sys.exit('STOP, nothing was changed: %s has to be 96x96 or smaller, with 16 colors.' % path)
    full = Image.new('P', (96, 96), 0)
    full.paste(a, ((96 - a.width) // 2, 96 - a.height))
    out = Image.new('P', (160, 80), 0)
    out.putpalette(a.getpalette()[:48])
    for x, y, w, h, u, v in PIECES:
        out.paste(full.crop((x, y, x + w, y + h)), (u, v))
    # the game unlocks a sprite with its first 4 pixels, those have to be empty: they go to a free spot in the second cell
    out.paste(out.crop((0, 0, 4, 1)), (144, 40))
    out.paste(0, (0, 0, 4, 1))
    for i, c in enumerate(MARK):
        out.putpixel((152 + i, 79), c)
    return out


if __name__ == '__main__':
    if len(sys.argv) != 4: sys.exit(__doc__)
    folder = 'data/graphics/sprites/' + sys.argv[1]
    if not os.path.isdir(folder): sys.exit('STOP, nothing was changed: there is no ' + folder)
    done = [(name, cut(path)) for name, path in zip(('front', 'back'), sys.argv[2:])]
    for name, img in done:
        for gender in ('male', 'female'):
            if os.path.getsize('%s/male/%s.png' % (folder, name)): img.save('%s/%s/%s.png' % (folder, gender, name), bits=4)
    print('%s has big battle sprites now.' % sys.argv[1])

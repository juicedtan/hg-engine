#!/usr/bin/env python3
"""Adds your own sprites and draws a picture of the result, so no build is needed to look at them.

  python3 scripts/addsprite.py missing         lists everything that still has the Bulbasaur placeholder
  python3 scripts/addsprite.py check           only draws preview.png, changes nothing in the game
  python3 scripts/addsprite.py add             puts them in the game and draws preview.png

  python3 scripts/addsprite.py followers "PATH"  copies the missing walking sprites out of the Generation 9 Resource Pack for
                                                 Pokemon Essentials. PATH is the unpacked folder. Run check and add after it

It takes every picture in D:\\personal\\ROM Hacks\\HGSS Sprites (another folder: --from "PATH"). The names say what they are:
  iron_hands.png              front             iron_hands_shiny.png        shiny front
  iron_hands_back.png         back              iron_hands_shiny_back.png   shiny back
  iron_hands_walk.png         walking sprite    iron_hands_shiny_walk.png   shiny walking sprite
A front needs a back with it, the rest is optional. Any size works, but up to 96x96 is best. A see-through or
one-color background is removed. A walking sheet is 4 wide and 4 high: down, left, right, up."""
import os, re, shutil, sys
from collections import Counter
from PIL import Image, ImageDraw

SPRITES, HEIGHTS = 'data/graphics/sprites/', 'data/HeightTable.c'
FOLDER = '/mnt/d/personal/ROM Hacks/HGSS Sprites'
KINDS = ('_shiny_back', '_back_shiny', '_shiny_walk', '_walk_shiny', '_shiny', '_back', '_walk', '_front', '')
CLEAR = (0, 0, 0, 0)

def stop(text): sys.exit('STOP: ' + text)

def filled(path): return os.path.exists(path) and os.path.getsize(path) > 0

def pixels(path): return Image.open(path).tobytes()

def missing():
    rows = [d for d in sorted(os.listdir(SPRITES)) if os.path.isdir(SPRITES + d) and not d.isdigit() and d not in ('bulbasaur', 'lurantis_large')]
    battle, walk = pixels(SPRITES + 'gigantamax_venusaur/male/front.png'), pixels(SPRITES + 'gigantamax_venusaur/overworld.png')
    a, b = [], []
    for d in rows:
        front = SPRITES + d + '/male/front.png'
        if not filled(front): front = SPRITES + d + '/female/front.png'
        if filled(front) and pixels(front) == battle: a.append(d)
        elif filled(SPRITES + d + '/overworld.png') and pixels(SPRITES + d + '/overworld.png') == walk and not re.match('mega_|primal', d): b.append(d)
    big = [d for d in a if d.startswith('gigantamax')]
    print('No battle sprites (%d):\n  %s\n' % (len(a) - len(big), '\n  '.join(d for d in a if d not in big)))
    print('No Gigantamax sprites (%d), not used by the game yet.\n' % len(big))
    print('Battle sprites are fine, no walking sprite (%d):\n  %s' % (len(b), '\n  '.join(b)))

FORMS = {'eiscue_noice_face': 'EISCUE_1', 'morpeko_hangry': 'MORPEKO_1', 'palafin_hero': 'PALAFIN_1', 'tauros_combat': 'TAUROS_1',
         'tauros_blaze': 'TAUROS_2', 'tauros_aqua': 'TAUROS_3', 'ogerpon_wellspring_mask': 'OGERPON_1', 'ogerpon_hearthflame_mask': 'OGERPON_2',
         'ogerpon_cornerstone_mask': 'OGERPON_3', 'terapagos_terastal': 'TERAPAGOS_1', 'terapagos_stellar': 'TERAPAGOS_2', 'zacian_crowned': 'ZACIAN_1',
         'zamazenta_crowned': 'ZAMAZENTA_1', 'cramorant_gulping': 'CRAMORANT_1', 'cramorant_gorging': 'CRAMORANT_2'}
BASE = '''scream_tail brute_bonnet slither_wing sandy_shocks iron_treads iron_hands iron_jugulis iron_moth frigibax arctibax baxcalibur
wo_chien chien_pao ting_lu chi_yu iron_valiant koraidon miraidon iron_leaves poltchageist sinistcha okidogi munkidori fezandipiti ogerpon
gouging_fire raging_bolt iron_boulder iron_crown terapagos'''.split()

def followers(path):
    if not os.path.isdir(path): stop('there is no folder ' + path)
    if not os.path.isdir(FOLDER): stop('there is no folder ' + FOLDER)
    have = {False: {}, True: {}}
    for top, _, files in os.walk(path):
        part = os.path.basename(top).lower()
        if part.startswith('followers'):
            for f in files:
                if f.lower().endswith('.png'): have['shiny' in part].setdefault(f[:-4].upper(), os.path.join(top, f))
    if not have[False]: stop('no Followers folder with pictures in ' + path)
    empty = pixels(SPRITES + 'gigantamax_venusaur/overworld.png'); found, none = [], []
    for name in BASE + list(FORMS):
        if pixels(SPRITES + name + '/overworld.png') != empty: continue
        code = FORMS.get(name, name.replace('_', '').upper())
        if code not in have[False]: none.append(name); continue
        found.append(name)
        for shiny, end in ((False, '_walk.png'), (True, '_shiny_walk.png')):
            if code in have[shiny]: shutil.copyfile(have[shiny][code], os.path.join(FOLDER, name + end))
    print('Copied %d to %s:\n  %s' % (len(found), FOLDER, ', '.join(found)))
    if none: print('Not in the pack:\n  ' + ', '.join(none))
    print('Now run: python3 scripts/addsprite.py check')

def load(path):
    """the picture at its real size, without its background"""
    im = Image.open(path).convert('RGBA'); px = im.load(); w, h = im.size
    if min(px[x, y][3] for x in range(w) for y in range(h)) > 127:  # no see-through part: the color in the corner goes, from the edges in
        back = px[0, 0]; todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
        while todo:
            x, y = todo.pop()
            if 0 <= x < w and 0 <= y < h and px[x, y] == back:
                px[x, y] = CLEAR; todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
        if max(back[:3]) - min(back[:3]) > 60:  # a bright background also goes between arms and legs. White or black could be part of the Pokemon
            for y in range(h):
                for x in range(w):
                    if px[x, y] == back: px[x, y] = CLEAR
    for y in range(h):
        for x in range(w): px[x, y] = px[x, y][:3] + (255,) if px[x, y][3] > 127 else CLEAR
    for k in range(12, 1, -1):  # a sprite that was made bigger goes back to its own size
        if w % k == 0 and h % k == 0:
            small = im.resize((w // k, h // k), 0)
            if small.resize((w, h), 0).tobytes() == im.tobytes(): return small
    return im

def trim(im, notes, what, limit=96):
    box = im.getchannel('A').getbbox()
    if not box: stop(what + ' is empty.')
    im = im.crop(box)
    if max(im.size) > limit:
        old = im.size; k = limit / max(old)
        im = im.resize((max(1, int(old[0] * k)), max(1, int(old[1] * k))), 0)
        notes.append('%s was %dx%d and got shrunk, it may look rough' % (what, *old))
    return im, box

def pairs(im, shiny):
    """every pixel as (normal color, shiny color)"""
    a, b = im.load(), shiny.load() if shiny else None
    out = {}
    for y in range(im.height):
        for x in range(im.width):
            if a[x, y][3]:
                s = b[x, y] if b else None
                out[x, y] = (a[x, y][:3], s[:3] if s and s[3] else None)
    return out

def dist(p, q): return sum((i - j) ** 2 * k for i, j, k in zip(p, q, (3, 4, 2)))

def palette(parts, notes, limit=15):
    """one palette for all the parts, normal and shiny. gives back the colors and the number of each pixel"""
    known = {}
    for part in parts:
        for n, s in part.values():
            if s: known.setdefault(n, Counter())[s] += 1
    def shiny(n):
        if n in known: return known[n].most_common(1)[0][0]
        if not known: return n
        near = min(known, key=lambda c: dist(c, n)); return known[near].most_common(1)[0][0] if dist(near, n) < 1500 else n
    parts = [{k: (n, s or shiny(n)) for k, (n, s) in p.items()} for p in parts]
    count = Counter(v for p in parts for v in p.values()); goal = {c: c for c in count}
    first = len({n for n, s in count})
    # stray pixels of a shiny that does not line up perfectly are not worth a color
    groups = {c: [c, n] for c, n in count.items()}
    if len(groups) > 200:
        step = 8
        while len(groups) > 200:
            new = {}
            for c, n in count.items(): new.setdefault(tuple(tuple(v // step for v in t) for t in c), Counter())[c] += n
            groups = {}
            for g in new.values():
                top = g.most_common(1)[0][0]; groups[top] = [top, sum(g.values())]
                for c in g: goal[c] = top
            step += 8
    while len(groups) > limit:
        keys = list(groups); best = None
        for i, a in enumerate(keys):
            for b in keys[i + 1:]:
                na, nb = groups[a][1], groups[b][1]
                cost = (dist(a[0], b[0]) + dist(a[1], b[1])) * na * nb / (na + nb)
                if best is None or cost < best[0]: best = (cost, a, b)
        _, a, b = best
        if groups[a][1] < groups[b][1]: a, b = b, a
        groups[a][1] += groups.pop(b)[1]
        for c in goal:
            if goal[c] == b: goal[c] = a
    if first > limit: notes.append('had %d colors, now %d' % (first, len(groups)))
    order = sorted(groups, key=lambda c: sum(c[0])); number = {c: i + 1 for i, c in enumerate(order)}
    return order, [{k: number[goal[v]] for k, v in p.items()} for p in parts]

def colors(order, which):
    p = [(164, 180, 131)] + [c[which] for c in order]; p += [(0, 0, 0)] * (16 - len(p))
    return [v for c in p for v in c]

def draw(numbers, size, at, pal, canvas):
    im = Image.new('P', canvas, 0); im.putpalette(pal)
    for (x, y), n in numbers.items(): im.putpixel((x + at[0], y + at[1]), n)
    return im

def two_frames(im):
    out = Image.new('P', (160, 80), 0); out.putpalette(im.getpalette()[:48])
    out.paste(im, (0, 0)); out.paste(im, (80, 0)); out.paste(0, (0, 0, 4, 1))  # the game unlocks a sprite with its first 4 pixels
    return out

def match(shiny, box, size, notes, what):
    """cuts the shiny the same way as the normal one"""
    own = shiny.getchannel('A').getbbox()
    if own and (own[2] - own[0], own[3] - own[1]) == (box[2] - box[0], box[3] - box[1]): shiny = shiny.crop(own)
    else: notes.append('%s has another shape than the normal one, check its colors' % what); shiny = shiny.crop(own or box)
    return shiny.resize(size, 0) if shiny.size != size else shiny

def battle(files, notes):
    ims, parts = [], []
    for kind, s, what in (('', '_shiny', 'front'), ('_back', '_shiny_back', 'back')):
        full = load(files[kind]); im, box = trim(full, notes, what)
        shiny = match(load(files[s]), box, im.size, notes, 'shiny ' + what) if s in files else None
        ims.append(im); parts.append(pairs(im, shiny))
    order, nums = palette(parts, notes)
    if '_shiny' not in files: notes.append('no shiny yet, it has the normal colors')
    big = any(max(im.size) > 80 for im in ims); side = 96 if big else 80; out = {}
    if big: notes.append('big sprite, no idle bounce')
    for (kind, which), im, n in zip((('front', 0), ('back', 1)), ims, nums):
        out[kind] = [draw(n, im.size, ((side - im.width) // 2, side - im.height), colors(order, w), (side, side)) for w in (which, 1 - which)]
    return big, out

def walk(files, notes, size):
    def cells(path):
        im = load(path); w, h = im.size
        if w % 4 == 0 and w == h: c = w // 4; spots = [(0, 3), (1, 3), (0, 0), (1, 0), (0, 1), (1, 1), (0, 2), (1, 2)]
        elif h == 8 * w: c = w; spots = [(0, i) for i in range(8)]
        else: stop('%s is %dx%d. A walking sheet is square, 4 pictures wide and 4 high.' % (os.path.basename(path), w, h))
        return [im.crop((x * c, y * c, x * c + c, y * c + c)) for x, y in spots]
    a = cells(files['_walk']); b = cells(files['_shiny_walk']) if '_shiny_walk' in files else [None] * 8
    if '_shiny_walk' not in files: notes.append('no shiny walking sprite yet, it has the normal colors')
    boxes = [i.getchannel('A').getbbox() for i in a]
    if not all(boxes): stop('the walking sheet has an empty picture.')
    x0, y0, x1, y1 = (f(v[i] for v in boxes) for i, f in enumerate((min, min, max, max)))
    k = min(1, size / max(x1 - x0, y1 - y0)); parts = []
    if k < 1: notes.append('walking sprite got shrunk from %dx%d' % (x1 - x0, y1 - y0))
    new = max(1, int((x1 - x0) * k)), max(1, int((y1 - y0) * k))
    fit = lambda i: i.crop((x0, y0, x1, y1)).resize(new, 0) if i else None
    parts = [pairs(fit(i), fit(j)) for i, j in zip(a, b)]
    order, nums = palette(parts, notes); at = ((size - new[0]) // 2, size - new[1]); out = []
    for which in (0, 1):
        sheet = Image.new('P', (size, size * 8), 0); sheet.putpalette(colors(order, which))
        for i, n in enumerate(nums):
            for (x, y), c in n.items(): sheet.putpixel((x + at[0], y + at[1] + i * size), c)
        out.append(sheet)
    return out

def find(folder):
    if not os.path.isdir(folder): stop('there is no folder %s. Make it and put your pictures in it.' % folder)
    names, out, bad = [d for d in os.listdir(SPRITES) if os.path.isdir(SPRITES + d)], {}, []
    for f in sorted(os.listdir(folder)):
        base, ext = os.path.splitext(f)
        if ext.lower() not in ('.png', '.gif', '.bmp', '.webp') or base.startswith('preview'): continue
        n = re.sub(r'[\s\-.]+', '_', base.strip().lower())
        for k in KINDS:
            if n.endswith(k) and n[:len(n) - len(k)] in names:
                kind = {'_back_shiny': '_shiny_back', '_walk_shiny': '_shiny_walk', '_front': ''}.get(k, k)
                out.setdefault(n[:len(n) - len(k)], {})[kind] = os.path.join(folder, f); break
        else: bad.append(f)
    for f in bad: print('SKIPPED %s: no Pokemon has that name. See "addsprite.py missing" for the names.' % f)
    return out

def show(im, side):
    pal = im.getpalette(); a = im.convert('RGBA'); a.putalpha(Image.frombytes('L', im.size, bytes(255 * (v > 0) for v in im.tobytes())))
    return a.resize((im.width * side, im.height * side), 0)

def preview(rows, path):
    width, line = 4 * 200 + 300, 224
    page = Image.new('RGB', (width, line * len(rows)), (214, 232, 208)); d = ImageDraw.Draw(page)
    for i, (name, big, art, steps, notes) in enumerate(rows):
        y = i * line; d.line((0, y, width, y), fill=(120, 140, 120)); d.text((6, y + 4), name.upper() + '   ' + '; '.join(notes), fill=(0, 0, 0))
        if art:
            for k, (im, t) in enumerate(((art['front'][0], 'front'), (art['front'][1], 'shiny'), (art['back'][1], 'back'), (art['back'][0], 'shiny back'))):
                x = k * 200 + 4; d.ellipse((x + 16, y + 190, x + 176, y + 220), fill=(180, 208, 170))
                a = show(im, 2); page.paste(a, (x + 96 - im.width, y + 212 - a.height), a); d.text((x, y + 18), t, fill=(90, 110, 90))
        for r, sheet in enumerate(steps or ()):
            c = sheet.width
            for k in range(4):
                a = show(sheet.crop((0, 2 * k * c, c, 2 * k * c + c)), 2 if c == 32 else 1); page.paste(a, (804 + k * 70, y + 40 + r * 80), a)
    page.save(path)

def stone(name):
    t = open('src/battle/mega.c', encoding='utf-8').read(); base = re.sub(r'_(X|Y|Z|DROOPY|STRETCHY|ORIGINAL|FEMALE)$', '', name.upper()[5:])
    return [base] + re.findall(r'\.monindex = SPECIES_%s,\s*\.itemindex = (ITEM_\w+)' % base, t)

def write(name, big, art, steps):
    folder = SPRITES + name
    if art:
        for kind in ('front', 'back'):
            if big: import bigsprite; art[kind][0].save('.git/addsprite.png'); im = bigsprite.cut('.git/addsprite.png'); os.remove('.git/addsprite.png')
            else: im = two_frames(art[kind][0])
            for g in ('male', 'female'):
                if filled('%s/%s/%s.png' % (folder, g, kind)): im.save('%s/%s/%s.png' % (folder, g, kind), bits=4)
        with open(HEIGHTS, encoding='utf-8', newline='') as f: t = f.read()
        # the pictures stand on the ground now. -1 means that there is no such picture and stays
        t = re.sub(r'(\[SPECIES_%s\s*\] = \{)([^}]*)\}' % name.upper(), lambda m: m[1] + ' ' + ', '.join('-1' if v.strip() == '-1' else '0' for v in m[2].split(',')) + ' }', t)
        with open(HEIGHTS, 'w', encoding='utf-8', newline='') as f: f.write(t)
    if steps:
        steps[0].save(folder + '/overworld.png', bits=4)
        for i, s in enumerate(steps):
            p = s.getpalette()[:48]
            with open('%s/overworld-tsure_poke%d.pal' % (folder, i), 'w', newline='') as f:
                f.write('JASC-PAL\r\n0100\r\n16\r\n' + ''.join('%d %d %d\r\n' % tuple(p[c * 3:c * 3 + 3]) for c in range(16)))

if __name__ == '__main__':
    args = sys.argv[1:]
    if '--from' in args: i = args.index('--from'); FOLDER = args[i + 1]; del args[i:i + 2]
    if len(args) == 2 and args[0] == 'followers' and os.path.isdir(SPRITES): followers(args[1]); sys.exit()
    if args not in (['missing'], ['check'], ['add']): sys.exit(__doc__)
    if not os.path.isdir(SPRITES): stop('run this in the hg-engine folder.')
    if args == ['missing']: missing(); sys.exit()
    rows = []
    for name, files in find(FOLDER).items():
        notes = []; big, art, steps = False, None, None
        if '' in files and '_back' in files: big, art = battle(files, notes)
        elif '' in files or '_back' in files: notes.append('NOT ADDED: needs a front and a back')
        if '_walk' in files: steps = walk(files, notes, Image.open(SPRITES + name + '/overworld.png').width)
        rows.append((name, big, art, steps, notes)); print('%-26s %s' % (name, '; '.join(notes) or 'good'))
    if not rows: stop('no pictures with a Pokemon name found in ' + FOLDER)
    for shot in ('preview.png', 'preview_2.png', 'preview_3.png'):  # Windows locks a picture that is open
        try: preview(rows, os.path.join(FOLDER, shot)); break
        except OSError: print('%s is still open in Windows, trying another name.' % shot)
    else: stop('close the preview pictures and try again.')
    print('\nLook at %s in %s' % (shot, FOLDER))
    good = [r for r in rows if r[2] or r[3]]
    if args == ['add']:
        for name, big, art, steps, notes in good: write(name, big, art, steps)
        test = []
        for r in good: test += stone(r[0]) if r[0].startswith('mega_') else [r[0].upper()]
        test = list(dict.fromkeys(test)); mons = [t for t in test if t[:5] != 'ITEM_']; items = [t for t in test if t[:5] == 'ITEM_']
        print('%d added. To see them in the game, once, when the whole batch is in:' % len(good))
        for i in range(0, len(mons), 12): print('  python3 scripts/testmode.py on 50 %s && make clean && make -j4' % ' '.join(mons[i:i + 12] + items))
    else: print('Nothing in the game was changed. If it looks good, run: python3 scripts/addsprite.py add')

# Usage: python3 scripts/mon.py <<'EOF' ... EOF     (see examples below)
#   TREECKO stats 40 40 35 70 55 70              hp atk def spa spd spe
#   TREECKO types GRASS GRASS
#   TREECKO abilities DRAGONS_MAW INFILTRATOR
#   TREECKO hidden UNBURDEN
#   TREECKO moves 1 POUND, 1 LEER, 4 ABSORB      level 0 = learned on evolving
#   TREECKO learn 30 TWISTER                    adds one move, keeps the rest
#   TYPHLOSION_HISUIAN tms_from TYPHLOSION       copy another Pokemon's TM list
#   TREECKO,GROVYLE,SCEPTILE hidden UNBURDEN     several at once, no spaces
import json, re, sys
FILES = {'S': 'data/Species.c', 'H': 'data/HiddenAbilityTable.c', 'J': 'data/learnsets/learnsets.json'}
rd = lambda p: open(p, encoding='utf-8', newline='').read()
T = {k: rd(p) for k, p in FILES.items()}
OLD = dict(T)
MOVES, ABILS = rd('include/constants/moves.h'), rd('include/constants/ability.h')
TYPES = 'NORMAL FIGHTING FLYING POISON GROUND ROCK BUG GHOST STEEL FAIRY FIRE WATER GRASS ELECTRIC PSYCHIC ICE DRAGON DARK'.split()
errors, log = [], []

def need(ok, msg):
    if not ok: raise ValueError(msg)

def swap(key, start, end, pattern, new):
    t = T[key]
    need(t.count(start) == 1, 'cannot find ' + start.strip() + ' in ' + FILES[key])
    i = t.index(start); j = t.find(end, i + len(start)); j = len(t) if j < 0 else j
    part = t[i:j]
    found = re.findall(pattern, part, re.S)
    need(len(found) == 1, 'unexpected layout in ' + FILES[key] + ' (check its brackets)')
    T[key] = t[:i] + re.sub(pattern, lambda m: new, part, flags=re.S) + t[j:]

def known(prefix, names, text):
    for n in names: need(re.search(r'#define %s%s\s' % (prefix, n), text), 'unknown name ' + prefix + n)

def run(mon, what, rest):
    head, nxt = '    [SPECIES_%s] = {' % mon, '\n    [SPECIES_'
    w = rest.split()
    if what == 'stats':
        v = [int(x) for x in w]
        need(len(v) == 6 and all(0 < x < 256 for x in v), 'needs 6 numbers from 1 to 255')
        f = 'hp attack defense spAttack spDefense speed'.split()
        swap('S', head, nxt, r'\.baseStats = \{.*?\}', '.baseStats = {\n' + ''.join('                .%s = %d,\n' % p for p in zip(f, v)) + '            }')
        return 'total %d' % sum(v)
    if what == 'types':
        need(len(w) == 2 and all(x in TYPES for x in w), 'needs 2 types (repeat it for a single type)')
        swap('S', head, nxt, r'\.types = \{.*?\}', '.types = { TYPE_%s, TYPE_%s }' % tuple(w))
    elif what == 'abilities':
        need(len(w) == 2, 'needs 2 abilities (use NONE for an empty slot)'); known('ABILITY_', w, ABILS)
        swap('S', head, nxt, r'\.abilities = \{.*?\}', '.abilities = { ABILITY_%s, ABILITY_%s }' % tuple(w))
    elif what == 'hidden':
        need(len(w) == 1, 'needs 1 ability'); known('ABILITY_', w, ABILS)
        pat = r'\n    \[SPECIES_%s\s*\] = ABILITY_\w+,' % mon
        need(len(re.findall(pat, T['H'])) == 1, 'cannot find it in ' + FILES['H'])
        T['H'] = re.sub(pat, '\n    [SPECIES_%s] = ABILITY_%s,' % (mon.ljust(28), w[0]), T['H'])
    elif what == 'moves':
        L = [x.split() for x in rest.split(',') if x.strip()]
        need(L and all(len(x) == 2 and x[0].isdigit() and int(x[0]) <= 100 for x in L), 'write moves as: 1 TACKLE, 5 GROWL')
        known('MOVE_', [x[1] for x in L], MOVES)
        L.sort(key=lambda x: int(x[0]))
        body = ',\n'.join('      { "Level": %s, "Move": "MOVE_%s" }' % tuple(x) for x in L)
        swap('J', '  "SPECIES_%s": {' % mon, '\n  "SPECIES_', r'"LevelMoves": \[.*?\]', '"LevelMoves": [\n' + body + '\n    ]')
        return '%d moves' % len(L)
    elif what == 'learn':
        need(len(w) == 2 and w[0].isdigit() and int(w[0]) <= 100, 'write it as: learn 30 TACKLE')
        known('MOVE_', w[1:], MOVES); J = json.loads(T['J']); src = J.get('SPECIES_' + mon)
        need(src and src.get('LevelMoves'), 'no level-up list found')
        L = [[str(x['Level']), x['Move'][5:]] for x in src['LevelMoves']]
        if w not in L: L.append(w)
        return run(mon, 'moves', ', '.join(' '.join(x) for x in L)) + ', learns %s at %s' % (w[1], w[0])
    elif what == 'tms_from':
        J = json.loads(T['J']); src = J.get('SPECIES_' + rest.strip())
        need(src and src.get('MachineMoves'), 'no TM list to copy')
        swap('J', '  "SPECIES_%s": {' % mon, '\n  "SPECIES_', r'"MachineMoves": \[.*?\]', '"MachineMoves": [\n' + ',\n'.join('      "%s"' % m for m in src['MachineMoves']) + '\n    ]')
        return '%d TMs' % len(src['MachineMoves'])
    else: need(False, 'use stats, types, abilities, hidden, moves, learn or tms_from')
    return ' / '.join(w)

for n, line in enumerate(sys.stdin, 1):
    line = line.split('#')[0].strip()
    if not line: continue
    p = line.split(None, 2)
    try:
        need(len(p) == 3, 'line is incomplete')
        for mon in p[0].upper().split(','):
            log.append('  %-20s %-10s %s' % (mon, p[1], run(mon, p[1].lower(), p[2].upper())))
    except ValueError as e: errors.append('  line %d (%s): %s' % (n, ' '.join(p[:2]), e))
try: json.loads(T['J'])
except ValueError as e: errors.append('  learnsets.json has a typo: %s' % e)
if errors: sys.exit('NOTHING WAS CHANGED. Problems:\n' + '\n'.join(errors))
for k, p in FILES.items():
    if T[k] != OLD[k]: open(p, 'w', encoding='utf-8', newline='').write(T[k])
print('\n'.join(log)); print('Done: %d changes saved.' % len(log))

# Usage: python3 scripts/newability.py ID_NAME "Name" "Line 1|Line 2"        (adds the number, name and description; the effect is separate code)
import re, sys
def need(ok, msg):
    if not ok: sys.exit('NOTHING WAS CHANGED: ' + msg)
need(len(sys.argv) == 4, 'needs 3 values')
ID, name, desc = sys.argv[1:]
rd = lambda p: open(p, encoding='utf-8', newline='').read()
H, F, T = 'include/constants/ability.h', 'data/AbilityFlags.c', ['data/text/720.txt', 'data/text/721.txt', 'data/text/722.txt']
h, f, t = rd(H), rd(F), [rd(p) for p in T]
need(not re.search(r'#define ABILITY_%s\s' % ID, h), 'ABILITY_%s already exists' % ID)
need(len(name) <= 16, 'name is longer than 16 letters')
need(desc.count('|') < 2 and all(len(x) <= 24 for x in desc.split('|')), 'description: 2 lines of 24 letters at most')
m = re.search(r'#define NUM_ABILITIES ABILITY_(\w+) \+ 1', h); need(m, 'NUM_ABILITIES not found')
new = int(re.search(r'#define ABILITY_%s\s+(\d+)' % m[1], h)[1]) + 1
need(new <= 511, 'no room for more abilities')
need(all(len(x.rstrip('\r\n').split('\n')) == new for x in t), 'the ability text files do not have %d lines' % new)
need(f.rstrip().endswith('};'), 'AbilityFlags.c looks different')
h = h.replace(m[0], '#define NUM_ABILITIES ABILITY_%s + 1' % ID)
i = h.index('#define NUM_ABILITIES'); h = h[:i].rstrip('\n') + '\n#define ABILITY_%s %d\n\n' % (ID.ljust(16), new) + h[i:]
f = f.rstrip()[:-2] + '    [ABILITY_%s] = { .disabledByNeutralizingGas = TRUE },\n};\n' % ID
wr = lambda p, s: open(p, 'w', encoding='utf-8', newline='').write(s)
wr(H, h); wr(F, f)
for p, old, s in zip(T, t, [name, name.upper(), desc.replace('|', '\\n')]): nl = '\r\n' if '\r\n' in old else '\n'; wr(p, old.rstrip('\r\n') + nl + s)
print('Done: %s added as ability %d.' % (name, new))

# Usage: python3 scripts/newmove.py ID_NAME "Name" TYPE PHYSICAL|SPECIAL power accuracy pp EFFECT chance contact|nocontact ANIMATION_FROM "Line 1|Line 2|..."
import glob, os, re, sys
def need(ok, msg):
    if not ok: sys.exit('NOTHING WAS CHANGED: ' + msg)
need(len(sys.argv) == 13, 'needs 12 values')
ID, name, typ, split, power, acc, pp, eff, chance, contact, anim, desc = sys.argv[1:]
rd = lambda p: open(p, encoding='utf-8', newline='').read()
H, C = 'include/constants/moves.h', 'data/Moves.c'
h, c = rd(H), rd(C)
need(not re.search(r'#define MOVE_%s\s' % ID, h), 'MOVE_%s already exists' % ID)
need(len(name) <= 14, 'name is longer than 14 letters')
need('#define %s ' % ('MOVE_EFFECT_' + eff) in rd('include/constants/move_effects.h'), 'unknown effect ' + eff)
need(all(len(x) <= 21 for x in desc.split('|')) and desc.count('|') < 5, 'description: 5 lines of 21 letters at most')
m = re.search(r'#define NUM_OF_CUSTOM_MOVES (\d+)', h); need(m, 'NUM_OF_CUSTOM_MOVES not found')
a = re.search(r'#define MOVE_%s\s+(\d+)' % anim, h); need(a, 'unknown animation move ' + anim)
last = list(re.finditer(r'^#define MOVE_\w+ \(NUM_OF_CANONICAL_MOVES(?: \+ \d+)?\)[^\n]*\n', h, re.M))
n = int(m[1]); need(len(last) == n, 'NUM_OF_CUSTOM_MOVES does not match the moves listed')
nums = [int(re.search(r'(\d+)_', os.path.basename(p))[1]) for p in glob.glob('data/battle_scripts/moves/move_script_*.s')]
new = max(nums) + 1
src = 'armips/move/move_anim/%03d.s' % int(a[1]); t = rd(src)
t2 = re.sub(r'(0_|a010_)%03d\b' % int(a[1]), r'\g<1>%03d' % new, t); need(t2 != t, 'animation file looks different')
end = '    [NUM_OF_MOVES] = {'; need(c.count(end) == 1, 'end of Moves.c not found')
flags = 'FLAG_MIRROR_MOVE | FLAG_PROTECT' + (' | FLAG_CONTACT' if contact == 'contact' else '')
block = '''    [MOVE_%s] = {
        .names = {
            .name = "%s",
            .capsName = "%s",
            .fullName = "%s",
        },
        .data = {
            .effect = MOVE_EFFECT_%s,
            .split = SPLIT_%s,
            .power = %s,
            .type = TYPE_%s,
            .accuracy = %s,
            .pp = %s,
            .effectChance = %s,
        },
        .battle = {
            .target = RANGE_SINGLE_TARGET,
            .priority = 0,
            .flags = %s,
        },
        .contest = {
            .appeal = 0,
            .contestType = CONTEST_COOL,
        },
        .description = "%s",
    },
''' % (ID, name, name.upper(), name, eff, split, power, typ, acc, pp, chance, flags, desc.replace('|', '\\\\n'))
i = last[-1].end()
h = h[:i] + '#define MOVE_%s (NUM_OF_CANONICAL_MOVES + %d)\n' % (ID, n) + h[i:]
h = h.replace(m[0], '#define NUM_OF_CUSTOM_MOVES %d' % (n + 1))
c = c.replace(end, block + end)
wr = lambda p, s: open(p, 'w', encoding='utf-8', newline='').write(s)
wr(H, h); wr(C, c); wr('armips/move/move_anim/%03d.s' % new, t2)
wr('data/battle_scripts/moves/move_script_%04d_%s.s' % (new, ID), '#include "constants/battle_constants.h"\n.include "battle_commands.inc"\n\n.data\n\n_000:\n    GoToEffectScript \n')
print('Done: %s added as move %d.' % (name, new))

#!/usr/bin/env python3
"""Test mode for looking at Pokemon in game. Nothing it does can be committed by accident.
  python3 scripts/testmode.py on                          Professor Elm gives 10 Master Balls when you talk to him
  python3 scripts/testmode.py on 50 HAXORUS MELOETTA      the same, and Route 29 grass has these at level 50 (up to 12)
  python3 scripts/testmode.py off                         puts everything back
After "on", run: make -j4          After "off", run: make clean && make -j4"""
import os, re, struct, subprocess, sys

ROM, ENC = 'rom.nds', 'data/Encounters.c'
ELM = 'data/scr_seq/scr_seq_00843_testmode_elm.s'  # script 843 is Elm's lab, entry 0 is talking to Elm
SAVED, HOOK, EXCLUDE = '.git/testmode_Encounters.c', '.git/hooks/pre-commit', '.git/info/exclude'
MARK = '# made by testmode.py'
FLAG, MENU, MEGA = 'include/testmode_on.h', 'src/party_menu.c', 'src/battle/mega.c'; UNOWN = 'src/field/unown_tracker.c'; BOSS = 'data/scr_seq/scr_seq_00003_commonscript.s', 'src/script_new_cmds.c', 'src/route_weather.c', 'src/field/enemy_party.c'  # adds Shiny Swap to the party menu
HOOKS, HOOK_MARK = 'hooks', '# test mode, scripts/testmode.py takes these away again'
FLY = ['arm9 TestMode_FlypointFlagAction 02066930 3', 'arm9 TestMode_GetMapUnlockLevel 0202EE70 1', '0101 TestMode_FlyAnywhere 021EA804 3']  # src/party_menu.c
ELM_START = struct.pack('<HHHH', 73, 1500, 96, 104)  # play_se select, lockall, faceplayer

def stop(msg): sys.exit('STOP, nothing was changed: ' + msg)
def read(p): return open(p, encoding='utf-8', newline='').read()
def write(p, t):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'w', encoding='utf-8', newline='').write(t)

def elm_source(old):
    """Same script file as the ROM has, except that entry 0 gives the balls first and then carries on as normal."""
    start = 4 + struct.unpack_from('<i', old, 0)[0]
    if not 0 < start < len(old) - 8 or old[start:start + 8] != ELM_START: stop("Elm's script in rom.nds looks different.")
    rest = '\n'.join('    .byte ' + ', '.join(map(str, old[i:i + 16])) for i in range(4, len(old), 16))
    return '''// made by scripts/testmode.py, never commit this
.include "asm/include/interop_macros.inc"
.include "asm/include/scriptmacros.inc"
.include "asm/include/vars.inc"
.include "asm/include/std_scripts.inc"

#include "constants/item.h"

.data

orig:
    .word testmode_elm - . - 4
%s
    .balign 4, 0
testmode_elm:
    play_se 1500
    lockall
    faceplayer
    hasitem ITEM_POCKET_CENTER, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne testmode_has_center
    giveitem_no_check ITEM_POCKET_CENTER, 1
testmode_has_center:
    giveitem_no_check ITEM_MASTER_BALL, 10
    giveitem_no_check ITEM_RARE_CANDY, 100
    giveitem_no_check ITEM_FROSTED_ORB, 1
    giveitem_no_check ITEM_KOMMONIUM_Z_ITEM, 1
    giveitem_no_check ITEM_JYNXITE, 1
    giveitem_no_check ITEM_KINGDRANITE, 1
    giveitem_no_check ITEM_MAGMORTARITE, 1
    giveitem_no_check ITEM_ELECTIVIRITE, 1
    giveitem_no_check ITEM_HAXORITE, 1
    giveitem_no_check ITEM_TYPHLOSIONITE, 1
    giveitem_no_check ITEM_CLAWITZITE, 1
    giveitem_no_check ITEM_TINKATONITE, 1
    giveitem_no_check ITEM_CRYOGONITE, 1
    giveitem_no_check ITEM_DODRIONITE, 1
    giveitem_no_check ITEM_TORTERRANITE, 1
    giveitem_no_check ITEM_INFERNITE, 1
    giveitem_no_check ITEM_EMPOLEONITE, 1
    giveitem_no_check ITEM_DRAGON_SCALE, 1
    giveitem_no_check ITEM_MEWTWO_ARMOR, 1
    giveitem_no_check ITEM_ADAMANT_CRYSTAL, 1
    giveitem_no_check ITEM_LUSTROUS_GLOBE, 1
    giveitem_no_check ITEM_N_SOLARIZER_FUSE, 1
    giveitem_no_check ITEM_N_LUNARIZER_FUSE, 1
    giveitem_no_check ITEM_ULTRANECROZIUM_Z_ITEM, 1
    hasitem ITEM_AZURE_FLUTE, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne testmode_has_flute
    giveitem_no_check ITEM_GS_BALL, 1
    giveitem_no_check ITEM_AZURE_FLUTE, 1
testmode_has_flute:
    giveitem_no_check ITEM_ASH_ROCK, 1
    giveitem_no_check ITEM_TM117, 1
    closemsg
    goto orig + %d
    .balign 4, 0
''' % (rest, start + 8)

def species(name):
    name = 'SPECIES_' + name.upper().replace('SPECIES_', '')
    if not re.search(r'#define %s\s' % name, read('include/constants/species.h')): stop('there is no ' + name)
    for base, forms in re.findall(r'\[(SPECIES_\w+)\] = \{([^}]*)\}', read('data/PokeFormDataTbl.c')):
        forms = [f.split('|')[-1].strip() for f in re.sub(r'//.*', '', forms).split(',')]
        if name in forms: return 'MON_WITH_FORM(%s, %d)' % (base, forms.index(name) + 1)
    return name

def encounters(level, names):
    t = read(ENC); mons = [species(n) for n in names]
    i = t.index('[ENCDATA_R29_ROUTE_29] = {'); j = t.index('.hoennSoundSpecies', i); k = t[i:j]
    nl = '\r\n' if '\r\n' in t else '\n'
    k, a = re.subn(r'(\.levels = \{)[^}]*\}', lambda m: m[1] + ' ' + ', '.join([str(level)] * 12) + ' }', k)
    slots = nl.join('                %s,' % mons[n % len(mons)] for n in range(12))
    k, b = re.subn(r'(\.species(?:Morning|Day|Night) = \{)[^}]*\}', lambda m: m[1] + nl + slots + nl + '            }', k)
    if (a, b) != (1, 3): stop('Route 29 in Encounters.c looks different.')
    return t[:i] + k + t[j:]

def fly_hooks(add):
    """the lines at the end of the hooks file that open the whole Fly map"""
    t = read(HOOKS); nl = '\r\n' if '\r\n' in t else '\n'; old = t.count(HOOK_MARK)
    lines = [x for x in t.split(nl) if x != HOOK_MARK and x not in FLY]
    if add:
        while lines and not lines[-1]: lines.pop()
        lines += [HOOK_MARK] + FLY + ['']
    if add or old:
        with open(HOOKS, 'w', encoding='utf-8', newline='') as f: f.write(nl.join(lines))

def put_back():
    if os.path.exists(SAVED): os.replace(SAVED, ENC)
    if os.path.exists(ELM): os.remove(ELM)
    if os.path.exists(FLAG): os.remove(FLAG)
    fly_hooks(False)
    os.utime(MENU); os.utime(MEGA); os.utime(UNOWN); [os.utime(p) for p in BOSS]  # so make builds them again
    if os.path.exists(HOOK) and MARK in read(HOOK): os.remove(HOOK)

def on(args):
    if not os.path.exists(ROM): stop('rom.nds is not in this folder.')
    if os.path.exists(SAVED): os.replace(SAVED, ENC)  # already on: start again from the real encounters
    if subprocess.run(['git', 'status', '--porcelain', '--', ENC], capture_output=True, text=True).stdout.strip():
        stop('commit your changes to Encounters.c first.')
    if os.path.exists(HOOK) and MARK not in read(HOOK): stop('you already have your own git pre-commit hook.')
    import ndspy.narc, ndspy.rom
    scripts = ndspy.narc.NARC(ndspy.rom.NintendoDSRom.fromFile(ROM).getFileByName('a/0/1/2'))
    source = elm_source(scripts.files[843]); new = None
    if args:
        if len(args) < 2 or not args[0].isdigit() or not 1 <= int(args[0]) <= 100 or len(args) > 13:
            stop('write it as: on 50 HAXORUS MELOETTA   (up to 12)')
        new = encounters(int(args[0]), args[1:])
    if new:
        write(SAVED, read(ENC)); write(ENC, new)
    write(ELM, source)
    fly_hooks(True)
    write(FLAG, '// made by scripts/testmode.py, never commit this\n'); os.utime(MENU); os.utime(MEGA); os.utime(UNOWN); [os.utime(p) for p in BOSS]
    ex = read(EXCLUDE) if os.path.exists(EXCLUDE) else ''
    for p in (ELM, FLAG):
        if p not in ex.split('\n'): ex = ex.rstrip('\n') + '\n' + p + '\n'
    write(EXCLUDE, ex)
    write(HOOK, '#!/bin/sh\n%s\necho "STOP: test mode is on. Run: python3 scripts/testmode.py off"\nexit 1\n' % MARK); os.chmod(HOOK, 0o755)
    print('Test mode is ON. Talk to Elm for a Pocket Center (heals, opens the PC and the training menu), 10 Master Balls, 100 Rare Candies, a Frosted Orb, a Kommonite, a Jynxite, a Kingdranite, a Magmortarite, an Electivirite, a Haxorite, a Typhlosionite, a Clawitzite, a Tinkatonite, a Cryogonite, a Dodrionite, a Torterranite, an Infernite, an Empoleonite, a Dragon Scale, the Mewtwo Armor, an Adamant Crystal, TM117 Hyper Voice, the GS Ball and the Azure Flute. Every Pokemon can Fly anywhere from the party menu. Megas are unlocked. BOSS TEST in the Pocket Center starts any boss battle, and TEST WEATHER in there sets the weather of the routes. The Ruins of Alph researcher puts all 28 Unown in your PC.' + (' Route 29: %s at level %s.' % (', '.join(args[1:]), args[0]) if new else ''))
    print('Now run: make -j4')

if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    if len(sys.argv) < 2 or sys.argv[1] not in ('on', 'off'): sys.exit(__doc__)
    if sys.argv[1] == 'off':
        put_back(); print('Test mode is OFF. Now run: make clean && make -j4')
    else:
        try: import ndspy
        except ImportError:
            py = os.path.abspath('.venv/bin/python')
            if not os.path.exists(py) or os.environ.get('TESTMODE'): stop('ndspy is missing, run make once first.')
            os.environ['TESTMODE'] = '1'; os.execv(py, [py, os.path.join('scripts', 'testmode.py')] + sys.argv[1:])
        on(sys.argv[2:])

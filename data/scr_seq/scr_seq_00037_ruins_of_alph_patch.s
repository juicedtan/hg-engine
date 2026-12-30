// custom: Ruins of Alph: Arceus can go back to the Sinjoh Ruins until it has made all three dragons and you have beaten the full-grown ones
// the original script comes out of rom.nds (scripts/rom_scripts.py), this only adds to it
.include "asm/include/interop_macros.inc"
.include "asm/include/scriptmacros.inc"
.include "asm/include/flags.inc"
.include "asm/include/soundeffects.inc"
.include "asm/include/vars.inc"
.include "asm/include/std_scripts.inc"
.include "data/scr_seq/story_flags.inc"

#include "constants/item.h"
#include "constants/species.h"

.data

orig:
    .incbin "build/rom_scripts/037.bin", 0x0, 0x14
    scrdef ruins
    .incbin "build/rom_scripts/037.bin", 0x18
    .balign 4, 0


.equ ruins_original, orig + 0xA2

ruins:
    compare VAR_SCENE_SINJOH_MYSTRI_ROOM, 14 // the last scene is over
    goto_if_ne ruins_original
    goto_if_unset FLAG_CHOSE_DIALGA, _ruins_again
    goto_if_unset FLAG_CHOSE_PALKIA, _ruins_again
    goto_if_unset FLAG_CHOSE_GIRATINA, _ruins_again
    goto_if_unset FLAG_BEAT_DIALGA, _ruins_again
    goto_if_unset FLAG_BEAT_PALKIA, _ruins_again
    goto_if_set FLAG_BEAT_GIRATINA, ruins_original
_ruins_again:
    setvar VAR_SCENE_SINJOH_MYSTRI_ROOM, 10
    goto ruins_original
    .balign 4, 0

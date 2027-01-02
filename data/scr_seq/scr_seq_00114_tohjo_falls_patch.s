// custom: Tohjo Falls in the story of Celebi: Giovanni leaves the Mewtwo Armor behind when you beat him
// the original script comes out of rom.nds (scripts/rom_scripts.py), this only adds to it
.include "asm/include/interop_macros.inc"
.include "asm/include/scriptmacros.inc"
.include "asm/include/flags.inc"
.include "asm/include/soundeffects.inc"
.include "asm/include/vars.inc"
.include "asm/include/std_scripts.inc"

#include "constants/item.h"

.data

orig:
    .incbin "build/rom_scripts/114.bin", 0x0, 0x170
    goto giovanni_gone // 8 bytes: he walks off the map
    .balign 4, 0
    .incbin "build/rom_scripts/114.bin", 0x178
    .balign 4, 0

.equ giovanni_scene, orig + 0x178

giovanni_gone:
    .incbin "build/rom_scripts/114.bin", 0x170, 8
    hasitem ITEM_MEWTWO_ARMOR, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne giovanni_scene
    msgbox_extern 40, 270
    closemsg
    giveitem_no_check ITEM_MEWTWO_ARMOR, 1
    closemsg
    goto giovanni_scene
    .balign 4, 0

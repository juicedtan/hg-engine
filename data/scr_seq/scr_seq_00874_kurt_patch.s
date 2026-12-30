// custom: Kurt gives you the GS Ball after the Radio Tower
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
    .incbin "build/rom_scripts/874.bin", 0x0, 0x4
    scrdef kurt
    .incbin "build/rom_scripts/874.bin", 0x8
    .balign 4, 0


.equ kurt_original, orig + 0x6D

kurt:
    goto_if_unset FLAG_BEAT_RADIO_TOWER_ROCKETS, kurt_original
    goto_if_unset FLAG_UNK_07C, kurt_original // his first Ball comes first
    goto_if_set FLAG_GOT_GS_BALL, kurt_original
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    buffer_players_name 0
    msgbox_extern 40, 234
    giveitem_no_check ITEM_GS_BALL, 1
    setflag FLAG_GOT_GS_BALL
    msgbox_extern 40, 235
    wait_button
    closemsg
    releaseall
    end
    .balign 4, 0

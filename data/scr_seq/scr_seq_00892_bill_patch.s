// custom: Bill gives you the Pocket Center together with his Eevee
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
    scrdef bill
    .incbin "build/rom_scripts/892.bin", 0x4, 0xC2
    goto bill_gave_eevee // 7 bytes: his last line about Eevee
    .byte 0
    .incbin "build/rom_scripts/892.bin", 0xCD
    .balign 4, 0

.equ bill_original, orig + 0xE
.equ bill_close, orig + 0xCD

bill:
    goto_if_unset FLAG_GOT_EEVEE_FROM_BILL, bill_original
    hasitem ITEM_POCKET_CENTER, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne bill_original
    play_se SEQ_SE_DP_SELECT // you got Eevee before he had it ready
    lockall
    faceplayer
    goto _bill_pocket_center

bill_gave_eevee:
    npc_msg 3
    wait_button
    hasitem ITEM_POCKET_CENTER, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _bill_close
_bill_pocket_center:
    msgbox_extern 40, 268
    giveitem_no_check ITEM_POCKET_CENTER, 1
    msgbox_extern 40, 269
    wait_button
_bill_close:
    closemsg
    goto bill_close
    .balign 4, 0

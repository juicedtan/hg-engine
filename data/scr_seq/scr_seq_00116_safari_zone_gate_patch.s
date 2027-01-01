// custom: Safari Zone Gate: you can come here before the Safari Zone opens now, so its two workers stand at the door until then
// the original script comes out of rom.nds (scripts/rom_scripts.py), this only adds to it
.include "asm/include/interop_macros.inc"
.include "asm/include/scriptmacros.inc"
.include "asm/include/flags.inc"
.include "asm/include/soundeffects.inc"
.include "asm/include/vars.inc"
.include "asm/include/std_scripts.inc"

.data

orig:
    .incbin "build/rom_scripts/116.bin", 0x0, 0x38
    scrdef gate_enter
    scrdef gate_worker_1
    scrdef gate_worker_2
    .incbin "build/rom_scripts/116.bin", 0x44
    .balign 4, 0

.equ gate_enter_original, orig + 0x46
.equ gate_worker_1_original, orig + 0x398
.equ gate_worker_2_original, orig + 0x3AB
.equ FLAG_SAFARI_ZONE_OPEN, 245 // FLAG_UNK_0F5, Baoba called
.equ FLAG_HIDE_SAFARI_ZONE_WORKERS_2, 793

gate_enter:
    goto_if_set FLAG_SAFARI_ZONE_OPEN, _gate_open
    clearflag FLAG_HIDE_SAFARI_ZONE_WORKERS_2
    move_person 13, 88, 294
    move_person 14, 89, 294
    goto gate_enter_original
_gate_open:
    compare 0x4057, 5 // from here on the game itself wants them on the map, in their normal place
    goto_if_ge gate_enter_original
    setflag FLAG_HIDE_SAFARI_ZONE_WORKERS_2
    goto gate_enter_original

gate_worker_1:
    goto_if_set FLAG_SAFARI_ZONE_OPEN, gate_worker_1_original
    goto _gate_closed
gate_worker_2:
    goto_if_set FLAG_SAFARI_ZONE_OPEN, gate_worker_2_original
_gate_closed:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    msgbox_extern 40, 261
    wait_button
    closemsg
    releaseall
    end
    .balign 4, 0

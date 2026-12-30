// custom: Mystri Stage: each of the three dragons once, all from the same Arceus. After each one, the full-grown dragon wants a battle, a test of strength: it can not be caught.
// custom: Arceus only has to lead the team, one free place in the party is enough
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
    .incbin "build/rom_scripts/131.bin", 0x0, 0xC
    scrdef circle_palkia
    scrdef circle_dialga
    scrdef circle_giratina
    .incbin "build/rom_scripts/131.bin", 0x18, 0x11C
    .hword 6 // Cynthia: only a full party is too much
    .incbin "build/rom_scripts/131.bin", 0x136, 0x1E
    goto cynthia_party_full
    .byte 0
    .incbin "build/rom_scripts/131.bin", 0x15B, 0x3FD
    .hword 6 // the circles, the same
    .incbin "build/rom_scripts/131.bin", 0x55A, 0x2
    .byte 5 // not equal
    .incbin "build/rom_scripts/131.bin", 0x55D, 0xC0
    goto circle_party_full
    .byte 0
    .incbin "build/rom_scripts/131.bin", 0x624, 0x392
    goto circle_chosen
    .byte 0, 0, 0
    .incbin "build/rom_scripts/131.bin", 0x9BF, 0x8E
    goto dragon_comes
    .space 8
    .incbin "build/rom_scripts/131.bin", 0xA5B, 0x3D
    .hword 2 // which kind of Arceus the next visit needs: always the one from the Azure Flute
    .incbin "build/rom_scripts/131.bin", 0xA9A
    .balign 4, 0


.equ circle_silent, orig + 0x545

cynthia_party_full:
    msgbox_extern 40, 251
    wait_button
    closemsg
    goto orig + 0x15B
circle_party_full:
    msgbox_extern 40, 252
    wait_button
    closemsg
    goto orig + 0x624

circle_palkia:
    goto_if_unset FLAG_CHOSE_PALKIA, orig + 0x444
    goto_if_set FLAG_BEAT_PALKIA, _circle_done
    setvar VAR_UNK_4103, 2
    goto dragon_waits
circle_dialga:
    goto_if_unset FLAG_CHOSE_DIALGA, orig + 0x3DC
    goto_if_set FLAG_BEAT_DIALGA, _circle_done
    setvar VAR_UNK_4103, 1
    goto dragon_waits
circle_giratina:
    goto_if_unset FLAG_CHOSE_GIRATINA, orig + 0x4AC
    goto_if_set FLAG_BEAT_GIRATINA, _circle_done
    setvar VAR_UNK_4103, 3
    goto dragon_waits
_circle_done:
    scrcmd_609
    lockall
    goto circle_silent

// the dragon is in the party. 4103 is the last one that was chosen
circle_chosen:
    compare VAR_UNK_4103, 1
    goto_if_eq _chose_dialga
    compare VAR_UNK_4103, 2
    goto_if_eq _chose_palkia
    setflag FLAG_CHOSE_GIRATINA
    goto _circle_nickname
_chose_dialga:
    setflag FLAG_CHOSE_DIALGA
    goto _circle_nickname
_chose_palkia:
    setflag FLAG_CHOSE_PALKIA
_circle_nickname:
    touchscreen_menu_hide
    npc_msg 32
    getmenuchoice VAR_SPECIAL_RESULT
    goto orig + 0x9BF

// the full-grown dragon. 4103 = 1 Dialga, 2 Palkia, 3 Giratina
// right after the small one was given
dragon_comes:
    play_se SEQ_SE_GS_ZENIGAME_JOURO
    screen_shake 0, 2, 2, 12
    msgbox_extern 40, 246
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _dragon_later
    call dragon_battle
_dragon_leave: // the original way out of the scene
    play_se SEQ_SE_GS_ZENIGAME_JOURO
    fade_screen 6, 6, 0, 0
    goto orig + 0xA5B
_dragon_later:
    msgbox_extern 40, 248
    wait_button
    closemsg
    goto _dragon_leave

// on a later visit, with the whole team
dragon_waits:
    scrcmd_609
    lockall
    msgbox_extern 40, 247
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _dragon_not_now
    call dragon_battle
    setvar VAR_SCENE_SINJOH_MYSTRI_ROOM, 14
    goto _dragon_leave
_dragon_not_now:
    releaseall
    end

dragon_battle:
    setvar VAR_SPECIAL_x8005, SPECIES_DIALGA
    compare VAR_UNK_4103, 1
    goto_if_eq _dragon_species
    setvar VAR_SPECIAL_x8005, SPECIES_PALKIA
    compare VAR_UNK_4103, 2
    goto_if_eq _dragon_species
    setvar VAR_SPECIAL_x8005, SPECIES_GIRATINA
_dragon_species:
    stop_bgm 0
    fade_screen 6, 6, 0, RGB_WHITE
    wait_fade
    copyvar VAR_SPECIAL_x8006, VAR_SPECIAL_x8005
    RunNewCommand 15, VAR_SPECIAL_x8006
    fade_screen 6, 6, 1, RGB_WHITE
    wait_fade
    play_cry VAR_SPECIAL_x8005, 0
    wait_cry
    RunNewCommand 1, VAR_SPECIAL_x8006 // level of the next boss
    compare VAR_SPECIAL_x8006, 97
    goto_if_le _dragon_go
    setvar VAR_SPECIAL_x8006, 97
_dragon_go:
    setflag FLAG_DRAGON_TRIAL
    scrcmd_686 VAR_SPECIAL_x8005, VAR_SPECIAL_x8006
    clearflag FLAG_DRAGON_TRIAL
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _dragon_lost
    RunNewCommand 8, VAR_SPECIAL_x8007
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_ne _dragon_free
    compare VAR_UNK_4103, 1
    goto_if_eq _beat_dialga
    compare VAR_UNK_4103, 2
    goto_if_eq _beat_palkia
    setflag FLAG_BEAT_GIRATINA
    goto _dragon_beaten
_beat_dialga:
    setflag FLAG_BEAT_DIALGA
    goto _dragon_beaten
_beat_palkia:
    setflag FLAG_BEAT_PALKIA
_dragon_beaten:
    msgbox_extern 40, 250
    goto _dragon_said
_dragon_free:
    msgbox_extern 40, 248
    goto _dragon_said
_dragon_lost: // no black out, that would leave the story halfway
    heal_party
    restore_overworld // after a loss the game leaves the field closed
    RunNewCommand 8, VAR_SPECIAL_x8007
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    msgbox_extern 40, 249
_dragon_said:
    wait_button
    closemsg
    return
    .balign 4, 0

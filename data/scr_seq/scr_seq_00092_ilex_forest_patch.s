// custom: Ilex Forest: the GS Ball opens the shrine and Celebi comes out. The original scene of Celebi and the shrine follows after that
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
    .incbin "build/rom_scripts/092.bin", 0x0, 0x30
    scrdef shrine
    .incbin "build/rom_scripts/092.bin", 0x34
    .balign 4, 0


.equ shrine_original, orig + 0x1768
.equ shrine_celebi_scene, orig + 0x1F48 // for the event Celebi, this one is the same Pokemon

shrine:
    goto_if_set FLAG_CAUGHT_CELEBI, _shrine_after
    hasitem ITEM_GS_BALL, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq shrine_original
    play_se SEQ_SE_DP_SELECT
    lockall
    msgbox_extern 40, 229
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _shrine_close
    buffer_players_name 0
    msgbox_extern 40, 230
    wait_button
    msgbox_extern 40, 231
    closemsg
    stop_bgm 0
    play_se SEQ_SE_GS_SUZUSYUTUGEN_HO
    fade_screen 6, 6, 0, RGB_WHITE
    wait_fade
    setvar VAR_SPECIAL_x8006, SPECIES_CELEBI
    RunNewCommand 15, VAR_SPECIAL_x8006
    fade_screen 6, 6, 1, RGB_WHITE
    wait_fade
    call _shrine_look
    play_cry SPECIES_CELEBI, 0
    wait_cry
    RunNewCommand 1, VAR_SPECIAL_x8006 // level of the next boss
    compare VAR_SPECIAL_x8006, 97
    goto_if_le _shrine_battle
    setvar VAR_SPECIAL_x8006, 97
_shrine_battle:
    scrcmd_686 SPECIES_CELEBI, VAR_SPECIAL_x8006 // a wild battle with a fateful encounter
    RunNewCommand 8, VAR_SPECIAL_x8007
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _shrine_lost
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 4
    goto_if_ne _shrine_gone
    setflag FLAG_CAUGHT_CELEBI
    takeitem ITEM_GS_BALL, 1, VAR_SPECIAL_RESULT
    goto _shrine_hint

_shrine_gone:
    msgbox_extern 40, 233
    wait_button
_shrine_close:
    closemsg
    releaseall
    end

_shrine_lost:
    white_out
    releaseall
    end

_shrine_look:
    switch VAR_SPECIAL_x8006
    case 1, _shrine_look_up
    case 2, _shrine_look_down
    case 3, _shrine_look_left
    case 4, _shrine_look_right
    return
_shrine_look_up:
    apply_movement 255, _step_up
    goto _shrine_looked
_shrine_look_down:
    apply_movement 255, _step_down
    goto _shrine_looked
_shrine_look_left:
    apply_movement 255, _step_left
    goto _shrine_looked
_shrine_look_right:
    apply_movement 255, _step_right
_shrine_looked:
    wait_movement
    return

    .balign 4, 0
_step_up:
    step 0, 1
    step_end
_step_down:
    step 1, 1
    step_end
_step_left:
    step 2, 1
    step_end
_step_right:
    step 3, 1
    step_end

_shrine_after:
    compare VAR_UNK_40FE, 4 // the scene is over
    goto_if_ge shrine_original
    player_on_bike_check VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq shrine_original
    get_party_lead_alive VAR_TEMP_x4006
    follower_poke_is_event_trigger 0, VAR_TEMP_x4006, VAR_TEMP_x4007 // the event Pichu has its own scene
    compare VAR_TEMP_x4007, 0
    goto_if_ne shrine_original
    follower_poke_is_event_trigger 3, VAR_TEMP_x4006, VAR_TEMP_x4007
    compare VAR_TEMP_x4007, 0
    goto_if_ne shrine_celebi_scene
    play_se SEQ_SE_DP_SELECT
    lockall
_shrine_hint:
    msgbox_extern 40, 232
    wait_button
    goto _shrine_close
    .balign 4, 0

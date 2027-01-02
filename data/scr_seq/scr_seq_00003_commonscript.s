.include "asm/include/interop_macros.inc"

.include "asm/include/scriptmacros.inc"
.include "asm/include/flags.inc"
.include "asm/include/soundeffects.inc"
.include "asm/include/vars.inc"

.include "asm/include/events.inc"
.include "asm/include/game_stats.inc"
.include "asm/include/maps.inc"
.include "asm/include/map_sections.inc"
.include "asm/include/movements.inc"
.include "asm/include/rankings.inc"
.include "asm/include/spawns.inc"
.include "data/scr_seq/story_flags.inc"
.include "asm/include/std_scripts.inc"
.include "asm/include/trainers.inc"

#include "constants/item.h"
#include "constants/moves.h"
#include "constants/species.h"


// text archive to grab from: 040.txt

.data


scrdef scr_seq_0003_000
scrdef scr_seq_0003_001
scrdef scr_seq_0003_002
scrdef scr_seq_0003_003
scrdef scr_seq_0003_004
scrdef scr_seq_0003_005
scrdef scr_seq_0003_006
scrdef scr_seq_0003_007
scrdef scr_seq_0003_008
scrdef scr_seq_0003_009
scrdef scr_seq_0003_010
scrdef scr_seq_0003_011
scrdef scr_seq_0003_012
scrdef scr_seq_0003_013
scrdef scr_seq_0003_014
scrdef scr_seq_0003_015
scrdef scr_seq_0003_016
scrdef scr_seq_0003_017
scrdef scr_seq_0003_018
scrdef scr_seq_0003_019
scrdef scr_seq_0003_020
scrdef scr_seq_0003_021
scrdef scr_seq_0003_022
scrdef scr_seq_0003_023
scrdef scr_seq_0003_024
scrdef scr_seq_0003_025
scrdef scr_seq_0003_026
scrdef scr_seq_0003_027
scrdef scr_seq_0003_028
scrdef scr_seq_0003_029
scrdef scr_seq_0003_030
scrdef scr_seq_0003_031
scrdef scr_seq_0003_032
scrdef scr_seq_0003_033_give_item_verbose
scrdef scr_seq_0003_034
scrdef scr_seq_0003_035
scrdef scr_seq_0003_036
scrdef scr_seq_0003_037
scrdef scr_seq_0003_038
scrdef scr_seq_0003_039
scrdef scr_seq_0003_040
scrdef scr_seq_0003_041
scrdef scr_seq_0003_042
scrdef scr_seq_0003_043
scrdef scr_seq_0003_044
scrdef scr_seq_0003_045
scrdef scr_seq_0003_046
scrdef scr_seq_0003_047
scrdef scr_seq_0003_048
scrdef scr_seq_0003_049
scrdef scr_seq_0003_050
scrdef scr_seq_0003_051
scrdef scr_seq_0003_052
scrdef scr_seq_0003_053
scrdef scr_seq_0003_054
scrdef scr_seq_0003_055
scrdef scr_seq_0003_056
scrdef scr_seq_0003_057
scrdef scr_seq_0003_058
scrdef scr_seq_0003_059
scrdef scr_seq_0003_060
scrdef scr_seq_0003_061
scrdef scr_seq_0003_062
scrdef scr_seq_0003_063
scrdef scr_seq_0003_064
scrdef scr_seq_0003_065
scrdef scr_seq_0003_066
scrdef scr_seq_0003_067
scrdef scr_seq_0003_068
scrdef scr_seq_0003_069
scrdef scr_seq_0003_070
scrdef scr_seq_0003_071
scrdef scr_seq_0003_072_repels
scrdef scr_seq_0003_073_autobattle_testing
scrdef scr_seq_0003_074_pocket_center
scrdef scr_seq_0003_075_training
scrdef scr_seq_0003_076_weather_call
scrdef scr_seq_0003_077_azure_flute
scrdef scr_seq_0003_078_mega_ring
scrdef scr_seq_0003_079_league_juice
scrdef scr_seq_0003_080_league_closed
scrdef scr_seq_0003_081_jirachi
scrdef_end

scr_seq_0003_002:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    get_trcard_stars VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 4
    goto_if_ge _03E3
    setvar VAR_SPECIAL_x8004, 0
    scrcmd_379 VAR_SPECIAL_RESULT
    debugwatch VAR_SPECIAL_RESULT
    setvar VAR_SPECIAL_x8004, 83
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0175
    setvar VAR_SPECIAL_x8004, 84
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0175
    setvar VAR_SPECIAL_x8004, 0
_0175:
    non_npc_msg_var VAR_SPECIAL_x8004
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _01AA
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _019B
    end

_019B:
    npc_msg 3
    wait_button_or_walk_away
    touchscreen_menu_show
    closemsg
    releaseall
    endstd
    end

_01AA:
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _01C5
    set_avatar_bits PLAYER_TRANSITION_ROCKET_HEAL
    goto _01C9

_01C5:
    set_avatar_bits PLAYER_TRANSITION_HEAL
_01C9:
    update_avatar_state
    apply_movement obj_player, _0460
    wait_movement
    scrcmd_599
    get_trcard_stars VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 4
    call_if_ge _0211
    compare VAR_SPECIAL_RESULT, 4
    call_if_lt _020C
    call _0216
    goto_if_unset FLAG_UNK_065, _034D
    goto _023A

_020C:
    npc_msg 1
    return

_0211:
    npc_msg 7
    return

_0216:
    apply_movement VAR_SPECIAL_x8007, _1064
    wait_movement
    party_count_not_egg VAR_SPECIAL_x8006
    pokecen_anim VAR_SPECIAL_x8006
    apply_movement VAR_SPECIAL_x8007, _107C
    wait_movement
    get_party_lead_alive VAR_SPECIAL_x8008
    heal_party
    return

_023A:
    compare VAR_SPECIAL_x8004, 1
    goto_if_eq _02CB
    npc_msg 2
    apply_movement obj_player, _0468
    wait_movement
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _026F
    set_avatar_bits PLAYER_TRANSITION_ROCKET
    goto _0273

_026F:
    set_avatar_bits PLAYER_TRANSITION_WALKING
_0273:
    update_avatar_state
    get_party_lead_alive VAR_SPECIAL_x8009
    compare VAR_SPECIAL_x8008, VAR_SPECIAL_x8009
    goto_if_eq _02B2
    wait 15, VAR_SPECIAL_x800A
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    scrcmd_436
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    bufferpartymonnick 0, VAR_SPECIAL_x8009
    npc_msg 102
_02B2:
    apply_movement VAR_SPECIAL_x8007, _0454
    wait_movement
    npc_msg 3
    wait_button_or_walk_away
    closemsg
    touchscreen_menu_show
    releaseall
    endstd
    end

_02CB:
    npc_msg 8
    apply_movement obj_player, _0468
    wait_movement
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _02F3
    set_avatar_bits PLAYER_TRANSITION_ROCKET
    goto _02F7

_02F3:
    set_avatar_bits PLAYER_TRANSITION_WALKING
_02F7:
    update_avatar_state
    get_party_lead_alive VAR_SPECIAL_x8009
    compare VAR_SPECIAL_x8008, VAR_SPECIAL_x8009
    goto_if_eq _0336
    wait 15, VAR_SPECIAL_x800A
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    scrcmd_436
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    bufferpartymonnick 0, VAR_SPECIAL_x8009
    npc_msg 102
_0336:
    apply_movement VAR_SPECIAL_x8007, _0454
    wait_movement
    npc_msg 9
    wait_button_or_walk_away
    closemsg
    releaseall
    endstd
    end

_034D:
    party_has_pokerus VAR_SPECIAL_x8006
    compare VAR_SPECIAL_x8006, 1
    goto_if_eq _0364
    goto _023A

_0364:
    setflag FLAG_UNK_065
    scrcmd_148 1, 0
    apply_movement obj_player, _0468
    wait_movement
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _0391
    set_avatar_bits PLAYER_TRANSITION_ROCKET
    goto _0395

_0391:
    set_avatar_bits PLAYER_TRANSITION_WALKING
_0395:
    get_party_lead_alive VAR_SPECIAL_x8009
    compare VAR_SPECIAL_x8008, VAR_SPECIAL_x8009
    goto_if_eq _03D4
    update_avatar_state
    wait 15, VAR_SPECIAL_x800A
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    scrcmd_436
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    bufferpartymonnick 0, VAR_SPECIAL_x8009
    npc_msg 102
_03D4:
    npc_msg 10
    wait_button_or_walk_away
    closemsg
    touchscreen_menu_show
    releaseall
    endstd
    end

_03E3:
    goto_if_set FLAG_NURSE_NOTICED_TRAINER_CARD, _041D
    setflag FLAG_NURSE_NOTICED_TRAINER_CARD
    npc_msg 4
    buffer_players_name 0
    npc_msg 5
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0445
    npc_msg 9
    wait_button_or_walk_away
    closemsg
    releaseall
    endstd
    end

_041D:
    buffer_players_name 0
    npc_msg 6
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0445
    npc_msg 9
    wait_button_or_walk_away
    closemsg
    releaseall
    endstd
    end

_0445:
    setvar VAR_SPECIAL_x8004, 1
    goto _01AA

.balign 4

_0454:
    step 100, 1
    step 62, 1
    step_end

_0460:
    step 102, 1
    step_end

_0468:
    step 104, 1
    step_end


scr_seq_0003_069:
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_436
    play_fanfare SEQ_ME_ASA
    wait_fanfare
    heal_party
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    endstd
    end

scr_seq_0003_000:
    switch VAR_SPECIAL_RESULT
    case 0, _04D6
    case 1, _04DD
    scrcmd_060 VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, _04DD
    scrcmd_057 2
    endstd
    end

_04D6:
    scrcmd_057 2
    endstd
    end

_04DD:
    scrcmd_057 4
    scrcmd_058
    scrcmd_061
    endstd
    end

scr_seq_0003_001:
    call _04F2
    endstd
    end

_04F2:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 7, _0574
    case 0, _0568
    case 4, _0568
    case 1, _0568
    case 2, _0568
    case 6, _0568
    case 5, _057A
    case 3, _056E
    end

_0568:
    play_fanfare SEQ_ME_ITEM
    return

_056E:
    play_fanfare SEQ_ME_WAZA
    return

_0574:
    play_fanfare SEQ_ME_KEYITEM
    return

_057A:
    play_fanfare SEQ_ME_HYOUKA2
    return
    .byte 0x15, 0x00, 0x02, 0x00
scr_seq_0003_003:
    scrcmd_609
    lockall
    get_party_count VAR_SPECIAL_x8004
    setvar VAR_SPECIAL_x8005, 0
_0592:
    survive_poisoning VAR_SPECIAL_RESULT, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _05AD
    bufferpartymonnick 0, VAR_SPECIAL_x8005
    npc_msg 53
_05AD:
    addvar VAR_SPECIAL_x8005, 1
    compare VAR_SPECIAL_x8004, VAR_SPECIAL_x8005
    goto_if_ne _0592
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _05F5
    closemsg
    releaseall
    end

scr_seq_0003_004:
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    wait_button
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    end

_05F5:
    buffer_players_name 0
    npc_msg 11
    wait_button
    closemsg
    fade_out_bgm 0, 10
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_436
    overworld_white_out
    end

scr_seq_0003_005:
    clearflag FLAG_MAPTEMP_020
    call _0646
    scrcmd_347 VAR_SPECIAL_RESULT
    closemsg
    end

scr_seq_0003_024:
    npc_msg 20
    wait_button
    closemsg
    end

scr_seq_0003_006:
    setflag FLAG_MAPTEMP_020
    call _0646
    copyvar VAR_TEMP_x4000, VAR_SPECIAL_RESULT
    endstd
    end

_0646:
    show_save_stats
    npc_msg 13
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0740
    get_save_file_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0698
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _06BD
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq _06A9
    compare VAR_SPECIAL_RESULT, 3
    goto_if_eq _06C6
    end

_0698:
    hide_save_stats
    touchscreen_menu_show
    npc_msg 20
    wait_button
    setvar VAR_SPECIAL_RESULT, 0
    return

_06A9:
    npc_msg 14
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0740
_06BD:
    npc_msg 21
    goto _06F2

_06C6:
    npc_msg 14
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0740
    goto_if_unset FLAG_MAPTEMP_020, _076A
    goto_if_set FLAG_MAPTEMP_020, _0775
    end

_06F2:
    player_movement_saving_set
    wait 2, VAR_SPECIAL_RESULT
    call _0708
    player_movement_saving_clear
    goto _071D

_0708:
    add_waiting_icon
    call_if_set FLAG_MAPTEMP_020, _0762
    save_game_normal VAR_SPECIAL_RESULT
    remove_waiting_icon
    return

_071D:
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _074C
    buffer_players_name 0
    npc_msg 16
    play_se SEQ_SE_DP_SAVE
    wait_se SEQ_SE_DP_SAVE
    wait_button_or_delay 30
    hide_save_stats
    return

_0740:
    hide_save_stats
    touchscreen_menu_show
    setvar VAR_SPECIAL_RESULT, 0
    return

_074C:
    npc_msg 18
    wait_button
    hide_save_stats
    touchscreen_menu_show
    return

_0757:
    npc_msg 21
    goto _06F2
    .byte 0x02, 0x00
_0762:
    save_wipe_extra_chunks
    clearflag FLAG_MAPTEMP_020
    return

_076A:
    npc_msg 15
    goto _06F2
    .byte 0x02, 0x00
_0775:
    scrcmd_642 VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0757
    goto _076A
    .byte 0x02, 0x00
scr_seq_0003_007:
    call _07AA
    npc_msg 32
    wait_button
    endstd
    end

scr_seq_0003_035:
    call _07AA
    npc_msg 90
    endstd
    end

_07AA:
    play_fanfare SEQ_ME_ACCE
    scrcmd_403 VAR_SPECIAL_x8004, VAR_SPECIAL_x8005
    buffer_fashion_name 0, VAR_SPECIAL_x8004
    npc_msg 25
    wait_fanfare
    buffer_players_name 0
    buffer_fashion_name 1, VAR_SPECIAL_x8004
    return

scr_seq_0003_026:
    call _07E4
    npc_msg 32
    wait_button
    endstd
    end

scr_seq_0003_034:
    call _07E4
    npc_msg 90
    endstd
    end

_07E4:
    play_fanfare SEQ_ME_ACCE
    scrcmd_406 VAR_SPECIAL_x8004
    buffer_background_name 0, VAR_SPECIAL_x8004
    npc_msg 25
    wait_fanfare
    buffer_players_name 0
    buffer_background_name 1, VAR_SPECIAL_x8004
    return

scr_seq_0003_008:
    call _080A
    endstd
    end

_080A:
    call _04F2
    giveitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 7
    call_if_eq _0892
    compare VAR_SPECIAL_RESULT, 7
    call_if_ne _08A3
    compare VAR_SPECIAL_x8005, 1
    goto_if_gt _084E
    npc_msg 30
    goto _0851

_084E:
    npc_msg 31
_0851:
    wait_button_or_walk_away
    return

scr_seq_0003_033_give_item_verbose:
    call _085F
    endstd
    end

_085F:
    call _04F2
    giveitem VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_RESULT
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 7
    call_if_eq _0892
    compare VAR_SPECIAL_RESULT, 7
    call_if_ne _08A3
    npc_msg 89
    return

_0892:
    buffer_players_name 0
    buffer_item_name_indef 1, VAR_SPECIAL_x8004
    npc_msg 28
    goto _08C9

_08A3:
    compare VAR_SPECIAL_x8005, 1
    goto_if_gt _08BB
    buffer_item_name_indef 0, VAR_SPECIAL_x8004
    goto _08C0

_08BB:
    buffer_item_name_plural 0, VAR_SPECIAL_x8004
_08C0:
    npc_msg 25
    goto _08C9

_08C9:
    wait_fanfare
    buffer_players_name 0
    compare VAR_SPECIAL_x8005, 1
    goto_if_gt _08E6
    buffer_item_name 1, VAR_SPECIAL_x8004
    goto _08EB

_08E6:
    buffer_item_name_plural 1, VAR_SPECIAL_x8004
_08EB:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 7, _0972
    case 0, _0961
    case 4, _09B6
    case 1, _09A5
    case 2, _09C7
    case 6, _0983
    case 5, _0994
    case 3, _09D8
    end

_0961:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_0972:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_0983:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_0994:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_09A5:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_09B6:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_09C7:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_09D8:
    getitempocket VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    buffer_pocket_name 2, VAR_SPECIAL_RESULT
    goto _09E9

_09E9:
    return

scr_seq_0003_009:
    call _09F5
    endstd
    end

_09F5:
    npc_msg 27
    wait_button_or_walk_away
    return

scr_seq_0003_010:
    scrcmd_609
    lockall
    play_se SEQ_SE_DP_PC_ON
    call _0A18
    buffer_players_name 0
    npc_msg 33
    touchscreen_menu_hide
    goto _0A2E

_0A18:
    scrcmd_500 90
    scrcmd_501 90
    scrcmd_308 90
    return

_0A23:
    scrcmd_502 90
    scrcmd_308 90
    scrcmd_309 90
    return

_0A2E:
    buffer_players_name 0
    npc_msg 34
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_x8006
    call_if_unset FLAG_SYS_MET_BILL, _0A78
    call_if_set FLAG_SYS_MET_BILL, _0A82
    menu_item_add 63, 255, 1
    goto_if_set FLAG_GAME_CLEAR, _0A8C
    goto_if_unset FLAG_GAME_CLEAR, _0AD1
    goto _0AD1
    .byte 0x02, 0x00
_0A78:
    menu_item_add 61, 255, 0
    return

_0A82:
    menu_item_add 62, 255, 0
    return

_0A8C:
    menu_item_add 64, 255, 2
    menu_item_add 66, 255, 3
    menu_exec
    switch VAR_SPECIAL_x8006
    case 0, _0B01
    case 1, _0C23
    case 2, _0DBA
    goto _0DF0

_0AD1:
    menu_item_add 66, 255, 2
    menu_exec
    switch VAR_SPECIAL_x8006
    case 0, _0B01
    case 1, _0C23
    goto _0DF0

_0B01:
    play_se SEQ_SE_DP_PC_LOGIN
    buffer_players_name 0
    npc_msg 35
    call _0B17
    goto _0B53

_0B17:
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 67, 76, 0
    menu_item_add 68, 77, 1
    menu_item_add 69, 78, 2
    menu_item_add 70, 79, 3
    menu_item_add 72, 81, 5
    return
    .byte 0x46, 0x00, 0x47, 0x00, 0x50, 0x00, 0x04
    .byte 0x00, 0x1b, 0x00
_0B53:
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _0BA2
    case 1, _0BB5
    case 2, _0BC8
    case 3, _0BDB
    case 4, _0BEE
    goto _0A2E

_0BA2:
    closemsg
    call _0E16
    scrcmd_158 0
    restore_overworld
    goto _0C01

_0BB5:
    closemsg
    call _0E16
    scrcmd_158 1
    restore_overworld
    goto _0C01

_0BC8:
    closemsg
    call _0E16
    scrcmd_158 2
    restore_overworld
    goto _0C01

_0BDB:
    closemsg
    call _0E16
    scrcmd_158 3
    restore_overworld
    goto _0C01

_0BEE:
    closemsg
    call _0E16
    scrcmd_158 4
    restore_overworld
    goto _0C01

_0C01:
    buffer_players_name 0
    non_npc_msg 34
    call _0B17
    call _0A18
    fade_screen 6, 1, 1, RGB_BLACK
    goto _0B53

_0C23:
    play_se SEQ_SE_DP_PC_LOGIN
    buffer_players_name 0
    npc_msg 36
    goto _0C33

_0C33:
    call _0CA7
_0C39:
    count_saved_photos VAR_TEMP_x4000
    compare VAR_TEMP_x4000, 0
    goto_if_ne _0C72
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _0CEC
    case 1, _0D3A
    goto _0A2E

_0C72:
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _0CEC
    case 1, _0D3A
    case 2, _0D86
    goto _0A2E

_0CA7:
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 73, 82, 0
    menu_item_add 74, 83, 1
    count_saved_photos VAR_TEMP_x4000
    compare VAR_TEMP_x4000, 0
    goto_if_ne _0CDA
    menu_item_add 75, 84, 2
    return

_0CDA:
    menu_item_add 65, 85, 2
    menu_item_add 75, 84, 3
    return

_0CEC:
    closemsg
    scrcmd_377 VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0D0F
    call _0E16
    scrcmd_376
    restore_overworld
    goto _0D18

_0D0F:
    npc_msg 47
    goto _0C33

_0D18:
    buffer_players_name 0
    non_npc_msg 34
    call _0CA7
    call _0A18
    fade_screen 6, 1, 1, RGB_BLACK
    goto _0C39

_0D3A:
    get_unique_seals_quantity VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _0D5B
    closemsg
    call _0E16
    scrcmd_156
    goto _0D64

_0D5B:
    npc_msg 79
    goto _0C33

_0D64:
    buffer_players_name 0
    non_npc_msg 34
    call _0CA7
    call _0A18
    fade_screen 6, 1, 1, RGB_BLACK
    goto _0C39

_0D86:
    closemsg
    call _0E16
    open_photo_album
    restore_overworld
    goto _0D98

_0D98:
    buffer_players_name 0
    non_npc_msg 34
    call _0CA7
    call _0A18
    fade_screen 6, 1, 1, RGB_BLACK
    goto _0C39

_0DBA:
    play_se SEQ_SE_DP_PC_LOGIN
    closemsg
    scrcmd_706 VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0DE7
    call _0E16
    scrcmd_164
    restore_overworld
    call _0E02
    goto _0A2E

_0DE7:
    npc_msg 94
    goto _0A2E

_0DF0:
    closemsg
    play_se SEQ_SE_DP_PC_LOGOFF
    call _0A23
    touchscreen_menu_show
    releaseall
    end

_0E02:
    call _0A18
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    return

_0E16:
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_309 90
    return

scr_seq_0003_014:
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_156
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    end

scr_seq_0003_011:
    npc_msg 38
    endstd
    end

scr_seq_0003_012:
    scrcmd_609
    lockall
    apply_movement obj_player, _1054
    apply_movement 0, _105C
    wait_movement
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    buffer_players_name 0
    npc_msg 41
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    play_fanfare SEQ_ME_ASA
    wait_fanfare
    heal_party
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    npc_msg 42
    wait_button_or_walk_away
    closemsg
    releaseall
    end
    .byte 0x2d
    .byte 0x00, 0x2a, 0x1b, 0x00, 0x2d, 0x00, 0x2b, 0x1b, 0x00
scr_seq_0003_013:
    scrcmd_609
    lockall
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _0ED4
    set_avatar_bits PLAYER_TRANSITION_ROCKET_HEAL
    goto _0ED8

_0ED4:
    set_avatar_bits PLAYER_TRANSITION_HEAL
_0ED8:
    update_avatar_state
    apply_movement obj_player, _0460
    wait_movement
    npc_msg 44
    call _0F89
    call _0216
    check_badge BADGE_ZEPHYR, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _0F49
    npc_msg 45
    apply_movement obj_player, _0468
    wait_movement
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _0F2E
    set_avatar_bits PLAYER_TRANSITION_ROCKET
    goto _0F32

_0F2E:
    set_avatar_bits PLAYER_TRANSITION_WALKING
_0F32:
    update_avatar_state
    apply_movement VAR_SPECIAL_x8007, _0454
    wait_movement
    npc_msg 46
    wait_button_or_walk_away
    closemsg
    releaseall
    end

_0F49:
    apply_movement obj_player, _0468
    wait_movement
    get_player_state VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, PLAYER_STATE_ROCKET
    goto_if_ne _0F6E
    set_avatar_bits PLAYER_TRANSITION_ROCKET
    goto _0F72

_0F6E:
    set_avatar_bits PLAYER_TRANSITION_WALKING
_0F72:
    update_avatar_state
    apply_movement VAR_SPECIAL_x8007, _0454
    wait_movement
    npc_msg 40
    wait_button_or_walk_away
    closemsg
    releaseall
    end

_0F89:
    scrcmd_446 VAR_SPECIAL_x8004
    compare VAR_SPECIAL_x8004, 69
    goto_if_eq _100A
    compare VAR_SPECIAL_x8004, 158
    goto_if_eq _1012
    compare VAR_SPECIAL_x8004, 166
    goto_if_eq _101A
    compare VAR_SPECIAL_x8004, 236
    goto_if_eq _1022
    compare VAR_SPECIAL_x8004, 185
    goto_if_eq _102A
    compare VAR_SPECIAL_x8004, 81
    goto_if_eq _1032
    compare VAR_SPECIAL_x8004, 246
    goto_if_eq _103A
    compare VAR_SPECIAL_x8004, 293
    goto_if_eq _1042
    compare VAR_SPECIAL_x8004, 169
    goto_if_eq _104A
    setvar VAR_SPECIAL_x8007, 0
    return

_100A:
    setvar VAR_SPECIAL_x8007, 0
    return

_1012:
    setvar VAR_SPECIAL_x8007, 3
    return

_101A:
    setvar VAR_SPECIAL_x8007, 6
    return

_1022:
    setvar VAR_SPECIAL_x8007, 3
    return

_102A:
    setvar VAR_SPECIAL_x8007, 0
    return

_1032:
    setvar VAR_SPECIAL_x8007, 0
    return

_103A:
    setvar VAR_SPECIAL_x8007, 2
    return

_1042:
    setvar VAR_SPECIAL_x8007, 3
    return

_104A:
    setvar VAR_SPECIAL_x8007, 3
    return

.balign 4

_1054:
    step 0, 1
    step_end

_105C:
    step 1, 1
    step_end

_1064:
    step 2, 1
    step_end
    .byte 0x00, 0x00, 0x01, 0x00
    .byte 0xfe, 0x00, 0x00, 0x00, 0x03, 0x00, 0x01, 0x00, 0xfe, 0x00, 0x00, 0x00

_107C:
    step 1, 1
    step_end


scr_seq_0003_015:
    play_se SEQ_SE_DP_SELECT
    lockall
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_450
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    releaseall
    end

scr_seq_0003_016:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    scrcmd_455
    wait_button_or_walk_away
    closemsg
    releaseall
    end

scr_seq_0003_017:
    simple_npc_msg 54
    end

scr_seq_0003_018:
    simple_npc_msg 57
    end

scr_seq_0003_019:
    simple_npc_msg 58
    end

scr_seq_0003_020:
    hasitem 450, 1, VAR_SPECIAL_RESULT // ITEM_BIKE
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _1163
    scrcmd_609
    lockall
    play_se SEQ_SE_DP_SELECT
    player_on_bike_check VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _1140
    npc_msg 59
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _115D
    player_on_bike_set 1
    closemsg
    releaseall
    end

_1140:
    npc_msg 60
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _115D
    player_on_bike_set 0
    closemsg
    releaseall
    end

_115D:
    closemsg
    releaseall
    end

_1163:
    end

scr_seq_0003_021:
    play_se SEQ_SE_DP_SELECT
    lockall
    npc_msg 62
    wait_button
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    egg_hatch_anim
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    releaseall
    end

scr_seq_0003_022:
    play_se SEQ_SE_DP_SELECT
    lockall
    npc_msg 65
    wait_button
    closemsg
    releaseall
    end

scr_seq_0003_072_repels:
    play_se SEQ_SE_DP_SELECT
    lockall
    npc_msg 118
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq scr_seq_0003_072_end
    QueueNewRepel
    PlayFanfare SEQ_SE_DP_CARD2
    buffer_players_name 0
    buffer_item_name 1, VAR_SPECIAL_RESULT
    npc_msg 119
    wait_button_or_walk_away
scr_seq_0003_072_end:
    closemsg
    releaseall
    end

scr_seq_0003_023:
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    npc_msg 103
    touchscreen_menu_hide
_11AE:
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 112, 255, 0
    menu_item_add 113, 255, 1
    menu_item_add 114, 255, 2
    menu_item_add 115, 255, 3
    menu_item_add 116, 255, 4
    menu_exec
    compare VAR_SPECIAL_RESULT, 4
    goto_if_ge _1277
    setvar VAR_SPECIAL_x8004, 104
    addvar VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    non_npc_msg_var VAR_SPECIAL_x8004
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    closemsg
    setvar VAR_SPECIAL_x8000, 2
    addvar VAR_SPECIAL_x8000, VAR_SPECIAL_RESULT
    scrcmd_492 VAR_SPECIAL_x8000, VAR_SPECIAL_RESULT, VAR_SPECIAL_x8001
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _1277
    npc_msg 109
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _11AE
    compare VAR_SPECIAL_x8001, 65535
    goto_if_eq _126A
    scrcmd_494 0, VAR_SPECIAL_x8001
    npc_msg 111
    goto _126D

_126A:
    npc_msg 110
_126D:
    wait_button_or_walk_away
    closemsg
    touchscreen_menu_show
    releaseall
    end

_1277:
    npc_msg 108
    goto _126D
    .byte 0x02, 0x00
scr_seq_0003_025:
    simple_npc_msg 68
    end

scr_seq_0003_027:
    end

scr_seq_0003_028:
    scrcmd_609
    lockall
    releaseall
    end
    .byte 0x2d
    .byte 0x00, 0x58, 0x32, 0x00, 0x35, 0x00, 0x61, 0x00, 0x02, 0x00, 0x35, 0x00, 0x61, 0x00, 0x02, 0x00
scr_seq_0003_029:
    stop_bgm 0
    get_player_gender VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    call_if_eq _12D6
    compare VAR_SPECIAL_RESULT, 1
    call_if_eq _12DC
    endstd
    end

_12D6:
    temp_bgm SEQ_GS_E_SUPPORT_F
    return

_12DC:
    temp_bgm SEQ_GS_E_SUPPORT_M
    return

scr_seq_0003_031:
    stop_bgm 0
    temp_bgm SEQ_GS_E_RIVAL1
    endstd
    end

scr_seq_0003_070:
    stop_bgm 0
    temp_bgm SEQ_GS_E_RIVAL2
    endstd
    end

scr_seq_0003_042:
    stop_bgm 0
    temp_bgm SEQ_GS_E_MINAKI
    endstd
    end

scr_seq_0003_044:
    stop_bgm 0
    temp_bgm SEQ_GS_IBUKI
    endstd
    end

scr_seq_0003_036:
    stop_bgm 0
    temp_bgm SEQ_GS_E_TSURETEKE1
    endstd
    end

scr_seq_0003_037:
    stop_bgm 0
    temp_bgm SEQ_GS_E_TSURETEKE2
    endstd
    end

scr_seq_0003_065:
    stop_bgm 0
    temp_bgm SEQ_GS_E_G_PICHU
    endstd
    end

scr_seq_0003_067:
    stop_bgm 0
    temp_bgm SEQ_GS_E_MAIKO_THEME
    endstd
    end

scr_seq_0003_030:
scr_seq_0003_032:
scr_seq_0003_038:
scr_seq_0003_043:
scr_seq_0003_045:
scr_seq_0003_066:
scr_seq_0003_068:
scr_seq_0003_071:
    fade_out_bgm 0, 30
    stop_bgm 0
    reset_bgm
    endstd
    end

scr_seq_0003_039:
    set_phone_call VAR_SPECIAL_x8004, VAR_SPECIAL_x8005, VAR_SPECIAL_x8006
    call _136C
    endstd
    end

scr_seq_0003_047:
    call _136C
    end

// custom: Juice shows Mega Evolution at the Safari Zone Gate and gives you the Mega Ring (src/route_weather.c)
scr_seq_0003_078_mega_ring:
    scrcmd_609
    lockall
    RunNewCommand 18, VAR_SPECIAL_x8004
    compare VAR_SPECIAL_x8004, 0
    goto_if_eq _mega_ring_drop
    fade_out_bgm 0, 10
    stop_bgm 0
    call _juice_music
    apply_movement 250, _mega_ring_walk
    apply_movement 249, _mega_ring_walk
    wait_movement
    compare VAR_SPECIAL_x8004, 1
    goto_if_eq _mega_ring_above
    apply_movement 250, _mega_ring_side
    apply_movement 255, _juice_step_right
    wait_movement
    goto _mega_ring_talk
_mega_ring_above:
    apply_movement 255, _juice_step_up
    wait_movement
    goto _mega_ring_talk

_mega_ring_drop:
    RunNewCommand 6, VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, _mega_ring_face_up
    case 2, _mega_ring_face_down
    case 3, _mega_ring_face_left
    case 4, _mega_ring_face_right
    releaseall // no room for him here, the next step tries again
    end
_mega_ring_face_up:
    apply_movement 255, _juice_step_up
    goto _mega_ring_fall
_mega_ring_face_down:
    apply_movement 255, _juice_step_down
    goto _mega_ring_fall
_mega_ring_face_left:
    apply_movement 255, _juice_step_left
    goto _mega_ring_fall
_mega_ring_face_right:
    apply_movement 255, _juice_step_right
_mega_ring_fall:
    make_object_visible 250 // the name is backwards, this one hides
    RunNewCommand 17, VAR_SPECIAL_x8007
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _mega_ring_fall_juice
    make_object_visible 249
_mega_ring_fall_juice:
    fade_out_bgm 0, 10
    stop_bgm 0
    play_se SEQ_SE_GS_RAKKA01
    apply_movement 250, _juice_step_drop
    scrcmd_374 250
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _mega_ring_land
    apply_movement 249, _juice_step_drop
    scrcmd_374 249
_mega_ring_land:
    wait_movement
    screen_shake 0, 1, 1, 8
    play_se SEQ_SE_DP_SUTYA2
    call _juice_music

_mega_ring_talk:
    buffer_players_name 0
    npc_msg 253
    check_badge 4, VAR_SPECIAL_RESULT // the lines about Chuck only make sense before his Badge
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _mega_ring_challenge
    npc_msg 254
_mega_ring_challenge:
    npc_msg 255
    wait_button
    closemsg
    trainer_battle 741, 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _mega_ring_lost
    call _juice_music
    addmoney 20000
    buffer_players_name 0
    play_se SEQ_SE_DP_REGI
    msgbox_extern 40, 256
    wait_button
    msgbox_extern 40, 257
    wait_button
    setvar VAR_SPECIAL_x8004, ITEM_MEGA_RING
    setvar VAR_SPECIAL_x8005, 1
    callstd std_give_item_verbose
    setflag FLAG_GOT_MEGA_RING
    setflag FLAG_MEGA_EVOLUTION_ENABLED
    msgbox_extern 40, 258
    check_badge 4, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq _mega_ring_bye
    msgbox_extern 40, 259
_mega_ring_bye:
    msgbox_extern 40, 260
    wait_button
_mega_ring_leave:
    closemsg
_mega_ring_fly: // the message has to be closed once, a second time freezes the game
    play_se SEQ_SE_DP_TELE
    apply_movement 250, _juice_step_fly
    RunNewCommand 17, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _mega_ring_gone
    apply_movement 249, _juice_step_fly
_mega_ring_gone:
    wait_movement
    RunNewCommand 8, VAR_SPECIAL_RESULT
    fade_out_bgm 0, 10
    stop_bgm 0
    reset_bgm
    releaseall
    end

_mega_ring_lost: // he is still here when you come back
    white_out
    releaseall
    end

    .balign 4, 0
_mega_ring_walk:
    step 13, 6
    step_end
    .balign 4, 0
_mega_ring_side:
    step 13, 1
    step 2, 1
    step_end
    .balign 4, 0

// custom: Juice as the secret boss in front of the Pokemon League, two battles in a row (src/field/mega_ring.c)
scr_seq_0003_079_league_juice:
    scrcmd_609
    lockall
    RunNewCommand 18, VAR_SPECIAL_x8004
    compare VAR_SPECIAL_x8004, 0
    goto_if_eq _league_juice_drop
    fade_out_bgm 0, 10
    stop_bgm 0
    call _juice_music
    apply_movement 250, _league_juice_walk
    apply_movement 249, _league_juice_walk
    wait_movement
    apply_movement 255, _juice_step_up
    wait_movement
    goto _league_juice_talk

_league_juice_drop:
    RunNewCommand 6, VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, _league_juice_face_up
    case 2, _league_juice_face_down
    case 3, _league_juice_face_left
    case 4, _league_juice_face_right
    releaseall // no room for him here
    end
_league_juice_face_up:
    apply_movement 255, _juice_step_up
    goto _league_juice_fall
_league_juice_face_down:
    apply_movement 255, _juice_step_down
    goto _league_juice_fall
_league_juice_face_left:
    apply_movement 255, _juice_step_left
    goto _league_juice_fall
_league_juice_face_right:
    apply_movement 255, _juice_step_right
_league_juice_fall:
    make_object_visible 250 // the name is backwards, this one hides
    RunNewCommand 17, VAR_SPECIAL_x8007
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _league_juice_fall_juice
    make_object_visible 249
_league_juice_fall_juice:
    fade_out_bgm 0, 10
    stop_bgm 0
    play_se SEQ_SE_GS_RAKKA01
    apply_movement 250, _juice_step_drop
    scrcmd_374 250
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _league_juice_land
    apply_movement 249, _juice_step_drop
    scrcmd_374 249
_league_juice_land:
    wait_movement
    screen_shake 0, 1, 1, 8
    play_se SEQ_SE_DP_SUTYA2
    call _juice_music

_league_juice_talk:
    buffer_players_name 0
    msgbox_extern 40, 262
    msgbox_extern 40, 263
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _league_juice_no
    msgbox_extern 40, 275
    wait_button
    heal_party
    play_fanfare SEQ_ME_ASA
    wait_fanfare
    closemsg
    trainer_battle 739, 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _mega_ring_lost
    call _juice_music
    msgbox_extern 40, 265
    wait_button
    closemsg
    trainer_battle 742, 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _mega_ring_lost
    call _juice_music
    setflag FLAG_BEAT_JUICE_LEAGUE
    buffer_players_name 0
    msgbox_extern 40, 266
    wait_button
    heal_party
    play_fanfare SEQ_ME_ASA
    wait_fanfare
    msgbox_extern 40, 267
    wait_button
    closemsg
    touchscreen_menu_hide
    setvar VAR_SPECIAL_x8004, 99 // Juice's shop, src/field/mart.c
    mart_buy VAR_SPECIAL_x8004
    msgbox_extern 40, 272 // before the touch screen comes back, or the game freezes
    touchscreen_menu_show
    wait_button
    goto _mega_ring_leave
_league_juice_no:
    goto_if_set FLAG_GAME_CLEAR, _mega_ring_leave // a Champion can go in
    msgbox_extern 40, 264
    wait_button
    closemsg
    compare VAR_SPECIAL_x8004, 0
    goto_if_eq _league_juice_back
    apply_movement 255, _league_juice_step_back
    wait_movement
    goto _mega_ring_fly

// inside the League without having beaten him, for example after flying to the door
// custom: Jirachi in Mt. Moon Square (src/field/mega_ring.c puts it there), person 248
scr_seq_0003_081_jirachi:
    play_se SEQ_SE_DP_SELECT
    lockall
    msgbox_extern 40, 277
    wait_button
    faceplayer
    play_cry SPECIES_JIRACHI, 0
    msgbox_extern 40, 278
    wait_cry
    wait_button
    closemsg
    RunNewCommand 1, VAR_SPECIAL_x8006 // level of the next boss
    compare VAR_SPECIAL_x8006, 97
    goto_if_le _jirachi_battle
    setvar VAR_SPECIAL_x8006, 97
_jirachi_battle:
    scrcmd_686 SPECIES_JIRACHI, VAR_SPECIAL_x8006 // a wild battle with a fateful encounter
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _jirachi_lost
    hide_person 248
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 4
    goto_if_eq _jirachi_end
    setflag FLAG_DAILY_JIRACHI_GONE
    msgbox_extern 40, 279
    wait_button
    closemsg
_jirachi_end:
    releaseall
    end
_jirachi_lost:
    white_out
    releaseall
    end

scr_seq_0003_080_league_closed:
    scrcmd_609
    lockall
    msgbox_extern 40, 276
    wait_button
    closemsg
_league_juice_back:
    fade_out_bgm 0, 10
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    warp MAP_T10, 0, 912, 207, 0
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    releaseall
    end

    .balign 4, 0
_league_juice_walk:
    step 13, 3
    step_end
    .balign 4, 0
_league_juice_step_back:
    step 13, 1
    step_end
    .balign 4, 0

// custom: Juice calls about rare weather (src/route_weather.c)
// custom: the Azure Flute, from src/item.c
scr_seq_0003_077_azure_flute:
    scrcmd_609
    lockall
    setvar VAR_SPECIAL_x8006, MAP_D24R0101
    RunNewCommand 16, VAR_SPECIAL_x8006
    compare VAR_SPECIAL_x8006, 0
    goto_if_eq _flute_nothing
    goto_if_set FLAG_CAUGHT_ARCEUS, _flute_silent
    npc_msg 239
    touchscreen_menu_hide
    getmenuchoice VAR_SPECIAL_RESULT
    touchscreen_menu_show
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _flute_close
    setvar VAR_SPECIAL_x8006, SPECIES_ARCEUS
    RunNewCommand 15, VAR_SPECIAL_x8006 // only to see if there is room
    RunNewCommand 8, VAR_SPECIAL_x8007
    compare VAR_SPECIAL_x8006, 0
    goto_if_eq _flute_no_room
    stop_bgm 0
    buffer_players_name 0
    play_fanfare SEQ_ME_POKEGET
    npc_msg 240
    wait_fanfare
    closemsg
    play_se SEQ_SE_GS_TAMASYUTUGEN
    screen_shake 0, 2, 2, 12
    npc_msg 241
    closemsg
    fade_screen 6, 6, 0, RGB_WHITE
    wait_fade
    setvar VAR_SPECIAL_x8006, SPECIES_ARCEUS
    RunNewCommand 15, VAR_SPECIAL_x8006
    fade_screen 6, 6, 1, RGB_WHITE
    wait_fade
    stop_se SEQ_SE_GS_TAMASYUTUGEN
    play_cry SPECIES_ARCEUS, 0
    wait_cry
    RunNewCommand 1, VAR_SPECIAL_x8006 // level of the next boss
    compare VAR_SPECIAL_x8006, 97
    goto_if_le _flute_battle
    setvar VAR_SPECIAL_x8006, 97
_flute_battle:
    scrcmd_686 SPECIES_ARCEUS, VAR_SPECIAL_x8006 // a wild battle with a fateful encounter
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _flute_lost
    RunNewCommand 8, VAR_SPECIAL_x8007
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 4
    goto_if_ne _flute_gone
    setflag FLAG_CAUGHT_ARCEUS
    npc_msg 243
    goto _flute_wait
_flute_gone:
    npc_msg 242
    goto _flute_wait
_flute_silent:
    npc_msg 244
    goto _flute_wait
_flute_no_room:
    npc_msg 245
    goto _flute_wait
_flute_nothing:
    buffer_players_name 0
    npc_msg 238
_flute_wait:
    wait_button
_flute_close:
    closemsg
    releaseall
    end
_flute_lost:
    white_out
    releaseall
    end

scr_seq_0003_076_weather_call:
    set_phone_call 25, 0, 0
    call _136C
    end

_136C:
    play_se SEQ_SE_GS_PHONE0
    wait_se SEQ_SE_GS_PHONE0
    play_se SEQ_SE_GS_PHONE0
    wait_se SEQ_SE_GS_PHONE0
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    run_phone_call
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    return

scr_seq_0003_040:
    goto_if_set FLAG_GOT_ALL_FOUR_FRONTIER_PRINTS, _13F6
    compare VAR_BATTLE_FACTORY_PRINT_PROGRESS, 4
    goto_if_ne _13F6
    compare VAR_BATTLE_HALL_PRINT_PROGRESS, 4
    goto_if_ne _13F6
    compare VAR_BATTLE_CASTLE_PRINT_PROGRESS, 4
    goto_if_ne _13F6
    compare VAR_BATTLE_ARCADE_PRINT_PROGRESS, 4
    goto_if_ne _13F6
    compare VAR_BATTLE_TOWER_PRINT_PROGRESS, 4
    goto_if_ne _13F6
    setflag FLAG_GOT_ALL_FOUR_FRONTIER_PRINTS
    add_special_game_stat_2 31
    goto _13F6
    .byte 0x02, 0x00
_13F6:
    endstd
    end

scr_seq_0003_041:
    npc_msg 93
    wait_button_or_walk_away
    closemsg
    releaseall
    endstd
    end

scr_seq_0003_046:
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    scrcmd_166 VAR_SPECIAL_RESULT
    copyvar VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    scrcmd_662 VAR_SPECIAL_x8005, VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _1444
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    endstd
    end

_1444:
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    endstd
    end

scr_seq_0003_048:
    goto _145E
    .byte 0x02, 0x00
_145E:
    touchscreen_menu_hide
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 321, 255, 0
    menu_item_add 322, 255, 1
    menu_item_add 323, 255, 2
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, scr_seq_0003_049
    case 1, scr_seq_0003_050
    case 2, scr_seq_0003_051
    end

scr_seq_0003_049:
    mart_buy VAR_SPECIAL_x8004
    goto _14DD
    .byte 0x02, 0x00
scr_seq_0003_050:
    mart_sell
    goto _14DD
    .byte 0x02, 0x00
scr_seq_0003_051:
    touchscreen_menu_show
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 1
    wait_button_or_walk_away
    closemsg
    endstd
    end

_14DD:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 6
    holdmsg
    goto _145E
    .byte 0x02, 0x00
scr_seq_0003_052:
    goto _14FB
    .byte 0x02, 0x00
_14FB:
    touchscreen_menu_hide
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 321, 255, 0
    menu_item_add 322, 255, 1
    menu_item_add 323, 255, 2
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, scr_seq_0003_053
    case 1, scr_seq_0003_054
    case 2, scr_seq_0003_055
    end

scr_seq_0003_053:
    special_mart_buy VAR_SPECIAL_x8004
    goto _15A6
    .byte 0x02, 0x00
scr_seq_0003_054:
    mart_sell
    goto _15A6
    .byte 0x02, 0x00
scr_seq_0003_055:
    touchscreen_menu_show
    goto_if_set FLAG_SPECIAL_MART_PHARMACY, _15E8
    goto_if_set FLAG_SPECIAL_MART_BITTER, _160C
    goto_if_set FLAG_SPECIAL_MART_MAHOGANY_GOOD, _1630
    goto_if_set FLAG_SPECIAL_MART_MT_MOON, _1654
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 1
_159E:
    wait_button_or_walk_away
    closemsg
    endstd
    end

_15A6:
    goto_if_set FLAG_SPECIAL_MART_PHARMACY, _15FA
    goto_if_set FLAG_SPECIAL_MART_BITTER, _161E
    goto_if_set FLAG_SPECIAL_MART_MAHOGANY_GOOD, _1642
    goto_if_set FLAG_SPECIAL_MART_MT_MOON, _1666
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 6
_15DE:
    holdmsg
    goto _14FB
    .byte 0x02, 0x00
_15E8:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 2
    goto _159E

_15FA:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 7
    goto _15DE

_160C:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 3
    goto _159E

_161E:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 8
    goto _15DE

_1630:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 4
    goto _159E

_1642:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 9
    goto _15DE

_1654:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 5
    goto _159E

_1666:
    get_std_msg_naix 3, VAR_SPECIAL_RESULT
    msgbox_extern VAR_SPECIAL_RESULT, 10
    goto _15DE

scr_seq_0003_056:
    touchscreen_menu_hide
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 321, 255, 0
    menu_item_add 324, 255, 1
    menu_item_add 323, 255, 2
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, scr_seq_0003_057
    case 1, scr_seq_0003_058
    case 2, scr_seq_0003_059
    end

scr_seq_0003_057:
    scrcmd_771
    endstd
    end

scr_seq_0003_058:
    touchscreen_menu_show
    endstd
    end

scr_seq_0003_059:
    touchscreen_menu_show
    endstd
    end

scr_seq_0003_060:
    touchscreen_menu_hide
    menu_init_std_gmm 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 321, 255, 0
    menu_item_add 324, 255, 1
    menu_item_add 323, 255, 2
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, scr_seq_0003_061
    case 1, scr_seq_0003_062
    case 2, scr_seq_0003_063
    end

scr_seq_0003_061:
    scrcmd_772
    endstd
    end

scr_seq_0003_062:
    touchscreen_menu_show
    endstd
    end

scr_seq_0003_063:
    touchscreen_menu_show
    endstd
    end

scr_seq_0003_064:
    play_se SEQ_SE_DP_SELECT
    lockall
    get_follow_poke_party_index VAR_SPECIAL_x8005
    bufferpartymonnick 0, VAR_SPECIAL_x8005
    npc_msg 99
    closemsg
    scrcmd_806
    get_follow_poke_party_index VAR_SPECIAL_x8005
    bufferpartymonnick 0, VAR_SPECIAL_x8005
    npc_msg 100
    wait_button
    closemsg
    releaseall
    end

scr_seq_0003_073_autobattle_testing:
    play_se SEQ_SE_DP_SELECT
    lockall
    npc_msg 120
    closemsg
    trainer_battle 5, 0, 0, 0
    //setvar 0x800B, 1
    //WildBattleSp 785 | (1 << 11), 50, 0
    releaseall
    end

// custom: the Pocket Center key item starts this one from src/item.c
scr_seq_0003_074_pocket_center:
    scrcmd_609
    lockall
    setvar VAR_SPECIAL_x8005, MAP_D22R0102 // the Bug-Catching Contest keeps the rest of the team, a new one would get lost
    RunNewCommand 16, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_x8005, 1
    goto_if_eq _pocket_center_no_signal
    setvar VAR_SPECIAL_x8004, MAP_T10R0201 // no new team between the Elite Four, up to the Hall of Fame
_pocket_center_league:
    copyvar VAR_SPECIAL_x8005, VAR_SPECIAL_x8004
    RunNewCommand 16, VAR_SPECIAL_x8005
    compare VAR_SPECIAL_x8005, 1
    goto_if_eq _pocket_center_no_signal
    addvar VAR_SPECIAL_x8004, 1
    compare VAR_SPECIAL_x8004, MAP_T10R0701
    goto_if_le _pocket_center_league
    play_se SEQ_SE_DP_PC_ON
    touchscreen_menu_hide
_pocket_center_menu:
    npc_msg 121
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
#if !__has_include("testmode_on.h") // scripts/testmode.py makes this file
    goto_if_unset FLAG_GAME_CLEAR, _pocket_center_no_heal
#endif
    menu_item_add 123, 255, 0
_pocket_center_no_heal:
    menu_item_add 124, 255, 1
    menu_item_add 125, 255, 2
    menu_item_add 126, 255, 3
    menu_item_add 127, 255, 4
    menu_item_add 129, 255, 6
#if __has_include("testmode_on.h") // scripts/testmode.py makes this file
    menu_item_add 188, 255, 7
#endif
    menu_item_add 128, 255, 5
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _pocket_center_heal
    case 1, _pocket_center_withdraw
    case 2, _pocket_center_deposit
    case 3, _pocket_center_move
    case 4, _pocket_center_move_items
    case 6, _training_menu // for now, until it has its own phone contact
#if __has_include("testmode_on.h") // scripts/testmode.py makes this file
    case 7, _boss_test
#endif
    closemsg
    play_se SEQ_SE_DP_PC_LOGOFF
    touchscreen_menu_show
    releaseall
    end

_pocket_center_no_signal:
    msgbox_extern 40, 271
    wait_button
    closemsg
    releaseall
    end

_pocket_center_heal:
    heal_party
    play_fanfare SEQ_ME_ASA
    npc_msg 122
    wait_fanfare
    goto _pocket_center_menu

_pocket_center_withdraw:
    call _pocket_center_fade_out
    scrcmd_158 1
    goto _pocket_center_back

_pocket_center_deposit:
    call _pocket_center_fade_out
    scrcmd_158 0
    goto _pocket_center_back

_pocket_center_move:
    call _pocket_center_fade_out
    scrcmd_158 2
    goto _pocket_center_back

_pocket_center_move_items:
    call _pocket_center_fade_out
    scrcmd_158 3
    goto _pocket_center_back

_pocket_center_fade_out:
    play_se SEQ_SE_DP_PC_LOGIN
    closemsg
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    return

_pocket_center_back:
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    goto _pocket_center_menu

// custom: test mode only, battle any boss from anywhere. the menu numbers are the trainer numbers
#if __has_include("testmode_on.h") // scripts/testmode.py makes this file
_boss_test:
    npc_msg 189
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 190, 255, 0
    menu_item_add 191, 255, 1
    menu_item_add 192, 255, 2
    menu_item_add 217, 255, 4
    menu_item_add 228, 255, 5
    menu_item_add 137, 255, 3
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _boss_test_0
    case 1, _boss_test_1
    case 2, _boss_test_2
    case 4, _weather_test
    case 5, _meteor_test
    goto _pocket_center_menu
_meteor_test:
    setvar VAR_SPECIAL_x8007, 8
    RunNewCommand 14, VAR_SPECIAL_x8007
    npc_msg 227
    goto _pocket_center_menu
_weather_test:
    npc_msg 218
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8007
    menu_item_add 219, 255, 0
    menu_item_add 220, 255, 1
    menu_item_add 221, 255, 2
    menu_item_add 222, 255, 3
    menu_item_add 223, 255, 4
    menu_item_add 224, 255, 5
    menu_item_add 225, 255, 6
    menu_item_add 226, 255, 7
    menu_exec
    compare VAR_SPECIAL_x8007, 1000
    goto_if_ge _boss_test // B button
    RunNewCommand 14, VAR_SPECIAL_x8007
    npc_msg 227
    goto _pocket_center_menu
_boss_test_0:
    npc_msg 189
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8006
    menu_item_add 195, 255, 20
    menu_item_add 196, 255, 21
    menu_item_add 197, 255, 30
    menu_item_add 198, 255, 31
    menu_item_add 199, 255, 34
    menu_item_add 200, 255, 33
    menu_item_add 201, 255, 32
    menu_item_add 202, 255, 35
    menu_exec
    goto _boss_test_picked
_boss_test_1:
    npc_msg 189
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8006
    menu_item_add 203, 255, 253
    menu_item_add 204, 255, 254
    menu_item_add 205, 255, 255
    menu_item_add 206, 255, 256
    menu_item_add 207, 255, 257
    menu_item_add 208, 255, 258
    menu_item_add 209, 255, 259
    menu_item_add 210, 255, 261
    menu_exec
    goto _boss_test_picked
_boss_test_2:
    npc_msg 189
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8006
    menu_item_add 211, 255, 245
    menu_item_add 212, 255, 247
    menu_item_add 213, 255, 418
    menu_item_add 214, 255, 246
    menu_item_add 215, 255, 244
    menu_item_add 216, 255, 260
    menu_exec
    goto _boss_test_picked
_boss_test_picked:
    compare VAR_SPECIAL_x8006, 1000
    goto_if_ge _boss_test // B button
    copyvar VAR_SPECIAL_x8007, VAR_SPECIAL_x8006
    RunNewCommand 12, VAR_SPECIAL_x8007
    buffer_int 0, VAR_SPECIAL_x8007
    npc_msg 193
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _boss_test_battle
    RunNewCommand 13, VAR_SPECIAL_x8007
_boss_test_battle:
    heal_party
    closemsg
    touchscreen_menu_show
    trainer_battle VAR_SPECIAL_x8006, 0, 1, 0
    heal_party
    touchscreen_menu_hide
    npc_msg 194
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _boss_test_battle
    goto _boss_test
#endif

// custom: level cap switch, EV and Exp battles, EV reset, EV and IV check
scr_seq_0003_075_training:
    scrcmd_609
    lockall
    play_se SEQ_SE_DP_SELECT
    touchscreen_menu_hide
    RunNewCommand 6, VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, _juice_face_up
    case 2, _juice_face_down
    case 3, _juice_face_left
    case 4, _juice_face_right
    goto _training_menu // no room for him here, so just the call
_juice_face_up:
    apply_movement 255, _juice_step_up
    goto _juice_drop
_juice_face_down:
    apply_movement 255, _juice_step_down
    goto _juice_drop
_juice_face_left:
    apply_movement 255, _juice_step_left
    goto _juice_drop
_juice_face_right:
    apply_movement 255, _juice_step_right
    goto _juice_drop
_juice_drop:
    make_object_visible 250 // the name is backwards, this one hides
    RunNewCommand 17, VAR_SPECIAL_x8007 // 1 if his Larvitar has room too
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _juice_drop_music
    make_object_visible 249
_juice_drop_music:
    fade_out_bgm 0, 10
    stop_bgm 0
    play_se SEQ_SE_GS_RAKKA01
    apply_movement 250, _juice_step_drop
    scrcmd_374 250
    compare VAR_SPECIAL_x8007, 0
    goto_if_eq _juice_land
    apply_movement 249, _juice_step_drop
    scrcmd_374 249
_juice_land:
    wait_movement
    screen_shake 0, 1, 1, 8
    play_se SEQ_SE_DP_SUTYA2
    call _juice_music
_training_menu:
    npc_msg 130
    menu_init 1, 1, 0, 1, VAR_SPECIAL_RESULT
    menu_item_add 131, 255, 0
    menu_item_add 132, 255, 1
    menu_item_add 133, 255, 2
    menu_item_add 134, 255, 3
    menu_item_add 135, 255, 4
    menu_item_add 136, 255, 5
    goto_if_unset FLAG_BEAT_JUICE_LEAGUE, _training_no_shop
    menu_item_add 232, 255, 7
_training_no_shop:
    menu_item_add 137, 255, 6
    menu_exec
    switch VAR_SPECIAL_RESULT
    case 0, _training_ev
    case 1, _training_exp
    case 2, _training_reset
    case 3, _training_look
    case 4, _training_judge
    case 5, _training_cap
    case 7, _training_shop
    npc_msg 173
    wait_button
    closemsg
    RunNewCommand 7, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _training_end
    play_se SEQ_SE_DP_TELE
    apply_movement 250, _juice_step_fly
    RunNewCommand 17, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _juice_gone
    apply_movement 249, _juice_step_fly
_juice_gone:
    wait_movement
    RunNewCommand 8, VAR_SPECIAL_RESULT
    fade_out_bgm 0, 10
    stop_bgm 0
    reset_bgm
    goto _training_end

_training_shop:
    msgbox_extern 40, 274
    wait_button
    closemsg
    setvar VAR_SPECIAL_x8004, 99 // Juice's shop, src/field/mart.c
    mart_buy VAR_SPECIAL_x8004
    goto _training_menu

_training_end:
    touchscreen_menu_show
    releaseall
    end

// Global Terminal theme while he is here, also when coming back from a battle with him
_juice_music:
    RunNewCommand 7, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _juice_no_music
    stop_bgm 0
    play_bgm SEQ_GS_WIFITOWER
_juice_no_music:
    return

    .balign 4
_juice_step_up:
    step 0, 1
    step_end
    .balign 4
_juice_step_down:
    step 1, 1
    step_end
    .balign 4
_juice_step_left:
    step 2, 1
    step_end
    .balign 4
_juice_step_right:
    step 3, 1
    step_end
    .balign 4
_juice_step_drop:
    step 68, 1
    step_end
    .balign 4
_juice_step_fly:
    step 67, 1
    step_end
    .balign 4

_training_ev:
    npc_msg 138
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8004
    menu_item_add 139, 255, 0
    menu_item_add 140, 255, 1
    menu_item_add 141, 255, 2
    menu_item_add 142, 255, 3
    menu_item_add 143, 255, 4
    menu_item_add 144, 255, 5
    menu_item_add 137, 255, 6
    menu_exec
    compare VAR_SPECIAL_x8004, 6
    goto_if_ge _training_menu
    npc_msg 145
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8005
    menu_item_add 146, 255, 1
    menu_item_add 147, 255, 2
    menu_item_add 148, 255, 3
    menu_item_add 137, 255, 4
    menu_exec
    compare VAR_SPECIAL_x8005, 4
    goto_if_ge _training_ev
    RunNewCommand 2, VAR_SPECIAL_x8006
    goto _training_ready

_training_exp:
    npc_msg 149
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8006
    menu_item_add 150, 255, SPECIES_AUDINO
    menu_item_add 151, 255, SPECIES_CHANSEY
    menu_item_add 152, 255, SPECIES_BLISSEY
    menu_item_add 137, 255, 0
    menu_exec
    compare VAR_SPECIAL_x8006, 0
    goto_if_eq _training_menu
    compare VAR_SPECIAL_x8006, SPECIES_AUDINO
    goto_if_gt _training_menu // B button

_training_ready:
    RunNewCommand 1, VAR_SPECIAL_x8007
    buffer_int 0, VAR_SPECIAL_x8007
    npc_msg 153
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _training_menu
_training_battle:
    npc_msg 170
    wait_button
    closemsg
    touchscreen_menu_show
    RunNewCommand 5, VAR_SPECIAL_x8006
    trainer_battle 738, 0, 1, 0
    call _juice_music
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _training_lost
    touchscreen_menu_hide
    npc_msg 154
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq _training_battle
    goto _training_menu

_training_lost:
    heal_party
    touchscreen_menu_hide
    npc_msg 169
    wait_button
    goto _training_menu

_training_reset:
    closemsg
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    party_select_ui
    get_party_selection VAR_SPECIAL_x8004
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    compare VAR_SPECIAL_x8004, 255
    goto_if_eq _training_menu
    bufferpartymonnick 0, VAR_SPECIAL_x8004
    npc_msg 155
    menu_init 1, 1, 0, 1, VAR_SPECIAL_x8005
    menu_item_add 139, 255, 0
    menu_item_add 140, 255, 1
    menu_item_add 141, 255, 2
    menu_item_add 142, 255, 3
    menu_item_add 143, 255, 4
    menu_item_add 144, 255, 5
    menu_item_add 156, 255, 6
    menu_item_add 137, 255, 7
    menu_exec
    compare VAR_SPECIAL_x8005, 7
    goto_if_ge _training_menu
    RunNewCommand 4, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 999
    goto_if_eq _training_egg
    play_se SEQ_SE_DP_SELECT
    npc_msg 157
    wait_button
    goto _training_menu

_training_look:
    closemsg
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    party_select_ui
    get_party_selection VAR_SPECIAL_x8004
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    compare VAR_SPECIAL_x8004, 255
    goto_if_eq _training_menu
    setvar VAR_SPECIAL_RESULT, 0
    RunNewCommand 3, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 999
    goto_if_eq _training_egg
    bufferpartymonnick 0, VAR_SPECIAL_x8004
    npc_msg 171
    buffer_int 0, VAR_SPECIAL_x8005
    buffer_int 1, VAR_SPECIAL_x8006
    buffer_int 2, VAR_SPECIAL_x8007
    buffer_int 3, VAR_SPECIAL_x8008
    buffer_int 4, VAR_SPECIAL_x8009
    buffer_int 5, VAR_SPECIAL_x800A
    buffer_int 6, VAR_SPECIAL_RESULT
    npc_msg 158
    wait_button
    goto _training_menu

_training_judge:
    closemsg
    fade_screen 6, 1, 0, RGB_BLACK
    wait_fade
    party_select_ui
    get_party_selection VAR_SPECIAL_x8004
    restore_overworld
    fade_screen 6, 1, 1, RGB_BLACK
    wait_fade
    compare VAR_SPECIAL_x8004, 255
    goto_if_eq _training_menu
    setvar VAR_SPECIAL_RESULT, 1
    RunNewCommand 3, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 999
    goto_if_eq _training_egg
    bufferpartymonnick 0, VAR_SPECIAL_x8004
    npc_msg 172
    buffer_int 0, VAR_SPECIAL_x8005
    buffer_int 1, VAR_SPECIAL_x8006
    buffer_int 2, VAR_SPECIAL_x8007
    buffer_int 3, VAR_SPECIAL_x8008
    buffer_int 4, VAR_SPECIAL_x8009
    buffer_int 5, VAR_SPECIAL_x800A
    npc_msg 159
    compare VAR_SPECIAL_RESULT, 151
    goto_if_ge _training_iv4
    compare VAR_SPECIAL_RESULT, 121
    goto_if_ge _training_iv3
    compare VAR_SPECIAL_RESULT, 91
    goto_if_ge _training_iv2
    npc_msg 163
    goto _training_judged
_training_iv4:
    npc_msg 160
    goto _training_judged
_training_iv3:
    npc_msg 161
    goto _training_judged
_training_iv2:
    npc_msg 162
_training_judged:
    wait_button
    goto _training_menu

_training_egg:
    npc_msg 164
    wait_button
    goto _training_menu

_training_cap:
    RunNewCommand 1, VAR_SPECIAL_x8007
    buffer_int 0, VAR_SPECIAL_x8007
    checkflag 2602
    goto_if_eq _training_cap_is_off
    npc_msg 165
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _training_cap_kept
    setflag 2602
    npc_msg 167
    wait_button
    goto _training_menu
_training_cap_kept:
    npc_msg 168
    wait_button
    goto _training_menu
_training_cap_is_off:
    npc_msg 166
    getmenuchoice VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne _training_menu
    clearflag 2602
    npc_msg 168
    wait_button
    goto _training_menu

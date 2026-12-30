// Ruins of Alph Research Center, the same script the game has. custom: the researcher with the Unown Report also
// lists the letters you have not caught yet, and all 28 fuse into Alphown (_tracker, src/unown_tracker.c)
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

.equ obj_D24R0102_suit, 0

// text archive to grab from: 073.txt

.data


	scrdef scr_seq_D24R0102_000
	scrdef scr_seq_D24R0102_001
	scrdef scr_seq_D24R0102_002
	scrdef scr_seq_D24R0102_003
	scrdef scr_seq_D24R0102_004
	scrdef scr_seq_D24R0102_005
	scrdef_end

scr_seq_D24R0102_005:
	clearflag FLAG_UNK_10F
	end

scr_seq_D24R0102_000:
	play_se SEQ_SE_DP_SELECT
	lockall
	faceplayer
	scrcmd_545 VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 28
	goto_if_eq _0093
	compare VAR_UNK_40EC, 1
	goto_if_ge _008A
	goto_if_set FLAG_UNK_10F, _0081
	npc_msg 0
	setflag FLAG_UNK_10F
	get_player_facing VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 0
	goto_if_ne _0077
	apply_movement obj_D24R0102_suit, _009C
	goto _007F

_0077:
	apply_movement obj_D24R0102_suit, _00E4
_007F:
	wait_movement
_0081:
	npc_msg 1
	goto _0366

_008A:
	npc_msg 2
	goto _0366

_0093:
	npc_msg 3
	goto _0366

	.balign 4, 0
_009C:
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 75, 1
	step_end

	.balign 4, 0
_00E4:
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 1, 1
	step 2, 1
	step 0, 1
	step 3, 1
	step 75, 1
	step_end

// custom: the Azure Flute, after Red
_flute:
	msgbox_extern 40, 236
	giveitem_no_check ITEM_AZURE_FLUTE, 1
	setflag FLAG_GOT_FLUTE
	msgbox_extern 40, 237
	goto _0366

scr_seq_D24R0102_001:
	play_se SEQ_SE_DP_SELECT
	lockall
	faceplayer
	goto_if_set FLAG_GOT_FLUTE, _no_flute
	goto_if_defeated 260, _flute
_no_flute:
	compare VAR_UNOWN_REPORT_LEVEL, 8
	goto_if_eq _033C
	compare VAR_UNOWN_REPORT_LEVEL, 7
	goto_if_eq _02C4
	compare VAR_UNOWN_REPORT_LEVEL, 4
	goto_if_ge _0277
	scrcmd_545 VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 0
	goto_if_eq _02DB
	check_seen_all_letter_unown VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 1
	goto_if_eq _0223
	compare VAR_UNK_40EC, 4
	goto_if_eq _01F6
	compare VAR_UNK_40EC, 3
	goto_if_eq _01D6
	compare VAR_UNK_40EC, 2
	goto_if_eq _01C3
	compare VAR_UNK_40EC, 1
	goto_if_eq _01BA
_01B1:
	npc_msg 4
	goto _tracker

_01BA:
	npc_msg 5
	goto _tracker

_01C3:
	compare VAR_UNOWN_REPORT_LEVEL, 1
	goto_if_eq _035D
	goto _02FA

_01D6:
	compare VAR_UNOWN_REPORT_LEVEL, 2
	goto_if_eq _035D
	compare VAR_UNOWN_REPORT_LEVEL, 1
	goto_if_eq _0303
	goto _02FA

_01F6:
	compare VAR_UNOWN_REPORT_LEVEL, 3
	goto_if_eq _035D
	compare VAR_UNOWN_REPORT_LEVEL, 2
	goto_if_eq _030C
	compare VAR_UNOWN_REPORT_LEVEL, 1
	goto_if_eq _0303
	goto _02FA

_0223:
	compare VAR_UNK_40EC, 0
	goto_if_eq _01B1
	compare VAR_UNK_40EC, 1
	goto_if_eq _01BA
	compare VAR_UNOWN_REPORT_LEVEL, 4
	goto_if_eq _035D
	compare VAR_UNOWN_REPORT_LEVEL, 3
	goto_if_eq _0315
	compare VAR_UNOWN_REPORT_LEVEL, 2
	goto_if_eq _030C
	compare VAR_UNOWN_REPORT_LEVEL, 1
	goto_if_eq _0303
	goto _02FA

_0277:
	compare VAR_UNOWN_REPORT_LEVEL, 6
	goto_if_eq _035D
	compare VAR_UNK_40F1, 4
	goto_if_eq _02B1
	compare VAR_UNOWN_REPORT_LEVEL, 5
	goto_if_eq _035D
	compare VAR_UNK_40F1, 1
	goto_if_ge _0321
	goto _035D

_02B1:
	compare VAR_UNOWN_REPORT_LEVEL, 5
	goto_if_eq _032A
	goto _0321

_02C4:
	scrcmd_545 VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 28
	goto_if_eq _0333
	goto _035D

_02DB:
	compare VAR_UNK_40EC, 1
	goto_if_eq _02F1
	npc_msg 4
	goto _tracker

_02F1:
	npc_msg 9
	goto _tracker

_02FA:
	npc_msg 6
	goto _0345

_0303:
	npc_msg 7
	goto _0345

_030C:
	npc_msg 8
	goto _0345

_0315:
	npc_msg 10
	npc_msg 11
	goto _0345

_0321:
	npc_msg 12
	goto _0345

_032A:
	npc_msg 13
	goto _0345

_0333:
	npc_msg 14
	goto _0345

_033C:
	npc_msg 17
	goto _tracker

_0345:
	buffer_players_name 0
	npc_msg 16
	play_fanfare SEQ_ME_LVUP
	wait_fanfare
	addvar VAR_UNOWN_REPORT_LEVEL, 1
	goto _tracker

_035D:
	npc_msg 15
	goto _tracker

// custom: 0x8004 = 0 if no Unown was caught yet, otherwise which tip he gives. text is in data/text/040.txt
_tracker:
	RunNewCommand 9, VAR_SPECIAL_x8004
	compare VAR_SPECIAL_x8004, 0
	goto_if_eq _0366
	wait_button
	compare VAR_SPECIAL_x8004, 1
	goto_if_eq _trackerAll
	msgbox_extern 40, 175 // how many, and the missing letters
	compare VAR_SPECIAL_x8004, 2
	goto_if_eq _trackerPuzzles
	compare VAR_SPECIAL_x8004, 3
	goto_if_eq _trackerRadio
	msgbox_extern 40, 178 // only ! and ? are left
	goto _0366

_trackerPuzzles:
	msgbox_extern 40, 176
	goto _0366

_trackerRadio:
	msgbox_extern 40, 177
	goto _0366

// all 28 were caught: with one of each in the party or PC, every Unown fuses into Alphown (once, flag 2604)
_trackerAll:
	goto_if_set 2604, _fusionDone
	RunNewCommand 10, VAR_SPECIAL_x8005
	msgbox_extern 40, 179
	compare VAR_SPECIAL_x8005, 1
	goto_if_eq _fusionMissing
	compare VAR_SPECIAL_x8005, 2
	goto_if_eq _fusionPartyFull
	msgbox_extern 40, 182
	touchscreen_menu_hide
	getmenuchoice VAR_SPECIAL_RESULT
	touchscreen_menu_show
	compare VAR_SPECIAL_RESULT, 1
	goto_if_eq _fusionNo
	msgbox_extern 40, 184
	closemsg
	get_player_coords VAR_SPECIAL_x8006, VAR_SPECIAL_x8007
	get_player_facing VAR_SPECIAL_x8008
	play_cry SPECIES_UNOWN, 0
	fade_screen 6, 3, 0, RGB_WHITE
	wait_fade
	wait_cry
	RunNewCommand 11, VAR_SPECIAL_x8005
	give_mon SPECIES_ALPHOWN, 50, 0, 0, 0, VAR_SPECIAL_RESULT
	setflag 2604
	warp MAP_D24R0102, 0, VAR_SPECIAL_x8006, VAR_SPECIAL_x8007, VAR_SPECIAL_x8008 // so that the right Pokemon follows the player
	fade_screen 6, 3, 1, RGB_WHITE
	wait_fade
	lockall
	play_cry SPECIES_ALPHOWN, 0
	wait_cry
	buffer_players_name 0
	msgbox_extern 40, 185
	play_fanfare SEQ_ME_POKEGET
	wait_fanfare
	wait_button
	msgbox_extern 40, 186
	goto _0366

_fusionMissing:
	msgbox_extern 40, 180
	goto _0366

_fusionPartyFull:
	msgbox_extern 40, 181
	goto _0366

_fusionNo:
	msgbox_extern 40, 183
	goto _0366

_fusionDone:
	msgbox_extern 40, 187
	goto _0366

_0366:
	wait_button
	closemsg
	releaseall
	end

scr_seq_D24R0102_002:
	play_se SEQ_SE_DP_SELECT
	lockall
	faceplayer
	check_seen_all_letter_unown VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 1
	goto_if_eq _03AA
	scrcmd_545 VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 0
	goto_if_eq _03A1
	npc_msg 19
	goto _0366

_03A1:
	npc_msg 18
	goto _0366

_03AA:
	npc_msg 20
	goto _0366

scr_seq_D24R0102_003:
	play_se SEQ_SE_DP_SELECT
	lockall
	faceplayer
	compare VAR_UNOWN_REPORT_LEVEL, 7
	goto_if_ge _03EB
	check_seen_all_letter_unown VAR_SPECIAL_RESULT
	compare VAR_SPECIAL_RESULT, 1
	goto_if_eq _03E2
	npc_msg 21
	goto _0366

_03E2:
	npc_msg 22
	goto _0366

_03EB:
	npc_msg 23
	goto _0366

scr_seq_D24R0102_004:
	play_se SEQ_SE_DP_SELECT
	lockall
	faceplayer
	npc_msg 24
	goto _0366
	.balign 4, 0

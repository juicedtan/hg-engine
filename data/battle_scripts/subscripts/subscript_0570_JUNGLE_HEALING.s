#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
// and Lunar Blessing: a quarter of the HP and any status, for the user and its ally
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    UpdateVarFromVar OPCODE_SET, BSCRIPT_VAR_MSG_BATTLER_TEMP, BSCRIPT_VAR_BATTLER_ATTACKER

_one:
    MoveCode MOVE_CODE_HEAL_QUARTER, _status
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_BATTLE_STATUS, BATTLE_STATUS_NO_BLINK
    Call BATTLE_SUBSCRIPT_UPDATE_HP
    // {0} had its HP restored.
    PrintMessage 1396, TAG_NICKNAME, BATTLER_CATEGORY_MSG_BATTLER_TEMP
    Wait
    WaitButtonABTime 30

_status:
    CompareMonDataToValue OPCODE_FLAG_NOT, BATTLER_CATEGORY_MSG_BATTLER_TEMP, BMON_DATA_STATUS, STATUS_ALL, _next
    UpdateMonData OPCODE_SET, BATTLER_CATEGORY_MSG_BATTLER_TEMP, BMON_DATA_STATUS, STATUS_NONE
    // {0}’s status returned to normal!
    PrintMessage 491, TAG_NICKNAME, BATTLER_CATEGORY_MSG_BATTLER_TEMP
    Wait
    SetHealthbarStatus BATTLER_CATEGORY_MSG_BATTLER_TEMP, BATTLE_ANIMATION_NONE
    WaitButtonABTime 30

_next:
    MoveCode MOVE_CODE_NEXT_ALLY, _end
    GoTo _one

_end:
    End

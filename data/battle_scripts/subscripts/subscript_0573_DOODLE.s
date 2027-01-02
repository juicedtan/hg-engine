#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    MoveCode MOVE_CODE_DOODLE, _fail
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    // {0} acquired {1}!
    PrintMessage 1021, TAG_NICKNAME_ABILITY, BATTLER_CATEGORY_ATTACKER, BATTLER_CATEGORY_ATTACKER
    Wait
    WaitButtonABTime 30
    SetAbilityActivatedFlag BATTLER_CATEGORY_ATTACKER, FALSE
    End

_fail:
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End

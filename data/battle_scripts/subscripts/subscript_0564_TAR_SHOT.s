#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_PARAM, MOVE_SUBSCRIPT_PTR_SPEED_DOWN_1_STAGE
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE
    CheckSubstitute BATTLER_CATEGORY_DEFENDER, _end
    MoveCode MOVE_CODE_TAR_SHOT, _end
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30

_end:
    End

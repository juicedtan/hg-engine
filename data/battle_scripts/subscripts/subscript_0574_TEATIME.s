#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    MoveCode MOVE_CODE_TEATIME_CHECK, _fail
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION

_loop:
    MoveCode MOVE_CODE_TEATIME_NEXT, _end
    CompareVarToValue OPCODE_EQU, BSCRIPT_VAR_TEMP_DATA, 0, _nothing
    CallFromVar BSCRIPT_VAR_TEMP_DATA
    GoTo _remove

_nothing:
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30

_remove:
    MoveCode MOVE_CODE_TEATIME_REMOVE, _loop
    RemoveItem BATTLER_CATEGORY_MSG_BATTLER_TEMP
    GoTo _loop

_end:
    End

_fail:
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End

#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    MoveCode MOVE_CODE_TOPSY_TURVY, _end
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30

_end:
    End

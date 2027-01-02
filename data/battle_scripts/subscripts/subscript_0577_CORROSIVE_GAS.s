#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    CheckSubstitute BATTLER_CATEGORY_SIDE_EFFECT_MON, _end
    MoveCode MOVE_CODE_CORROSIVE_GAS, _end
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30

_end:
    End

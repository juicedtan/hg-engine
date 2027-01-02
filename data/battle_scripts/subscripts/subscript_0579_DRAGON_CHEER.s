#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    MoveCode MOVE_CODE_DRAGON_CHEER, _end

_end:
    // {0} is getting pumped!
    PrintMessage 276, TAG_NICKNAME, BATTLER_CATEGORY_DEFENDER
    Wait
    WaitButtonABTime 30
    End

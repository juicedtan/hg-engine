#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    // {0}’s shell trap didn’t work!
    PrintMessage 1857, TAG_NICKNAME, BATTLER_CATEGORY_ATTACKER
    Wait
    WaitButtonABTime 30
    End

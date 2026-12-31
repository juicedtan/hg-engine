#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_MSG_BATTLER_TEMP
    // {0} is held in a clinch!
    PrintMessage 1875, TAG_NICKNAME, BATTLER_CATEGORY_SIDE_EFFECT_MON
    Wait
    WaitButtonABTime 30
    End

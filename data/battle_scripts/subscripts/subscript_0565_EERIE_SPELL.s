#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_DEFENDER, BMON_DATA_HP, 0, _end
    CheckSubstitute BATTLER_CATEGORY_DEFENDER, _end
    CheckIgnorableAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_DEFENDER, ABILITY_SHIELD_DUST, _end
    MoveCode MOVE_CODE_EERIE_SPELL, _end
    // It reduced the PP of {0}’s {1} by {2}!
    PrintMessage 398, TAG_NICKNAME_MOVE_NUMBER, BATTLER_CATEGORY_DEFENDER, BATTLER_CATEGORY_MSG_TEMP, BATTLER_CATEGORY_MSG_TEMP
    Wait
    WaitButtonABTime 30

_end:
    End

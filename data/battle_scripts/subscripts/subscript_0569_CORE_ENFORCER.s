#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_DEFENDER, BMON_DATA_HP, 0, _end
    CheckSubstitute BATTLER_CATEGORY_DEFENDER, _end
    MoveCode MOVE_CODE_CORE_ENFORCER, _end
    UpdateMonData OPCODE_FLAG_ON, BATTLER_CATEGORY_DEFENDER, BMON_DATA_MOVE_EFFECT, MOVE_EFFECT_FLAG_ABILITY_SUPPRESSED
    // {0}’s ability was suppressed!
    PrintMessage 1012, TAG_NICKNAME, BATTLER_CATEGORY_DEFENDER
    Wait
    WaitButtonABTime 30

_end:
    End

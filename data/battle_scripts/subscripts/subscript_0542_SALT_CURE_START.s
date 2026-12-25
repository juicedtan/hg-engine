#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_SIDE_EFFECT_MON, BMON_DATA_HP, 0, _end
    CheckSubstitute BATTLER_CATEGORY_SIDE_EFFECT_MON, _end
    CheckIgnorableAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_SIDE_EFFECT_MON, ABILITY_SHIELD_DUST, _end
    GoToIfMoveConditionFlagSet MOVE_SALT_CURE, BATTLER_CATEGORY_SIDE_EFFECT_MON, _end
    SetMoveConditionFlag MOVE_SALT_CURE, BATTLER_CATEGORY_SIDE_EFFECT_MON
    // {0} is being salt cured!
    PrintMessage 1828, TAG_NICKNAME, BATTLER_CATEGORY_SIDE_EFFECT_MON
    Wait
    WaitButtonABTime 30

_end:
    End

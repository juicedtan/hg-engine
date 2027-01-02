#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    CompareMonDataToValue OPCODE_EQU, BATTLER_CATEGORY_DEFENDER, BMON_DATA_HP, 0, _end
    CheckSubstitute BATTLER_CATEGORY_DEFENDER, _end
    CheckIgnorableAbility CHECK_OPCODE_HAVE, BATTLER_CATEGORY_DEFENDER, ABILITY_SHIELD_DUST, _end
    // 50% Defense drop and 30% flinch, each on its own
    Random 99, 0
    CompareVarToValue OPCODE_GT, BSCRIPT_VAR_CALC_TEMP, 49, _flinch
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_PARAM, MOVE_SUBSCRIPT_PTR_DEFENSE_DOWN_1_STAGE
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE

_flinch:
    Random 99, 0
    CompareVarToValue OPCODE_GT, BSCRIPT_VAR_CALC_TEMP, 29, _end
    Call BATTLE_SUBSCRIPT_FLINCH_MON

_end:
    End

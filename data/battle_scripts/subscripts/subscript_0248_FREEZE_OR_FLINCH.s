#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    CheckEffectActivation _003
    Call BATTLE_SUBSCRIPT_FREEZE

_003:
    CheckEffectActivation _007
    // the chance is 30% for frostbite, so only 1 in 3 of these flinch to keep that at 10%
    Random 2, 0
    CompareVarToValue OPCODE_NEQ, BSCRIPT_VAR_CALC_TEMP, 0, _007
    Call BATTLE_SUBSCRIPT_FLINCH_MON

_007:
    End 

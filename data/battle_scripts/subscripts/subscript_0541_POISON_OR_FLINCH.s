#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    CheckEffectActivation _flinch
    Call BATTLE_SUBSCRIPT_POISON

_flinch:
    // 30% flinch, separate from the move's own effect chance
    Random 99, 0
    CompareVarToValue OPCODE_GT, BSCRIPT_VAR_CALC_TEMP, 29, _end
    Call BATTLE_SUBSCRIPT_FLINCH_MON

_end:
    End

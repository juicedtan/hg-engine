#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    MoveCode MOVE_CODE_ECHOED_VOICE, _go

_go:
    CalcCrit
    CalcDamage
    End

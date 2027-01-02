#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom
_000:
    MoveCode MOVE_CODE_ORDER_UP, _end
    Call BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE

_end:
    End

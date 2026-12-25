#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    // custom: fails in singles, see BattleController_BeforeMove.c
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_FLAGS_DIRECT, MOVE_SIDE_EFFECT_TO_DEFENDER|MOVE_SUBSCRIPT_PTR_CELEBRATE
    End

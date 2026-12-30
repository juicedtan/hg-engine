#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    // custom: the target moves again, see MOVE_PERFORMANCE_STEP_30_0_DANCER in ServerDoPostMoveEffects.c
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_FLAGS_DIRECT, MOVE_SIDE_EFFECT_TO_DEFENDER|MOVE_SUBSCRIPT_PTR_INSTRUCT
    End

#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

// custom: works on any target. The subscript lowers Attack, Sp. Atk and Speed, then poisons
_000:
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_FLAGS_DIRECT, MOVE_SIDE_EFFECT_TO_DEFENDER|MOVE_SUBSCRIPT_PTR_ATK_SP_ATK_SPEED_DOWN
    End

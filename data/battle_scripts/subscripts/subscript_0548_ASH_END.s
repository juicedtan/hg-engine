#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    UpdateVar OPCODE_FLAG_OFF, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_ASH_TEMP
    // The volcanic ash settled.
    PrintMessage 1838, TAG_NONE
    Wait
    WaitButtonABTime 30
    GoToSubscript BATTLE_SUBSCRIPT_SWITCH_IN_ABILITY_CHECK
    End

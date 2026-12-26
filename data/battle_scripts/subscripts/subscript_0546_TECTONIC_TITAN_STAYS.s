#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    // custom: {0} stood its ground!
    BufferMessage 1831, TAG_NICKNAME, BATTLER_CATEGORY_MSG_TEMP
    PrintAttackMessage
    Wait
    WaitButtonABTime 30
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30
    End

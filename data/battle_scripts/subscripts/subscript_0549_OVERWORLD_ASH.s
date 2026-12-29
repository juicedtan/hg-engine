#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    // custom: the route has this weather (src/route_weather.c)
    PlayBattleAnimation BATTLER_CATEGORY_PLAYER, BATTLE_ANIMATION_WEATHER_ASH
    Wait
    // Volcanic ash is falling.
    PrintMessage 1839, TAG_NONE
    Wait
    WaitButtonABTime 30
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_ASH_TEMP
    UpdateVar OPCODE_SET, BSCRIPT_VAR_WEATHER_TURNS, 255
    End

#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    PlayBattleAnimation BATTLER_CATEGORY_PLAYER, BATTLE_ANIMATION_WEATHER_SAND
    Wait 
    // The sandstorm is raging!
    PrintMessage 804, TAG_NONE
    Wait 
    WaitButtonABTime 30
    // custom: not permanent, so that moves and abilities can replace the weather of the route
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_SANDSTORM
    UpdateVar OPCODE_SET, BSCRIPT_VAR_WEATHER_TURNS, 255
    End 

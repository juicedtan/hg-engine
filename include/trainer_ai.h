#ifndef TRAINER_AI_H
#define TRAINER_AI_H

#include "battle.h"

// custom: the trainer AI lives in src/individual/TrainerAI.c, src/battle/ai.c loads it
#define AI_MODE_MOVE          0
#define AI_MODE_SWITCH        1
#define AI_MODE_REPLACE       2
#define AI_MODE_REPLACE_SMART 3

// src/individual gets this as a pointer, the linker script gives overlays the wrong address for variables
struct TrainerAIShared {
    u16 seenMoves[2][6][4]; // the moves each party member has shown in this battle
    u16 lastSwitch[CLIENT_MAX]; // the turn it last switched on, plus 1
    u8 switches[CLIENT_MAX];
    u16 moveTurn[CLIENT_MAX]; // the turn `move` is for, plus 1. It is picked together with the switch, that saves loading everything twice
    s8 move[CLIENT_MAX];
    u8 damageRoll; // while the AI is counting, CalcDamageOverall uses this damage roll and no random one
};
extern struct TrainerAIShared gTrainerAI; // only for src/battle

void LONG_CALL CalcDamageOverall(void *bw, struct BattleStruct *sp);
void LONG_CALL AITypeCalc(struct BattleStruct *sp, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, u32 *flag);
BOOL LONG_CALL BattlerCantSwitch(void *bw, struct BattleStruct *sp, int battlerId);

#endif // TRAINER_AI_H

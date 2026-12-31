#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/trainerclass.h"

#include "battle.h"
#include "overlay.h"
#include "pokemon.h"
#include "trainer_ai.h"

// function declarations

// custom: the original AI functions in overlay 10
#define TrainerAI_Init          ((void (*)(struct BattleSystem *, struct BattleStruct *, u8, u8))(0x0221BE20 | 1))
#define TrainerAI_MainSingles   ((u8 (*)(struct BattleSystem *, struct BattleStruct *))(0x0221BF44 | 1))
#define TrainerAI_MainDoubles   ((u8 (*)(struct BattleSystem *, struct BattleStruct *))(0x0221C038 | 1))
#define TrainerAI_ShouldSwitch  ((BOOL (*)(struct BattleSystem *, struct BattleStruct *, int))(0x022203A4 | 1))
#define Battler_GetRandomOpposingBattlerId ((u8 (*)(struct BattleSystem *, struct BattleStruct *, int))(0x02253DA0 | 1))
#define TrainerAI_ShouldUseItem ((BOOL (*)(struct BattleSystem *, int))(0x022206B0 | 1))

struct TrainerAIShared gTrainerAI = { 0 };

// trainers that also think about switching. Everybody else picks moves just as well
static const u8 sSwitchingClasses[] = {
    TRAINERCLASS_PKMN_TRAINER_ETHAN, TRAINERCLASS_PKMN_TRAINER_LYRA, TRAINERCLASS_RIVAL, TRAINERCLASS_JUICE,
    TRAINERCLASS_ACE_TRAINER_M, TRAINERCLASS_ACE_TRAINER_F, TRAINERCLASS_ACE_TRAINER_M_GS, TRAINERCLASS_ACE_TRAINER_F_GS, TRAINERCLASS_VETERAN, TRAINERCLASS_DOUBLE_TEAM,
    TRAINERCLASS_KIMONO_GIRL, TRAINERCLASS_ELDER, TRAINERCLASS_MYSTERY_MAN,
    TRAINERCLASS_LEADER_FALKNER, TRAINERCLASS_LEADER_BUGSY, TRAINERCLASS_LEADER_WHITNEY, TRAINERCLASS_LEADER_MORTY, TRAINERCLASS_LEADER_CHUCK,
    TRAINERCLASS_LEADER_JASMINE, TRAINERCLASS_LEADER_PRYCE, TRAINERCLASS_LEADER_CLAIR,
    TRAINERCLASS_LEADER_BROCK, TRAINERCLASS_LEADER_MISTY, TRAINERCLASS_LEADER_LT_SURGE, TRAINERCLASS_LEADER_ERIKA, TRAINERCLASS_LEADER_JANINE,
    TRAINERCLASS_LEADER_SABRINA, TRAINERCLASS_LEADER_BLAINE, TRAINERCLASS_LEADER_BLUE,
    TRAINERCLASS_ELITE_FOUR_WILL, TRAINERCLASS_ELITE_FOUR_KOGA, TRAINERCLASS_ELITE_FOUR_BRUNO, TRAINERCLASS_ELITE_FOUR_KAREN, TRAINERCLASS_CHAMPION, TRAINERCLASS_PKMN_TRAINER_LANCE,
    TRAINERCLASS_PKMN_TRAINER_RED, TRAINERCLASS_CHAMPION_CYNTHIA,
    TRAINERCLASS_EXECUTIVE_ARIANA, TRAINERCLASS_EXECUTIVE_ARCHER, TRAINERCLASS_EXECUTIVE_PROTON, TRAINERCLASS_EXECUTIVE_PETREL, TRAINERCLASS_ROCKET_BOSS,
};

static BOOL TrainerThinksAboutSwitching(struct BattleSystem *bsys, int battler)
{
    int trainerClass = bsys->trainers[battler].tr_type;

    if (BattleTypeGet(bsys) & (BATTLE_TYPE_FRONTIER | BATTLE_TYPE_LINK)) {
        return TRUE;
    }
    for (u32 i = 0; i < NELEMS(sSwitchingClasses); i++) {
        if (sSwitchingClasses[i] == trainerClass) {
            return TRUE;
        }
    }
    return FALSE;
}

// load the AI, ask it, and put everything back. -2 if there is no room for it right now
static int RunTrainerAI(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler, int mode)
{
    int restore = -1, ret = -2;

    if (IsOverlayLoaded(OVERLAY_WIFI)) {
        restore = OVERLAY_WIFI;
    } else if (IsOverlayLoaded(OVERLAY_POKEDEX)) {
        restore = OVERLAY_POKEDEX;
    }
    if (restore >= 0) {
        UnloadOverlayByID(restore);
    }
    if (HandleLoadOverlay(OVERLAY_TRAINERAI, 2)) {
        if (HandleLoadOverlay(OVERLAY_CALCBASEDAMAGE, 2)) {
            ret = ((int (*)(struct BattleSystem *, struct BattleStruct *, int, int, struct TrainerAIShared *))(0x021E5900 | 1))(bsys, ctx, battler, mode, &gTrainerAI);
            UnloadOverlayByID(OVERLAY_CALCBASEDAMAGE);
        }
        UnloadOverlayByID(OVERLAY_TRAINERAI);
    }
    gTrainerAI.damageRoll = 0;
    if (restore >= 0) {
        HandleLoadOverlay(restore, 2);
    }
    return ret;
}

/**
 *  @brief which move a trainer's Pokemon uses, replaces the original function in overlay 10
 */
u8 LONG_CALL TrainerAI_Main(struct BattleSystem *bsys, u8 battler)
{
    struct BattleStruct *ctx = bsys->sp;

    if (!(BattleTypeGet(bsys) & (BATTLE_TYPE_ROAMER | BATTLE_TYPE_SAFARI | BATTLE_TYPE_TUTORIAL))) {
        int slot = gTrainerAI.move[battler];
        if (gTrainerAI.moveTurn[battler] != ctx->total_turn + 1) {
            slot = RunTrainerAI(bsys, ctx, battler, AI_MODE_MOVE);
        }
        gTrainerAI.moveTurn[battler] = 0;
        if (slot >= 0) {
            return slot;
        }
    }

    // the original: roaming Pokemon, and trainers that can only Struggle
    if (!(ctx->aiWorkTable.ai_status_flag & 0x10)) {
        ctx->aiWorkTable.ai_attack_client = battler;
        ctx->aiWorkTable.ai_defence_client = Battler_GetRandomOpposingBattlerId(bsys, ctx, battler);
        TrainerAI_Init(bsys, ctx, battler, 0xF);
    }
    return BattleTypeGet(bsys) & BATTLE_TYPE_DOUBLES ? TrainerAI_MainDoubles(bsys, ctx) : TrainerAI_MainSingles(bsys, ctx);
}

/**
 *  @brief fight, use an item or switch, replaces the original function in overlay 10
 *
 *  @return SELECT_*_COMMAND
 */
int LONG_CALL TrainerAI_PickCommand(struct BattleSystem *bsys, int battler)
{
    struct BattleStruct *ctx = bsys->sp;

    if (!(BattleTypeGet(bsys) & BATTLE_TYPE_TRAINER) && IsClientEnemy(bsys, battler)) {
        return SELECT_FIGHT_COMMAND;
    }

    if (TrainerThinksAboutSwitching(bsys, battler)) {
        int slot = RunTrainerAI(bsys, ctx, battler, AI_MODE_SWITCH);
        if (slot >= 0) {
            ctx->ai_reshuffle_sel_mons_no[battler] = slot;
            return SELECT_POKEMON_COMMAND;
        }
    } else if (TrainerAI_ShouldSwitch(bsys, ctx, battler)) {
        if (ctx->ai_reshuffle_sel_mons_no[battler] == 6) {
            int slot = RunTrainerAI(bsys, ctx, battler, AI_MODE_REPLACE);
            if (slot < 0 || slot >= 6) {
                return SELECT_FIGHT_COMMAND;
            }
            ctx->ai_reshuffle_sel_mons_no[battler] = slot;
        }
        return SELECT_POKEMON_COMMAND;
    }

    return TrainerAI_ShouldUseItem(bsys, battler) ? SELECT_ITEM_COMMAND : SELECT_FIGHT_COMMAND;
}

/**
 *  @brief who comes in after a knockout, replaces the original function in overlay 12
 *
 *  @return party slot, 6 if there is nobody
 */
int LONG_CALL TrainerAI_PostKOSwitchIn(struct BattleSystem *bsys, int battler)
{
    struct BattleStruct *ctx = bsys->sp;
    int slot = RunTrainerAI(bsys, ctx, battler, TrainerThinksAboutSwitching(bsys, battler) ? AI_MODE_REPLACE_SMART : AI_MODE_REPLACE);

    return slot < 0 ? 6 : slot;
}

/**
 *  @brief set up type calc flags for AI to respect and make decisions based on
 *
 *  @param sp global battle structure
 *  @param move index of the move being used
 *  @param atkAbility ability of the attacker
 *  @param defAbility ability of the defender
 *  @param held_effect held item effect of the attacker
 *  @param type1 primary type of defender
 *  @param type2 secondary type of defender
 *  @param flag flags to modify so that the AI knows what decision to make
 */
void AITypeCalc(struct BattleStruct *sp, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, u32 *flag)
{
    int i;
    u8 typeLocal;

    if (move == MOVE_STRUGGLE) {
        return;
    }

    typeLocal = GetAdjustedMoveTypeBasics(sp, move, atkAbility, type); // not just normalize, now others

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_LEVITATE || defAbility == ABILITY_EELEVATE || defAbility == ABILITY_SOUL_LINKED)
        && (typeLocal == TYPE_GROUND)
        && ((sp->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && (held_effect != HOLD_EFFECT_SPEED_DOWN_GROUNDED)
        && !(sp->moveConditionsFlags[sp->defence_client].grounded)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    } else if ((typeLocal == TYPE_GROUND)
        && ((sp->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && !(sp->moveConditionsFlags[sp->defence_client].grounded)
        && (held_effect == HOLD_EFFECT_UNGROUND_DESTROYED_ON_HIT)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    } else {
        i = 0;
        while (TypeEffectivenessTable[i][0] != TYPE_ENDTABLE) {
            // custom Normalize: Normal moves skip every resistance and immunity
            if (TypeEffectivenessTable[i][0] == TYPE_NORMAL && typeLocal == TYPE_NORMAL && atkAbility == ABILITY_NORMALIZE) {
                i++;
                continue;
            }
            if (TypeEffectivenessTable[i][0] == TYPE_RING_TARGET) {
                if (held_effect == HOLD_EFFECT_LOSE_TYPE_IMMUNITIES) {
                    break;
                } else {
                    i++;
                    continue;
                }
            } else if (TypeEffectivenessTable[i][0] == TYPE_FORESIGHT) {
                if (atkAbility == ABILITY_SCRAPPY || atkAbility == ABILITY_MINDS_EYE) {
                    break;
                } else {
                    i++;
                    continue;
                }
            }
            // TODO: Handle Primal Weathers so that the AI knows about them
            if (TypeEffectivenessTable[i][0] == typeLocal) {
                if (TypeEffectivenessTable[i][1] == type1) {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, atkAbility, type1, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } else if (TypeEffectivenessTable[i][1] == type2) {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, atkAbility, type2, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                }
                /*else if ((TypeEffectivenessTable[i][1] == type3))
                {
                    if (AI_ShouldUseNormalTypeEffCalc(sp, held_effect, i) == TRUE)
                    {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, atkAbility, type3, TypeEffectivenessTable[i][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } */
            }
            i++;
        }
    }

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_WONDER_GUARD)
        && (ShouldDelayTurnEffectivenessChecking(sp, move))
        && (((flag[0] & MOVE_STATUS_SUPER_EFFECTIVE) == 0) || ((flag[0] & (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)) == (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)))) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    }

    return;
}

/**
 *  @brief see if bind should restrain switching for AI
 *
 *  @param bw battle work structure
 *  @param sp global battle structure
 *  @param battler battler whose bind counter to check
 *  @return TRUE if the switch should not be able to happen, FALSE otherwise
 */
BOOL SeeIfBindShouldRestrainSwitch(struct BattleSystem *bw UNUSED, struct BattleStruct *sp, u32 battler)
{
    // debug_printf("Battler %d can%s switch out.\n", battler, (sp->binding_turns[battler] != 0) ? "'t" : "");
    return sp->binding_turns[battler] != 0 || sp->moveConditionsFlags[battler].octolockFlags.isActive || sp->clinchEnd[battler] > sp->total_turn;
}

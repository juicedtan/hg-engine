#include "config.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_constants.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "battle.h"
#include "move_data.h"
#include "overlay.h"
#include "pokemon.h"
#include "trainer_ai.h"

// custom: how trainers pick their moves and switch.
// Every number about damage comes from the game's own damage code (CalcDamageOverall), so abilities, items, weather and custom moves always count.
// About the player's Pokemon it only knows the moves that were already used, and guesses a STAB move for the ones it has not seen.

#define AI_ROLL     92 // the damage roll it counts with
#define MAX_TURNS   12
#define NO_KO_TURNS 99

static struct TrainerAIShared *sShared;

typedef struct AIView {
    struct BattleSystem *bsys;
    struct BattleStruct *ctx;
    int me;
    int foe;
    int dmg[4]; // damage of my four moves at an average roll
    int acc[4];
    int prio[4];
    u32 blocked; // moves that can not be picked
    int best; // the most damage I can repeat every turn, accuracy included
    int threat; // the most damage the foe does to me, average roll
    int prioThreat; // same, but only its priority moves
    BOOL threatPhysical;
    BOOL faster;
    BOOL dying; // the foe can knock me out this turn
    int foeSleep; // turns in which the foe can not act
    int resid; // damage I take at the end of each turn
    int foeResid;
    int foesLeft; // healthy foes that are not on the field
    int alliesLeft;
    int mySide;
    int foeSide;
} AIView;

// attack, defense, speed, sp. atk, sp. def, evasion or accuracy, HP it costs in %
static const struct {
    u16 effect;
    s8 stat[6];
    u8 cost;
} sBoosts[] = {
    { MOVE_EFFECT_ATK_UP, { 1, 0, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_HOWL, { 1, 0, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_DEF_UP, { 0, 1, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_DEF_UP_DOUBLE_ROLLOUT_POWER, { 0, 1, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SPEED_UP, { 0, 0, 1, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_ATK_UP, { 0, 0, 0, 1, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_DEF_UP, { 0, 0, 0, 0, 1, 0 }, 0 },
    { MOVE_EFFECT_SP_DEF_UP_DOUBLE_ELECTRIC_POWER, { 0, 0, 0, 0, 1, 0 }, 0 },
    { MOVE_EFFECT_EVA_UP, { 0, 0, 0, 0, 0, 1 }, 0 },
    { MOVE_EFFECT_EVA_UP_2_MINIMIZE, { 0, 0, 0, 0, 0, 2 }, 0 },
    { MOVE_EFFECT_ATK_UP_2, { 2, 0, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_DEF_UP_2, { 0, 2, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_STUFF_CHEEKS, { 0, 2, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SPEED_UP_2, { 0, 0, 2, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_AUTOTOMIZE, { 0, 0, 2, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_ATK_UP_2, { 0, 0, 0, 2, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_DEF_UP_2, { 0, 0, 0, 0, 2, 0 }, 0 },
    { MOVE_EFFECT_EVA_UP_2, { 0, 0, 0, 0, 0, 2 }, 0 },
    { MOVE_EFFECT_ATK_UP_3, { 3, 0, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_DEF_UP_3, { 0, 3, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SPEED_UP_3, { 0, 0, 3, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_ATK_UP_3, { 0, 0, 0, 3, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_DEF_UP_3, { 0, 0, 0, 0, 3, 0 }, 0 },
    { MOVE_EFFECT_DEF_SP_DEF_UP, { 0, 1, 0, 0, 1, 0 }, 0 },
    { MOVE_EFFECT_STOCKPILE, { 0, 1, 0, 0, 1, 0 }, 0 },
    { MOVE_EFFECT_ATK_DEF_UP, { 1, 1, 0, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_SP_ATK_SP_DEF_UP, { 0, 0, 0, 1, 1, 0 }, 0 },
    { MOVE_EFFECT_TAKE_HEART, { 0, 0, 0, 1, 1, 0 }, 0 },
    { MOVE_EFFECT_ATK_SPEED_UP, { 1, 0, 1, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_TIDY_UP, { 1, 0, 1, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_ATK_ACC_UP, { 1, 0, 0, 0, 0, 1 }, 0 },
    { MOVE_EFFECT_SP_ATK_SP_DEF_SPEED_UP, { 0, 0, 1, 1, 1, 0 }, 0 },
    { MOVE_EFFECT_ATK_DEF_ACC_UP, { 1, 1, 0, 0, 0, 1 }, 0 },
    { MOVE_EFFECT_SPEED_UP_2_ATK_UP, { 1, 0, 2, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_ATK_SP_ATK_SPEED_UP_2_DEF_SP_DEF_DOWN, { 2, -1, 2, 2, -1, 0 }, 0 },
    { MOVE_EFFECT_ATK_SP_ATK_UP, { 1, 0, 0, 1, 0, 0 }, 0 },
    { MOVE_EFFECT_ATK_DEF_SPEED_UP, { 1, 1, 1, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_CURSE, { 1, 1, -1, 0, 0, 0 }, 0 },
    { MOVE_EFFECT_MAX_ATK_LOSE_HALF_MAX_HP, { 12, 0, 0, 0, 0, 0 }, 50 },
    { MOVE_EFFECT_ATK_SP_ATK_SPEED_UP_2_LOSE_HALF_MAX_HP, { 2, 0, 2, 2, 0, 0 }, 50 },
    { MOVE_EFFECT_RAISE_ALL_STATS_LOSE_THIRD_MAX_HP, { 1, 1, 1, 1, 1, 0 }, 33 },
    { MOVE_EFFECT_RAISE_ALL_STATS_TRAP_USER, { 1, 1, 1, 1, 1, 0 }, 0 },
    { MOVE_EFFECT_CHARGE_TURN_ATK_SP_ATK_SPEED_UP_2, { 0, 0, 2, 2, 2, 0 }, 0 },
};

// effects that Sheer Force turns into more power
static const u16 sSheerForceEffects[] = {
    MOVE_EFFECT_FLINCH_HIT, MOVE_EFFECT_ALWAYS_FLINCH_FIRST_TURN_ONLY, MOVE_EFFECT_BLIZZARD, MOVE_EFFECT_PARALYZE_HIT, MOVE_EFFECT_LOWER_ATTACK_HIT,
    MOVE_EFFECT_LOWER_SPEED_HIT, MOVE_EFFECT_CONFUSE_HIT, MOVE_EFFECT_LOWER_DEFENSE_HIT, MOVE_EFFECT_LOWER_DEFENSE_2_HIT, MOVE_EFFECT_LOWER_SP_DEF_HIT,
    MOVE_EFFECT_BURN_HIT, MOVE_EFFECT_FLINCH_BURN_HIT, MOVE_EFFECT_FLINCH_POISON_HIT, MOVE_EFFECT_POISON_HIT, MOVE_EFFECT_FREEZE_HIT, MOVE_EFFECT_FLINCH_FREEZE_HIT,
    MOVE_EFFECT_LOWER_ACCURACY_HIT, MOVE_EFFECT_BADLY_POISON_HIT, MOVE_EFFECT_SECRET_POWER, MOVE_EFFECT_SLEEP_HIT, MOVE_EFFECT_POISON_HIT_DOUBLE_POWER_ON_POISONED,
    MOVE_EFFECT_SLEEP_POISON_PARALYZE_HIT, MOVE_EFFECT_LOWER_SP_ATK_HIT, MOVE_EFFECT_THROAT_CHOP, MOVE_EFFECT_THUNDER, MOVE_EFFECT_HURRICANE, MOVE_EFFECT_FLINCH_PARALYZE_HIT,
    MOVE_EFFECT_FLINCH_DOUBLE_DAMAGE_FLY_OR_BOUNCE, MOVE_EFFECT_LOWER_SP_DEF_2_HIT, MOVE_EFFECT_THAW_AND_BURN_HIT, MOVE_EFFECT_CHATTER, MOVE_EFFECT_FLINCH_MINIMIZE_DOUBLE_HIT,
    MOVE_EFFECT_RANDOM_PRIMARY_STATUS_HIT, MOVE_EFFECT_PREVENT_HEALING_HIT, MOVE_EFFECT_SANDSEAR_STORM, MOVE_EFFECT_BLEAKWIND_STORM, MOVE_EFFECT_WILDBOLT_STORM,
    MOVE_EFFECT_SYRUP_BOMB, MOVE_EFFECT_SALT_CURE, MOVE_EFFECT_POISON_MULTI_HIT, MOVE_EFFECT_CONFUSE_HIT_CRASH_ON_MISS, MOVE_EFFECT_HIT_TWICE_AND_FLINCH,
    MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT_BURN_HIT, MOVE_EFFECT_HIGH_CRITICAL_FLINCH_HIT, MOVE_EFFECT_HIGH_CRITICAL_BURN_HIT, MOVE_EFFECT_HIGH_CRITICAL_POISON_HIT,
    MOVE_EFFECT_RECOIL_BURN_HIT, MOVE_EFFECT_RECOIL_PARALYZE_HIT, MOVE_EFFECT_RAISE_ALL_STATS_HIT, MOVE_EFFECT_RAISE_SP_ATK_HIT, MOVE_EFFECT_RAISE_SPEED_HIT,
    MOVE_EFFECT_RAISE_ATTACK_HIT, MOVE_EFFECT_RAISE_DEF_HIT, MOVE_EFFECT_REMOVE_HAZARDS_AND_BINDING, MOVE_EFFECT_RAISE_DEF_2_HIT, MOVE_EFFECT_RAISE_EVA_HIT,
    MOVE_EFFECT_HIGH_CRITICAL_RAISE_SPEED_HIT, MOVE_EFFECT_ATTACK_ORDER
};

static const u8 sAccStage[13] = { 33, 37, 43, 50, 60, 75, 100, 133, 166, 200, 233, 250, 255 };

static int ChooseMove(struct BattleSystem *bsys, struct BattleStruct *ctx, int me);
static int ChooseSwitch(struct BattleSystem *bsys, struct BattleStruct *ctx, int me);
static int ChooseReplacement(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, BOOL smart);

int __attribute__((section(".init"))) TrainerAIInternal(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler, int mode, struct TrainerAIShared *shared)
{
    sShared = shared;
    switch (mode) {
    case AI_MODE_MOVE:
        return ChooseMove(bsys, ctx, battler);
    case AI_MODE_SWITCH: {
        int slot = ChooseSwitch(bsys, ctx, battler);
        if (slot < 0) {
            shared->move[battler] = ChooseMove(bsys, ctx, battler);
            shared->moveTurn[battler] = ctx->total_turn + 1;
        }
        return slot;
    }
    default:
        return ChooseReplacement(bsys, ctx, battler, mode == AI_MODE_REPLACE_SMART);
    }
}

static int Min(int a, int b)
{
    return a < b ? a : b;
}

static int Max(int a, int b)
{
    return a > b ? a : b;
}

static BOOL IsSheerForceEffect(int effect)
{
    for (u32 i = 0; i < NELEMS(sSheerForceEffects); i++) {
        if (sSheerForceEffects[i] == effect) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL IsChoiceItem(int hold)
{
    return hold == HOLD_EFFECT_CHOICE_ATK || hold == HOLD_EFFECT_CHOICE_SPATK || hold == HOLD_EFFECT_CHOICE_SPEED;
}

static int HpPercent(struct BattleStruct *ctx, int battler)
{
    int maxhp = ctx->battlemon[battler].maxhp;
    return maxhp ? Max(1, ctx->battlemon[battler].hp * 100 / maxhp) : 0;
}

static BOOL HasTerrain(struct BattleStruct *ctx, int type)
{
    return ctx->terrainOverlay.numberOfTurnsLeft > 0 && ctx->terrainOverlay.type == type;
}

static int GetPriority(struct BattleStruct *ctx, int battler, int move)
{
    int prio = ctx->moveTbl[move].priority;
    int ability = GetBattlerAbility(ctx, battler);

    if (move == MOVE_GRASSY_GLIDE && ctx->terrainOverlay.type == GRASSY_TERRAIN) {
        prio++;
    }
    if (ability == ABILITY_PRANKSTER && GetMoveSplit(ctx, move) == SPLIT_STATUS) {
        prio++;
    }
    if (ability == ABILITY_GALE_WINGS && ctx->moveTbl[move].type == TYPE_FLYING) {
        prio++;
    }
    if (ability == ABILITY_MISTY_SURGE && move == MOVE_MISTY_EXPLOSION) {
        prio += 2;
    }
    if (ability == ABILITY_TRIAGE && IsTriageBoostedMove(move)) {
        prio += 3;
    }
    return prio;
}

// would the move do nothing at all because of a type, an ability or the field
static BOOL IsImmune(struct BattleSystem *bsys, struct BattleStruct *ctx, int atk, int def, int move)
{
    u32 flag = 0;
    int atkAbility = GetBattlerAbility(ctx, atk);
    int type = GetAdjustedMoveType(ctx, atk, move);
    BOOL status = GetMoveSplit(ctx, move) == SPLIT_STATUS;
    u32 weather = GetWeather(bsys, ctx, atk);

    ctx->attack_client = atk;
    ctx->defence_client = def;
    ctx->current_move_index = move;

    if (!status) {
        if (GetTypeEffectiveness(bsys, ctx, atk, def, type, &flag) == TYPE_MUL_NO_EFFECT) {
            return TRUE;
        }
        flag = 0;
        AITypeCalc(ctx, move, type, atkAbility, GetBattlerAbility(ctx, def), HeldItemHoldEffectGet(ctx, def), ctx->battlemon[def].type1, ctx->battlemon[def].type2, &flag);
        if ((flag & MOVE_STATUS_NO_EFFECT) && move != MOVE_EXPLOSION && move != MOVE_SELF_DESTRUCT) {
            return TRUE;
        }
        if ((weather & FIELD_CONDITION_HEAVY_RAIN) && type == TYPE_FIRE) {
            return TRUE;
        }
        if ((weather & FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT) && type == TYPE_WATER) {
            return TRUE;
        }
    }
    if (MoveCheckDamageNegatingAbilities(ctx, atk, def)) {
        return TRUE;
    }
    if (MoldBreakerAbilityCheck(ctx, atk, def, ABILITY_BULLETPROOF) && IsBallOrBombMove(move)) {
        return TRUE;
    }
    if (IsPowderMove(move)
        && (HasType(ctx, def, TYPE_GRASS) || GetBattlerAbility(ctx, def) == ABILITY_OVERCOAT || HeldItemHoldEffectGet(ctx, def) == HOLD_EFFECT_SPORE_POWDER_IMMUNITY)) {
        return TRUE;
    }
    if (GetPriority(ctx, atk, move) > 0 && (ctx->moveTbl[move].target & (RANGE_USER | RANGE_USER_SIDE | RANGE_FIELD | RANGE_OPPONENT_SIDE)) == 0) {
        if (HasTerrain(ctx, PSYCHIC_TERRAIN) && IsClientGrounded(ctx, def)) {
            return TRUE;
        }
        for (int i = 0; i < 2; i++) {
            int b = i ? BATTLER_ALLY(def) : def;
            if (ctx->battlemon[b].hp == 0 || b >= (int)BattleWorkClientSetMaxGet(bsys)) {
                continue;
            }
            if (MoldBreakerAbilityCheck(ctx, atk, b, ABILITY_DAZZLING) || MoldBreakerAbilityCheck(ctx, atk, b, ABILITY_QUEENLY_MAJESTY) || MoldBreakerAbilityCheck(ctx, atk, b, ABILITY_ARMOR_TAIL)) {
                return TRUE;
            }
        }
        if (status && atkAbility == ABILITY_PRANKSTER && HasType(ctx, def, TYPE_DARK)) {
            return TRUE;
        }
    }
    return FALSE;
}

// damage of a move at the AI's roll. Everything it touches in the battle struct is put back
static int CalcDamage(struct BattleSystem *bsys, struct BattleStruct *ctx, int atk, int def, int move)
{
    struct {
        int attack_client, defence_client, damage, critical, damage_power, hp_calc_work, addeffect_type, addeffect_param, state_client, battlerIdTemp, move_type;
        u32 current_move_index, server_status_flag, waza_status_flag;
        u8 multiHitCount, multiHitCountTemp, beat_up_count, parental, parentalActive, sheer;
    } old;
    int effect = ctx->moveTbl[move].effect;
    int foeHp = ctx->battlemon[def].hp;
    int level = ctx->battlemon[atk].level;
    int ability = GetBattlerAbility(ctx, atk);
    int damage = 0;

    if (move == MOVE_NONE || GetMoveSplit(ctx, move) == SPLIT_STATUS) {
        return 0;
    }

    old.attack_client = ctx->attack_client;
    old.defence_client = ctx->defence_client;
    old.damage = ctx->damage;
    old.critical = ctx->critical;
    old.damage_power = ctx->damage_power;
    old.hp_calc_work = ctx->hp_calc_work;
    old.addeffect_type = ctx->addeffect_type;
    old.addeffect_param = ctx->addeffect_param;
    old.state_client = ctx->state_client;
    old.battlerIdTemp = ctx->battlerIdTemp;
    old.move_type = ctx->move_type;
    old.current_move_index = ctx->current_move_index;
    old.server_status_flag = ctx->server_status_flag;
    old.waza_status_flag = ctx->waza_status_flag;
    old.multiHitCount = ctx->multiHitCount;
    old.multiHitCountTemp = ctx->multiHitCountTemp;
    old.beat_up_count = ctx->beat_up_count;
    old.parental = ctx->oneTurnFlag[atk].parental_bond_flag;
    old.parentalActive = ctx->oneTurnFlag[atk].parental_bond_is_active;
    old.sheer = ctx->battlemon[atk].sheer_force_flag;

    ctx->server_status_flag &= ~(SERVER_STATUS_FLAG_TYPE_FLAT | SERVER_STATUS_FLAG_TYPE_NONE | SERVER_STATUS_FLAG_x20);
    ctx->waza_status_flag = 0;

    if (!IsImmune(bsys, ctx, atk, def, move)) {
        switch (effect) {
        case MOVE_EFFECT_LEVEL_DAMAGE_FLAT:
        case MOVE_EFFECT_RANDOM_DAMAGE_1_TO_150_LEVEL:
            damage = level;
            break;
        case MOVE_EFFECT_40_DAMAGE_FLAT:
            damage = 40;
            break;
        case MOVE_EFFECT_10_DAMAGE_FLAT:
            damage = 20;
            break;
        case MOVE_EFFECT_HALVE_HP:
            damage = Max(1, foeHp / 2);
            break;
        case MOVE_EFFECT_ONE_HIT_KO:
            damage = level >= ctx->battlemon[def].level && !MoldBreakerAbilityCheck(ctx, atk, def, ABILITY_STURDY) ? foeHp : 0;
            break;
        case MOVE_EFFECT_FINAL_GAMBIT:
            damage = ctx->battlemon[atk].hp;
            break;
        case MOVE_EFFECT_SET_HP_EQUAL_TO_USER:
            damage = Max(0, foeHp - ctx->battlemon[atk].hp);
            break;
        case MOVE_EFFECT_COUNTER:
        case MOVE_EFFECT_MIRROR_COAT:
        case MOVE_EFFECT_METAL_BURST:
        case MOVE_EFFECT_BIDE:
            damage = 0; // looked at separately
            break;
        default:
            ctx->critical = 1;
            if (effect == MOVE_EFFECT_ALWAYS_CRITICAL || effect == MOVE_EFFECT_HIT_THREE_TIMES_ALWAYS_CRITICAL) {
                ctx->critical = 2;
            }
            ctx->damage_power = effect == MOVE_EFFECT_RANDOM_POWER_10_CASES ? 70 : effect == MOVE_EFFECT_RANDOM_POWER_MAYBE_HEAL ? 50 : 40;
            ctx->multiHitCount = 3;
            ctx->beat_up_count = 0;
            ctx->oneTurnFlag[atk].parental_bond_flag = 0;
            ctx->battlemon[atk].sheer_force_flag = ability == ABILITY_SHEER_FORCE && IsSheerForceEffect(effect);
            sShared->damageRoll = AI_ROLL;
            CalcDamageOverall(bsys, ctx);
            sShared->damageRoll = 0;
            damage = ctx->damage;

            switch (effect) {
            case MOVE_EFFECT_MULTI_HIT:
                damage = damage * (ability == ABILITY_SKILL_LINK ? 5 : 3);
                break;
            case MOVE_EFFECT_HIT_TWICE:
            case MOVE_EFFECT_HIT_TWICE_AND_FLINCH:
            case MOVE_EFFECT_POISON_MULTI_HIT:
                damage *= 2;
                break;
            case MOVE_EFFECT_HIT_THREE_TIMES:
            case MOVE_EFFECT_HIT_THREE_TIMES_ALWAYS_CRITICAL:
                damage *= 3;
                break;
            case MOVE_EFFECT_HIT_THREE_TIMES_INCREMENT_BASE_POWER_10:
            case MOVE_EFFECT_HIT_THREE_TIMES_INCREMENT_BASE_POWER_20:
                damage *= 5;
                break;
            case MOVE_EFFECT_UP_TO_10_HITS:
                damage *= ability == ABILITY_SKILL_LINK ? 10 : 6;
                break;
            case MOVE_EFFECT_BEAT_UP:
                damage *= 3;
                break;
            case MOVE_EFFECT_LEAVE_WITH_1_HP:
                damage = Min(damage, foeHp - 1);
                break;
            default:
                if (ability == ABILITY_PARENTAL_BOND && !IsBannedParentalBondMove(move)) {
                    damage += damage / 2;
                }
                break;
            }
            break;
        }
    }

    ctx->attack_client = old.attack_client;
    ctx->defence_client = old.defence_client;
    ctx->damage = old.damage;
    ctx->critical = old.critical;
    ctx->damage_power = old.damage_power;
    ctx->hp_calc_work = old.hp_calc_work;
    ctx->addeffect_type = old.addeffect_type;
    ctx->addeffect_param = old.addeffect_param;
    ctx->state_client = old.state_client;
    ctx->battlerIdTemp = old.battlerIdTemp;
    ctx->move_type = old.move_type;
    ctx->current_move_index = old.current_move_index;
    ctx->server_status_flag = old.server_status_flag;
    ctx->waza_status_flag = old.waza_status_flag;
    ctx->multiHitCount = old.multiHitCount;
    ctx->multiHitCountTemp = old.multiHitCountTemp;
    ctx->beat_up_count = old.beat_up_count;
    ctx->oneTurnFlag[atk].parental_bond_flag = old.parental;
    ctx->oneTurnFlag[atk].parental_bond_is_active = old.parentalActive;
    ctx->battlemon[atk].sheer_force_flag = old.sheer;
    return damage;
}

// the same for a move that is aimed at someone but does no damage
static BOOL StatusMoveFails(struct BattleSystem *bsys, struct BattleStruct *ctx, int atk, int def, int move)
{
    int attack = ctx->attack_client, defence = ctx->defence_client, hp = ctx->hp_calc_work, type = ctx->addeffect_type, param = ctx->addeffect_param;
    int state = ctx->state_client, temp = ctx->battlerIdTemp;
    u32 current = ctx->current_move_index, server = ctx->server_status_flag;

    ctx->server_status_flag &= ~SERVER_STATUS_FLAG_x20;
    BOOL ret = IsImmune(bsys, ctx, atk, def, move);
    if (!ret && (ctx->moveTbl[move].flag & FLAG_MAGIC_COAT) && MoldBreakerAbilityCheck(ctx, atk, def, ABILITY_MAGIC_BOUNCE)) {
        ret = TRUE;
    }

    ctx->attack_client = attack;
    ctx->defence_client = defence;
    ctx->hp_calc_work = hp;
    ctx->addeffect_type = type;
    ctx->addeffect_param = param;
    ctx->state_client = state;
    ctx->battlerIdTemp = temp;
    ctx->current_move_index = current;
    ctx->server_status_flag = server;
    return ret;
}

static int GetAccuracy(struct BattleSystem *bsys, struct BattleStruct *ctx, int atk, int def, int move)
{
    int acc = ctx->moveTbl[move].accuracy;
    u32 flag = ctx->waza_status_flag;
    int ability = GetBattlerAbility(ctx, atk);

    if (ctx->moveTbl[move].effect == MOVE_EFFECT_ONE_HIT_KO) {
        return Min(100, 30 + ctx->battlemon[atk].level - ctx->battlemon[def].level);
    }
    if (acc == 0) {
        return 100;
    }
    BOOL sure = BattleSystem_CheckMoveEffect(bsys, ctx, atk, def, move);
    ctx->waza_status_flag = flag;
    if (sure) {
        return 100;
    }
    int stage = 6 + ctx->battlemon[atk].states[STAT_ACCURACY] - ctx->battlemon[def].states[STAT_EVASION];
    stage = Max(0, Min(12, stage));
    acc = acc * sAccStage[stage] / 100;
    if (ability == ABILITY_COMPOUND_EYES) {
        acc = acc * 130 / 100;
    }
    if (ability == ABILITY_HUSTLE && GetMoveSplit(ctx, move) == SPLIT_PHYSICAL) {
        acc = acc * 80 / 100;
    }
    // custom: volcanic ash
    if (GetBattlerWeather(bsys, ctx, atk) & FIELD_CONDITION_ASH_ALL) {
        if (move == MOVE_SMOG || move == MOVE_MAGMA_STORM) {
            return 100;
        }
        if (!HasType(ctx, atk, TYPE_FIRE) && !HasType(ctx, atk, TYPE_GROUND) && !HasType(ctx, atk, TYPE_ROCK) && !HasType(ctx, atk, TYPE_POISON)) {
            acc = acc * 80 / 100;
        }
    }
    return Min(100, acc);
}

static u16 *SeenMoves(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler)
{
    int slot = ctx->sel_mons_no[battler];
    return sShared->seenMoves[IsClientEnemy(bsys, battler) ? 1 : 0][slot < 6 ? slot : 0];
}

static BOOL FoeKnows(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler, int effect)
{
    u16 *seen = SeenMoves(bsys, ctx, battler);
    for (int i = 0; i < 4; i++) {
        if (seen[i] && ctx->moveTbl[seen[i]].effect == effect) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL IsFirst(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int foe)
{
    return CalcSpeed(bsys, ctx, me, foe, CALCSPEED_FLAG_NO_PRIORITY) == 0;
}

// two turns for one hit
static BOOL NeedsCharge(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int effect)
{
    u32 weather = GetWeather(bsys, ctx, me);

    if (HeldItemHoldEffectGet(ctx, me) == HOLD_EFFECT_CHARGE_SKIP || GetBattlerAbility(ctx, me) == ABILITY_TIME_WARP) {
        return FALSE;
    }
    switch (effect) {
    case MOVE_EFFECT_CHARGE_TURN_SUN_SKIPS:
        return !(weather & FIELD_CONDITION_SUN_ALL);
    case MOVE_EFFECT_CHARGE_TURN_SP_ATK_UP_RAIN_SKIPS:
        return !(weather & FIELD_CONDITION_RAIN_ALL);
    case MOVE_EFFECT_CHARGE_TURN_HIGH_CRIT:
    case MOVE_EFFECT_CHARGE_TURN_HIGH_CRIT_FLINCH:
    case MOVE_EFFECT_CHARGE_TURN_DEF_UP:
    case MOVE_EFFECT_CHARGE_TURN_SP_ATK_UP:
    case MOVE_EFFECT_CHARGE_TURN_PARALYZE_HIT:
    case MOVE_EFFECT_CHARGE_TURN_BURN_HIT:
    case MOVE_EFFECT_CHARGE_TURN_ATK_SP_ATK_SPEED_UP_2:
    case MOVE_EFFECT_FLY:
    case MOVE_EFFECT_DIG:
    case MOVE_EFFECT_DIVE:
    case MOVE_EFFECT_BOUNCE:
    case MOVE_EFFECT_SHADOW_FORCE:
        return TRUE;
    default:
        return FALSE;
    }
}

// how much of a move's damage can be counted on every turn, in %
static int RepeatPercent(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int move)
{
    int effect = ctx->moveTbl[move].effect;

    if (NeedsCharge(bsys, ctx, me, effect)) {
        return 50;
    }
    switch (effect) {
    case MOVE_EFFECT_HALVE_DEFENSE: // Explosion
    case MOVE_EFFECT_FINAL_GAMBIT:
    case MOVE_EFFECT_ALWAYS_FLINCH_FIRST_TURN_ONLY:
    case MOVE_EFFECT_FIRST_TURN_ONLY:
    case MOVE_EFFECT_HIT_IN_3_TURNS:
    case MOVE_EFFECT_NATURAL_GIFT:
    case MOVE_EFFECT_FLING:
    case MOVE_EFFECT_REMOVE_USER_FIRE_TYPE_HIT:
    case MOVE_EFFECT_REMOVE_USER_ELECTRIC_TYPE_HIT:
        return 0;
    case MOVE_EFFECT_RECOVER_DAMAGE_SLEEP:
    case MOVE_EFFECT_DAMAGE_WHILE_ASLEEP:
    case MOVE_EFFECT_FAIL_IF_NOT_USED_ALL_OTHER_MOVES:
    case MOVE_EFFECT_SPIT_UP:
    case MOVE_EFFECT_BELCH:
    case MOVE_EFFECT_HIT_LAST_WHIFF_IF_HIT:
        return 10;
    case MOVE_EFFECT_RECHARGE_AFTER:
        return 50;
    case MOVE_EFFECT_USER_SP_ATK_DOWN_2:
        return 65;
    case MOVE_EFFECT_HIT_FIRST_IF_TARGET_ATTACKING:
        return 80;
    default:
        return 100;
    }
}

static int BestRepeat(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int foe, u32 blocked)
{
    int best = 0;
    for (int i = 0; i < 4; i++) {
        int move = ctx->battlemon[me].move[i];
        if (move == MOVE_NONE || (blocked & (1 << i))) {
            continue;
        }
        int percent = RepeatPercent(bsys, ctx, me, move);
        if (percent) {
            best = Max(best, CalcDamage(bsys, ctx, me, foe, move) * GetAccuracy(bsys, ctx, me, foe, move) / 100 * percent / 100);
        }
    }
    return best;
}

// what the foe can do: the moves it has shown, and a guess for the others
static int GetThreat(struct BattleSystem *bsys, struct BattleStruct *ctx, int foe, int me, BOOL *physical, int *prioThreat)
{
    u16 *seen = SeenMoves(bsys, ctx, foe);
    struct BattlePokemon *mon = &ctx->battlemon[foe];
    int best = 0, known = 0;

    *prioThreat = 0;
    *physical = mon->attack >= mon->spatk;

    for (int i = 0; i < 4; i++) {
        int move = seen[i];
        if (move == MOVE_NONE) {
            continue;
        }
        known++;
        int damage = CalcDamage(bsys, ctx, foe, me, move);
        int percent = RepeatPercent(bsys, ctx, foe, move);
        damage = damage * Max(percent, 40) / 100;
        if (GetPriority(ctx, foe, move) > 0) {
            *prioThreat = Max(*prioThreat, damage);
        }
        if (damage > best) {
            best = damage;
            *physical = GetMoveSplit(ctx, move) == SPLIT_PHYSICAL;
        }
    }

    if (known < 4) { // a normal STAB move for its level, with its better attacking stat
        struct BattleMove old = ctx->moveTbl[MOVE_POUND];
        BOOL phys = mon->attack >= mon->spatk;
        int power = mon->level < 20 ? 40 : mon->level < 35 ? 60 : 80;

        for (int i = 0; i < 2; i++) {
            int type = i ? mon->type2 : mon->type1;
            if (i && type == mon->type1) {
                break;
            }
            ctx->moveTbl[MOVE_POUND].type = type;
            ctx->moveTbl[MOVE_POUND].power = power;
            ctx->moveTbl[MOVE_POUND].split = phys ? SPLIT_PHYSICAL : SPLIT_SPECIAL;
            ctx->moveTbl[MOVE_POUND].flag = 0;
            int damage = CalcDamage(bsys, ctx, foe, me, MOVE_POUND);
            if (damage > best) {
                best = damage;
                *physical = phys;
            }
        }
        ctx->moveTbl[MOVE_POUND] = old;
    }
    return best;
}

static int ResidualDamage(struct BattleStruct *ctx, int battler)
{
    struct BattlePokemon *mon = &ctx->battlemon[battler];
    int ability = GetBattlerAbility(ctx, battler);
    int damage = 0;

    if (ability == ABILITY_MAGIC_GUARD) {
        return 0;
    }
    if ((mon->condition & STATUS_POISON_ALL) && ability != ABILITY_POISON_HEAL) {
        damage += mon->condition & STATUS_BAD_POISON ? mon->maxhp * (((mon->condition & STATUS_POISON_COUNT) >> STATUS_POISON_COUNT_SHIFT) + 1) / 16 : mon->maxhp / 8;
    }
    if (mon->condition & (STATUS_BURN | STATUS_FREEZE)) {
        damage += mon->maxhp / 16;
    }
    if (mon->effect_of_moves & MOVE_EFFECT_FLAG_LEECH_SEED) {
        damage += mon->maxhp / 8;
    }
    if (mon->condition2 & STATUS2_CURSE) {
        damage += mon->maxhp / 4;
    }
    if (ctx->moveConditionsFlags[battler].saltCured) {
        damage += mon->maxhp / 8;
    }
    if (ctx->binding_turns[battler]) {
        damage += mon->maxhp / 8;
    }
    if (HeldItemHoldEffectGet(ctx, battler) == HOLD_EFFECT_HP_RESTORE_GRADUAL) {
        damage -= mon->maxhp / 16;
    }
    return damage;
}

/**
 *  @brief play the matchup out. I attack from turn `setup` + 1 on
 *
 *  @param turns how long it took
 *  @return 1 to 100 = I win with that much of my HP left, 0 to -100 = I lose and the foe has that much left, 0 if nobody wins
 */
static int PlayOut(AIView *v, int best, int threat, BOOL first, int setup, int firstThreat, int hp, int *turns)
{
    int maxhp = v->ctx->battlemon[v->me].maxhp;
    int foeMax = v->ctx->battlemon[v->foe].maxhp;
    int foeHp = v->ctx->battlemon[v->foe].hp;

    for (int t = 1; t <= MAX_TURNS; t++) {
        BOOL setupTurn = t <= setup;
        int hit = t <= v->foeSleep ? 0 : (setupTurn ? firstThreat : threat);
        BOOL first2 = setupTurn ? v->faster : first;

        *turns = t;
        if (!first2) {
            hp -= hit;
            if (hp <= 0) {
                return -Max(1, foeHp * 100 / foeMax);
            }
        }
        if (!setupTurn) {
            foeHp -= best;
            if (foeHp <= 0) {
                return Max(1, Min(100, hp * 100 / maxhp));
            }
        }
        if (first2) {
            hp -= hit;
            if (hp <= 0) {
                return -Max(1, foeHp * 100 / foeMax);
            }
        }
        hp = Min(maxhp, hp - v->resid);
        foeHp = Min(foeMax, foeHp - v->foeResid);
        if (hp <= 0) {
            return -Max(1, foeHp * 100 / foeMax);
        }
        if (foeHp <= 0) {
            return Max(1, hp * 100 / maxhp);
        }
    }
    *turns = NO_KO_TURNS;
    return 0;
}

static BOOL IsHealthyMon(struct PartyPokemon *mon)
{
    int species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL);
    return species != SPECIES_NONE && species != SPECIES_EGG && GetMonData(mon, MON_DATA_HP, NULL) != 0;
}

static BOOL IsPartySlotFree(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler, int slot)
{
    int ally = BATTLER_ALLY(battler);

    if (slot == ctx->sel_mons_no[battler] || slot == ctx->ai_reshuffle_sel_mons_no[battler]) {
        return FALSE;
    }
    if (ally < (int)BattleWorkClientSetMaxGet(bsys) && !(BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG))
        && (slot == ctx->sel_mons_no[ally] || slot == ctx->ai_reshuffle_sel_mons_no[ally])) {
        return FALSE;
    }
    return IsHealthyMon(BattleWorkPokemonParamGet(bsys, battler, slot));
}

static int CountBench(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler)
{
    int count = 0, size = BattleWorkPokeCountGet(bsys, battler);
    for (int i = 0; i < size; i++) {
        count += IsPartySlotFree(bsys, ctx, battler, i);
    }
    return count;
}

static void LoadView(AIView *v, struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int foe, u32 blocked)
{
    struct BattlePokemon *mon = &ctx->battlemon[me];
    struct BattlePokemon *target = &ctx->battlemon[foe];

    v->bsys = bsys;
    v->ctx = ctx;
    v->me = me;
    v->foe = foe;
    v->blocked = blocked;
    v->mySide = IsClientEnemy(bsys, me);
    v->foeSide = IsClientEnemy(bsys, foe);
    v->best = 0;
    for (int i = 0; i < 4; i++) {
        int move = mon->move[i];
        v->dmg[i] = v->acc[i] = v->prio[i] = 0;
        if (move == MOVE_NONE || (blocked & (1 << i))) {
            continue;
        }
        v->dmg[i] = CalcDamage(bsys, ctx, me, foe, move);
        v->acc[i] = GetAccuracy(bsys, ctx, me, foe, move);
        v->prio[i] = GetPriority(ctx, me, move);
        v->best = Max(v->best, v->dmg[i] * v->acc[i] / 100 * RepeatPercent(bsys, ctx, me, move) / 100);
    }
    v->threat = GetThreat(bsys, ctx, foe, me, &v->threatPhysical, &v->prioThreat);
    if (CheckSubstitute(ctx, me)) {
        v->threat = v->threat / 3;
        v->prioThreat = 0;
    }
    v->faster = IsFirst(bsys, ctx, me, foe);

    v->foeSleep = 0;
    if ((target->condition & STATUS_SLEEP) && GetBattlerAbility(ctx, foe) != ABILITY_EARLY_BIRD) {
        v->foeSleep = (target->condition & STATUS_SLEEP) > 1 ? 1 : 0;
    } else if ((target->condition2 & STATUS2_RECHARGE) || CheckTruant(ctx, foe)) {
        v->foeSleep = 1;
    }

    int maxHit = v->threat * 100 / AI_ROLL;
    v->dying = v->foeSleep == 0 && maxHit >= mon->hp;
    if (v->dying && mon->hp == (s32)mon->maxhp && (HeldItemHoldEffectGet(ctx, me) == HOLD_EFFECT_ENDURE || GetBattlerAbility(ctx, me) == ABILITY_STURDY)) {
        v->dying = FALSE;
    }
    v->resid = ResidualDamage(ctx, me);
    v->foeResid = ResidualDamage(ctx, foe);
    v->foesLeft = CountBench(bsys, ctx, foe);
    v->alliesLeft = CountBench(bsys, ctx, me);
}

static int TotalBoosts(struct BattleStruct *ctx, int battler)
{
    int total = 0;
    for (int i = STAT_ATTACK; i <= STAT_SPECIAL_DEFENSE; i++) {
        total += ctx->battlemon[battler].states[i] - 6;
    }
    return total;
}

// does the move get used before I am knocked out
static BOOL ActsInTime(AIView *v, int slot)
{
    if (!v->dying) {
        return TRUE;
    }
    if (v->prioThreat * 100 / AI_ROLL >= v->ctx->battlemon[v->me].hp && (v->prio[slot] <= 0 || !v->faster)) {
        return FALSE;
    }
    return v->prio[slot] > 0 || (v->prio[slot] == 0 && v->faster);
}

static int ScoreBoost(AIView *v, const s8 *stat, int cost, int extraTurns)
{
    static const u8 order[6] = { STAT_ATTACK, STAT_DEFENSE, STAT_SPEED, STAT_SPECIAL_ATTACK, STAT_SPECIAL_DEFENSE, STAT_EVASION };
    struct BattleStruct *ctx = v->ctx;
    struct BattlePokemon *mon = &ctx->battlemon[v->me];
    int ability = GetBattlerAbility(ctx, v->me);
    int foeAbility = GetBattlerAbility(ctx, v->foe);
    int mul = ability == ABILITY_CONTRARY ? -1 : ability == ABILITY_SIMPLE ? 2 : 1;
    int hp = mon->hp - (int)mon->maxhp * cost / 100;
    int foeHp = ctx->battlemon[v->foe].hp;
    int gained = 0, turns0, turns1, dummyPrio;
    BOOL dummy;
    s8 old[8];

    if (hp <= 0 || v->dying) {
        return 0;
    }
    if (foeAbility == ABILITY_UNAWARE) {
        return 5;
    }
    if (FoeKnows(v->bsys, ctx, v->foe, MOVE_EFFECT_RESET_STAT_CHANGES) || FoeKnows(v->bsys, ctx, v->foe, MOVE_EFFECT_CLEAR_SMOG)
        || FoeKnows(v->bsys, ctx, v->foe, MOVE_EFFECT_FORCE_SWITCH) || FoeKnows(v->bsys, ctx, v->foe, MOVE_EFFECT_FORCE_SWITCH_HIT)) {
        return 10;
    }

    int before = PlayOut(v, v->best, v->threat, v->faster, 0, 0, mon->hp, &turns0);

    for (int i = 0; i < 8; i++) {
        old[i] = mon->states[i];
    }
    for (int i = 0; i < 6; i++) {
        int now = Max(0, Min(12, mon->states[order[i]] + stat[i] * mul));
        gained += now - mon->states[order[i]];
        mon->states[order[i]] = now;
    }
    int best = 0, threat = 0;
    BOOL faster = v->faster;
    if (gained > 0) {
        best = BestRepeat(v->bsys, ctx, v->me, v->foe, v->blocked);
        threat = GetThreat(v->bsys, ctx, v->foe, v->me, &dummy, &dummyPrio);
        if (stat[5]) {
            threat = threat * 85 / 100;
        }
        faster = IsFirst(v->bsys, ctx, v->me, v->foe);
    }
    for (int i = 0; i < 8; i++) {
        mon->states[i] = old[i];
    }
    if (gained <= 0) {
        return 0;
    }

    int after = PlayOut(v, best, threat, faster, 1 + extraTurns, v->faster ? threat : v->threat, hp, &turns1);
    BOOL helpsOffense = best > v->best * 11 / 10 || (faster && !v->faster);
    int have = Max(0, TotalBoosts(ctx, v->me));

    if (!helpsOffense) { // walls: worth it while the foe can not break through
        if (threat < v->threat * 8 / 10 && v->threat * 4 > (int)mon->maxhp && after > before && have < 6) {
            return 85;
        }
        return after > 0 && before <= 0 ? 95 : 15;
    }
    if (after <= 0) {
        return before <= 0 && after == 0 ? 40 : 0;
    }
    if (v->best >= foeHp) { // it can already knock the foe out
        return v->threat * 8 < mon->hp && v->foesLeft > 0 && have < 2 ? 130 : 10;
    }
    if (before <= 0) {
        return 185; // only wins this with the boost
    }
    if (v->foesLeft == 0) {
        return turns1 <= turns0 && after >= before ? 120 : 20;
    }
    if (have >= 4) {
        return 25;
    }
    if (after >= 60) {
        return 170;
    }
    if (after >= 35) {
        return turns1 <= turns0 + 1 ? 130 : 60;
    }
    return 30;
}

static BOOL IsStatusBlocked(AIView *v, u32 status)
{
    struct BattleStruct *ctx = v->ctx;
    int foe = v->foe;
    int ability = GetBattlerAbility(ctx, foe);
    u32 weather = GetWeather(v->bsys, ctx, foe);

    if (ctx->battlemon[foe].condition != 0 || (ctx->side_condition[v->foeSide] & SIDE_STATUS_SAFEGUARD) || CheckSubstitute(ctx, foe)) {
        return TRUE;
    }
    if (HasTerrain(ctx, MISTY_TERRAIN) && IsClientGrounded(ctx, foe)) {
        return TRUE;
    }
    if (GetBattlerAbility(ctx, v->me) == ABILITY_MOLD_BREAKER) {
        ability = ABILITY_NONE;
    }
    switch (ability) {
    case ABILITY_COMATOSE:
    case ABILITY_PURIFYING_SALT:
    case ABILITY_GOOD_AS_GOLD:
        return TRUE;
    case ABILITY_LEAF_GUARD:
        if (weather & FIELD_CONDITION_SUN_ALL) {
            return TRUE;
        }
        break;
    case ABILITY_FLOWER_VEIL:
        if (HasType(ctx, foe, TYPE_GRASS)) {
            return TRUE;
        }
        break;
    default:
        break;
    }
    switch (status) {
    case STATUS_SLEEP:
        return ability == ABILITY_INSOMNIA || ability == ABILITY_VITAL_SPIRIT || ability == ABILITY_SWEET_VEIL
            || (HasTerrain(ctx, ELECTRIC_TERRAIN) && IsClientGrounded(ctx, foe)) || (ctx->field_condition & FIELD_CONDITION_UPROAR);
    case STATUS_PARALYSIS:
        return ability == ABILITY_LIMBER || HasType(ctx, foe, TYPE_ELECTRIC) || ability == ABILITY_QUICK_FEET;
    case STATUS_BURN:
        return ability == ABILITY_WATER_VEIL || ability == ABILITY_WATER_BUBBLE || ability == ABILITY_THERMAL_EXCHANGE || ability == ABILITY_GUTS
            || ability == ABILITY_FLASH_FIRE || ability == ABILITY_WELL_BAKED_BODY || HasType(ctx, foe, TYPE_FIRE);
    default:
        if (ability == ABILITY_IMMUNITY || ability == ABILITY_PASTEL_VEIL || ability == ABILITY_POISON_HEAL || ability == ABILITY_GUTS || ability == ABILITY_MAGIC_GUARD) {
            return TRUE;
        }
        return GetBattlerAbility(ctx, v->me) != ABILITY_CORROSION && (HasType(ctx, foe, TYPE_POISON) || HasType(ctx, foe, TYPE_STEEL));
    }
}

static int ScoreHeal(AIView *v, int amount, BOOL now)
{
    struct BattlePokemon *mon = &v->ctx->battlemon[v->me];
    int percent = HpPercent(v->ctx, v->me);
    int missing = mon->maxhp - mon->hp;
    int turns;

    if (mon->moveeffect.healBlockTurns || missing <= 0) {
        return 0;
    }
    int heal = Min(missing, (int)mon->maxhp * amount / 100);
    int hit = v->foeSleep ? 0 : v->threat * 100 / AI_ROLL;
    if (percent > 65 || heal * 100 < (int)mon->maxhp * 25) {
        return 8;
    }
    if (heal <= hit) { // it would only lose the turn
        return 15;
    }
    if (!now) {
        return v->dying ? 0 : 90;
    }
    // with the HP back, does this matchup get better
    int after = PlayOut(v, v->best, v->threat, v->faster, 1, v->threat, mon->hp + heal, &turns);
    if (v->dying && !v->faster) {
        return 0;
    }
    return after > 0 ? 165 - percent / 2 : 120 - percent / 2;
}

static int ScoreStatDrop(AIView *v, int stat, int stages)
{
    struct BattleStruct *ctx = v->ctx;
    int ability = GetBattlerAbility(ctx, v->foe);
    int now = ctx->battlemon[v->foe].states[stat] - 6;

    if (CheckSubstitute(ctx, v->foe) || (ctx->side_condition[v->foeSide] & SIDE_STATUS_MIST) || ability == ABILITY_CLEAR_BODY || ability == ABILITY_WHITE_SMOKE
        || ability == ABILITY_FULL_METAL_BODY || ability == ABILITY_CONTRARY || ability == ABILITY_DEFIANT || ability == ABILITY_COMPETITIVE || now <= -3) {
        return 0;
    }
    int score = 20 + stages * 10;
    switch (stat) {
    case STAT_ATTACK:
        score = v->threatPhysical ? score + 15 : 5;
        break;
    case STAT_SPECIAL_ATTACK:
        score = v->threatPhysical ? 5 : score + 15;
        break;
    case STAT_SPEED:
        score = v->faster ? 5 : score + 30;
        break;
    case STAT_EVASION:
        score = 10;
        break;
    default:
        break;
    }
    if (now < 0) {
        score = score / 2;
    }
    return score;
}

static int HazardScore(AIView *v, int base)
{
    if (v->foesLeft == 0) {
        return 0;
    }
    if (v->best >= v->ctx->battlemon[v->foe].hp || v->dying) {
        return base / 2;
    }
    return base + Min(v->foesLeft, 4) * 10;
}

static BOOL HasDamagingType(AIView *v, int type)
{
    for (int i = 0; i < 4; i++) {
        int move = v->ctx->battlemon[v->me].move[i];
        if (move && GetMoveSplit(v->ctx, move) != SPLIT_STATUS && GetAdjustedMoveType(v->ctx, v->me, move) == type) {
            return TRUE;
        }
    }
    return FALSE;
}

static int WeatherScore(AIView *v, u32 active, int type, int ability1, int ability2)
{
    int ability = GetBattlerAbility(v->ctx, v->me);

    if (v->ctx->field_condition & (active | FIELD_CONDITION_STRONG_WINDS | FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT | FIELD_CONDITION_HEAVY_RAIN)) {
        return 0;
    }
    if (ability == ability1 || ability == ability2) {
        return 110;
    }
    return (type >= 0 && HasDamagingType(v, type)) || HasType(v->ctx, v->me, type) ? 80 : 20;
}

static int ScoreStatus(AIView *v, int slot)
{
    struct BattleStruct *ctx = v->ctx;
    struct BattlePokemon *mon = &ctx->battlemon[v->me];
    struct BattlePokemon *foe = &ctx->battlemon[v->foe];
    int move = mon->move[slot];
    int effect = ctx->moveTbl[move].effect;
    int foeAbility = GetBattlerAbility(ctx, v->foe);
    int hold = HeldItemHoldEffectGet(ctx, v->me);
    int range = ctx->moveTbl[move].target;
    u32 mine = ctx->side_condition[v->mySide];
    u32 theirs = ctx->side_condition[v->foeSide];
    u32 weather = ctx->field_condition;
    int lastFoeMove = ctx->waza_no_old[v->foe];
    BOOL foeUsedStatus = lastFoeMove && GetMoveSplit(ctx, lastFoeMove) == SPLIT_STATUS && !BattlerFirstTurnOut(ctx, v->foe);
    BOOL longFight = v->best * 3 < foe->hp;
    BOOL doubles = (BattleTypeGet(v->bsys) & BATTLE_TYPE_DOUBLES) != 0;
    BOOL ally = doubles && ctx->battlemon[BATTLER_ALLY(v->me)].hp != 0;

    if (effect == MOVE_EFFECT_CURSE && HasType(ctx, v->me, TYPE_GHOST)) {
        return !(foe->condition2 & STATUS2_CURSE) && HpPercent(ctx, v->me) > 65 && longFight ? 80 : 5;
    }
    for (u32 i = 0; i < NELEMS(sBoosts); i++) {
        if (sBoosts[i].effect == effect) {
            if (effect == MOVE_EFFECT_STOCKPILE && mon->moveeffect.stockpileCount >= 3) {
                return 0;
            }
            if (effect == MOVE_EFFECT_STUFF_CHEEKS && !IS_ITEM_BERRY(mon->item)) {
                return 0;
            }
            return ScoreBoost(v, sBoosts[i].stat, sBoosts[i].cost, NeedsCharge(v->bsys, ctx, v->me, effect));
        }
    }

    // aimed at the foe and it can not work
    if ((range & (RANGE_USER | RANGE_USER_SIDE | RANGE_FIELD | RANGE_ALLY | RANGE_SINGLE_TARGET_USER_SIDE)) == 0 && StatusMoveFails(v->bsys, ctx, v->me, v->foe, move)) {
        return 0;
    }

    switch (effect) {
    // --- status conditions
    case MOVE_EFFECT_STATUS_SLEEP:
        return IsStatusBlocked(v, STATUS_SLEEP) ? 0 : 60 + v->acc[slot];
    case MOVE_EFFECT_STATUS_SLEEP_NEXT_TURN:
        return IsStatusBlocked(v, STATUS_SLEEP) || (foe->effect_of_moves & MOVE_EFFECT_FLAG_YAWN) ? 0 : 115;
    case MOVE_EFFECT_STATUS_PARALYZE:
        if (IsStatusBlocked(v, STATUS_PARALYSIS) || (GetAdjustedMoveType(ctx, v->me, move) == TYPE_ELECTRIC && HasType(ctx, v->foe, TYPE_GROUND))) {
            return 0;
        }
        return (v->faster ? 55 : 110) * v->acc[slot] / 100;
    case MOVE_EFFECT_STATUS_BURN:
        return IsStatusBlocked(v, STATUS_BURN) ? 0 : (v->threatPhysical ? 125 : 45) * v->acc[slot] / 100;
    case MOVE_EFFECT_STATUS_BADLY_POISON:
        return IsStatusBlocked(v, STATUS_POISON) ? 0 : (longFight ? 115 : 50) * v->acc[slot] / 100;
    case MOVE_EFFECT_STATUS_POISON:
    case MOVE_EFFECT_TOXIC_THREAD:
        return IsStatusBlocked(v, STATUS_POISON) ? 0 : (longFight ? 75 : 35) * v->acc[slot] / 100;
    case MOVE_EFFECT_STATUS_LEECH_SEED:
        return (foe->effect_of_moves & MOVE_EFFECT_FLAG_LEECH_SEED) || HasType(ctx, v->foe, TYPE_GRASS) || CheckSubstitute(ctx, v->foe)
                || foeAbility == ABILITY_LIQUID_OOZE || foeAbility == ABILITY_MAGIC_GUARD
            ? 0
            : (longFight ? 110 : 50) * v->acc[slot] / 100;
    case MOVE_EFFECT_STATUS_CONFUSE:
    case MOVE_EFFECT_CONFUSE_ALL_ADJACENT:
    case MOVE_EFFECT_ATK_UP_2_STATUS_CONFUSION:
    case MOVE_EFFECT_SP_ATK_UP_CAUSE_CONFUSION:
        if ((foe->condition2 & STATUS2_CONFUSION) || foeAbility == ABILITY_OWN_TEMPO || CheckSubstitute(ctx, v->foe) || (theirs & SIDE_STATUS_SAFEGUARD)) {
            return 0;
        }
        if (effect == MOVE_EFFECT_ATK_UP_2_STATUS_CONFUSION && v->threatPhysical) {
            return 30;
        }
        return 60 * v->acc[slot] / 100;
    case MOVE_EFFECT_INFATUATE:
        return (foe->condition2 & STATUS2_ATTRACT) || mon->sex == foe->sex || mon->sex > 1 || foe->sex > 1 || foeAbility == ABILITY_OBLIVIOUS || foeAbility == ABILITY_AROMA_VEIL ? 0 : 60;
    case MOVE_EFFECT_STATUS_NIGHTMARE:
        return (foe->condition & STATUS_SLEEP) && !(foe->condition2 & STATUS2_NIGHTMARE) ? 80 : 0;
    case MOVE_EFFECT_TAUNT:
        return foe->moveeffect.tauntTurns ? 0 : foeUsedStatus ? 120 : 25;
    case MOVE_EFFECT_ENCORE:
        return foe->moveeffect.encoredTurns || !lastFoeMove ? 0 : (foeUsedStatus && v->faster ? 135 : foeUsedStatus ? 70 : 10);
    case MOVE_EFFECT_DISABLE:
        return foe->moveeffect.disabledTurns || !lastFoeMove ? 0 : (v->faster ? 65 : 45) * v->acc[slot] / 100;
    case MOVE_EFFECT_TORMENT:
        return foe->condition2 & STATUS2_TORMENT ? 0 : 30;
    case MOVE_EFFECT_PREVENT_ESCAPE:
        return foe->condition2 & STATUS2_MEAN_LOOK ? 0 : 15;
    case MOVE_EFFECT_ALL_FAINT_3_TURNS:
        return (foe->effect_of_moves & MOVE_EFFECT_FLAG_PERISH_SONG) || v->alliesLeft == 0 ? 0 : TotalBoosts(ctx, v->foe) >= 3 ? 110 : 25;
    case MOVE_EFFECT_OCTOLOCK:
        return ctx->moveConditionsFlags[v->foe].octolockFlags.isActive ? 0 : 60;
    case MOVE_EFFECT_VENOM_DRENCH:
        return foe->condition & STATUS_POISON_ALL ? 90 : 0;

    // --- lowering stats
    case MOVE_EFFECT_ATK_DOWN:
        return ScoreStatDrop(v, STAT_ATTACK, 1);
    case MOVE_EFFECT_DEF_DOWN:
        return ScoreStatDrop(v, STAT_DEFENSE, 1);
    case MOVE_EFFECT_SPEED_DOWN:
        return ScoreStatDrop(v, STAT_SPEED, 1);
    case MOVE_EFFECT_ACC_DOWN:
        return ScoreStatDrop(v, STAT_ACCURACY, 1);
    case MOVE_EFFECT_EVA_DOWN_2:
        return ScoreStatDrop(v, STAT_EVASION, 1);
    case MOVE_EFFECT_ATK_DOWN_2:
        return ScoreStatDrop(v, STAT_ATTACK, 3);
    case MOVE_EFFECT_DEF_DOWN_2:
        return ScoreStatDrop(v, STAT_DEFENSE, 2);
    case MOVE_EFFECT_SPEED_DOWN_2:
        return ScoreStatDrop(v, STAT_SPEED, 2);
    case MOVE_EFFECT_SP_ATK_DOWN_2:
        return ScoreStatDrop(v, STAT_SPECIAL_ATTACK, 3);
    case MOVE_EFFECT_SP_DEF_DOWN_2:
        return ScoreStatDrop(v, STAT_SPECIAL_DEFENSE, 2);
    case MOVE_EFFECT_ATK_DEF_DOWN:
        return ScoreStatDrop(v, STAT_ATTACK, 2);
    case MOVE_EFFECT_ATK_SP_ATK_DOWN:
        return ScoreStatDrop(v, v->threatPhysical ? STAT_ATTACK : STAT_SPECIAL_ATTACK, 2);
    case MOVE_EFFECT_PARTING_SHOT:
        return v->alliesLeft ? 45 + ScoreStatDrop(v, v->threatPhysical ? STAT_ATTACK : STAT_SPECIAL_ATTACK, 2) : 10;
    case MOVE_EFFECT_FAINT_AND_ATK_SP_ATK_DOWN_2:
        return v->alliesLeft && HpPercent(ctx, v->me) < 35 ? 75 : 0;

    // --- entry hazards
    case MOVE_EFFECT_STEALTH_ROCK:
        return theirs & SIDE_STATUS_STEALTH_ROCK ? 0 : HazardScore(v, 95);
    case MOVE_EFFECT_STICKY_WEB:
        return theirs & SIDE_STATUS_STICKY_WEB ? 0 : HazardScore(v, 85);
    case MOVE_EFFECT_SET_SPIKES:
        return ctx->scw[v->foeSide].spikesLayers >= 3 ? 0 : HazardScore(v, 75 - ctx->scw[v->foeSide].spikesLayers * 25);
    case MOVE_EFFECT_TOXIC_SPIKES:
        return ctx->scw[v->foeSide].toxicSpikesLayers >= 2 ? 0 : HazardScore(v, 65 - ctx->scw[v->foeSide].toxicSpikesLayers * 35);
    case MOVE_EFFECT_REMOVE_HAZARDS_SCREENS_EVA_DOWN:
        if (theirs & (SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHT_SCREEN | SIDE_STATUS_AURORA_VEIL)) {
            return 85;
        }
        return v->alliesLeft && (mine & (SIDE_STATUS_STEALTH_ROCK | SIDE_STATUS_SPIKES | SIDE_STATUS_STICKY_WEB | SIDE_STATUS_TOXIC_SPIKES)) ? 90 : 0;

    // --- screens, field, weather
    case MOVE_EFFECT_SET_REFLECT:
        return mine & (SIDE_STATUS_REFLECT | SIDE_STATUS_AURORA_VEIL) ? 0 : v->threatPhysical ? 95 : 25;
    case MOVE_EFFECT_SET_LIGHT_SCREEN:
        return mine & (SIDE_STATUS_LIGHT_SCREEN | SIDE_STATUS_AURORA_VEIL) ? 0 : v->threatPhysical ? 25 : 95;
    case MOVE_EFFECT_SET_AURORA_VEIL:
        return !(weather & (FIELD_CONDITION_HAIL_ALL | FIELD_CONDITION_SNOW_ALL)) || (mine & SIDE_STATUS_AURORA_VEIL) ? 0 : 125;
    case MOVE_EFFECT_DOUBLE_SPEED_3_TURNS:
        return ctx->tailwindCount[v->mySide] ? 0 : v->faster ? 15 : 100;
    case MOVE_EFFECT_TRICK_ROOM:
        return v->faster ? 0 : 105; // the speed check already counts Trick Room, so this also never turns off a good one
    case MOVE_EFFECT_PREVENT_STATUS:
        return mine & SIDE_STATUS_SAFEGUARD ? 0 : 25;
    case MOVE_EFFECT_PREVENT_STAT_REDUCTION:
        return mine & SIDE_STATUS_MIST ? 0 : 10;
    case MOVE_EFFECT_WEATHER_RAIN:
        return WeatherScore(v, FIELD_CONDITION_RAIN_ALL, TYPE_WATER, ABILITY_SWIFT_SWIM, ABILITY_RAIN_DISH);
    case MOVE_EFFECT_WEATHER_SUN:
        return WeatherScore(v, FIELD_CONDITION_SUN_ALL, TYPE_FIRE, ABILITY_CHLOROPHYLL, ABILITY_SOLAR_POWER);
    case MOVE_EFFECT_WEATHER_SANDSTORM:
        return WeatherScore(v, FIELD_CONDITION_SANDSTORM_ALL, TYPE_ROCK, ABILITY_SAND_RUSH, ABILITY_SAND_FORCE);
    case MOVE_EFFECT_WEATHER_HAIL:
        return WeatherScore(v, FIELD_CONDITION_HAIL_ALL, TYPE_ICE, ABILITY_SLUSH_RUSH, ABILITY_ICE_BODY);
    case MOVE_EFFECT_WEATHER_SNOW:
        return WeatherScore(v, FIELD_CONDITION_SNOW_ALL, TYPE_ICE, ABILITY_SLUSH_RUSH, ABILITY_ICE_BODY);
    case MOVE_EFFECT_WEATHER_ASH:
        return WeatherScore(v, FIELD_CONDITION_ASH_ALL, HasType(ctx, v->me, TYPE_POISON) ? TYPE_POISON : TYPE_FIRE, ABILITY_NONE, ABILITY_NONE);
    case MOVE_EFFECT_APPLY_TERRAINS:
        return ctx->terrainOverlay.numberOfTurnsLeft > 0 ? 0 : HasDamagingType(v, ctx->moveTbl[move].type) ? 75 : 20;
    case MOVE_EFFECT_GRAVITY:
        return weather & FIELD_CONDITION_GRAVITY ? 0 : 15;

    // --- healing
    case MOVE_EFFECT_RESTORE_HALF_HP:
    case MOVE_EFFECT_HEAL_HALF_REMOVE_FLYING_TYPE:
        return ScoreHeal(v, 50, TRUE);
    case MOVE_EFFECT_HEAL_HALF_DIFFERENT_IN_WEATHER:
        if (move == MOVE_SHORE_UP) {
            return ScoreHeal(v, weather & FIELD_CONDITION_SANDSTORM_ALL ? 66 : 50, TRUE);
        }
        return ScoreHeal(v, weather & FIELD_CONDITION_SUN_ALL ? 66 : weather & FIELD_CONDITION_WEATHER ? 25 : 50, TRUE);
    case MOVE_EFFECT_SWALLOW:
        return ScoreHeal(v, mon->moveeffect.stockpileCount == 3 ? 100 : mon->moveeffect.stockpileCount * 25, TRUE);
    case MOVE_EFFECT_LIFE_DEW:
        return ScoreHeal(v, 25, TRUE);
    case MOVE_EFFECT_STRENGTH_SAP:
        return Max(ScoreHeal(v, 45, TRUE), ScoreStatDrop(v, STAT_ATTACK, 1));
    case MOVE_EFFECT_HEAL_IN_3_TURNS:
        return ctx->fcc.wish_count[v->me] ? 0 : ScoreHeal(v, 50, FALSE);
    case MOVE_EFFECT_RECOVER_HEALTH_AND_SLEEP: {
        int ability = GetBattlerAbility(ctx, v->me);
        if (HpPercent(ctx, v->me) > 45 || ability == ABILITY_INSOMNIA || ability == ABILITY_VITAL_SPIRIT || (mon->condition & STATUS_SLEEP)
            || (HasTerrain(ctx, ELECTRIC_TERRAIN) && IsClientGrounded(ctx, v->me))) {
            return 0;
        }
        return v->threat * 3 < (int)mon->maxhp ? 120 : 20; // it has to live through the nap
    }
    case MOVE_EFFECT_AVERAGE_HP:
        return Max(0, Min(130, (foe->hp - mon->hp) * 130 / (int)mon->maxhp));
    case MOVE_EFFECT_RESTORE_HP_EVERY_TURN:
        return mon->effect_of_moves & MOVE_EFFECT_FLAG_AQUA_RING ? 0 : longFight ? 55 : 10;
    case MOVE_EFFECT_GROUND_TRAP_USER_CONTINUOUS_HEAL:
        return mon->effect_of_moves & MOVE_EFFECT_FLAG_INGRAIN ? 0 : longFight ? 50 : 10;
    case MOVE_EFFECT_CURE_PARTY_STATUS:
    case MOVE_EFFECT_HEAL_STATUS:
        return mon->condition & STATUS_ALL ? 80 : 0;
    case MOVE_EFFECT_HEAL_TARGET:
        return 0;
    case MOVE_EFFECT_FAINT_AND_FULL_HEAL_NEXT_MON:
    case MOVE_EFFECT_FAINT_FULL_RESTORE_NEXT_MON:
        return v->alliesLeft && HpPercent(ctx, v->me) < 25 ? 60 : 0;

    // --- protecting
    case MOVE_EFFECT_PROTECT:
        if (ctx->protectSuccessTurns[v->me] || v->foeSleep) {
            return 0;
        }
        return 15 + (v->foeResid * 12 >= (int)foe->maxhp ? 45 : 0) + (ctx->fcc.wish_count[v->me] ? 100 : 0) + (v->resid < 0 && HpPercent(ctx, v->me) < 90 ? 15 : 0) + (ally ? 20 : 0);
    case MOVE_EFFECT_SURVIVE_WITH_1_HP:
        return ctx->protectSuccessTurns[v->me] || !v->dying ? 0 : 20;
    case MOVE_EFFECT_PROTECT_USER_SIDE:
        return ally ? 35 : 5;
    case MOVE_EFFECT_SET_SUBSTITUTE:
        if (CheckSubstitute(ctx, v->me) || mon->hp * 4 <= (int)mon->maxhp + 4) {
            return 0;
        }
        return v->foeSleep || v->threat * 4 < (int)mon->maxhp ? 110 : foeUsedStatus && v->faster ? 85 : 20;

    // --- stat changes on the field
    case MOVE_EFFECT_FORCE_SWITCH:
        if (v->foesLeft == 0 || foeAbility == ABILITY_SUCTION_CUPS || foeAbility == ABILITY_GUARD_DOG || (foe->effect_of_moves & MOVE_EFFECT_FLAG_INGRAIN)) {
            return 0;
        }
        return TotalBoosts(ctx, v->foe) >= 2 ? 150 : theirs & (SIDE_STATUS_STEALTH_ROCK | SIDE_STATUS_SPIKES) ? 65 : 15;
    case MOVE_EFFECT_RESET_STAT_CHANGES:
        return TotalBoosts(ctx, v->foe) - TotalBoosts(ctx, v->me) >= 2 ? 140 : 0;
    case MOVE_EFFECT_COPY_STAT_CHANGES:
    case MOVE_EFFECT_SWAP_STAT_CHANGES:
        return TotalBoosts(ctx, v->foe) - TotalBoosts(ctx, v->me) >= 2 ? 130 : 0;
    case MOVE_EFFECT_PASS_STATS_AND_STATUS:
        return v->alliesLeft && TotalBoosts(ctx, v->me) >= 2 ? 90 : 5;
    case MOVE_EFFECT_SHED_TAIL:
        return v->alliesLeft && mon->hp * 2 > (int)mon->maxhp + 1 ? 85 : 0;
    case MOVE_EFFECT_CRIT_UP_2:
        return mon->condition2 & STATUS2_FOCUS_ENERGY ? 0 : longFight ? 60 : 15;
    case MOVE_EFFECT_NEXT_ATTACK_ALWAYS_HITS:
    case MOVE_EFFECT_LASER_FOCUS:
        return 15;
    case MOVE_EFFECT_RANDOM_STAT_UP_2:
        return longFight ? 60 : 15;

    // --- the rest
    case MOVE_EFFECT_KO_MON_THAT_DEFEATED_USER:
        return v->dying && v->faster ? 125 : 10;
    case MOVE_EFFECT_REMOVE_ALL_PP_ON_DEFEAT:
        return v->dying && v->faster ? 30 : 0;
    case MOVE_EFFECT_SWITCH_HELD_ITEMS:
        return IsChoiceItem(hold) || hold == HOLD_EFFECT_PSN_USER || hold == HOLD_EFFECT_BRN_USER ? 105 : mon->item == ITEM_NONE && foe->item != ITEM_NONE ? 60 : 5;
    case MOVE_EFFECT_TRANSFORM:
        return CheckSubstitute(ctx, v->foe) ? 0 : 140;
    case MOVE_EFFECT_USE_RANDOM_LEARNED_MOVE_SLEEP:
        return (mon->condition & STATUS_SLEEP) > 1 ? 140 : 0;
    case MOVE_EFFECT_CALL_RANDOM_MOVE:
    case MOVE_EFFECT_USE_RANDOM_ALLY_MOVE:
    case MOVE_EFFECT_NATURE_POWER:
        return 50;
    case MOVE_EFFECT_COPY_MOVE:
    case MOVE_EFFECT_USE_LAST_USED_MOVE:
    case MOVE_EFFECT_USE_MOVE_FIRST:
    case MOVE_EFFECT_COPY_MOVE_FOR_BATTLE:
        return lastFoeMove ? 40 : 0;
    case MOVE_EFFECT_GIVE_GROUND_IMMUNITY:
        return !mon->moveeffect.magnetRiseTurns && IsClientGrounded(ctx, v->me) && HasType(ctx, v->foe, TYPE_GROUND) ? 85 : 0;
    case MOVE_EFFECT_BOOST_ALLY_POWER_BY_50_PERCENT:
    case MOVE_EFFECT_COACHING:
    case MOVE_EFFECT_DECORATE:
        return ally ? 55 : 0;
    case MOVE_EFFECT_MAKE_GLOBAL_TARGET:
        return ally && !v->dying ? 50 : 0;
    case MOVE_EFFECT_TRANSFER_STATUS:
        return (mon->condition & STATUS_ALL) && !IsStatusBlocked(v, STATUS_POISON) ? 90 : 0;
    case MOVE_EFFECT_MAGIC_COAT:
    case MOVE_EFFECT_STEAL_STATUS_MOVE:
        return foeUsedStatus ? 40 : 5;
    case MOVE_EFFECT_HIT: // moves that are not made
    case MOVE_EFFECT_DO_NOTHING:
    case MOVE_EFFECT_CELEBRATE:
    case MOVE_EFFECT_INSTRUCT:
        return 0;
    // custom moves
    case MOVE_EFFECT_TAR_SHOT:
        return ScoreStatDrop(v, STAT_SPEED, 1) + (!ctx->moveConditionsFlags[v->foe].tarShot && HasDamagingType(v, TYPE_FIRE) && longFight ? 50 : 0);
    case MOVE_EFFECT_COURT_CHANGE: {
        u32 bad = SIDE_STATUS_STEALTH_ROCK | SIDE_STATUS_SPIKES | SIDE_STATUS_STICKY_WEB | SIDE_STATUS_TOXIC_SPIKES;
        u32 good = SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHT_SCREEN | SIDE_STATUS_AURORA_VEIL;
        int score = (mine & bad ? 50 : 0) + (theirs & good ? 50 : 0) - (theirs & bad ? 60 : 0) - (mine & good ? 60 : 0);
        return Max(0, score);
    }
    case MOVE_EFFECT_JUNGLE_HEALING:
        return ScoreHeal(v, 25, TRUE) + (mon->condition & STATUS_ALL ? 50 : 0);
    case MOVE_EFFECT_FLORAL_HEALING:
        return ScoreHeal(v, HasTerrain(ctx, GRASSY_TERRAIN) ? 66 : 50, TRUE);
    case MOVE_EFFECT_PURIFY:
        return foe->condition & STATUS_ALL ? ScoreHeal(v, 50, TRUE) * 2 / 3 : 0;
    case MOVE_EFFECT_DOODLE:
    case MOVE_EFFECT_REFLECT_TYPE:
        return longFight ? 15 : 0;
    case MOVE_EFFECT_TEATIME:
        return IS_ITEM_BERRY(mon->item) && HpPercent(ctx, v->me) < 50 ? 50 : 0;
    case MOVE_EFFECT_REVIVAL_BLESSING: {
        for (int i = 0; i < Battle_GetClientPartySize(v->bsys, v->me); i++) {
            struct PartyPokemon *pp = Battle_GetClientPartyMon(v->bsys, v->me, i);
            if (GetMonData(pp, MON_DATA_MAXHP, NULL) && !GetMonData(pp, MON_DATA_HP, NULL)) {
                return v->dying && !v->faster ? 20 : 125;
            }
        }
        return 0;
    }
    case MOVE_EFFECT_TOPSY_TURVY:
        return Max(0, TotalBoosts(ctx, v->foe)) * 60;
    case MOVE_EFFECT_CORROSIVE_GAS:
        return foe->item != ITEM_NONE && longFight ? 45 : 0;
    case MOVE_EFFECT_DRAGON_CHEER:
        return (mon->condition2 & STATUS2_FOCUS_ENERGY) || ctx->moveConditionsFlags[v->me].dragonCheer ? 0 : longFight ? 45 : 15;
    case MOVE_EFFECT_CHILLY_RECEPTION:
        return v->alliesLeft ? (weather & FIELD_CONDITION_SNOW_ALL ? 35 : 55) : 10;
    case MOVE_EFFECT_FLEE_FROM_WILD_BATTLE:
    case MOVE_EFFECT_LEARN_MOVE_PERMANENT:
    case MOVE_EFFECT_AFTER_YOU:
    case MOVE_EFFECT_QUASH:
    case MOVE_EFFECT_GIVE_HELD_ITEM:
        return 0;
    default:
        return 20;
    }
}

static int ScoreAttack(AIView *v, int slot)
{
    struct BattleStruct *ctx = v->ctx;
    struct BattlePokemon *mon = &ctx->battlemon[v->me];
    struct BattlePokemon *foe = &ctx->battlemon[v->foe];
    int move = mon->move[slot];
    int effect = ctx->moveTbl[move].effect;
    int chance = ctx->moveTbl[move].secondaryEffectChance;
    int ability = GetBattlerAbility(ctx, v->me);
    int foeAbility = GetBattlerAbility(ctx, v->foe);
    int damage = v->dmg[slot];
    int hpPercent = HpPercent(ctx, v->me);
    int bonus = 0;
    BOOL recoilSafe = ability == ABILITY_ROCK_HEAD || ability == ABILITY_MAGIC_GUARD;
    BOOL suicide = effect == MOVE_EFFECT_HALVE_DEFENSE || effect == MOVE_EFFECT_FINAL_GAMBIT;
    BOOL charge = NeedsCharge(v->bsys, ctx, v->me, effect);

    switch (effect) {
    case MOVE_EFFECT_COUNTER:
    case MOVE_EFFECT_MIRROR_COAT:
    case MOVE_EFFECT_METAL_BURST:
        if (v->dying || v->foeSleep || (effect == MOVE_EFFECT_COUNTER && !v->threatPhysical) || (effect == MOVE_EFFECT_MIRROR_COAT && v->threatPhysical)) {
            return 0;
        }
        return Min(100, v->threat * 2 * 100 / Max(1, foe->hp)) * 7 / 10;
    case MOVE_EFFECT_BIDE:
        return 10;
    default:
        break;
    }
    if (damage <= 0) {
        return 0;
    }

    // moves that need something first
    switch (effect) {
    case MOVE_EFFECT_ALWAYS_FLINCH_FIRST_TURN_ONLY:
    case MOVE_EFFECT_FIRST_TURN_ONLY:
        if (!BattlerFirstTurnOut(ctx, v->me)) {
            return 0;
        }
        break;
    case MOVE_EFFECT_RECOVER_DAMAGE_SLEEP:
        if (!(foe->condition & STATUS_SLEEP) && foeAbility != ABILITY_COMATOSE) {
            return 0;
        }
        break;
    case MOVE_EFFECT_DAMAGE_WHILE_ASLEEP:
        if ((mon->condition & STATUS_SLEEP) <= 1) {
            return 0;
        }
        bonus += 60;
        break;
    case MOVE_EFFECT_SPIT_UP:
        if (mon->moveeffect.stockpileCount == 0) {
            return 0;
        }
        break;
    case MOVE_EFFECT_FLING:
    case MOVE_EFFECT_NATURAL_GIFT:
        if (mon->item == ITEM_NONE) {
            return 0;
        }
        break;
    case MOVE_EFFECT_POLTERGEIST:
        if (foe->item == ITEM_NONE) {
            return 0;
        }
        break;
    case MOVE_EFFECT_REMOVE_USER_FIRE_TYPE_HIT:
        if (!HasType(ctx, v->me, TYPE_FIRE)) {
            return 0;
        }
        break;
    case MOVE_EFFECT_REMOVE_USER_ELECTRIC_TYPE_HIT:
        if (!HasType(ctx, v->me, TYPE_ELECTRIC)) {
            return 0;
        }
        break;
    case MOVE_EFFECT_BELCH:
        if (!ctx->onceOnlyMoveConditionFlags[SanitizeClientForTeamAccess(v->bsys, v->me)][ctx->sel_mons_no[v->me]].berryEatenAndCanBelch) {
            return 0;
        }
        break;
    case MOVE_EFFECT_HIT_IN_3_TURNS:
        if (ctx->fcc.future_prediction_count[v->foe]) {
            return 0;
        }
        return Min(100, damage * 100 / foe->hp) * 6 / 10;
    case MOVE_EFFECT_FAIL_IF_NOT_USED_ALL_OTHER_MOVES: {
        int moves = 0;
        for (int i = 0; i < 4; i++) {
            moves += mon->move[i] != MOVE_NONE;
        }
        if ((int)mon->moveeffect.lastResortCount < moves - 1) {
            return 0;
        }
        break;
    }
    default:
        break;
    }

    if (CheckSubstitute(ctx, v->foe) && !IsMoveSoundBased(move) && ability != ABILITY_INFILTRATOR) {
        damage = Min(damage, foe->moveeffect.substituteHp);
    }

    if (move == MOVE_SHELL_TRAP && !v->foeSleep && ctx->waza_no_old[v->foe] && GetMoveSplit(ctx, ctx->waza_no_old[v->foe]) != SPLIT_STATUS) {
        damage *= 2; // the foe will most likely hit first
    }

    int low = damage * 85 / AI_ROLL;
    int score = Min(100, damage * 100 / foe->hp);
    BOOL ko = low >= foe->hp;
    BOOL maybeKo = damage * 100 / AI_ROLL >= foe->hp;
    BOOL last = v->foesLeft == 0;

    if (suicide) {
        if (v->alliesLeft == 0 && !(last && ko)) {
            return 1;
        }
        if (!ko && hpPercent > 35 && !v->dying) {
            return score / 4;
        }
        score = score * 8 / 10;
    }
    if (charge) {
        score = score * (effect == MOVE_EFFECT_FLY || effect == MOVE_EFFECT_DIG || effect == MOVE_EFFECT_DIVE || effect == MOVE_EFFECT_BOUNCE || effect == MOVE_EFFECT_SHADOW_FORCE ? 6 : 5) / 10;
        ko = maybeKo = FALSE;
    }
    if (effect == MOVE_EFFECT_HIT_LAST_WHIFF_IF_HIT && !v->foeSleep && !CheckSubstitute(ctx, v->me)) {
        return score / 5;
    }
    if (move == MOVE_SHELL_TRAP) { // it always moves last
        if (v->dying) {
            return score / 5;
        }
        score = score * 9 / 10;
    }
    if (move == MOVE_UPPER_HAND) { // custom: only works on a priority attack
        int lastFoeMove = ctx->waza_no_old[v->foe];
        if (v->foeSleep || !lastFoeMove || ctx->moveTbl[lastFoeMove].priority <= 0 || ctx->moveTbl[lastFoeMove].split == SPLIT_STATUS) {
            return 0;
        }
        score = score * 8 / 10;
        ko = maybeKo = FALSE;
    }
    if (effect == MOVE_EFFECT_HIT_FIRST_IF_TARGET_ATTACKING) {
        int lastFoeMove = ctx->waza_no_old[v->foe];
        if (v->foeSleep) {
            return 0;
        }
        if (lastFoeMove && !BattlerFirstTurnOut(ctx, v->foe) && GetMoveSplit(ctx, lastFoeMove) == SPLIT_STATUS) {
            score = score / 2;
            ko = maybeKo = FALSE;
        } else {
            score = score * 9 / 10;
        }
    }
    if (effect == MOVE_EFFECT_RECHARGE_AFTER && !(ko && last)) {
        score = ko ? score : score * 6 / 10;
        bonus -= 25;
    }

    if (ko) {
        score = 200;
        if (v->prio[slot] > 0 && (!v->faster || v->dying)) {
            bonus += 25;
        }
    } else if (maybeKo) {
        score = 130;
    } else if (v->foeResid > 0 && damage + v->foeResid >= foe->hp) {
        score = 125;
    }

    // what else the move does
    if (!ko) {
        BOOL secondary = ability != ABILITY_SHEER_FORCE && foeAbility != ABILITY_SHIELD_DUST && HeldItemHoldEffectGet(ctx, v->foe) != HOLD_EFFECT_PREVENT_SECONDARY_EFFECTS
            && !CheckSubstitute(ctx, v->foe);
        if (ability == ABILITY_SERENE_GRACE) {
            chance = Min(100, chance * 2);
        }
        switch (effect) {
        case MOVE_EFFECT_ALWAYS_FLINCH_FIRST_TURN_ONLY:
            bonus += foeAbility == ABILITY_INNER_FOCUS || foeAbility == ABILITY_SHIELD_DUST || ability == ABILITY_SHEER_FORCE ? 0 : 95; // a free hit
            break;
        case MOVE_EFFECT_LOWER_SPEED_HIT:
        case MOVE_EFFECT_SYRUP_BOMB:
            bonus += secondary && !v->faster ? chance / 6 : 0;
            break;
        case MOVE_EFFECT_FLINCH_HIT:
        case MOVE_EFFECT_FLINCH_MINIMIZE_DOUBLE_HIT:
        case MOVE_EFFECT_HIGH_CRITICAL_FLINCH_HIT:
        case MOVE_EFFECT_HIT_TWICE_AND_FLINCH:
            bonus += secondary && v->faster && foeAbility != ABILITY_INNER_FOCUS ? chance / 4 : 0;
            break;
        case MOVE_EFFECT_BURN_HIT:
        case MOVE_EFFECT_THAW_AND_BURN_HIT:
        case MOVE_EFFECT_HIGH_CRITICAL_BURN_HIT:
            bonus += secondary && !IsStatusBlocked(v, STATUS_BURN) ? chance / (v->threatPhysical ? 3 : 6) : 0;
            break;
        case MOVE_EFFECT_PARALYZE_HIT:
        case MOVE_EFFECT_THUNDER:
            bonus += secondary && !IsStatusBlocked(v, STATUS_PARALYSIS) ? chance / (v->faster ? 6 : 3) : 0;
            break;
        case MOVE_EFFECT_POISON_HIT:
        case MOVE_EFFECT_BADLY_POISON_HIT:
        case MOVE_EFFECT_POISON_HIT_DOUBLE_POWER_ON_POISONED:
        case MOVE_EFFECT_HIGH_CRITICAL_POISON_HIT:
            bonus += secondary && !IsStatusBlocked(v, STATUS_POISON) ? chance / 6 : 0;
            break;
        case MOVE_EFFECT_FREEZE_HIT:
        case MOVE_EFFECT_BLIZZARD:
            bonus += secondary && foe->condition == 0 && !HasType(ctx, v->foe, TYPE_ICE) ? chance / (v->threatPhysical ? 6 : 3) : 0;
            break;
        case MOVE_EFFECT_RAISE_ATTACK_HIT:
        case MOVE_EFFECT_RAISE_SP_ATK_HIT:
        case MOVE_EFFECT_RAISE_ALL_STATS_HIT:
            bonus += ability != ABILITY_SHEER_FORCE && !v->dying && TotalBoosts(ctx, v->me) < 6 ? chance / 5 : 0;
            break;
        case MOVE_EFFECT_RAISE_SPEED_HIT:
        case MOVE_EFFECT_HIGH_CRITICAL_RAISE_SPEED_HIT:
            bonus += ability != ABILITY_SHEER_FORCE && !v->faster && !v->dying ? chance / 5 : 0;
            break;
        case MOVE_EFFECT_REMOVE_HELD_ITEM:
        case MOVE_EFFECT_STEAL_HELD_ITEM:
            bonus += foe->item != ITEM_NONE ? 10 : 0;
            break;
        case MOVE_EFFECT_SWITCH_HIT:
            bonus += v->alliesLeft ? 8 : 0;
            break;
        case MOVE_EFFECT_REMOVE_SCREENS:
            bonus += ctx->side_condition[v->foeSide] & (SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHT_SCREEN | SIDE_STATUS_AURORA_VEIL) ? 30 : 0;
            break;
        case MOVE_EFFECT_REMOVE_HAZARDS_AND_BINDING:
        case MOVE_EFFECT_MORTAL_SPIN:
            bonus += v->alliesLeft && (ctx->side_condition[v->mySide] & (SIDE_STATUS_STEALTH_ROCK | SIDE_STATUS_SPIKES | SIDE_STATUS_STICKY_WEB | SIDE_STATUS_TOXIC_SPIKES)) ? 45 : 0;
            break;
        case MOVE_EFFECT_STEALTH_ROCK_HIT:
            bonus += v->foesLeft && !(ctx->side_condition[v->foeSide] & SIDE_STATUS_STEALTH_ROCK) ? 30 : 0;
            break;
        case MOVE_EFFECT_SET_SPIKES_HIT:
            bonus += v->foesLeft && ctx->scw[v->foeSide].spikesLayers < 3 ? 20 : 0;
            break;
        case MOVE_EFFECT_RESET_STAT_CHANGES_HIT:
        case MOVE_EFFECT_CLEAR_SMOG:
        case MOVE_EFFECT_FORCE_SWITCH_HIT:
            bonus += Max(0, TotalBoosts(ctx, v->foe)) * 25;
            break;
        case MOVE_EFFECT_SALT_CURE:
            bonus += secondary && !ctx->moveConditionsFlags[v->foe].saltCured ? 25 : 0;
            break;
        case MOVE_EFFECT_TRIPLE_ARROWS:
            bonus += secondary ? 15 : 0;
            break;
        case MOVE_EFFECT_ORDER_UP:
            bonus += 5;
            break;
        case MOVE_EFFECT_BIND_HIT:
        case MOVE_EFFECT_WHIRLPOOL:
            bonus += ctx->binding_turns[v->foe] ? 0 : 15;
            break;
        case MOVE_EFFECT_LEECH_SEED_HIT:
            bonus += 25;
            break;
        default:
            break;
        }
    }
    switch (effect) {
    case MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT:
    case MOVE_EFFECT_RECOVER_FULL_DAMAGE_DEALT:
    case MOVE_EFFECT_RECOVER_THREE_QUARTERS_DAMAGE_DEALT:
    case MOVE_EFFECT_RECOVER_HALF_DAMAGE_DEALT_BURN_HIT:
    case MOVE_EFFECT_RECOVER_DAMAGE_SLEEP:
        bonus += foeAbility == ABILITY_LIQUID_OOZE ? -30 : (100 - hpPercent) / 4;
        break;
    case MOVE_EFFECT_RECOIL_QUARTER:
    case MOVE_EFFECT_RECOIL_THIRD:
    case MOVE_EFFECT_RECOIL_HALF:
    case MOVE_EFFECT_RECOIL_BURN_HIT:
    case MOVE_EFFECT_RECOIL_PARALYZE_HIT:
        if (!recoilSafe) {
            int part = effect == MOVE_EFFECT_RECOIL_HALF ? 2 : effect == MOVE_EFFECT_RECOIL_QUARTER ? 4 : 3;
            int recoil = Min(damage, foe->hp) / part;
            bonus -= recoil >= mon->hp ? (last && ko ? 10 : 60) : recoil * 20 / (int)mon->maxhp + 3;
        }
        break;
    case MOVE_EFFECT_STEEL_BEAM:
    case MOVE_EFFECT_RECOIL_HALF_MAX_HP:
        if (!recoilSafe) {
            bonus -= hpPercent <= 50 ? 50 : 20;
        }
        break;
    case MOVE_EFFECT_USER_ATK_DEF_DOWN_HIT:
    case MOVE_EFFECT_USER_SP_ATK_DOWN_2:
    case MOVE_EFFECT_USER_DEF_SP_DEF_DOWN_HIT:
    case MOVE_EFFECT_USER_DEF_SP_DEF_SPEED_DOWN_HIT:
    case MOVE_EFFECT_USER_SPEED_DOWN_HIT:
    case MOVE_EFFECT_USER_SPEED_DOWN_2_HIT:
    case MOVE_EFFECT_USER_DEF_DOWN_HIT:
    case MOVE_EFFECT_MAKE_IT_RAIN:
        bonus += ability == ABILITY_CONTRARY ? 30 : -6;
        break;
    case MOVE_EFFECT_CRASH_ON_MISS:
    case MOVE_EFFECT_CONFUSE_HIT_CRASH_ON_MISS:
        bonus -= 5;
        break;
    case MOVE_EFFECT_CONTINUE_AND_CONFUSE_SELF:
        bonus -= ko && !last ? 12 : 4;
        break;
    default:
        break;
    }

    // a miss costs the turn, and twice as much if the foe wins the next one
    int acc = v->acc[slot];
    score = (score + bonus) * acc / 100;
    if (acc < 100 && ko && v->dying) {
        score -= 10;
    }
    return Max(1, score);
}

static int ScoreMove(AIView *v, int slot)
{
    struct BattleStruct *ctx = v->ctx;
    int move = ctx->battlemon[v->me].move[slot];
    BOOL status = GetMoveSplit(ctx, move) == SPLIT_STATUS;
    int score = status ? ScoreStatus(v, slot) : ScoreAttack(v, slot);

    if (status && IsChoiceItem(HeldItemHoldEffectGet(ctx, v->me)) && ctx->moveTbl[move].effect != MOVE_EFFECT_SWITCH_HELD_ITEMS) {
        score /= 4;
    }
    if (!ActsInTime(v, slot)) {
        score = score * 3 / 10;
    }
    return score;
}

static void RememberMoves(struct BattleSystem *bsys, struct BattleStruct *ctx, int me)
{
    if (ctx->total_turn == 0) {
        for (int i = 0; i < 2 * 6 * 4; i++) {
            ((u16 *)sShared->seenMoves)[i] = MOVE_NONE;
        }
        for (int i = 0; i < CLIENT_MAX; i++) {
            sShared->lastSwitch[i] = 0;
            sShared->switches[i] = 0;
            sShared->moveTurn[i] = 0;
        }
        return;
    }
    for (int foe = 0; foe < (int)BattleWorkClientSetMaxGet(bsys); foe++) {
        int move = ctx->waza_no_old[foe];
        if ((foe & 1) == (me & 1) || move == MOVE_NONE || ctx->battlemon[foe].hp == 0 || (ctx->battlemon[foe].condition2 & STATUS2_TRANSFORM)) {
            continue;
        }
        u16 *seen = SeenMoves(bsys, ctx, foe);
        for (int i = 0; i < 4; i++) {
            if (ctx->battlemon[foe].move[i] == move) { // its own move, not one that Metronome picked or the last one's
                for (int j = 0; j < 4 && seen[j] != move; j++) {
                    if (seen[j] == MOVE_NONE) {
                        seen[j] = move;
                        break;
                    }
                }
                break;
            }
        }
    }
}

static int ChooseMove(struct BattleSystem *bsys, struct BattleStruct *ctx, int me)
{
    int bestScore = -1, bestSlot = -1, bestTarget = BATTLER_NONE;
    int battlers = BattleWorkClientSetMaxGet(bsys);
    u32 blocked = StruggleCheck(bsys, ctx, me, 0, ~0);
    BOOL doubles = (BattleTypeGet(bsys) & BATTLE_TYPE_DOUBLES) != 0;
    int ally = BATTLER_ALLY(me);
    int spread[4] = { 0, 0, 0, 0 };
    AIView v;

    RememberMoves(bsys, ctx, me);

    for (int foe = 0; foe < battlers; foe++) {
        if ((foe & 1) == (me & 1) || ctx->battlemon[foe].hp == 0) {
            continue;
        }
        LoadView(&v, bsys, ctx, me, foe, blocked);
        if (doubles && ctx->battlemon[BATTLER_ALLY(foe)].hp) { // the other one can hit me too
            BOOL physical;
            int prio;
            v.threat += GetThreat(bsys, ctx, BATTLER_ALLY(foe), me, &physical, &prio) / 2;
            v.dying = v.foeSleep == 0 && v.threat * 100 / AI_ROLL >= ctx->battlemon[me].hp;
        }
        for (int i = 0; i < 4; i++) {
            int move = ctx->battlemon[me].move[i];
            if (move == MOVE_NONE || (blocked & (1 << i))) {
                continue;
            }
            int score = ScoreMove(&v, i);
            int range = ctx->moveTbl[move].target;

            if (doubles && GetMoveSplit(ctx, move) != SPLIT_STATUS && (range & (RANGE_ADJACENT_OPPONENTS | RANGE_ALL_ADJACENT))) {
                int own = score;
                score += spread[i];
                spread[i] = own;
                if ((range & RANGE_ALL_ADJACENT) && ctx->battlemon[ally].hp) {
                    int hurt = CalcDamage(bsys, ctx, me, ally, move);
                    score -= Min(150, hurt * 150 / ctx->battlemon[ally].hp);
                }
            }
            if (score > 0) {
                score += BattleRand(bsys) % 6; // close calls are not always the same
            }
            if (score > bestScore) {
                bestScore = score;
                bestSlot = i;
                bestTarget = foe;
            }
        }
    }
    if (bestSlot < 0) {
        return -1;
    }

    int move = ctx->battlemon[me].move[bestSlot];
    if (ctx->moveTbl[move].target == RANGE_SINGLE_TARGET_USER_SIDE || (move == MOVE_CURSE && !HasType(ctx, me, TYPE_GHOST))) {
        bestTarget = me;
    }
    ctx->aiWorkTable.ai_dir_select_client[me] = bestTarget;
    return bestSlot;
}

// put a Pokemon from the party in the battler's place to see how it would do
static void LoadPartyMon(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler, int slot)
{
    struct PartyPokemon *mon = BattleWorkPokemonParamGet(bsys, battler, slot);
    struct BattlePokemon *b = &ctx->battlemon[battler];
    u8 *raw = (u8 *)b;

    for (u32 i = 0; i < sizeof(struct BattlePokemon); i++) {
        raw[i] = 0;
    }
    b->species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    b->attack = GetMonData(mon, MON_DATA_ATTACK, NULL);
    b->defense = GetMonData(mon, MON_DATA_DEFENSE, NULL);
    b->speed = GetMonData(mon, MON_DATA_SPEED, NULL);
    b->spatk = GetMonData(mon, MON_DATA_SPECIAL_ATTACK, NULL);
    b->spdef = GetMonData(mon, MON_DATA_SPECIAL_DEFENSE, NULL);
    for (int i = 0; i < 4; i++) {
        b->move[i] = GetMonData(mon, MON_DATA_MOVE1 + i, NULL);
        b->pp[i] = GetMonData(mon, MON_DATA_MOVE1PP + i, NULL);
    }
    for (int i = 0; i < 8; i++) {
        b->states[i] = 6;
    }
    b->weight = 500;
    b->type1 = GetMonData(mon, MON_DATA_TYPE_1, NULL);
    b->type2 = GetMonData(mon, MON_DATA_TYPE_2, NULL);
    b->type3 = TYPE_TYPELESS;
    b->form_no = GetMonData(mon, MON_DATA_FORM, NULL);
    b->level = GetMonData(mon, MON_DATA_LEVEL, NULL);
    b->friendship = GetMonData(mon, MON_DATA_FRIENDSHIP, NULL);
    b->hp = GetMonData(mon, MON_DATA_HP, NULL);
    b->maxhp = GetMonData(mon, MON_DATA_MAXHP, NULL);
    b->condition = GetMonData(mon, MON_DATA_STATUS, NULL);
    b->item = GetMonData(mon, MON_DATA_HELD_ITEM, NULL);
    b->ability = GetMonData(mon, MON_DATA_ABILITY, NULL);
    b->sex = GetMonData(mon, MON_DATA_GENDER, NULL);
}

static int HazardDamage(struct BattleSystem *bsys, struct BattleStruct *ctx, int battler)
{
    int side = IsClientEnemy(bsys, battler);
    u32 cond = ctx->side_condition[side];
    int maxhp = ctx->battlemon[battler].maxhp;
    int damage = 0;

    if (GetBattlerAbility(ctx, battler) == ABILITY_MAGIC_GUARD || HeldItemHoldEffectGet(ctx, battler) == HOLD_EFFECT_IGNORE_ENTRY_HAZARDS) {
        return 0;
    }
    if (cond & SIDE_STATUS_STEALTH_ROCK) {
        u32 flag = 0;
        u32 old = ctx->current_move_index;
        ctx->current_move_index = MOVE_STEALTH_ROCK;
        switch (GetTypeEffectiveness(bsys, ctx, BATTLER_OPPONENT(battler), battler, TYPE_ROCK, &flag)) {
        case TYPE_MUL_DOUBLE_SUPER_EFFECTIVE:
            damage += maxhp / 2;
            break;
        case TYPE_MUL_SUPER_EFFECTIVE:
            damage += maxhp / 4;
            break;
        case TYPE_MUL_NORMAL:
            damage += maxhp / 8;
            break;
        default:
            damage += maxhp / 16;
            break;
        }
        ctx->current_move_index = old;
    }
    if (ctx->scw[side].spikesLayers && IsClientGrounded(ctx, battler)) {
        damage += maxhp / (10 - 2 * ctx->scw[side].spikesLayers);
    }
    return damage;
}

/**
 *  @brief how good a party member is against the foe
 *
 *  @param hits how many hits it has to take first (1 when it is switched in by hand)
 *  @param move the move the foe is expected to use on the switch
 *  @return 100 to 200 = wins, 0 to 100 = loses
 */
static int ScoreSwitchIn(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, int foe, int slot, int hits, int move)
{
    struct BattlePokemon old = ctx->battlemon[me];
    int oldSlot = ctx->sel_mons_no[me];
    int turns, score = 0;
    AIView v;

    LoadPartyMon(bsys, ctx, me, slot);
    ctx->sel_mons_no[me] = slot;
    ctx->battlemon[me].hp -= HazardDamage(bsys, ctx, me);
    if (hits && ctx->battlemon[me].hp > 0) {
        BOOL physical;
        int prio;
        int hit = move ? CalcDamage(bsys, ctx, foe, me, move) : GetThreat(bsys, ctx, foe, me, &physical, &prio);
        ctx->battlemon[me].hp -= hit * 100 / AI_ROLL;
    }
    if (ctx->battlemon[me].hp > 0) {
        LoadView(&v, bsys, ctx, me, foe, 0);
        int result = PlayOut(&v, v.best, v.threat, v.faster, 0, 0, ctx->battlemon[me].hp, &turns);
        if (result > 0) {
            score = 100 + result - Min(20, turns * 3);
        } else {
            score = Max(1, 60 + result / 2);
        }
    }
    ctx->battlemon[me] = old;
    ctx->sel_mons_no[me] = oldSlot;
    return score;
}

static int FirstFoe(struct BattleSystem *bsys, struct BattleStruct *ctx, int me)
{
    int battlers = BattleWorkClientSetMaxGet(bsys);
    int start = me & 1 ? 0 : 1;
    for (int foe = start; foe < battlers; foe += 2) {
        if (ctx->battlemon[foe].hp) {
            return foe;
        }
    }
    return start;
}

// the party slot to switch to, or -1 to stay in
static int ChooseSwitch(struct BattleSystem *bsys, struct BattleStruct *ctx, int me)
{
    struct BattlePokemon *mon = &ctx->battlemon[me];
    int foe = FirstFoe(bsys, ctx, me);
    int size = BattleWorkPokeCountGet(bsys, me);
    int bestSlot = -1, bestScore = 0, turns;
    u32 blocked = StruggleCheck(bsys, ctx, me, 0, ~0);
    AIView v;

    RememberMoves(bsys, ctx, me);
    if (BattlerCantSwitch(bsys, ctx, me) || CountBench(bsys, ctx, me) == 0 || ctx->battlemon[foe].hp == 0) {
        return -1;
    }

    LoadView(&v, bsys, ctx, me, foe, blocked);
    BOOL perish = (mon->effect_of_moves & MOVE_EFFECT_FLAG_PERISH_SONG) && mon->moveeffect.perishSongTurns == 0;
    BOOL yawn = (mon->effect_of_moves & MOVE_EFFECT_FLAG_YAWN) != 0;
    BOOL useless = v.best * 100 < ctx->battlemon[foe].hp * 8; // nothing it has does real damage
    int stay = PlayOut(&v, v.best, v.threat, v.faster, 0, 0, mon->hp, &turns);
    int stayScore = stay > 0 ? 100 + stay - Min(20, turns * 3) : Max(1, 60 + stay / 2);

    if (!perish) {
        if (sShared->lastSwitch[me] && ctx->total_turn - sShared->lastSwitch[me] < 2) { // it only just came in
            return -1;
        }
        if (v.best >= ctx->battlemon[foe].hp && (v.faster || !v.dying)) {
            return -1;
        }
        if (stay > 0 && !yawn && !useless) {
            return -1;
        }
        if (TotalBoosts(ctx, me) >= 2 && !useless) {
            return -1;
        }
        if (HpPercent(ctx, me) < 20 && !useless) { // better to go down swinging than to give away a free turn
            return -1;
        }
    }

    // it expects the move that hurts the Pokemon on the field the most
    int expected = MOVE_NONE, expectedDamage = 0;
    u16 *seen = SeenMoves(bsys, ctx, foe);
    for (int i = 0; i < 4; i++) {
        int damage = seen[i] ? CalcDamage(bsys, ctx, foe, me, seen[i]) : 0;
        if (damage > expectedDamage) {
            expectedDamage = damage;
            expected = seen[i];
        }
    }

    for (int i = 0; i < size; i++) {
        if (!IsPartySlotFree(bsys, ctx, me, i)) {
            continue;
        }
        int score = ScoreSwitchIn(bsys, ctx, me, foe, i, v.foeSleep ? 0 : 1, expected);
        if (i == size - 1) {
            score -= 25;
        }
        if (score > bestScore) {
            bestScore = score;
            bestSlot = i;
        }
    }
    if (bestSlot < 0) {
        return -1;
    }
    if (!perish) {
        int need = (useless ? 25 : yawn ? 30 : 55) + sShared->switches[me] * 10; // no endless switching
        if (bestScore < 100 || bestScore < stayScore + need || BattleRand(bsys) % 5 == 0) {
            return -1;
        }
    }
    sShared->lastSwitch[me] = ctx->total_turn + 1;
    sShared->switches[me]++;
    return bestSlot;
}

// after a knockout: who comes in next. 6 if there is nobody
static int ChooseReplacement(struct BattleSystem *bsys, struct BattleStruct *ctx, int me, BOOL smart)
{
    int foe = FirstFoe(bsys, ctx, me);
    int size = BattleWorkPokeCountGet(bsys, me);
    int bestSlot = 6, bestScore = -100;

    RememberMoves(bsys, ctx, me);
    for (int i = 0; i < size; i++) {
        if (!IsPartySlotFree(bsys, ctx, me, i)) {
            continue;
        }
        int score = 0;
        if (smart) {
            score = ScoreSwitchIn(bsys, ctx, me, foe, i, 0, MOVE_NONE);
            if (i == size - 1) { // the ace waits for the end, unless it is clearly the best one
                score -= 25;
            }
        } else {
            struct BattlePokemon old = ctx->battlemon[me];
            LoadPartyMon(bsys, ctx, me, i);
            score = BestRepeat(bsys, ctx, me, foe, 0);
            ctx->battlemon[me] = old;
        }
        if (score > bestScore) {
            bestScore = score;
            bestSlot = i;
        }
    }
    return bestSlot;
}

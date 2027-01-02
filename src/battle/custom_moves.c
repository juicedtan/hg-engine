#include "config.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_message_constants.h"
#include "constants/battle_script_constants.h"
#include "constants/item.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "battle.h"
#include "pokemon.h"

// custom: the parts of the newer moves that the battle scripts can't do on their own.
// Script side: MoveCode MOVE_CODE_X, label. It jumps to the label when there is nothing to do.

#define MSG_TAR_SHOT      1878
#define MSG_COURT_CHANGE  1881
#define MSG_TOPSY_TURVY   1884
#define MSG_CORROSIVE_GAS 1887
#define MSG_REFLECT_TYPE  1890
#define MSG_REVIVED       1893
#define MSG_ATE_ITEM      1896

u32 EatBerryNow(void *bsys, struct BattleStruct *ctx, int battler);

static BOOL IsFixedAbility(int ability)
{
    static const u16 fixed[] = {
        ABILITY_MULTITYPE, ABILITY_ZEN_MODE, ABILITY_STANCE_CHANGE, ABILITY_SCHOOLING, ABILITY_COMATOSE, ABILITY_SHIELDS_DOWN,
        ABILITY_DISGUISE, ABILITY_RKS_SYSTEM, ABILITY_BATTLE_BOND, ABILITY_POWER_CONSTRUCT, ABILITY_ICE_FACE, ABILITY_GULP_MISSILE,
        ABILITY_AS_ONE_GLASTRIER, ABILITY_AS_ONE_SPECTRIER, ABILITY_ZERO_TO_HERO, ABILITY_COMMANDER, ABILITY_PROTOSYNTHESIS, ABILITY_QUARK_DRIVE
    };
    for (u32 i = 0; i < NELEMS(fixed); i++) {
        if (fixed[i] == ability) {
            return TRUE;
        }
    }
    return FALSE;
}

static void Buffer(struct BattleStruct *ctx, int id, int nickname)
{
    ctx->mp.id = id;
    ctx->mp.tag = TAG_NICKNAME;
    ctx->mp.param[0] = nickname;
}

static void SwapU32(u32 *a, u32 *b, u32 mask)
{
    u32 diff = (*a ^ *b) & mask;
    *a ^= diff;
    *b ^= diff;
}

static void CourtChange(struct BattleStruct *ctx)
{
    struct side_condition_work *a = &ctx->scw[0], *b = &ctx->scw[1], t = *a;

    SwapU32(&ctx->side_condition[0], &ctx->side_condition[1],
        SIDE_STATUS_REFLECT | SIDE_STATUS_LIGHT_SCREEN | SIDE_STATUS_SPIKES | SIDE_STATUS_SAFEGUARD | SIDE_STATUS_MIST
            | SIDE_STATUS_STEALTH_ROCK | SIDE_STATUS_TOXIC_SPIKES | SIDE_STATUS_STICKY_WEB | SIDE_STATUS_AURORA_VEIL);
#define SWAP(field)       a->field = b->field, b->field = t.field
#define SWAP_OWNER(field) a->field = b->field ^ 1, b->field = t.field ^ 1
    SWAP_OWNER(reflectBattler);
    SWAP(reflectCount);
    SWAP_OWNER(lightScreenBattler);
    SWAP(lightScreenCount);
    SWAP_OWNER(mistBattler);
    SWAP(mistCount);
    SWAP_OWNER(safeguardBattler);
    SWAP(safeguardCount);
    SWAP_OWNER(auroraVeilBattler);
    SWAP(auroraVeilCount);
    SWAP(spikesLayers);
    SWAP(toxicSpikesLayers);
#undef SWAP
#undef SWAP_OWNER
    for (int i = 0; i < NUM_HAZARD_IDX; i++) {
        u8 hazard = ctx->entryHazardQueue[0][i];
        ctx->entryHazardQueue[0][i] = ctx->entryHazardQueue[1][i];
        ctx->entryHazardQueue[1][i] = hazard;
    }
    u8 wind = ctx->tailwindCount[0];
    ctx->tailwindCount[0] = ctx->tailwindCount[1];
    ctx->tailwindCount[1] = wind;
}

// Order Up: what a Tatsugiri that can still fight raises, by its form. 0 without one
static int TatsugiriBoost(void *bsys, struct BattleStruct *ctx)
{
    static const u8 boosts[] = { MOVE_SUBSCRIPT_PTR_ATTACK_UP_1_STAGE, MOVE_SUBSCRIPT_PTR_DEFENSE_UP_1_STAGE, MOVE_SUBSCRIPT_PTR_SPEED_UP_1_STAGE };

    for (int i = 0; i < Battle_GetClientPartySize(bsys, ctx->attack_client); i++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(bsys, ctx->attack_client, i);
        if (GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL) == SPECIES_TATSUGIRI && GetMonData(mon, MON_DATA_HP, NULL)) {
            int form = GetMonData(mon, MON_DATA_FORM, NULL) % 3;
            return ctx->battlemon[ctx->attack_client].states[STAT_ATTACK + form] < 12 ? boosts[form] : 0;
        }
    }
    return 0;
}

static BOOL ReviveFirstFainted(void *bsys, struct BattleStruct *ctx)
{
    int me = ctx->attack_client;

    for (int i = 0; i < Battle_GetClientPartySize(bsys, me); i++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(bsys, me, i);
        int species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL);
        if (species == SPECIES_NONE || species == SPECIES_EGG || GetMonData(mon, MON_DATA_HP, NULL) || i == ctx->sel_mons_no[me]) {
            continue;
        }
        u32 hp = GetMonData(mon, MON_DATA_MAXHP, NULL) / 2, none = 0;
        hp = hp ? hp : 1;
        SetMonData(mon, MON_DATA_HP, &hp);
        SetMonData(mon, MON_DATA_STATUS, &none);
        Buffer(ctx, MSG_REVIVED, me | (i << 8));
        return TRUE;
    }
    return FALSE;
}

static BOOL HasBerry(struct BattleStruct *ctx, int battler)
{
    return ctx->battlemon[battler].hp && IS_ITEM_BERRY(ctx->battlemon[battler].item)
        && !(ctx->battlemon[battler].effect_of_moves & MOVE_EFFECT_FLAG_SEMI_INVULNERABLE);
}

static BOOL RunMoveCode(void *bsys, struct BattleStruct *ctx, int which)
{
    int me = ctx->attack_client, foe = ctx->defence_client, max = BattleWorkClientSetMaxGet(bsys), i;
    struct BattlePokemon *mon = &ctx->battlemon[me], *target = &ctx->battlemon[foe];
    BOOL doubles = (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES)) != 0;
    u8 *teatime = &ctx->padding_3173[0]; // who is next to eat

    switch (which) {
    case MOVE_CODE_TAR_SHOT:
        if (ctx->moveConditionsFlags[foe].tarShot || target->hp == 0) {
            return FALSE;
        }
        ctx->moveConditionsFlags[foe].tarShot = TRUE;
        Buffer(ctx, MSG_TAR_SHOT, CreateNicknameTag(ctx, foe));
        return TRUE;

    case MOVE_CODE_EERIE_SPELL:
        for (i = 0; i < 4; i++) {
            if (target->move[i] && target->move[i] == ctx->waza_no_old[foe] && target->pp[i]) {
                ctx->waza_work = target->move[i];
                ctx->msg_work = target->pp[i] < 3 ? target->pp[i] : 3;
                target->pp[i] -= ctx->msg_work;
                CopyBattleMonToPartyMon(bsys, ctx, foe);
                return TRUE;
            }
        }
        return FALSE;

    case MOVE_CODE_COURT_CHANGE:
        CourtChange(ctx);
        Buffer(ctx, MSG_COURT_CHANGE, CreateNicknameTag(ctx, me));
        return TRUE;

    case MOVE_CODE_ORDER_UP:
        i = mon->hp ? TatsugiriBoost(bsys, ctx) : 0;
        if (i) {
            ctx->addeffect_param = i;
        }
        return i != 0;

    case MOVE_CODE_CORE_ENFORCER:
        for (i = 0; i < max; i++) {
            if (ctx->executionOrder[i] == foe) {
                break;
            }
        }
        return ctx->executionIndex > i && !IsFixedAbility(target->ability) && target->item != ITEM_ABILITY_SHIELD
            && !(target->effect_of_moves & MOVE_EFFECT_FLAG_ABILITY_SUPPRESSED);

    case MOVE_CODE_HEAL_QUARTER:
        mon = &ctx->battlemon[ctx->battlerIdTemp];
        ctx->hp_calc_work = (mon->maxhp + 3) / 4;
        return mon->hp < (s32)mon->maxhp && mon->moveeffect.healBlockTurns == 0;

    case MOVE_CODE_NEXT_ALLY:
        if (!doubles || ctx->battlerIdTemp != me || !IsValidMoveTarget(ctx, BATTLER_ALLY(me))) {
            return FALSE;
        }
        ctx->battlerIdTemp = BATTLER_ALLY(me);
        return TRUE;

    case MOVE_CODE_DOODLE:
        if (mon->ability == target->ability || target->ability == ABILITY_NONE || target->ability == ABILITY_WONDER_GUARD
            || IsFixedAbility(mon->ability) || IsFixedAbility(target->ability) || mon->item == ITEM_ABILITY_SHIELD) {
            return FALSE;
        }
        mon->ability = target->ability;
        if (doubles && IsValidMoveTarget(ctx, BATTLER_ALLY(me)) && !IsFixedAbility(ctx->battlemon[BATTLER_ALLY(me)].ability)) {
            ctx->battlemon[BATTLER_ALLY(me)].ability = target->ability;
            ctx->battlemon[BATTLER_ALLY(me)].ability_activated_flag = 0;
        }
        return TRUE;

    case MOVE_CODE_TEATIME_CHECK:
        *teatime = 0;
        for (i = 0; i < max; i++) {
            if (HasBerry(ctx, i)) {
                return TRUE;
            }
        }
        return FALSE;

    case MOVE_CODE_TEATIME_NEXT:
        while (*teatime < max) {
            i = ctx->turnOrder[(*teatime)++];
            if (HasBerry(ctx, i)) {
                ctx->battlerIdTemp = i;
                ctx->item_work = ctx->battlemon[i].item;
                ctx->temp_work = EatBerryNow(bsys, ctx, i);
                Buffer(ctx, MSG_ATE_ITEM, CreateNicknameTag(ctx, i));
                ctx->mp.tag = TAG_NICKNAME_ITEM;
                ctx->mp.param[1] = ctx->item_work;
                return TRUE;
            }
        }
        return FALSE;

    case MOVE_CODE_TEATIME_REMOVE:
        ctx->battlerIdTemp = ctx->turnOrder[*teatime - 1];
        return ctx->battlemon[ctx->battlerIdTemp].item != ITEM_NONE;

    case MOVE_CODE_REVIVAL_BLESSING:
        return ReviveFirstFainted(bsys, ctx);

    case MOVE_CODE_TOPSY_TURVY:
        for (i = 0; i < 8; i++) {
            target->states[i] = 12 - target->states[i];
        }
        Buffer(ctx, MSG_TOPSY_TURVY, CreateNicknameTag(ctx, foe));
        return TRUE;

    case MOVE_CODE_CORROSIVE_GAS:
        i = ctx->state_client;
        if (ctx->battlemon[i].item == ITEM_NONE || ctx->battlemon[i].hp == 0) {
            return FALSE;
        }
        Buffer(ctx, MSG_CORROSIVE_GAS, CreateNicknameTag(ctx, i));
        ctx->mp.tag = TAG_NICKNAME_ITEM;
        ctx->mp.param[1] = ctx->battlemon[i].item;
        ctx->battlemon[i].item = ITEM_NONE;
        ctx->battlemon[i].moveeffect.knockOffFlag = TRUE;
        return TRUE;

    case MOVE_CODE_REFLECT_TYPE:
        mon->type1 = target->type1;
        mon->type2 = target->type2;
        mon->type3 = target->type3;
        Buffer(ctx, MSG_REFLECT_TYPE, CreateNicknameTag(ctx, me));
        return TRUE;

    case MOVE_CODE_DRAGON_CHEER:
        ctx->moveConditionsFlags[foe].dragonCheer = HasType(ctx, foe, TYPE_DRAGON) ? 2 : 1;
        return TRUE;

    case MOVE_CODE_ECHOED_VOICE:
        ctx->echoedVoice |= 0x80;
        return TRUE;
    }
    return FALSE;
}

BOOL btl_scr_cmd_131_MoveCode(void *bsys, struct BattleStruct *ctx)
{
    IncrementBattleScriptPtr(ctx, 1);
    int which = read_battle_script_param(ctx);
    int label = read_battle_script_param(ctx);

    if (!RunMoveCode(bsys, ctx, which)) {
        IncrementBattleScriptPtr(ctx, label);
    }

    return FALSE;
}

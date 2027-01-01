#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/constants/species.h"
#include "../include/level_cap.h"
#include "../include/pokemon.h"
#include "../include/repel.h"
#include "../include/roamer.h"
#include "../include/save.h"
#include "../include/script.h"
#include "../include/trainer_data.h"
#include "../include/types.h"

#define SCRIPT_NEW_CMD_REPEL_USE 0
// custom: training menu, scr_seq_0003_075_training. the stat order is HP, Attack, Defense, Sp. Atk, Sp. Def, Speed
#define SCRIPT_NEW_CMD_TRAINING_LEVEL   1 // var = level of the next big fight
#define SCRIPT_NEW_CMD_TRAINING_SPECIES 2 // var = opponent for stat 0x8004 (0-5) that gives 0x8005 (1-3) EVs
#define SCRIPT_NEW_CMD_TRAINING_READ    3 // EVs (var = 0) or IVs (var = 1) of party slot 0x8004 into 0x8005-0x800A, var = total, 999 for an Egg
#define SCRIPT_NEW_CMD_TRAINING_RESET   4 // stat 0x8005 (6 = all) of party slot 0x8004 back to 0 EVs, var = 999 for an Egg
#define SCRIPT_NEW_CMD_TRAINING_FOE     5 // Juice sends out species var in the next trainer battle 738

#define SCRIPT_NEW_CMD_JUICE_APPEAR     6 // puts Juice next to the player (src/juice_phone.c), var = 0 for no room or his direction + 1
#define SCRIPT_NEW_CMD_JUICE_IS_HERE    7 // var = 1 if he is on the map
#define SCRIPT_NEW_CMD_JUICE_REMOVE     8

#define SCRIPT_NEW_CMD_UNOWN_TRACKER    9 // 9 to 11 are in src/field/unown_tracker.c. buffers the missing Unown letters, var = which tip to give, 0 for no Unown yet
#define SCRIPT_NEW_CMD_UNOWN_FUSION     10 // var = 0 if all 28 letters are in the party or PC, 1 if some are not, 2 if the party is full
#define SCRIPT_NEW_CMD_UNOWN_FUSE       11 // takes away every Unown

#define SCRIPT_NEW_CMD_BOSS_LEVEL      12 // test mode only: var = trainer number, becomes the highest level on that team
#define SCRIPT_NEW_CMD_SET_LEVELS      13 // test mode only: the whole party goes to level var
#define SCRIPT_NEW_CMD_TEST_WEATHER    14 // test mode only: var = 1 to 6 for the same weather on every route, 0 for normal, 7 for a call from Juice, 8 for a meteor shower

#define SCRIPT_NEW_CMD_MON_APPEAR      15 // a Pokemon of species var next to the player, var = 0 for no room. command 8 takes it away again
#define SCRIPT_NEW_CMD_IS_ON_MAP       16 // var = 1 if the player is on map var

#define SCRIPT_NEW_CMD_LARVITAR_HERE   17 // var = 1 if his Larvitar found room next to him

#define SCRIPT_NEW_CMD_JUICE_WALK_UP   18 // src/field/mega_ring.c, Safari Zone Gate: var = 0 if the player is not on the way in, 1 or 2 for where he stops

#define SCRIPT_NEW_CMD_MAX 256

u32 Juice_Appear(FieldSystem *fieldSystem, u32 sprite);
BOOL Juice_IsHere(FieldSystem *fieldSystem, BOOL remove);
BOOL Juice_IsLarvitarHere(FieldSystem *fieldSystem);

static u16 sTrainingOpponent = SPECIES_NONE;

u16 LONG_CALL GetTrainingOpponent(void)
{
    return sTrainingOpponent;
}

// every one of these gives only its own stat, see .evYields in data/Species.c
static const u16 sTrainingSpecies[6][3] = {
    { SPECIES_HOOTHOOT, SPECIES_CLEFAIRY, SPECIES_WIGGLYTUFF },
    { SPECIES_MACHOP, SPECIES_NIDORINO, SPECIES_VICTREEBEL },
    { SPECIES_SANDSHREW, SPECIES_SANDSLASH, SPECIES_POLIWRATH },
    { SPECIES_MAREEP, SPECIES_FLAAFFY, SPECIES_AMPHAROS },
    { SPECIES_HOPPIP, SPECIES_LEDIAN, SPECIES_BELLOSSOM },
    { SPECIES_PIDGEY, SPECIES_PIDGEOTTO, SPECIES_PIDGEOT },
};

// the games store Speed before Sp. Atk
static const u8 sTrainingStatOrder[6] = { 0, 1, 2, 4, 5, 3 };

static u32 Training_ReadStats(struct PartyPokemon *mon, BOOL ivs)
{
    u32 total = 0;
    for (int i = 0; i < 6; i++) {
        u32 n = GetMonData(mon, (ivs ? MON_DATA_HP_IV : MON_DATA_HP_EV) + sTrainingStatOrder[i], NULL);
        SetScriptVar(0x8005 + i, n);
        total += n;
    }
    return total;
}

static void Training_ResetEVs(struct PartyPokemon *mon, u32 stat)
{
    u8 zero = 0;
    for (u32 i = 0; i < 6; i++) {
        if (stat == i || stat >= 6) {
            SetMonData(mon, MON_DATA_HP_EV + sTrainingStatOrder[i], &zero);
        }
    }
    RecalcPartyPokemonStats(mon);
}

static struct PartyPokemon *Training_GetMon(SCRIPTCONTEXT *ctx)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(SaveData_GetPlayerPartyPtr(ctx->fsys->savedata), GetScriptVar(0x8004));
    if (mon == NULL || GetMonData(mon, MON_DATA_IS_EGG, NULL)) {
        return NULL;
    }
    return mon;
}

#if __has_include("../include/testmode_on.h")
int LONG_CALL PokeParty_GetPokeCount(struct Party *party);
void RouteWeather_Test(u32 choice); // src/route_weather.c

static u32 BossTest_GetLevel(u32 trainer)
{
    u8 data[64], *party;
    u32 size = 8, highest = 0; // ivs, ability slot, level, species, ball seal

    ReadWholeNarcMemberByIdPair(data, ARC_TRAINER_DATA, trainer);
    if (data[0] & TRAINER_DATA_TYPE_ITEMS) size += 2;
    if (data[0] & TRAINER_DATA_TYPE_MOVES) size += 8;
    if (data[0] & TRAINER_DATA_TYPE_ABILITY) size += 2;
    if (data[0] & TRAINER_DATA_TYPE_BALL) size += 2;
    if (data[0] & TRAINER_DATA_TYPE_IV_EV_SET) size += 12;
    if (data[0] & TRAINER_DATA_TYPE_NATURE_SET) size += 1;
    if (data[0] & TRAINER_DATA_TYPE_SHINY_LOCK) size += 1;

    party = AllocAndReadWholeNarcMemberByIdPair(ARC_TRAINER_PARTY_DATA, trainer, 11);
    for (int i = 0; i < (data[3] & 0x7F); i++) {
        u32 level = party[i * size + 2];
        if (level > highest) {
            highest = level;
        }
    }
    sys_FreeMemoryEz(party);
    return highest;
}

static void BossTest_SetLevels(void *savedata, u32 level)
{
    struct Party *party = SaveData_GetPlayerPartyPtr(savedata);

    if (level < 1 || level > 100) {
        return;
    }
    for (int i = PokeParty_GetPokeCount(party) - 1; i >= 0; i--) {
        struct PartyPokemon *mon = Party_GetMonByIndex(party, i);
        if (GetMonData(mon, MON_DATA_IS_EGG, NULL)) {
            continue;
        }
        u32 exp = GetExpByGrowthRateAndLevel(PokePersonalParaGet(GetMonData(mon, MON_DATA_SPECIES, NULL), PERSONAL_EXP_GROUP), level);
        SetMonData(mon, MON_DATA_EXPERIENCE, &exp);
        SetMonData(mon, MON_DATA_LEVEL, &level);
        RecalcPartyPokemonStats(mon);
    }
}
#endif

BOOL Script_RunNewCmd(SCRIPTCONTEXT *ctx)
{
    u8 sw = ScriptReadByte(ctx);
    u16 UNUSED arg0 = ScriptReadHalfword(ctx);

    switch (sw) {
    case SCRIPT_NEW_CMD_REPEL_USE:;
#ifdef IMPLEMENT_REUSABLE_REPELS
        u16 most_recent_repel = Repel_GetMostRecent();
        SetScriptVar(arg0, most_recent_repel);
        Repel_Use(most_recent_repel, HEAPID_MAIN_HEAP);
#endif
        break;

    case SCRIPT_NEW_CMD_TRAINING_LEVEL:
        SetScriptVar(arg0, GetNextBossLevel());
        break;

    case SCRIPT_NEW_CMD_TRAINING_SPECIES:
        SetScriptVar(arg0, sTrainingSpecies[GetScriptVar(0x8004) % 6][(GetScriptVar(0x8005) - 1) % 3]);
        break;

    case SCRIPT_NEW_CMD_TRAINING_READ: {
        struct PartyPokemon *mon = Training_GetMon(ctx);
        SetScriptVar(arg0, mon ? Training_ReadStats(mon, GetScriptVar(arg0)) : 999);
        break;
    }

    case SCRIPT_NEW_CMD_TRAINING_RESET: {
        struct PartyPokemon *mon = Training_GetMon(ctx);
        if (mon) {
            Training_ResetEVs(mon, GetScriptVar(0x8005));
        }
        SetScriptVar(arg0, mon ? 0 : 999);
        break;
    }

    case SCRIPT_NEW_CMD_TRAINING_FOE:
        sTrainingOpponent = GetScriptVar(arg0);
        break;

    case SCRIPT_NEW_CMD_JUICE_APPEAR:
        SetScriptVar(arg0, Juice_Appear(ctx->fsys, 0));
        break;

    case SCRIPT_NEW_CMD_MON_APPEAR:
        SetScriptVar(arg0, Juice_Appear(ctx->fsys, GetScriptVar(arg0)));
        break;

    case SCRIPT_NEW_CMD_IS_ON_MAP:
        SetScriptVar(arg0, ctx->fsys->location->mapId == GetScriptVar(arg0));
        break;

    case SCRIPT_NEW_CMD_JUICE_IS_HERE:
    case SCRIPT_NEW_CMD_JUICE_REMOVE:
        SetScriptVar(arg0, Juice_IsHere(ctx->fsys, sw == SCRIPT_NEW_CMD_JUICE_REMOVE));
        break;

    case SCRIPT_NEW_CMD_LARVITAR_HERE:
        SetScriptVar(arg0, Juice_IsLarvitarHere(ctx->fsys));
        break;

#if __has_include("../include/testmode_on.h")
    case SCRIPT_NEW_CMD_BOSS_LEVEL:
        SetScriptVar(arg0, BossTest_GetLevel(GetScriptVar(arg0)));
        break;

    case SCRIPT_NEW_CMD_SET_LEVELS:
        BossTest_SetLevels(ctx->fsys->savedata, GetScriptVar(arg0));
        break;

    case SCRIPT_NEW_CMD_TEST_WEATHER:
        RouteWeather_Test(GetScriptVar(arg0));
        break;
#endif

    default:
        break;
    }

    return FALSE;
}

#ifdef EXPAND_ROAMERS
BOOL LONG_CALL ScrCmd_CreateRoamer(SCRIPTCONTEXT *ctx)
{
    u8 roamerNo = ScriptReadByte(ctx);
    Save_CreateRoamerByID(ctx->fsys->savedata, roamerNo);
    return FALSE;
}
#endif // EXPAND_ROAMERS

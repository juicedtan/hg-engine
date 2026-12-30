#include "config.h"
#include "debug.h"
#include "types.h"

#include "level_cap.h"

#include "pokemon.h"
#include "save.h"

// custom: the cap follows the badges, so no map script has to set it
// each number is the highest level on that leader's team in data/Trainers.c, change both together
// leaders that can be fought in any order are sorted from lowest to highest
#define FLAG_BEAT_LEAGUE 2404 // FLAG_GAME_CLEAR
#define FLAG_BEAT_RED    (0x550 + 260)
#define LEVEL_CAP_LEAGUE 55 // Lance
#define LEVEL_CAP_RED    97

static const u8 sJohtoCaps[8] = { 14, 18, 21, 27, 36, 38, 41, 45 }; // Falkner, Bugsy, Whitney, Morty, Chuck, Jasmine, Pryce, Clair
static const u8 sKantoCaps[8] = { 58, 59, 60, 61, 62, 62, 63, 63 }; // Brock, Misty, Lt. Surge, Erika, Blaine, Janine, Blue, Sabrina

u32 LONG_CALL GetNextBossLevel(void)
{
    struct PlayerProfile *profile = Sav2_PlayerData_GetProfileAddr(SaveBlock2_get());
    u32 johto = 0, kanto = 0;
    for (int i = 0; i < 8; i++) {
        johto += PlayerProfile_TestBadgeFlag(profile, i) == TRUE;
        kanto += PlayerProfile_TestBadgeFlag(profile, i + 8) == TRUE;
    }
    if (johto < 8) {
        return sJohtoCaps[johto];
    }
    if (!CheckScriptFlag(FLAG_BEAT_LEAGUE)) {
        return LEVEL_CAP_LEAGUE;
    }
    if (kanto < 8) {
        return sKantoCaps[kanto];
    }
    return CheckScriptFlag(FLAG_BEAT_RED) ? 100 : LEVEL_CAP_RED;
}

u32 LONG_CALL GetLevelCap(void)
{
#ifdef DEBUG_BATTLE_SCENARIOS
    return 100;
#else
#ifdef IMPLEMENT_LEVEL_CAP
    if (CheckScriptFlag(FLAG_LEVEL_CAP_OFF)) {
        return 100;
    }
    return GetNextBossLevel();
#else
    return 100;
#endif // IMPLEMENT_LEVEL_CAP
#endif // DEBUG_BATTLE_SCENARIOS
}

u32 LONG_CALL IsLevelAtLevelCap(u32 level)
{
    return level >= GetLevelCap();
}

#ifdef IMPLEMENT_LEVEL_CAP

/**
 *  @brief try leveling up a PartyPokemon
 *
 *  @param mon PartyPokemon to level up
 *  @return TRUE if PartyPokemon should level up and level has been augmented
 */
BOOL LONG_CALL Pokemon_TryLevelUp(struct PartyPokemon *mon)
{
    u16 species = (u16)GetMonData(mon, MON_DATA_SPECIES, NULL);
    u8 level = (u8)(GetMonData(mon, MON_DATA_LEVEL, NULL) + 1);
    u32 exp = GetMonData(mon, MON_DATA_EXPERIENCE, NULL);
    u32 growthrate = (u32)PokePersonalParaGet(species, PERSONAL_EXP_GROUP);
    u32 maxexp = GetExpByGrowthRateAndLevel((int)growthrate, GetLevelCap());
    if (exp > maxexp && level <= GetLevelCap() + 1) { // custom: a Pokemon already above the cap keeps its exp
        exp = maxexp;
        SetMonData(mon, MON_DATA_EXPERIENCE, &exp);
    }
    if (level > GetLevelCap()) {
        return FALSE;
    }
    if (exp >= (u32)GetExpByGrowthRateAndLevel((int)growthrate, level)) {
        SetMonData(mon, MON_DATA_LEVEL, &level);
        return TRUE;
    }
    return FALSE;
}

#endif

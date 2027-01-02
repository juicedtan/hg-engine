#include "../../include/types.h"

#include "../../include/constants/species.h"
#include "../../include/map_events_internal.h"
#include "../../include/pokemon.h"
#include "../../include/route_weather.h"
#include "../../include/rtc.h"
#include "../../include/save.h"
#include "../../include/script.h"

// custom: Juice shows Mega Evolution at the Safari Zone Gate and gives the player the Mega Ring.
// the scene itself is scr_seq_0003_078_mega_ring in data/scr_seq/scr_seq_00003_commonscript.s
// lives with the map code, because the always loaded code is full

#define SCRIPT_WEATHER_CALL     2076
#define PHONE_CONTACT_JUICE     25
#define PHONE_NOT_REGISTERED    0xFF
#define JUICE_OVERWORLD_TAG     7000
#define JUICE_OBJECT_ID         250
#define LARVITAR_OBJECT_ID      249

void *LONG_CALL SaveData_Pokegear_Get(void *saveData);
u8 LONG_CALL SavePokegear_IsNumberRegistered(void *pokegear, u8 contact);
void LONG_CALL SavePokegear_RegisterPhoneNumber(void *pokegear, u8 contact);
void LONG_CALL RouteWeather_SetCall(u32 roll); // src/route_weather.c
LocalMapObject *LONG_CALL Juice_CreateObject(FieldSystem *fieldSystem, int x, int y, u32 direction, u32 sprite, u32 id); // src/juice_phone.c
BOOL LONG_CALL RouteWeather_IsRoute(u32 mapId); // src/route_weather.c
BOOL LONG_CALL Pokedex_CheckMonCaughtFlag(void *pokedex, u16 species);
BOOL LONG_CALL PlayerStepEvent_RepelCounterDecrement(SaveData *saveData, FieldSystem *fieldSystem); // src/repel.c

// Juice calls on the first step in Cianwood City, and waits at the Safari Zone Gate with the Mega Ring
#define MAP_CIANWOOD_CITY       75
#define MAP_SAFARI_ZONE_GATE    174
#define FLAG_CALL_MEGA_RING     2626
#define FLAG_GOT_MEGA_RING      2627
#define FLAG_HIDE_GATE_WORKERS  585 // FLAG_UNK_249. the two workers in the Cliff Edge Gate, normally there until the Lighthouse is over
#define SCRIPT_MEGA_RING        2078
#define ROLL_CALL_MEGA_RING     (ROLL_MAX + 2)

// and once more in front of the Pokemon League, as the secret boss. Nobody gets in without beating him, only a Champion can say no
#define MAP_INDIGO_PLATEAU      58
#define MAP_LEAGUE_ENTRANCE     300
#define FLAG_GAME_CLEAR         2404
#define FLAG_BEAT_JUICE_LEAGUE  2628
#define SCRIPT_LEAGUE_JUICE     2079
#define SCRIPT_LEAGUE_CLOSED    2080
#define LEAGUE_Y                205
#define LEAGUE_FIRST_X          907
#define LEAGUE_LAST_X           913 // further right a statue is in the way

static BOOL sLeagueAsked;

static BOOL LeagueJuice_StepEvent(FieldSystem *fieldSystem, void *flags)
{
    u32 map = fieldSystem->location->mapId;
    if (map != MAP_INDIGO_PLATEAU && map != MAP_LEAGUE_ENTRANCE) {
        sLeagueAsked = FALSE;
        return FALSE;
    }
    if (CheckScriptFlagPassSave(flags, FLAG_BEAT_JUICE_LEAGUE)) {
        return FALSE;
    }
    BOOL champion = CheckScriptFlagPassSave(flags, FLAG_GAME_CLEAR);
    if (map == MAP_LEAGUE_ENTRANCE) {
        if (champion) {
            return FALSE;
        }
        EventSet_Script(fieldSystem, SCRIPT_LEAGUE_CLOSED, NULL);
        return TRUE;
    }
    if ((champion && sLeagueAsked) || GetPlayerYCoord(fieldSystem->playerAvatar) > LEAGUE_Y) {
        return FALSE;
    }
    sLeagueAsked = TRUE;
    EventSet_Script(fieldSystem, SCRIPT_LEAGUE_JUICE, NULL);
    return TRUE;
}

// Jirachi sleeps in Mt. Moon Square at night, once Deoxys is caught. Juice calls about it when the player is the Champion.
// not while the Clefairy dance there (Mondays), and not again on a day when it got away
#define MAP_MT_MOON_SQUARE      513
#define FLAG_CALL_JIRACHI       2629
#define FLAG_JIRACHI_GONE       2768 // FLAG_DAILY_JIRACHI_GONE
#define SCRIPT_JIRACHI          2081
#define ROLL_CALL_JIRACHI       (ROLL_MAX + 3)
#define JIRACHI_OBJECT_ID       248
#define CLEFAIRY_OBJECT_ID      1
#define JIRACHI_X               9
#define JIRACHI_Y               14 // on the grass, between the pond and the gap in the fence

static BOOL Jirachi_StepEvent(FieldSystem *fieldSystem, void *flags)
{
    u32 map = fieldSystem->location->mapId;
    BOOL here = map == MAP_MT_MOON_SQUARE;
    if (!here && CheckScriptFlagPassSave(flags, FLAG_CALL_JIRACHI)) {
        return FALSE;
    }
    void *pokedex = SaveData_GetDexPtr(fieldSystem->savedata);
    if (!Pokedex_CheckMonCaughtFlag(pokedex, SPECIES_DEOXYS) || Pokedex_CheckMonCaughtFlag(pokedex, SPECIES_JIRACHI)) {
        return FALSE;
    }
    if (!here) {
        if (!CheckScriptFlagPassSave(flags, FLAG_GAME_CLEAR) || !RouteWeather_IsRoute(map)
            || fieldSystem->playerAvatar->state == PLAYER_STATE_SURFING
            || SavePokegear_IsNumberRegistered(SaveData_Pokegear_Get(fieldSystem->savedata), PHONE_CONTACT_JUICE) == PHONE_NOT_REGISTERED) {
            return FALSE;
        }
        SetScriptFlagPassSave(flags, FLAG_CALL_JIRACHI);
        RouteWeather_SetCall(ROLL_CALL_JIRACHI);
        EventSet_Script(fieldSystem, SCRIPT_WEATHER_CALL, NULL);
        return TRUE;
    }
    struct RTCTime time;
    GF_RTC_CopyTime(&time);
    if ((time.hour >= 4 && time.hour < 20) || CheckScriptFlagPassSave(flags, FLAG_JIRACHI_GONE)
        || GetMapObjectByID(fieldSystem->mapObjectMan, JIRACHI_OBJECT_ID) != NULL
        || GetMapObjectByID(fieldSystem->mapObjectMan, CLEFAIRY_OBJECT_ID) != NULL
        || GetPlayerXCoord(fieldSystem->playerAvatar) < JIRACHI_X + 9) { // it is never seen popping up
        return FALSE;
    }
    LocalMapObject *jirachi = Juice_CreateObject(fieldSystem, JIRACHI_X, JIRACHI_Y, 1, FollowingPokemon_GetSpriteID(SPECIES_JIRACHI, 0, 0), JIRACHI_OBJECT_ID);
    if (jirachi != NULL) {
        MapObject_SetScript(jirachi, SCRIPT_JIRACHI);
    }
    return FALSE;
}

static BOOL MegaRing_StepEvent(FieldSystem *fieldSystem, void *flags)
{
    u32 map = fieldSystem->location->mapId;
    if ((map != MAP_CIANWOOD_CITY && map != MAP_SAFARI_ZONE_GATE)
        || CheckScriptFlagPassSave(flags, FLAG_GOT_MEGA_RING)
        || fieldSystem->playerAvatar->state == PLAYER_STATE_SURFING) {
        return FALSE;
    }
    BOOL called = CheckScriptFlagPassSave(flags, FLAG_CALL_MEGA_RING);
    if (map == MAP_CIANWOOD_CITY && !called) {
        void *pokegear = SaveData_Pokegear_Get(fieldSystem->savedata);
        if (SavePokegear_IsNumberRegistered(pokegear, PHONE_CONTACT_JUICE) == PHONE_NOT_REGISTERED) {
            SavePokegear_RegisterPhoneNumber(pokegear, PHONE_CONTACT_JUICE);
        }
        SetScriptFlagPassSave(flags, FLAG_CALL_MEGA_RING);
        SetScriptFlagPassSave(flags, FLAG_HIDE_GATE_WORKERS);
        RouteWeather_SetCall(ROLL_CALL_MEGA_RING);
        EventSet_Script(fieldSystem, SCRIPT_WEATHER_CALL, NULL);
        return TRUE;
    }
    // he walks up to the player just past the arch at the way in from Route 48. Elsewhere he drops in (after flying here)
    if (map == MAP_SAFARI_ZONE_GATE && called && GetPlayerYCoord(fieldSystem->playerAvatar) <= 312) {
        EventSet_Script(fieldSystem, SCRIPT_MEGA_RING, NULL);
        return TRUE;
    }
    return FALSE;
}

// every step. the Repel counter and Juice's other calls come first
BOOL PlayerStepEvent_Field(SaveData *saveData, FieldSystem *fieldSystem)
{
    return PlayerStepEvent_RepelCounterDecrement(saveData, fieldSystem)
        || MegaRing_StepEvent(fieldSystem, SavArray_Flags_get(fieldSystem->savedata))
        || LeagueJuice_StepEvent(fieldSystem, SavArray_Flags_get(fieldSystem->savedata))
        || Jirachi_StepEvent(fieldSystem, SavArray_Flags_get(fieldSystem->savedata));
}

// Safari Zone Gate, just past the arch at the way in from Route 48: he comes walking from 7 tiles further up, in the first column that is
// free all the way. returns 0 if the player is somewhere else, 1 if he ends up above the player, 2 for right of the player
#define GATE_Y           312
#define GATE_FIRST_X     86
#define GATE_LAST_X      91
u32 Juice_WalkUp(FieldSystem *fieldSystem)
{
    int x = GetPlayerXCoord(fieldSystem->playerAvatar);

    // Indigo Plateau: he comes from the door, 3 tiles
    if (fieldSystem->location->mapId == MAP_INDIGO_PLATEAU) {
        if (GetPlayerYCoord(fieldSystem->playerAvatar) != LEAGUE_Y || x < LEAGUE_FIRST_X || x > LEAGUE_LAST_X
            || Juice_CreateObject(fieldSystem, x, LEAGUE_Y - 4, 1, JUICE_OVERWORLD_TAG, JUICE_OBJECT_ID) == NULL) {
            return 0;
        }
        Juice_CreateObject(fieldSystem, x == LEAGUE_LAST_X ? x - 1 : x + 1, LEAGUE_Y - 4, 1, FollowingPokemon_GetSpriteID(SPECIES_LARVITAR, 0, 0), LARVITAR_OBJECT_ID);
        return 1;
    }
    if (GetPlayerYCoord(fieldSystem->playerAvatar) != GATE_Y || x < GATE_FIRST_X - 1 || x > GATE_LAST_X
        || GetMapObjectByID(fieldSystem->mapObjectMan, JUICE_OBJECT_ID) != NULL) {
        return 0;
    }
    int column = x < GATE_FIRST_X ? GATE_FIRST_X : x;
    if (Juice_CreateObject(fieldSystem, column, GATE_Y - 7, 1, JUICE_OVERWORLD_TAG, JUICE_OBJECT_ID) == NULL) {
        return 0;
    }
    Juice_CreateObject(fieldSystem, column == GATE_LAST_X ? column - 1 : column + 1, GATE_Y - 7, 1, FollowingPokemon_GetSpriteID(SPECIES_LARVITAR, 0, 0), LARVITAR_OBJECT_ID);
    return x < GATE_FIRST_X ? 2 : 1;
}

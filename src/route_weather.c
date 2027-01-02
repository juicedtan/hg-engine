#include "../include/types.h"

#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/map_events_internal.h"
#include "../include/pokemon.h"
#include "../include/rtc.h"
#include "../include/save.h"
#include "../include/route_weather.h"
#include "../include/script.h"
#include "../include/sound.h"

// custom: random weather on the routes. every route rolls again every 3 hours of the DS clock (12, 3, 6, 9),
// and a roll only depends on the time, the route and the trainer ID, so leaving and coming back changes nothing.

// ---------------------------------------------------------------- the odds

enum { AREA_MOST, AREA_SEA, AREA_FOREST, AREA_COLD, AREA_ROCKY, AREA_CINNABAR };

static const u8 sWeatherIds[ROLL_MAX] = { MAP_WEATHER_RAIN, MAP_WEATHER_STORM, MAP_WEATHER_FOG, MAP_WEATHER_ASH, MAP_WEATHER_SNOW, MAP_WEATHER_SAND, MAP_WEATHER_METEOR };

// percent, whatever is left is clear weather. 5 or less counts as rare: Juice calls about it
static const u8 sOdds[][ROLL_MAX] = {
    //                 rain storm fog ash snow sand
    [AREA_MOST]     = { 25, 12,   8,  5,  0,   0 },
    [AREA_SEA]      = { 28, 15,   5,  2,  0,   0 },
    [AREA_FOREST]   = { 22, 8,    18, 2,  0,   0 },
    [AREA_COLD]     = { 3,  0,    4,  3,  60,  0 },
    [AREA_ROCKY]    = { 9,  8,    6,  5,  0,   22 },
    [AREA_CINNABAR] = { 13, 8,    4,  40, 0,   0 },
};
#define RARE_PERCENT 5

// meteor showers come before all of the odds above: 1 in 100 on every route under the sky, from 9 PM to 6 AM
#define METEOR_PERCENT 1
#define MAP_ILEX_FOREST_ID     117
#define MAP_VIRIDIAN_FOREST_ID 147

// the third number: how many badges the player needs before Juice calls about that route
static const struct { u16 map; u8 area; u8 badges; } sRoutes[] = {
    // Johto
    { 33, AREA_MOST, 0 },   // Route 29
    { 34, AREA_MOST, 0 },   // Route 30
    { 35, AREA_MOST, 0 },   // Route 31
    { 36, AREA_MOST, 1 },   // Route 32
    { 37, AREA_MOST, 1 },   // Route 33 (always rains, so this line never does anything)
    { 38, AREA_MOST, 2 },   // Route 34
    { 39, AREA_MOST, 2 },   // Route 35
    { 40, AREA_MOST, 2 },   // Route 36
    { 41, AREA_MOST, 3 },   // Route 37
    { 42, AREA_MOST, 3 },   // Route 38
    { 43, AREA_MOST, 3 },   // Route 39
    { 94, AREA_SEA, 3 },    // Route 40
    { 95, AREA_SEA, 4 },    // Route 41
    { 44, AREA_MOST, 4 },   // Route 42
    { 45, AREA_FOREST, 4 }, // Route 43
    { 46, AREA_COLD, 7 },   // Route 44
    { 47, AREA_ROCKY, 8 },  // Route 45
    { 48, AREA_ROCKY, 0 },  // Route 46
    { 151, AREA_MOST, 5 },  // Route 47
    { 152, AREA_MOST, 5 },  // Route 48
    { 117, AREA_FOREST, 2 },// Ilex Forest
    { 90, AREA_COLD, 16 },  // Mt. Silver
    // Kanto
    { 9, AREA_MOST, 9 },    // Route 1
    { 10, AREA_MOST, 9 },   // Route 2
    { 414, AREA_MOST, 9 },  // Route 2, east side
    { 11, AREA_ROCKY, 9 },  // Route 3
    { 12, AREA_ROCKY, 9 },  // Route 4
    { 13, AREA_MOST, 8 },   // Route 5
    { 14, AREA_MOST, 8 },   // Route 6
    { 15, AREA_MOST, 8 },   // Route 7
    { 16, AREA_MOST, 8 },   // Route 8
    { 17, AREA_ROCKY, 9 },  // Route 9
    { 18, AREA_ROCKY, 9 },  // Route 10
    { 388, AREA_ROCKY, 9 }, // Route 10, south side
    { 19, AREA_MOST, 9 },   // Route 11
    { 20, AREA_MOST, 9 },   // Route 12
    { 21, AREA_MOST, 9 },   // Route 13
    { 22, AREA_MOST, 9 },   // Route 14
    { 23, AREA_MOST, 9 },   // Route 15
    { 24, AREA_MOST, 9 },   // Route 16
    { 422, AREA_MOST, 9 },  // Route 16, east side
    { 25, AREA_MOST, 9 },   // Route 17
    { 26, AREA_MOST, 9 },   // Route 18
    { 91, AREA_SEA, 10 },   // Route 19
    { 92, AREA_CINNABAR, 10 }, // Route 20
    { 93, AREA_CINNABAR, 10 }, // Route 21
    { 57, AREA_CINNABAR, 10 }, // Cinnabar Island
    { 27, AREA_MOST, 10 },  // Route 22
    { 28, AREA_MOST, 9 },   // Route 24
    { 29, AREA_MOST, 9 },   // Route 25
    { 30, AREA_MOST, 9 },   // Route 26
    { 31, AREA_MOST, 9 },   // Route 27
    { 32, AREA_COLD, 16 },  // Route 28
    { 147, AREA_FOREST, 10 }, // Viridian Forest
};

u32 LONG_CALL MapHeader_GetWeatherType(u32 mapId);
u32 LONG_CALL MapHeader_GetMapSec(u32 mapId);
BOOL LONG_CALL MapHeader_IsKanto(u32 mapId);
BOOL LONG_CALL FieldSystem_HasNoNationalDex(FieldSystem *fieldSystem); // sub_02055670

#if __has_include("../include/testmode_on.h")
static u8 sTestWeather = 0; // the Pocket Center: 0 normal, 1 to 7 this weather on every route
static u8 sTestCall = 0;
#endif

static int RouteWeather_FindRoute(u32 mapId)
{
    for (u32 i = 0; i < NELEMS(sRoutes); i++) {
        if (sRoutes[i].map == mapId) {
            return i;
        }
    }
    return -1;
}

// goes up by one every 3 hours
static u32 RouteWeather_GetTimeSlot(void)
{
    struct RTCDate date;
    struct RTCTime time;
    GF_RTC_CopyDateTime(&date, &time);
    return ((date.year * 12 + date.month) * 31 + date.day) * 8 + time.hour / 3;
}

static u32 RouteWeather_Hash(u32 value)
{
    value = (value ^ (value >> 16)) * 0x45D9F3B;
    value = (value ^ (value >> 16)) * 0x45D9F3B;
    return value ^ (value >> 16);
}

// ROLL_MAX is clear weather
static u32 RouteWeather_Roll(void *saveData, int route, u32 slot)
{
#if __has_include("../include/testmode_on.h")
    if (sTestWeather != 0) {
        return sTestWeather - 1;
    }
#endif
    const u8 *odds = sOdds[sRoutes[route].area];
    u32 trainerId = PlayerProfile_GetTrainerID_VisibleHalf(Sav2_PlayerData_GetProfileAddr(saveData));
    // by place name, so that both halves of a route have the same weather
    u32 hash = RouteWeather_Hash(RouteWeather_Hash(slot * 512 + MapHeader_GetMapSec(sRoutes[route].map)) + trainerId);
    u32 roll = hash % 100;
    u32 window = slot % 8; // 0 is midnight to 3 AM

    if ((window == 7 || window <= 1) && RouteWeather_Hash(hash + 1) % 100 < METEOR_PERCENT
        && sRoutes[route].map != MAP_ILEX_FOREST_ID && sRoutes[route].map != MAP_VIRIDIAN_FOREST_ID) {
        return ROLL_METEOR;
    }

    for (u32 i = 0; i < ROLL_MAX; i++) {
        if (roll < odds[i]) {
            return i;
        }
        roll -= odds[i];
    }
    return ROLL_MAX;
}

// replaces the function that says which weather a map has. the game asks when the player walks or flies into a map
u32 RouteWeather_GetWeather(FieldSystem *fieldSystem, u32 mapId)
{
    // the original function: diamond dust at the top of Mt. Silver on some days
    static const u8 sDiamondDustDays[][2] = { { 1, 1 }, { 1, 31 }, { 2, 1 }, { 2, 29 }, { 3, 15 }, { 10, 10 }, { 12, 3 }, { 12, 31 } };
    u32 weather = MapHeader_GetWeatherType(mapId);
    if (mapId == 465) {
        struct RTCDate date;
        struct RTCTime time;
        GF_RTC_CopyDateTime(&date, &time);
        for (u32 i = 0; i < NELEMS(sDiamondDustDays); i++) {
            if (date.month == sDiamondDustDays[i][0] && date.day == sDiamondDustDays[i][1]) {
                return FieldSystem_HasNoNationalDex(fieldSystem) ? weather : MAP_WEATHER_DUST;
            }
        }
        return weather;
    }

    int route = RouteWeather_FindRoute(mapId);
    if (weather != MAP_WEATHER_CLEAR || route < 0) {
        return weather; // the map has its own weather, or it is not a route
    }
    u32 roll = RouteWeather_Roll(fieldSystem->savedata, route, RouteWeather_GetTimeSlot());
    return roll == ROLL_MAX ? MAP_WEATHER_CLEAR : sWeatherIds[roll];
}

// ---------------------------------------------------------------- Juice calls about rare weather

#define SCRIPT_WEATHER_CALL    2076
#define PHONE_CONTACT_JUICE    25
#define PHONE_NOT_REGISTERED   0xFF
#define PHONE_SCRIPT_WEATHER   156  // to 162, messages 6 to 19 of data/text/691.txt, one for every ROLL
#define STEPS_BEFORE_CALL      40
#define FLAG_WEATHER_CALL_SLOT 2605 // to 2612: the last 3 hours that he looked at, so he calls once at most

void *LONG_CALL SaveData_Pokegear_Get(void *saveData);
u8 LONG_CALL SavePokegear_IsNumberRegistered(void *pokegear, u8 contact);

static u16 sCallMap = 0;
static u8 sCallRoll = 0;
static u8 sCallSteps = 0;

static u32 RouteWeather_CountBadges(void *saveData)
{
    u32 count = 0;
    for (u32 i = 0; i < 16; i++) {
        count += PlayerProfile_TestBadgeFlag(Sav2_PlayerData_GetProfileAddr(saveData), i) ? 1 : 0;
    }
    return count;
}

// a route in this region that the player can get to and that has rare weather, not the one the player is on
static BOOL RouteWeather_FindRare(FieldSystem *fieldSystem, u32 slot)
{
    void *saveData = fieldSystem->savedata;
    u32 here = fieldSystem->location->mapId;
    u32 badges = RouteWeather_CountBadges(saveData);
    u32 start = RouteWeather_Hash(slot) % NELEMS(sRoutes); // not always the same route first

    for (u32 n = 0; n < NELEMS(sRoutes) * 2; n++) {
        BOOL onlyMeteors = n < NELEMS(sRoutes); // a meteor shower is the news he calls about first
        u32 i = (start + n) % NELEMS(sRoutes);
        u32 map = sRoutes[i].map;
        if (sRoutes[i].badges > badges
            || MapHeader_GetWeatherType(map) != MAP_WEATHER_CLEAR
            || MapHeader_IsKanto(map) != MapHeader_IsKanto(here)
            || MapHeader_GetMapSec(map) == MapHeader_GetMapSec(here)) {
            continue;
        }
        u32 roll = RouteWeather_Roll(saveData, i, slot);
        if (onlyMeteors ? roll == ROLL_METEOR : roll != ROLL_MAX && sOdds[sRoutes[i].area][roll] <= RARE_PERCENT) {
            sCallMap = map;
            sCallRoll = roll;
            return TRUE;
        }
    }
    return FALSE;
}

// two calls about the story come before the weather, each of them once: Kurt has the GS Ball, the scientist has the Azure Flute
#define FLAG_RADIO_TOWER  198 // FLAG_BEAT_RADIO_TOWER_ROCKETS
#define FLAG_BEAT_RED     (0x550 + 260)
#define FLAG_GOT_GS_BALL  2613
#define FLAG_GOT_FLUTE    2615
#define FLAG_CALL_GS_BALL 2620
#define FLAG_CALL_FLUTE   2621

static BOOL RouteWeather_FindNews(void *flags, BOOL calls)
{
    static const u16 sNews[2][3] = { { FLAG_RADIO_TOWER, FLAG_GOT_GS_BALL, FLAG_CALL_GS_BALL }, { FLAG_BEAT_RED, FLAG_GOT_FLUTE, FLAG_CALL_FLUTE } };
    for (u32 i = 0; i < 2; i++) {
        if (CheckScriptFlagPassSave(flags, sNews[i][0]) && !CheckScriptFlagPassSave(flags, sNews[i][1]) && !CheckScriptFlagPassSave(flags, sNews[i][2])) {
            if (calls) {
                SetScriptFlagPassSave(flags, sNews[i][2]);
                sCallMap = 47; // not in the message
                sCallRoll = ROLL_MAX + i;
            }
            return TRUE;
        }
    }
    return FALSE;
}

// every step (src/repel.c). TRUE when the phone rings
BOOL RouteWeather_StepEvent(FieldSystem *fieldSystem)
{
    void *flags = SavArray_Flags_get(fieldSystem->savedata);
    u32 slot = RouteWeather_GetTimeSlot();
    u32 last = 0;

#if __has_include("../include/testmode_on.h")
    if (sTestCall != 0 && RouteWeather_FindRoute(fieldSystem->location->mapId) >= 0) {
        sTestCall = 0;
        if (sTestWeather != 0 || !RouteWeather_FindRare(fieldSystem, slot)) {
            sCallMap = 47; // Route 45
            sCallRoll = sTestWeather != 0 ? sTestWeather - 1 : ROLL_ASH;
        }
        EventSet_Script(fieldSystem, SCRIPT_WEATHER_CALL, NULL);
        return TRUE;
    }
    if (sTestWeather != 0) {
        return FALSE;
    }
#endif

    for (u32 i = 0; i < 8; i++) {
        last |= CheckScriptFlagPassSave(flags, FLAG_WEATHER_CALL_SLOT + i) ? 1 << i : 0;
    }
    if (last == (slot & 0xFF) && !RouteWeather_FindNews(flags, FALSE)) {
        return FALSE;
    }
    if (sCallSteps < STEPS_BEFORE_CALL) {
        sCallSteps++;
        return FALSE;
    }
    // only on the routes themselves, and only once he is in the phone
    if (RouteWeather_FindRoute(fieldSystem->location->mapId) < 0
        || SavePokegear_IsNumberRegistered(SaveData_Pokegear_Get(fieldSystem->savedata), PHONE_CONTACT_JUICE) == PHONE_NOT_REGISTERED) {
        return FALSE;
    }
    sCallSteps = 0;
    if (RouteWeather_FindNews(flags, TRUE)) {
        EventSet_Script(fieldSystem, SCRIPT_WEATHER_CALL, NULL);
        return TRUE;
    }
    for (u32 i = 0; i < 8; i++) {
        if (slot & (1 << i)) {
            SetScriptFlagPassSave(flags, FLAG_WEATHER_CALL_SLOT + i);
        } else {
            ClearScriptFlagPassSave(flags, FLAG_WEATHER_CALL_SLOT + i);
        }
    }
    if (!RouteWeather_FindRare(fieldSystem, slot)) {
        return FALSE;
    }
    EventSet_Script(fieldSystem, SCRIPT_WEATHER_CALL, NULL);
    return TRUE;
}

// for calls that are not about the weather (src/field/mega_ring.c), roll = ROLL_MAX or higher
void RouteWeather_SetCall(u32 roll)
{
    sCallMap = 47; // not in the message
    sCallRoll = roll;
}

BOOL RouteWeather_IsRoute(u32 mapId)
{
    return RouteWeather_FindRoute(mapId) >= 0;
}

// src/juice_phone.c asks what he has to say. the message has the name of the map in it
u16 RouteWeather_GetCallMessage(u16 *callerMap)
{
    *callerMap = sCallMap;
    return PHONE_SCRIPT_WEATHER + sCallRoll;
}

#if __has_include("../include/testmode_on.h")
void RouteWeather_Test(u32 choice)
{
    if (choice == 7) {
        sTestCall = 1;
    } else if (choice == 8) {
        sTestWeather = ROLL_METEOR + 1;
    } else if (choice < 7) {
        sTestWeather = choice;
    }
}
#endif

// ---------------------------------------------------------------- for src/field/weather_encounters.c

void *LONG_CALL Save_LocalFieldData_Get(void *saveData);
u16 LONG_CALL LocalFieldData_GetWeatherType(void *localFieldData);

// the random weather that the player sees right now, it may be from before the last change.
// ROLL_MAX on clear days, away from the routes and where it always rains
u32 RouteWeather_GetCurrentRoll(FieldSystem *fieldSystem)
{
    u32 map = fieldSystem->location->mapId;
    if (RouteWeather_FindRoute(map) < 0 || MapHeader_GetWeatherType(map) != MAP_WEATHER_CLEAR) {
        return ROLL_MAX;
    }
    u32 weather = LocalFieldData_GetWeatherType(Save_LocalFieldData_Get(fieldSystem->savedata));
    u32 roll = 0;
    while (roll < ROLL_MAX && sWeatherIds[roll] != weather) {
        roll++;
    }
    return roll;
}

BOOL RouteWeather_IsTest(void)
{
#if __has_include("../include/testmode_on.h")
    return sTestWeather != 0;
#else
    return FALSE;
#endif
}

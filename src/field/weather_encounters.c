#include "../../include/types.h"

#include "../../include/config.h"
#include "../../include/constants/file.h"
#include "../../include/constants/ability.h"
#include "../../include/constants/species.h"
#include "../../include/encounter_check.h"
#include "../../include/level_cap.h"
#include "../../include/map_events_internal.h"
#include "../../include/pokemon.h"
#include "../../include/route_weather.h"
#include "../../include/save.h"
#include "../../include/script.h"

// custom: Pokemon and legendaries that come out in the weather of the route (src/route_weather.c)

extern u32 gTriggerDouble;

#define WEATHER_MON_PERCENT  30 // of all encounters in the grass
#define LEGENDARY_PERCENT    1
#define METEOR_LEGENDARY     10 // the shower itself is the rare part
#define MAX_LEGENDARY_LEVEL  97 // Red. after him there is no next boss

struct WildSlot {
    u32 species;
    u16 maxLevel;
    u16 minLevel;
};

struct WeatherMons {
    u16 legendaries[4]; // the next one appears once the one before is caught, and none after the last
    u16 mons[5];
};

static const struct WeatherMons sWeatherMons[ROLL_MAX] = {
    [ROLL_RAIN]  = { { SPECIES_KELDEO, SPECIES_MANAPHY, SPECIES_PHIONE, SPECIES_VIRIZION }, { SPECIES_LOTAD, SPECIES_POLIWAG, SPECIES_WOOPER } },
    [ROLL_STORM] = { { SPECIES_THUNDURUS, SPECIES_TORNADUS, SPECIES_GENESECT, SPECIES_COBALION }, { SPECIES_ELEKID, SPECIES_ELECTRIKE, SPECIES_SHINX } },
    [ROLL_FOG]   = { { SPECIES_DARKRAI, SPECIES_CRESSELIA, SPECIES_HOOPA, SPECIES_MEW }, { SPECIES_GASTLY, SPECIES_MISDREAVUS, SPECIES_DUSKULL } },
    [ROLL_ASH]   = { { SPECIES_HEATRAN, SPECIES_VOLCANION, SPECIES_VICTINI, SPECIES_REGISTEEL }, { SPECIES_NUMEL, SPECIES_SLUGMA, SPECIES_SALANDIT, SPECIES_LARVESTA, SPECIES_HOUNDOUR } },
    [ROLL_SNOW]  = { { SPECIES_REGICE, SPECIES_KYUREM, SPECIES_REGIGIGAS, SPECIES_DIANCIE }, { SPECIES_SWINUB, SPECIES_SNORUNT, SPECIES_VANILLITE } },
    [ROLL_SAND]  = { { SPECIES_LANDORUS, SPECIES_REGIROCK, SPECIES_TERRAKION, SPECIES_ZYGARDE }, { SPECIES_SANDILE, SPECIES_GIBLE, SPECIES_LARVITAR } },
    [ROLL_METEOR] = { { SPECIES_DEOXYS }, { SPECIES_CLEFAIRY, SPECIES_LUNATONE, SPECIES_SOLROCK, SPECIES_BELDUM, SPECIES_ELGYEM } },
};

BOOL LONG_CALL Pokedex_CheckMonCaughtFlag(void *pokedex, u16 species);

// before the game picks one of the 12 slots of the grass. the slots are a copy for this encounter.
// the Pokemon keeps the level of whichever slot comes up, a legendary has the level of the next boss
static void RouteWeather_ChangeWildSlots(FieldSystem *fieldSystem, struct WildSlot *slots)
{
    u32 roll = RouteWeather_GetCurrentRoll(fieldSystem);
    if (roll == ROLL_MAX) {
        return;
    }

    const struct WeatherMons *mons = &sWeatherMons[roll];
    u32 percent = roll == ROLL_METEOR ? METEOR_LEGENDARY : LEGENDARY_PERCENT;
    if (RouteWeather_IsTest()) {
        percent = 25;
    }
    u32 species = SPECIES_NONE, level = 0;
    if (gf_rand() % 100 < percent) {
        void *pokedex = SaveData_GetDexPtr(fieldSystem->savedata);
        for (u32 i = 0; i < NELEMS(mons->legendaries) && mons->legendaries[i] != SPECIES_NONE; i++) {
            if (!Pokedex_CheckMonCaughtFlag(pokedex, mons->legendaries[i])) {
                species = mons->legendaries[i];
                level = GetNextBossLevel();
                if (level > MAX_LEGENDARY_LEVEL) {
                    level = MAX_LEGENDARY_LEVEL;
                }
                break;
            }
        }
    }
    if (species == SPECIES_NONE && gf_rand() % 100 < WEATHER_MON_PERCENT) {
        u32 count = 0;
        while (count < NELEMS(mons->mons) && mons->mons[count] != SPECIES_NONE) {
            count++;
        }
        species = mons->mons[gf_rand() % count];
    }
    if (species == SPECIES_NONE) {
        return;
    }
    for (u32 i = 0; i < 12; i++) {
        slots[i].species = species;
        if (level != 0) {
            slots[i].maxLevel = level;
            slots[i].minLevel = level;
        }
    }
}

// during a meteor shower every wild Pokemon has a 1 in 128 chance to be shiny, on top of the normal one.
// AddWildPartyPokemon (enemy_party.c) calls this for every wild Pokemon on the map
#define METEOR_SHINY_ODDS 128
#define METEOR_SHINY_TEST 4

u32 LONG_CALL GetShinySwapPID(struct PartyPokemon *mon); // src/party_menu.c, keeps the nature, the sex and the ability

void RouteWeather_TryMeteorShiny(struct PartyPokemon *mon)
{
    if (RouteWeather_GetCurrentRoll(gFieldSysPtr) == ROLL_METEOR && !MonIsShiny(mon)
        && gf_rand() % (RouteWeather_IsTest() ? METEOR_SHINY_TEST : METEOR_SHINY_ODDS) == 0) {
        u32 pid = GetShinySwapPID(mon);
        SetMonData(mon, MON_DATA_PERSONALITY, &pid);
    }
}

// data/Encounters.c has Pokemon with forms in it (MON_WITH_FORM). Static and Magnet Pull make the game look up the type of
// all slots, and it can't do that with a form number, so with those two the forms wait here until the Pokemon is made
#define SPECIES_BITS 0x7FF

extern u32 space_for_setmondata;
static u8 sWildForms[12];
static u16 sWildFormSpecies[12];

static void WildForms_Hide(struct WildSlot *slots, struct PartyPokemon *leadMon)
{
    u32 ability = GetMonData(leadMon, MON_DATA_ABILITY, NULL);
    BOOL hide = ability == ABILITY_STATIC || ability == ABILITY_MAGNET_PULL;
    for (u32 i = 0; i < NELEMS(sWildForms); i++) {
        sWildForms[i] = hide ? slots[i].species >> 11 : 0;
        if (sWildForms[i] != 0) {
            slots[i].species &= SPECIES_BITS;
            sWildFormSpecies[i] = slots[i].species;
        }
    }
}

// AddWildPartyPokemon (enemy_party.c), it sets the form from space_for_setmondata
void WildForms_Restore(u32 species)
{
    for (u32 i = 0; i < NELEMS(sWildForms); i++) {
        if (sWildForms[i] != 0 && sWildFormSpecies[i] == species) {
            space_for_setmondata = sWildForms[i];
        }
        sWildForms[i] = 0;
    }
}

/**
 *  @brief add the PartyPokemon to the wild "Party"
 *
 *  @param fsys field system structure
 *  @param pp PartyPokemon array to manipulate (is fully overwritten)
 *  @param bw battle work structure
 *  @param encData
 *  @param encArea
 *  @param encInfo
 *  @return TRUE if both were successful; FALSE otherwise
 */
u32 LONG_CALL FieldSystem_GenerateLandRegularEncounter(FieldSystem *fsys UNUSED, struct PartyPokemon *pp, void *bw, void *encData UNUSED, void *encArea, void *encInfo)
{
    u32 ret;
    RouteWeather_ChangeWildSlots(gFieldSysPtr, (struct WildSlot *)encArea); // custom: other Pokemon in the weather of the route
    WildForms_Hide((struct WildSlot *)encArea, pp);
    ret = FieldSystem_GenerateRegularEncounter(pp, 255, encInfo, encArea, 0, 1, bw);

#ifdef IMPLEMENT_WILD_DOUBLE_BATTLES

    if (gTriggerDouble) {
        ret = FieldSystem_GenerateRegularEncounter(pp, 255, encInfo, encArea, 0, 1, bw); // add another mon to the enemy party
    }

#endif

    return ret;
}

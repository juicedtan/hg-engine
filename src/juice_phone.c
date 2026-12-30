#include "../include/types.h"

#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/item.h"
#include "../include/map_events_internal.h"
#include "../include/pokemon.h"
#include "../include/script.h"
#include "../include/task.h"

// custom: Juice is phone contact 25 (Irwin's old spot, see scripts/juice_phone.py).
// Calling him closes the Pokegear after the call, and then the training menu opens.

#define SCRIPT_TRAINING          2075
#define PHONE_CONTACT_ELM        1
#define PHONE_CONTACT_JUICE      25
#define PHONE_NOT_REGISTERED     0xFF
#define PHONE_SCRIPT_JUICE       172 // message 38 of data/text/691.txt
#define START_MENU_STATE_RETURN  15 // back to the menu
#define START_MENU_STATE_RUN     12 // fade in, then run atexit_TaskFunc instead of the menu

void *LONG_CALL PokegearPhone_LaunchApp(FieldSystem *fieldSystem);
void *LONG_CALL SaveData_Pokegear_Get(void *saveData);
u8 LONG_CALL SavePokegear_IsNumberRegistered(void *pokegear, u8 contact);
void LONG_CALL SavePokegear_RegisterPhoneNumber(void *pokegear, u8 contact);
void LONG_CALL FieldSystem_LoadFieldOverlay(FieldSystem *fieldSystem);
void LONG_CALL Heap_FreeExplicit(u32 heapId, void *ptr);

BOOL LONG_CALL PhoneCall_Main(void *callContext);
BOOL LONG_CALL PhoneCall_Exit(void *phoneApp);

// states of the phone app
#define PHONE_MAIN_STATE_INPUT_LOOP      1
#define PHONE_MAIN_STATE_PLAY_CALL       6
#define PHONE_MAIN_STATE_FADE_GEAR_CLOSE 11
#define GEAR_RETURN_CLOSE                4

struct PokegearApp {
    u8 filler_00[0x1C];
    int appReturnCode; // 1C
};

struct PokegearPhoneApp {
    u8 filler_00[0xC];
    struct PokegearApp *pokegear; // 0C
    u8 filler_10[0xB4];
    void *callContext; // C4
};

static BOOL sJuiceIsComing = FALSE;
static BOOL sJuiceCalled = FALSE;

struct PhoneCallState {
    u8 filler_00[0x10];
    struct {
        u8 filler_00[6];
        u16 mapId; // {STRVAR_1 3, 3, 0} in a message is the name of this map
    } *phoneBookEntry; // 10
    u8 filler_14[5];
    u8 isIncomingCall; // 19
};

u16 RouteWeather_GetCallMessage(u16 *callerMap); // src/route_weather.c

// replaces PhoneCall_GetScriptId_Irwin: which message he answers the phone with
u16 JuicePhoneCall_GetScriptId(void *ctx UNUSED, struct PhoneCallState *state)
{
    if (state->isIncomingCall) { // he is the one who calls: rare weather somewhere
        sJuiceCalled = TRUE;
        return RouteWeather_GetCallMessage(&state->phoneBookEntry->mapId);
    }
    sJuiceIsComing = TRUE;
    return PHONE_SCRIPT_JUICE;
}

// replaces PokegearPhone_MainTask_DoPhoneCall: after a call to or from Juice the Pokegear closes, like pressing B on the list
int JuicePhone_DoPhoneCall(struct PokegearPhoneApp *phoneApp)
{
    if (!PhoneCall_Main(phoneApp->callContext)) {
        return PHONE_MAIN_STATE_PLAY_CALL;
    }
    PhoneCall_Exit(phoneApp);
    if (sJuiceIsComing || sJuiceCalled) {
        sJuiceCalled = FALSE;
        phoneApp->pokegear->appReturnCode = GEAR_RETURN_CLOSE;
        return PHONE_MAIN_STATE_FADE_GEAR_CLOSE;
    }
    return PHONE_MAIN_STATE_INPUT_LOOP;
}

// the script's own task goes on top of this one, same as the Pocket Center
static BOOL Task_JuiceTraining(TaskManager *taskManager)
{
    FieldSystem *fieldSystem = taskManager->fieldSystem;
    if (taskManager->state == 0) {
        taskManager->state++;
        fieldSystem->taskman = NULL; // EventSet_Script only starts when no task is running
        EventSet_Script(fieldSystem, SCRIPT_TRAINING, NULL);
        ((TaskManager *)fieldSystem->taskman)->prev = taskManager;
        return FALSE;
    }
    return TRUE;
}

static BOOL Task_StartMenu_PokegearClosed(TaskManager *taskManager)
{
    struct BagViewAppWork *env = taskManager->env;

    FieldSystem_LoadFieldOverlay(taskManager->fieldSystem);
    if (env->atexit_TaskEnv != NULL) {
        Heap_FreeExplicit(HEAPID_WORLD, env->atexit_TaskEnv);
    }
    if (sJuiceIsComing) {
        sJuiceIsComing = FALSE;
        env->atexit_TaskEnv = NULL;
        env->atexit_TaskFunc = Task_JuiceTraining;
        env->state = START_MENU_STATE_RUN;
    } else {
        env->state = START_MENU_STATE_RETURN;
    }
    return FALSE;
}

// replaces Task_StartMenu_Pokegear: also puts Juice in the phone once the player has Elm's number, so always after the starter
BOOL Task_StartMenu_OpenPokegear(TaskManager *taskManager)
{
    struct BagViewAppWork *env = taskManager->env;
    void *pokegear = SaveData_Pokegear_Get(taskManager->fieldSystem->savedata);

    if (SavePokegear_IsNumberRegistered(pokegear, PHONE_CONTACT_ELM) != PHONE_NOT_REGISTERED
        && SavePokegear_IsNumberRegistered(pokegear, PHONE_CONTACT_JUICE) == PHONE_NOT_REGISTERED) {
        SavePokegear_RegisterPhoneNumber(pokegear, PHONE_CONTACT_JUICE);
    }
    sJuiceIsComing = FALSE;
    env->atexit_TaskEnv = PokegearPhone_LaunchApp(taskManager->fieldSystem);
    env->atexit_TaskFunc = Task_StartMenu_PokegearClosed;
    return FALSE;
}
// custom: when he is called he drops in next to the player, and leaves again when the menu is closed
#define JUICE_OVERWORLD_TAG 7000 // data/graphics/overworlds/custom/0000.png
#define JUICE_OBJECT_ID     250  // map objects use low numbers, the player is 255 and the follower 253
#define LARVITAR_OBJECT_ID  249  // he never goes anywhere without his Larvitar

u32 LONG_CALL PlayerAvatar_GetFacingDirection(FIELD_PLAYER_AVATAR *avatar);
u32 LONG_CALL MapObject_CheckCollisionInDirection(LocalMapObject *object, u32 direction); // 1 = out of its range, 2 = wall or height, 4 = somebody there
void LONG_CALL MapObject_Remove(LocalMapObject *object);
BOOL LONG_CALL MetatileBehavior_IsSurfableWater(u8 tile);

static const s8 sStep[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };

// water, stairs, doors
static BOOL Juice_IsBadTile(FieldSystem *fieldSystem, int x, int y)
{
    u8 tile = GetMetatileBehaviorAt(fieldSystem, x, y);
    return MetatileBehavior_IsSurfableWater(tile) || (tile >= 0x5E && tile <= 0x6F);
}

// new objects start at height 0, they have to be on the same floor as the player
static LocalMapObject *Juice_CreateObject(FieldSystem *fieldSystem, int x, int y, u32 direction, u32 sprite, u32 id)
{
    LocalMapObject *object = CreateSpecialFieldObject(fieldSystem->mapObjectMan, x, y, direction, sprite, 0, fieldSystem->location->mapId);
    if (object != NULL) {
        MapObject_SetID(object, id);
        u32 *to = (u32 *)object;
        u32 *from = (u32 *)fieldSystem->playerAvatar->mapObject;
        to[0x50 / 4] = to[0x5C / 4] = to[0x68 / 4] = from[0x68 / 4];
        to[0x74 / 4] = from[0x74 / 4];
    }
    return object;
}

// next to him or else behind him. direction = where he stands, seen from the player. without room Larvitar stays in its ball
static void Juice_AddLarvitar(FieldSystem *fieldSystem, LocalMapObject *juice, int x, int y, u32 direction)
{
    u32 side = direction < 2 ? 3 : 1;
    u32 sides[3] = { side, side ^ 1, direction };
    for (u32 i = 0; i < 3; i++) {
        int x2 = x + sStep[sides[i]][0];
        int y2 = y + sStep[sides[i]][1];
        if ((MapObject_CheckCollisionInDirection(juice, sides[i]) & ~1) == 0 && !Juice_IsBadTile(fieldSystem, x2, y2)) {
            Juice_CreateObject(fieldSystem, x2, y2, direction ^ 1, FollowingPokemon_GetSpriteID(SPECIES_LARVITAR, 0, 0), LARVITAR_OBJECT_ID);
            return;
        }
    }
}

// sprite = 0 for Juice, or the species of a legendary that shows up in the same way (Celebi, Arceus)
// where he stands: in front of the player if that is free, otherwise the first free side. returns 0 for nowhere, or the direction (0-3: up, down, left, right) + 1
u32 Juice_Appear(FieldSystem *fieldSystem, u32 sprite)
{
    FIELD_PLAYER_AVATAR *avatar = fieldSystem->playerAvatar;
    LocalMapObject *player = avatar->mapObject;
    u32 facing = PlayerAvatar_GetFacingDirection(avatar);

    if (avatar->state == PLAYER_STATE_SURFING || GetMapObjectByID(fieldSystem->mapObjectMan, JUICE_OBJECT_ID) != NULL) {
        return 0;
    }
    for (u32 i = 0; i < 5; i++) {
        u32 direction = i == 0 ? facing : i - 1;
        if (direction > 3 || (i != 0 && direction == facing) || (MapObject_CheckCollisionInDirection(player, direction) & ~1) != 0) {
            continue;
        }
        int x = GetPlayerXCoord(avatar) + sStep[direction][0];
        int y = GetPlayerYCoord(avatar) + sStep[direction][1];
        if (Juice_IsBadTile(fieldSystem, x, y)) {
            continue;
        }
        LocalMapObject *juice = Juice_CreateObject(fieldSystem, x, y, direction ^ 1, sprite == 0 ? JUICE_OVERWORLD_TAG : FollowingPokemon_GetSpriteID(sprite, 0, 0), JUICE_OBJECT_ID);
        if (juice == NULL) {
            return 0;
        }
        if (sprite == 0) {
            Juice_AddLarvitar(fieldSystem, juice, x, y, direction);
        }
        return direction + 1;
    }
    return 0;
}

BOOL Juice_IsLarvitarHere(FieldSystem *fieldSystem)
{
    return GetMapObjectByID(fieldSystem->mapObjectMan, LARVITAR_OBJECT_ID) != NULL;
}

// remove = FALSE only checks if he is there
BOOL Juice_IsHere(FieldSystem *fieldSystem, BOOL remove)
{
    LocalMapObject *juice = GetMapObjectByID(fieldSystem->mapObjectMan, JUICE_OBJECT_ID);
    if (juice != NULL && remove) {
        MapObject_Remove(juice);
        LocalMapObject *larvitar = GetMapObjectByID(fieldSystem->mapObjectMan, LARVITAR_OBJECT_ID);
        if (larvitar != NULL) {
            MapObject_Remove(larvitar);
        }
    }
    return juice != NULL;
}

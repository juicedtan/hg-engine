#include "../include/types.h"

#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/item.h"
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

// replaces PhoneCall_GetScriptId_Irwin: which message he answers the phone with
u16 JuicePhoneCall_GetScriptId(void *ctx UNUSED, void *state UNUSED)
{
    sJuiceIsComing = TRUE;
    return PHONE_SCRIPT_JUICE;
}

// replaces PokegearPhone_MainTask_DoPhoneCall: after a call to Juice the Pokegear closes, like pressing B on the list
int JuicePhone_DoPhoneCall(struct PokegearPhoneApp *phoneApp)
{
    if (!PhoneCall_Main(phoneApp->callContext)) {
        return PHONE_MAIN_STATE_PLAY_CALL;
    }
    PhoneCall_Exit(phoneApp);
    if (sJuiceIsComing) {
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

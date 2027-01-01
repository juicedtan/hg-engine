#include "../../include/types.h"

#include "../../include/bag.h"
#include "../../include/constants/species.h"
#include "../../include/message.h"
#include "../../include/pokemon.h"
#include "../../include/pokemon_storage_system.h"
#include "../../include/save.h"
#include "../../include/script.h"

// custom: the researcher at the Ruins of Alph lists the Unown letters the player has not caught yet,
// and once the player has all 28 with them, every Unown fuses into Alphown.
// see _tracker in data/scr_seq/scr_seq_00038_ruins_research_center.s
// lives with the map code, because the always loaded code is full

#define UNOWN_LETTERS     28 // A-Z, !, ?
#define UNOWN_PER_LINE    14

#define CHAR_0            0x0121
#define CHAR_A            0x012B
#define CHAR_EXCLAMATION  0x01AB
#define CHAR_QUESTION     0x01AC
#define CHAR_SPACE        0x01DE
#define CHAR_NEWLINE      0xE000
#define CHAR_END          0xFFFF

#define FLAG_PUZZLE_KABUTO     2423 // A-J, then Aerodactyl R-V, Omanyte K-Q, Ho-Oh W-Z

#define SAVE_PCSTORAGE    41
#define FLAG_ALPHOWN      2604

#define FUSION_READY      0
#define FUSION_MISSING    1
#define FUSION_PARTY_FULL 2

#define TRACKER_NONE      0
#define TRACKER_ALL       1
#define TRACKER_PUZZLES   2
#define TRACKER_RADIO     3
#define TRACKER_LAST_TWO  4

int LONG_CALL Pokedex_GetSeenFormByIdx_Unown(void *pokedex, int idx, u32 caught); // -1 after the last one

int LONG_CALL PokeParty_GetPokeCount(struct Party *party);
void * LONG_CALL SaveArray_Get(SaveData *saveData, int id);
struct BoxPokemon * LONG_CALL PCStorage_GetMonByIndexPair(PCStorage *storage, u32 boxno, u32 slotno);
void LONG_CALL PCStorage_DeleteBoxMonByIndexPair(PCStorage *storage, u32 boxno, u32 slotno);
BOOL LONG_CALL PCStorage_PlaceMonInFirstEmptySlotInAnyBox(PCStorage *storage, struct BoxPokemon *boxMon);

static u32 UnownTracker_GetPuzzle(u32 letter)
{
    if (letter < 10) {
        return 0;
    }
    if (letter < 17) {
        return 2;
    }
    return letter < 22 ? 1 : 3;
}

static void UnownTracker_Buffer(MessageFormat *format, u32 slot, const u16 *text)
{
    String *string = String_New(64, 11);
    CopyU16ArrayToString(string, text);
    SetStringAsPlaceholder(format, slot, string, NULL);
    String_Delete(string);
}

// buffers every letter that is not in the mask, returns how many there are
static u32 UnownTracker_BufferMissing(MessageFormat *format, u32 slot, u32 letters)
{
    u16 text[UNOWN_LETTERS * 2];
    u32 missing = 0, length = 0;

    for (u32 i = 0; i < UNOWN_LETTERS; i++) {
        if (letters & (1 << i)) {
            continue;
        }
        if (missing != 0) {
            text[length++] = missing % UNOWN_PER_LINE == 0 ? CHAR_NEWLINE : CHAR_SPACE;
        }
        text[length++] = i < 26 ? CHAR_A + i : (i == 26 ? CHAR_EXCLAMATION : CHAR_QUESTION);
        missing++;
    }
    text[length] = CHAR_END;
    UnownTracker_Buffer(format, slot, text);
    return missing;
}

// scripts/testmode.py makes this file: while test mode is on he puts all 28 letters in the PC the first time
#if __has_include("../../include/testmode_on.h")
static void UnownTracker_GiveAll(FieldSystem *fieldSystem, void *pokedex)
{
    if (CheckScriptFlag(FLAG_ALPHOWN) || Pokedex_GetSeenFormByIdx_Unown(pokedex, UNOWN_LETTERS - 1, TRUE) >= 0) {
        return;
    }
    struct PartyPokemon *mon = AllocMonZeroed(11);
    for (u32 letter = 0; letter < UNOWN_LETTERS; letter++) {
        CreateMon(mon, SPECIES_UNOWN, 5, 32, FALSE, 0, 0, 0);
        SetMonData(mon, MON_DATA_FORM, &letter);
        UpdatePokedexWithReceivedSpecies(fieldSystem->savedata, mon);
        PCStorage_PlaceMonInFirstEmptySlotInAnyBox(SaveArray_Get(fieldSystem->savedata, SAVE_PCSTORAGE), &mon->box);
    }
    sys_FreeMemoryEz(mon);
}
#endif

// buffers how many were caught (0) and the missing letters (1)
static u32 UnownTracker_Run(FieldSystem *fieldSystem)
{
    MessageFormat **format = FieldSysGetAttrAddr(fieldSystem, SCRIPTENV_MSGFMT);
    void *pokedex = SaveData_GetDexPtr(fieldSystem->savedata);
    u16 text[3];
    u32 caught = 0, count = 0, length = 0;
    u32 result = TRACKER_LAST_TWO;

#if __has_include("../../include/testmode_on.h")
    UnownTracker_GiveAll(fieldSystem, pokedex);
#endif
    for (int i = 0; i < UNOWN_LETTERS; i++) {
        int letter = Pokedex_GetSeenFormByIdx_Unown(pokedex, i, TRUE);
        if (letter < 0) {
            break;
        }
        if (letter < UNOWN_LETTERS && !(caught & (1 << letter))) {
            caught |= 1 << letter;
            count++;
        }
    }
    if (count == 0) {
        return TRACKER_NONE;
    }

    if (count >= 10) {
        text[length++] = CHAR_0 + count / 10;
    }
    text[length++] = CHAR_0 + count % 10;
    text[length] = CHAR_END;
    UnownTracker_Buffer(*format, 0, text);
    if (count == UNOWN_LETTERS) {
        return TRACKER_ALL;
    }

    for (u32 i = 0; i < 26; i++) {
        if (caught & (1 << i)) {
            continue;
        }
        if (!CheckScriptFlag(FLAG_PUZZLE_KABUTO + UnownTracker_GetPuzzle(i))) {
            result = TRACKER_PUZZLES;
        } else if (result != TRACKER_PUZZLES) {
            result = TRACKER_RADIO;
        }
    }
    UnownTracker_BufferMissing(*format, 1, caught);
    return result;
}

static BOOL UnownFusion_IsUnown(struct BoxPokemon *mon)
{
    return GetBoxMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_UNOWN && !GetBoxMonData(mon, MON_DATA_IS_EGG, NULL);
}

// can the fusion happen? it needs one of each letter in the party or the PC. buffers the letters that are not there (1)
static u32 UnownFusion_Check(FieldSystem *fieldSystem)
{
    MessageFormat **format = FieldSysGetAttrAddr(fieldSystem, SCRIPTENV_MSGFMT);
    struct Party *party = SaveData_GetPlayerPartyPtr(fieldSystem->savedata);
    PCStorage *storage = SaveArray_Get(fieldSystem->savedata, SAVE_PCSTORAGE);
    int partyCount = PokeParty_GetPokeCount(party);
    u32 letters = 0;
    BOOL inParty = FALSE;

    for (int i = 0; i < partyCount; i++) {
        struct BoxPokemon *mon = &Party_GetMonByIndex(party, i)->box;
        if (UnownFusion_IsUnown(mon)) {
            letters |= 1 << GetBoxMonData(mon, MON_DATA_FORM, NULL);
            inParty = TRUE;
        }
    }
    for (u32 box = 0; box < NUM_PC_BOXES; box++) {
        for (u32 slot = 0; slot < MONS_PER_BOX; slot++) {
            struct BoxPokemon *mon = PCStorage_GetMonByIndexPair(storage, box, slot);
            if (UnownFusion_IsUnown(mon)) {
                letters |= 1 << GetBoxMonData(mon, MON_DATA_FORM, NULL);
            }
        }
    }
    if (UnownTracker_BufferMissing(*format, 1, letters) != 0) {
        return FUSION_MISSING;
    }
    return partyCount >= 6 && !inParty ? FUSION_PARTY_FULL : FUSION_READY;
}

static void UnownFusion_TakeItem(FieldSystem *fieldSystem, struct BoxPokemon *mon)
{
    u32 item = GetBoxMonData(mon, MON_DATA_HELD_ITEM, NULL);
    if (item != 0) {
        Bag_AddItem(Sav2_Bag_get(fieldSystem->savedata), item, 1, 11);
    }
}

// every Unown in the party and the PC is gone after this, the script gives Alphown
static void UnownFusion_Fuse(FieldSystem *fieldSystem)
{
    struct Party *party = SaveData_GetPlayerPartyPtr(fieldSystem->savedata);
    PCStorage *storage = SaveArray_Get(fieldSystem->savedata, SAVE_PCSTORAGE);

    for (int i = PokeParty_GetPokeCount(party) - 1; i >= 0; i--) {
        struct BoxPokemon *mon = &Party_GetMonByIndex(party, i)->box;
        if (UnownFusion_IsUnown(mon)) {
            UnownFusion_TakeItem(fieldSystem, mon);
            PokeParty_Delete(party, i);
        }
    }
    for (u32 box = 0; box < NUM_PC_BOXES; box++) {
        for (u32 slot = 0; slot < MONS_PER_BOX; slot++) {
            struct BoxPokemon *mon = PCStorage_GetMonByIndexPair(storage, box, slot);
            if (UnownFusion_IsUnown(mon)) {
                UnownFusion_TakeItem(fieldSystem, mon);
                PCStorage_DeleteBoxMonByIndexPair(storage, box, slot);
            }
        }
    }
}

u32 Juice_WalkUp(FieldSystem *fieldSystem); // src/field/mega_ring.c
BOOL LONG_CALL Script_RunNewCmd(SCRIPTCONTEXT *ctx); // src/script_new_cmds.c, has the list of all commands

// the game calls this one, and it passes on everything that has nothing to do with Unown
BOOL Script_RunNewCmdField(SCRIPTCONTEXT *ctx)
{
    u8 sw = ctx->script_ptr[0];

    if (sw == 18) { // SCRIPT_NEW_CMD_JUICE_WALK_UP
        ctx->script_ptr++;
        SetScriptVar(ScriptReadHalfword(ctx), Juice_WalkUp(ctx->fsys));
        return FALSE;
    }
    if (sw < 9 || sw > 11) {
        return Script_RunNewCmd(ctx);
    }
    ctx->script_ptr++;
    u16 var = ScriptReadHalfword(ctx);
    if (sw == 9) {
        SetScriptVar(var, UnownTracker_Run(ctx->fsys));
    } else if (sw == 10) {
        SetScriptVar(var, UnownFusion_Check(ctx->fsys));
    } else {
        UnownFusion_Fuse(ctx->fsys);
    }
    return FALSE;
}

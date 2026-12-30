#include "../include/party_menu.h"

#include "../include/bag.h"
#include "../include/battle.h"
#include "../include/config.h"
#include "../include/constants/file.h"
#include "../include/constants/item.h"
#include "../include/constants/moves.h"
#include "../include/constants/sndseq.h"
#include "../include/constants/species.h"
#include "../include/map_events_internal.h"
#include "../include/message.h"
#include "../include/overlay.h"
#include "../include/pokemon.h"
#include "../include/sound.h"
#include "../include/types.h"
#include "../include/window.h"

extern const u16 sButtonFrameTileOffsets[];
extern const u8 sButtonRects[][4];
extern const WindowTemplate sButtonWindowTemplates[];
extern const s8 sButtonWindowIDs[][2][8];

// mirrors the button layout
static const u8 sPartyMenuRotomCatalogFormOrder[] = { 3, 4, 5, /*quit*/ 0, 0, 1, 2 };

u32 LONG_CALL getButtonColorDepressed(int selection);
u32 LONG_CALL getButtonColorRaised(int selection);
void PartyMenu_ShowRotomCatalogList(struct PartyMenu *partyMenu);

void LONG_CALL PartyMonContextMenuAction_RelicSong(struct PartyMenu *partyMenu, int *pState);
extern u32 partyMenuSignal;

// custom: scripts/testmode.py makes this file, so Shiny Swap only exists while test mode is on
// custom: also for shiny Pokemon in a meteor shower (src/field/weather_encounters.c)
// finds a personality value with the opposite shininess that keeps the nature, the sex, the ability bit and the order the data is stored in
u32 GetShinySwapPID(struct PartyPokemon *mon)
{
    u32 pid = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
    u32 otid = GetMonData(mon, MON_DATA_OTID, NULL);
    u32 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u32 form = GetMonData(mon, MON_DATA_FORM, NULL);
    u32 ids = (otid >> 16) ^ (otid & 0xFFFF);
    u32 sex = GrabSexFromSpeciesAndForm(species, pid, form);
    u32 first = MonIsShiny(mon) ? 0x100 : 0; // 0-7 is shiny
    u32 last = MonIsShiny(mon) ? 0x200 : 8;

    for (u32 i = 0; i < 0x1000; i++) {
        u32 low = (pid & 0xE001) | ((((pid >> 1) + i) & 0xFFF) << 1);
        for (u32 value = first; value < last; value++) {
            u32 high = low ^ ids ^ value;
            u32 newPid = (high << 16) | low;
            if (((newPid ^ pid) & 0x3E001) == 0 && newPid % 25 == pid % 25 && GrabSexFromSpeciesAndForm(species, newPid, form) == sex) {
                return newPid;
            }
        }
    }
    return pid;
}

#define NARC_FILE_ABILITY_NAMES 720
#define MSG_CHANGED_FORME       188
#define MSG_ARMOR_ON            231
#define MSG_ARMOR_OFF           232

// custom: puts the name of the mon's Ability in the second blank of the next message
static void BufferMonAbilityName(struct PartyMenu *partyMenu, struct PartyPokemon *mon)
{
    MsgData *names = NewMsgDataFromNarc(MSGDATA_LOAD_LAZY, ARC_MSG_DATA, NARC_FILE_ABILITY_NAMES, HEAP_ID_PARTY_MENU);
    String *name = NewString_ReadMsgData(names, GetMonData(mon, MON_DATA_ABILITY, NULL));
    SetStringAsPlaceholder(partyMenu->msgFormat, 1, name, NULL);
    String_Delete(name);
    DestroyMsgData(names);
}

// custom: the message after a form change from an item (UseItemMonAttrLoadDiffMessage_hook). The Mewtwo Armor also tells the new Ability
u32 LONG_CALL PartyMenu_GetFormChangeMessage(struct PartyMenu *partyMenu)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);

    if (partyMenu->args->itemId != ITEM_MEWTWO_ARMOR) {
        return MSG_CHANGED_FORME;
    }
    BufferMonAbilityName(partyMenu, mon);
    return GetMonData(mon, MON_DATA_FORM, NULL) != 0 ? MSG_ARMOR_ON : MSG_ARMOR_OFF;
}

#if __has_include("../include/testmode_on.h")
#define TESTMODE_SHINY_SWAP
#define PARTY_MON_CONTEXT_MENU_ABILITY_SWAP (PARTY_MON_CONTEXT_MENU_MAX + 2)
#define MSG_ABILITY_SWAP                    229
#define MSG_ABILITY_IS_NOW                  230
void LONG_CALL PartyMonContextMenuAction_AbilitySwap(struct PartyMenu *partyMenu, int *pState);
#define PARTY_MON_CONTEXT_MENU_SHINY_SWAP (PARTY_MON_CONTEXT_MENU_MAX + 1)
#define MSG_SHINY_SWAP                    227
#define MSG_COLORS_CHANGED                228
void LONG_CALL PartyMonContextMenuAction_ShinySwap(struct PartyMenu *partyMenu, int *pState);
void LONG_CALL PartyMonContextMenuAction_TestFly(struct PartyMenu *partyMenu, int *pState);
#endif

u8 LONG_CALL sub_0207B0B0(struct PartyMenu *wk, u8 *buf)
{
    struct PartyPokemon *pp = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
    u16 move;
    u8 fieldMoveIndex = 0;
    u8 i;
    u8 count = 0;
    u8 fieldEffect;

    u8 isEgg = GetMonData(pp, MON_DATA_IS_EGG, NULL);
    u32 item = GetMonData(pp, MON_DATA_HELD_ITEM, NULL);

    buf[count] = PARTY_MON_CONTEXT_MENU_SUMMARY;
    ++count;
    if (!FieldSystem_MapIsBattleTowerMultiPartnerSelectRoom(wk->args->fieldSystem)) {
        buf[count] = PARTY_MON_CONTEXT_MENU_SWITCH;
        ++count;
        if (!isEgg) {
            if (IS_ITEM_MAIL(item)) {
                buf[count] = PARTY_MON_CONTEXT_MENU_MAIL;
            } else {
                buf[count] = PARTY_MON_CONTEXT_MENU_ITEM;
            }
            ++count;
            buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
            ++count;

            // here is where a custom check would go.  replace the below for loop with your own checks

            for (i = 0; i < MAX_MON_MOVES; ++i) {
                move = GetMonData(pp, MON_DATA_MOVE1 + i, NULL);
                if (move == MOVE_NONE) {
                    break;
                }

                fieldEffect = MoveId_GetFieldEffectId(move);
                if (move == MOVE_RELIC_SONG && GetMonData(pp, MON_DATA_SPECIES, NULL) == SPECIES_MELOETTA) { // custom: swaps form, see sub_0207AFC4
                    fieldEffect = PARTY_MON_CONTEXT_MENU_MAX;
                }
                if (fieldEffect != 0xFF) {
                    buf[count] = fieldEffect;
                    ++count;
                    PartyMenu_ContextMenuAddFieldMove(wk, move, fieldMoveIndex);
                    ++fieldMoveIndex;
                }
            }
#ifdef TESTMODE_SHINY_SWAP
            BOOL hasFly = FALSE;
            for (i = 0; i < count; i++) {
                hasFly |= buf[i] == PARTY_MON_CONTEXT_MENU_FLY;
            }
            if (!hasFly && fieldMoveIndex < MAX_MON_MOVES) {
                buf[count] = PARTY_MON_CONTEXT_MENU_FLY;
                ++count;
                PartyMenu_ContextMenuAddFieldMove(wk, MOVE_FLY, fieldMoveIndex);
                ++fieldMoveIndex;
            }
            if (fieldMoveIndex < MAX_MON_MOVES) { // there is only room for 4 of these
                buf[count] = PARTY_MON_CONTEXT_MENU_SHINY_SWAP;
                ++count;
                ReadMsgDataIntoString(wk->msgData, MSG_SHINY_SWAP, wk->contextMenuStrings[PARTY_MON_CONTEXT_MENU_FIELD_MOVES_BEGIN + fieldMoveIndex]);
                ++fieldMoveIndex;
            }
            if (fieldMoveIndex < MAX_MON_MOVES) {
                buf[count] = PARTY_MON_CONTEXT_MENU_ABILITY_SWAP;
                ++count;
                ReadMsgDataIntoString(wk->msgData, MSG_ABILITY_SWAP, wk->contextMenuStrings[PARTY_MON_CONTEXT_MENU_FIELD_MOVES_BEGIN + fieldMoveIndex]);
            }
#endif
        } else {
            buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
            ++count;
        }
    } else {
        buf[count] = PARTY_MON_CONTEXT_MENU_QUIT;
        ++count;
    }

    return count;
}

void LONG_CALL sub_0207AFC4(struct PartyMenu *wk)
{
    ClearFrameAndWindow2(&wk->windows[PARTY_MENU_WINDOW_ID_32], TRUE);

    u8 *buf;
    buf = sys_AllocMemory(HEAP_ID_PARTY_MENU, MAX_BUTTONS_IN_PARTY_MENU);
    u8 numItems;

    switch (wk->args->context) //(partyMenu->args->context)
    {
    case PARTY_MENU_CONTEXT_0:
        numItems = sub_0207B0B0(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_UNION_ROOM_BATTLE_SELECT:
    case PARTY_MENU_CONTEXT_17:
        numItems = sub_0207B23C(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_ATTACH_CAPSULE:
        numItems = PartyMenu_SetContextMenuItems_GiveCapsule(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_18:
        numItems = sub_0207B1C8(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_SPIN_TRADE:
        numItems = PartyMenu_SetContextMenuItems_SpinTrade(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_BATTLE_HALL:
        numItems = PartyMenu_SetContextMenuItems_BattleHallEntry(wk, buf);
        break;
    case PARTY_MENU_CONTEXT_23:
        numItems = sub_0207B2DC(wk, buf);
        break;
    default:
        numItems = sub_0207B200(wk, buf);
        break;
    }

    PartyMenu_OpenContextMenu(wk, buf, numItems);
    if (wk->args->context == PARTY_MENU_CONTEXT_0) { // custom: relic song gets its own action
        for (u32 i = 0; i < numItems; i++) {
            if (buf[i] == PARTY_MON_CONTEXT_MENU_MAX) {
                wk->listMenuItems[i].value = (int)PartyMonContextMenuAction_RelicSong;
            }
#ifdef TESTMODE_SHINY_SWAP
            if (buf[i] == PARTY_MON_CONTEXT_MENU_FLY) {
                wk->listMenuItems[i].value = (int)PartyMonContextMenuAction_TestFly;
            }
            if (buf[i] == PARTY_MON_CONTEXT_MENU_SHINY_SWAP) {
                wk->listMenuItems[i].value = (int)PartyMonContextMenuAction_ShinySwap;
            }
            if (buf[i] == PARTY_MON_CONTEXT_MENU_ABILITY_SWAP) {
                wk->listMenuItems[i].value = (int)PartyMonContextMenuAction_AbilitySwap;
            }
#endif
        }
    }
    Heap_FreeExplicit(HEAP_ID_PARTY_MENU, buf);
    sub_0207D1C8(wk);
    PartyMenu_PrintMessageOnWindow33(wk, -1, TRUE);
    thunk_Sprite_SetPalIndex(wk->sprites[PARTY_MENU_SPRITE_ID_CURSOR], 1);
}

/*
 * @brief hooks rare candy usage in the bag to allow for repeated use without returning to the bag between each
 * thanks to yako for the format
 */
int PartyMenu_ItemUseFunc_LevelUpLearnMovesLoop_Case6(struct PartyMenu *wk)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(wk->args->party, wk->partyMonIndex);
    wk->args->species = GetMonEvolution(wk->args->party, mon, EVOCTX_LEVELUP, EVO_NONE, (int *)&wk->args->evoMethod);
    if (wk->args->species != SPECIES_NONE) {
        wk->args->selectedAction = 0x9;
        return 0x20;
    }
    wk->args->selectedAction = 0x0;
    if (Bag_HasItem(wk->args->bag, wk->args->itemId, 1, HEAP_ID_PARTY_MENU)) {
        ClearFrameAndWindow2(&wk->windows[34], TRUE);
        PartyMenu_PrintMessageOnWindow32(wk, 33, TRUE); // message index in 300.txt
        return 0x4;
    }
    return 0x20;
}

/*
 * @brief hooks into the ending of pokeheartgold PartyMenu_ItemUseFunc_WaitTextPrinterThenExit
 * to allow for item reuse if not an evo item and the bag has more of the item
 */
int PartyMenu_ItemUseFunc_ReuseItem(struct PartyMenu *wk)
{
    wk->args->selectedAction = 0;
    if (GetItemData(wk->args->itemId, ITEM_PARAM_EVOLUTION, HEAP_ID_PARTY_MENU) == 0 && Bag_HasItem(wk->args->bag, wk->args->itemId, 1, HEAP_ID_PARTY_MENU)) {
        ClearFrameAndWindow2(&wk->windows[34], TRUE);
        PartyMenu_PrintMessageOnWindow32(wk, 33, TRUE); // message index in 300.txt
        return 0x4;
    }
    return 0x20;
}

void PartyMenu_LearnMoveToSlot(struct PartyMenu *partyMenu, struct PartyPokemon *mon, int moveIdx)
{
    int data = partyMenu->args->moveId;
    SetMonData(mon, MON_DATA_MOVE1 + moveIdx, &data);
    data = 0;
    SetMonData(mon, MON_DATA_MOVE1PPUP + moveIdx, &data);
    data = GetMoveMaxPP(partyMenu->args->moveId, 0);
    SetMonData(mon, MON_DATA_MOVE1PP + moveIdx, &data);
    if (partyMenu->args->itemId != ITEM_NONE) {
#ifdef REUSABLE_TMS
        BOOL consumeItem = IS_ITEM_TR(partyMenu->args->itemId);
#else
        BOOL consumeItem = IS_ITEM_TM(partyMenu->args->itemId) || IS_ITEM_TR(partyMenu->args->itemId);
#endif // REUSABLE_TMS
        if (consumeItem) {
            Bag_TakeItem(partyMenu->args->bag, partyMenu->args->itemId, 1, HEAP_ID_PARTY_MENU);
        }
        MonApplyFriendshipMod(mon, 4, PartyMenu_GetCurrentMapSec(partyMenu));
        ApplyMonMoodModifier(mon, 3);
    }
}

void LONG_CALL PartyMonContextMenuAction_RotomCatalog(struct PartyMenu *partyMenu, int *pState)
{
    u8 form = 0;
    u8 sel = partyMenu->contextMenuButtonAnim.selection;
    if (sel <= 6) {
        form = sPartyMenuRotomCatalogFormOrder[sel];
    }
    partyMenu->args->species = PokeOtherFormMonsNoGet(SPECIES_ROTOM, form);
    Mon_UpdateRotomForm(Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex), form, 0);
    // TODO eventually expand PartyMenu_FormChangeScene_Begin with animations for Rotom
    PartyMenu_FormChangeScene_Begin(partyMenu);
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    *pState = PARTY_MENU_STATE_FORM_CHANGE_ANIM;
}

#define MSG_CHANGED_FORME 188
void LONG_CALL PartyMenu_RefreshMonIcon(struct PartyMenu *partyMenu, u8 partySlot);

// custom: closes the little menu, prints a message that starts with the pokémon's name, then goes back to picking a party member
static void PartyMenu_PrintSwapMessageAndStay(struct PartyMenu *partyMenu, int *pState, struct PartyPokemon *mon, u32 msgId)
{
    ClearFrameAndWindow2(&partyMenu->windows[PARTY_MENU_WINDOW_ID_33], TRUE);
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    PartyMenu_DisableMainScreenBlend_AfterYesNo();

    String *string = NewString_ReadMsgData(partyMenu->msgData, msgId);
    BufferBoxMonNickname(partyMenu->msgFormat, 0, &mon->box);
    StringExpandPlaceholders(partyMenu->msgFormat, partyMenu->formattedStrBuf, string);
    String_Delete(string);
    PartyMenu_PrintMessageOnWindow34(partyMenu, -1, TRUE);
    partyMenu->afterTextPrinterState = PARTY_MENU_STATE_3;
    *pState = PARTY_MENU_STATE_WAIT_TEXT_PRINTER;
}

// custom: using relic song from the party menu swaps meloetta between its aria and pirouette forms
void LONG_CALL PartyMonContextMenuAction_RelicSong(struct PartyMenu *partyMenu, int *pState)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);

    u32 form = GetMonData(mon, MON_DATA_FORM, NULL) ^ 1;

    ChangePartyPokemonToForm(mon, form);
    PartyMenu_RefreshMonIcon(partyMenu, partyMenu->partyMonIndex);
    PlayCry(SPECIES_MELOETTA, form);
    PartyMenu_PrintSwapMessageAndStay(partyMenu, pState, mon, MSG_CHANGED_FORME);
}

#ifdef TESTMODE_SHINY_SWAP
#define MSG_CANT_USE_THAT_HERE 101
#define FLAG_HAVE_FOLLOWER     2401
#define FLAG_ROCKET_COSTUME    2409

// Fly for everybody, without the badge. the vanilla checks for the map, a partner and the Rocket outfit still count
void LONG_CALL PartyMonContextMenuAction_TestFly(struct PartyMenu *partyMenu, int *pState)
{
    BOOL (*isFlyAllowed)(u32 mapId) = (BOOL (*)(u32))(0x0203B454 | 1); // MapHeader_IsFlyAllowed
    BOOL ok = isFlyAllowed(partyMenu->args->fieldSystem->location->mapId) && !CheckScriptFlag(FLAG_HAVE_FOLLOWER) && !CheckScriptFlag(FLAG_ROCKET_COSTUME);

    if (!ok) {
        ClearFrameAndWindow2(&partyMenu->windows[PARTY_MENU_WINDOW_ID_33], TRUE);
    }
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    PartyMenu_DisableMainScreenBlend_AfterYesNo();
    if (ok) {
        partyMenu->args->selectedAction = PARTY_MENU_ACTION_RETURN_FLY;
        *pState = PARTY_MENU_STATE_BEGIN_EXIT;
    } else {
        PartyMenu_PrintMessageOnWindow34(partyMenu, MSG_CANT_USE_THAT_HERE, TRUE);
        partyMenu->afterTextPrinterState = PARTY_MENU_STATE_3;
        *pState = PARTY_MENU_STATE_WAIT_TEXT_PRINTER;
    }
}

// these three are only hooked while test mode is on, scripts/testmode.py adds the lines to the hooks file.
// nothing is written to the save: the towns just look like they were visited
BOOL TestMode_FlypointFlagAction(void *state, u32 action, u32 flypoint)
{
    if (action == 2) { // check
        return TRUE;
    }
    if (action == 1) {
        SetScriptFlagPassSave(state, 2480 + flypoint);
    } else {
        ClearScriptFlagPassSave(state, 2480 + flypoint);
    }
    return FALSE;
}

// the whole map, Kanto included
u32 TestMode_GetMapUnlockLevel(void *pokegear UNUSED)
{
    return 2;
}

// Johto to Kanto and back
BOOL TestMode_FlyAnywhere(void)
{
    return TRUE;
}

void LONG_CALL PartyMonContextMenuAction_ShinySwap(struct PartyMenu *partyMenu, int *pState)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);
    u32 pid = GetShinySwapPID(mon);

    SetMonData(mon, MON_DATA_PERSONALITY, &pid);
    PlaySE(SEQ_SE_PL_W363);
    PartyMenu_PrintSwapMessageAndStay(partyMenu, pState, mon, MSG_COLORS_CHANGED);
}

// goes first ability -> second ability -> hidden ability -> first ability, skipping empty and repeated ones
void LONG_CALL PartyMonContextMenuAction_AbilitySwap(struct PartyMenu *partyMenu, int *pState)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(partyMenu->args->party, partyMenu->partyMonIndex);
    u32 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u32 form = GetMonData(mon, MON_DATA_FORM, NULL);
    u32 pidSlot = GetMonData(mon, MON_DATA_PERSONALITY, NULL) & 1;
    u32 current = GetMonData(mon, MON_DATA_ABILITY, NULL);
    u32 abilities[3];
    u32 slot;

    abilities[0] = PokeFormNoPersonalParaGet(species, form, PERSONAL_ABILITY_1);
    abilities[1] = PokeFormNoPersonalParaGet(species, form, PERSONAL_ABILITY_2);
    abilities[2] = GetMonHiddenAbility(species, form);

    if (GET_MON_HIDDEN_ABILITY_BIT(mon) && abilities[2] != 0) {
        slot = 2;
    } else if (abilities[1] != 0) {
        slot = pidSlot ^ (GET_MON_SWAP_ABILITY_SLOT_BIT(mon) != 0);
    } else {
        slot = 0;
    }

    for (u32 i = 1; i < 3; i++) {
        u32 next = (slot + i) % 3;
        if (abilities[next] != 0 && abilities[next] != current) {
            if ((GET_MON_HIDDEN_ABILITY_BIT(mon) != 0) != (next == 2)) {
                TOGGLE_MON_HIDDEN_ABILITY_BIT(mon)
            }
            if (next != 2 && abilities[1] != 0 && (pidSlot ^ (GET_MON_SWAP_ABILITY_SLOT_BIT(mon) != 0)) != next) {
                TOGGLE_MON_SWAP_ABILITY_SLOT_BIT(mon)
            }
            ResetPartyPokemonAbility(mon);
            break;
        }
    }

    BufferMonAbilityName(partyMenu, mon);
    PlaySE(SEQ_SE_PL_W363);
    PartyMenu_PrintSwapMessageAndStay(partyMenu, pState, mon, MSG_ABILITY_IS_NOW);
}
#endif

void LONG_CALL PartyMonContextMenuAction_QuitToBag(struct PartyMenu *partyMenu, int *pState)
{
    // clean up submenu UI elements
    ClearFrameAndWindow2(&partyMenu->windows[PARTY_MENU_WINDOW_ID_33], TRUE);
    PartyMenu_DeleteContextMenuAndList(partyMenu);
    PartyMenu_DisableMainScreenBlend_AfterYesNo();

    // fully quit out rather than just quitting the submenu
    partyMenu->args->selectedAction = PARTY_MENU_ACTION_RETURN_0;
    *pState = PARTY_MENU_STATE_BEGIN_EXIT;
}

int LONG_CALL PartyMenu_HandleUseItemOnMon(struct PartyMenu *partyMenu)
{
    u32 ovyId, target, offset;
    // clang-format off
    u16 (*internalFunc)(struct PartyMenu *);
    // clang-format on

    ovyId = OVERLAY_PARTY_HANDLEUSEITEMONMON;
    offset = 0x023C0400 | 1;

    HandleLoadOverlay(ovyId, 2);
    // clang-format off
    internalFunc = (u16 (*)(struct PartyMenu *))(offset);
    // clang-format on
    target = internalFunc(partyMenu);
    UnloadOverlayByID(ovyId);

    return target;
}

void LONG_CALL PartyMenu_PrintContextMenuItemText(struct PartyMenu *partyMenu, struct PartyMenuContextMenu *contextMenu, int numItems, int selection, int state, BOOL depressed)
{
    u32 color;
    u32 y;
    u32 x = 0;
    u32 fillValue;
    u8 windowId;

    windowId = sButtonWindowIDs[numItems - 1][state][selection];

    if (windowId == 7) {
        if (depressed == FALSE) {
            fillValue = 4;
            color = MAKE_TEXT_COLOR(14, 15, 4);
        } else {
            fillValue = 11;
            color = MAKE_TEXT_COLOR(14, 15, 11);
        }
        y = 4;
        x = FontID_String_GetCenterAlignmentX(4, contextMenu->items[selection].text, 0, GetWindowWidth(&partyMenu->contextMenuButtonWindows[windowId]) * 8);
    } else {
        if (partyMenu->args->itemId == ITEM_ROTOM_CATALOG) {
            // use the normal white colored text instead of blue field move text
            if (depressed == FALSE) {
                fillValue = 4;
                color = MAKE_TEXT_COLOR(14, 15, 4);
            } else {
                fillValue = 11;
                color = MAKE_TEXT_COLOR(14, 15, 11);
            }
        } else {
            if (depressed == FALSE) {
                fillValue = 4;
                color = getButtonColorRaised(selection);
            } else {
                fillValue = 11;
                color = getButtonColorDepressed(selection);
            }
        }
        y = 0;
    }
    FillWindowPixelBuffer(&partyMenu->contextMenuButtonWindows[windowId], fillValue);
    AddTextPrinterParameterizedWithColor(&partyMenu->contextMenuButtonWindows[windowId], 4, contextMenu->items[selection].text, x, y, TEXT_SPEED_NOTRANSFER, color, NULL);
    ScheduleWindowCopyToVram(&partyMenu->contextMenuButtonWindows[windowId]);
}

void LONG_CALL sub_0207E3A8(struct PartyMenu *partyMenu, int numItems, int selection, int state, int frameType)
{
    u16 tiles[8];
    s8 id = sButtonWindowIDs[numItems - 1][state][selection];

    // shallow copy vanilla rectangle
    u8 tempRect[4];
    const u8 *rect = sButtonRects[id];
    tempRect[0] = rect[0];
    tempRect[1] = rect[1];
    tempRect[2] = rect[2];
    tempRect[3] = rect[3];

    // nudge down one tile to line up columns
    if (partyMenu->args->itemId == ITEM_ROTOM_CATALOG) {
        if (id == 0 || id == 1 || id == 2) {
            tempRect[1] -= 1;
        }
    }

    u32 tileStart;
    if (frameType == 0) {
        tileStart = 0x2000;
    } else if (frameType == 1) {
        tileStart = 0x2009;
    } else {
        tileStart = 0x2012;
    }
    tileStart += 10;
    for (int i = 0; i < 8; ++i) { // MAX_BUTTONS_IN_PARTY_MENU ?
        tiles[i] = tileStart + sButtonFrameTileOffsets[i];
    }

    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[0], tempRect[0], tempRect[1], 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[1], tempRect[0] + tempRect[2] - 1, tempRect[1], 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[2], tempRect[0], tempRect[1] + tempRect[3] - 1, 1, 1);
    LoadRectToBgTilemapRect(partyMenu->bgConfig, 0, &tiles[3], tempRect[0] + tempRect[2] - 1, tempRect[1] + tempRect[3] - 1, 1, 1);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[4], tempRect[0], tempRect[1] + 1, 1, tempRect[3] - 2, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[5], tempRect[0] + tempRect[2] - 1, tempRect[1] + 1, 1, tempRect[3] - 2, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[6], tempRect[0] + 1, tempRect[1], tempRect[2] - 2, 1, TILEMAP_FILL_OVWT_PAL);
    FillBgTilemapRect(partyMenu->bgConfig, 0, tiles[7], tempRect[0] + 1, tempRect[1] + tempRect[3] - 1, tempRect[2] - 2, 1, TILEMAP_FILL_OVWT_PAL);
}

void LONG_CALL PartyMenu_StartContextMenuButtonPressAnim_FromCursorObj(struct PartyMenu *partyMenu, PartyMenuContextMenuCursor *cursor, int followUpState)
{
    int followUpStateTmp = followUpState;

    // intercept cancel signals sent from the B button to properly route to the Quit button for specific items
    u8 idx = cursor->numItems - 1;
    if (partyMenu->args && partyMenu->args->itemId == ITEM_ROTOM_CATALOG && followUpState == LIST_CANCEL) {
        for (int i = 0; i < cursor->numItems; i++) {
            if ((u32)cursor->menu.items[i].value == (u32)PartyMonContextMenuAction_QuitToBag) {
                idx = i;
                break;
            }
        }
        cursor->selection = idx;
        followUpStateTmp = cursor->menu.items[idx].value;
    }

    PartyMenuContextButtonAnimData *animData = &partyMenu->contextMenuButtonAnim;

    animData->autoAnimTimer = 0;
    animData->buttonAnimState = 0;
    animData->template = &cursor->menu;
    animData->numItems = cursor->numItems;
    animData->selection = cursor->selection;
    animData->state = cursor->state;
    animData->followUpState = followUpStateTmp;
    animData->active = TRUE;
}

/**
 *  @brief check if a rotom catalog can be used on a PartyPokemon
 *
 *  @param pp PartyPokemon to check reveal glass against
 *  @return TRUE if rotom catalog can be used; FALSE otherwise
 */
BOOL CanUseRotomCatalog(struct PartyPokemon *pp)
{
    return GetMonData(pp, MON_DATA_SPECIES, NULL) == SPECIES_ROTOM;
}

BOOL LONG_CALL Mon_CanUseGracidea(struct PartyPokemon *mon)
{
    struct RTCTime time;
    int species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    int form = GetMonData(mon, MON_DATA_FORM, NULL);
    int status = GetMonData(mon, MON_DATA_STATUS, NULL);
    int hp = GetMonData(mon, MON_DATA_HP, NULL);
    // BOOL fatefulEncounter = GetMonData(mon, MON_DATA_FATEFUL_ENCOUNTER, NULL);
    GF_RTC_CopyTime(&time);

    if (species == SPECIES_SHAYMIN && form == 0 && hp != 0 && !(status & STATUS_FREEZE) && (time.hour >= 4 && time.hour < 20)) {
        return TRUE;
    } else {
        return FALSE;
    }
}

BOOL LONG_CALL CanUseItemOnMonInParty(struct Party *party, u16 itemID, s32 partyIdx, s32 moveIdx, u32 heapID)
{
    struct PartyPokemon *mon = Party_GetMonByIndex(party, partyIdx);

    if (GetItemData(itemID, ITEM_PARAM_LEVEL_UP, heapID) && GetMonData(mon, MON_DATA_LEVEL, NULL) == 100 && GetMonEvolution(party, mon, EVOCTX_LEVELUP, itemID, NULL)) {
        return TRUE;
    }

    if (itemID == ITEM_ROTOM_CATALOG) {
        return CanUseRotomCatalog(mon);
    }

#if defined(IMPLEMENT_LEVEL_CAP) && defined(UNCAP_CANDIES_FROM_LEVEL_CAP)
    int currentLevel = GetMonData(mon, MON_DATA_LEVEL, NULL);
    if (GetItemData(itemID, ITEM_PARAM_LEVEL_UP, heapID)) {
        if (currentLevel < 100 && itemID == ITEM_RARE_CANDY) {
            return TRUE;
        }
    }
#endif
    return CanUseItemOnPokemon(mon, itemID, moveIdx, heapID);
}

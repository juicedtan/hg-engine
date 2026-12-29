#include "../include/types.h"
#include "../include/config.h"
#include "../include/pokemon.h"
#include "../include/constants/species.h"

// custom: Pokemon with more than one way to evolve by leveling up ask before they do it.
// evo_prompt_hook (asm/other_hook.s) runs this every frame, before the evolution scene does its own step

extern u16 gEvolutionSceneOverride[2][2]; // [1] = {species, form} it evolves into

struct EvolutionScene {
    u8 unk_00[0x60];
    u16 species;      // 0x60
    u16 target;       // 0x62
    u8 step;          // 0x64
    u8 textPrinter;   // 0x65
    u8 timer;         // 0x66
    u8 unk_67[0x78 - 0x67];
    int method;       // 0x78, EVO_*
    u8 unk_7C[0x8C - 0x7C];
    u8 yesWindow[16]; // 0x8C
    u8 noWindow[16];  // 0x9C
};

#define EvolutionScene_PrintMessage ((u8 (*)(struct EvolutionScene *, int msg))(0x020772F8 | 1))
#define EvolutionScene_PrintButton  ((void (*)(struct EvolutionScene *, void *window, void *msgData, int msg))(0x02075804 | 1))
#define EvolutionScene_ShowYesNo    ((void (*)(struct EvolutionScene *, int which))(0x0207584C | 1))
#define EvolutionScene_CheckYesNo   ((int (*)(struct EvolutionScene *))(0x02075A04 | 1)) // 0 while waiting, 1 yes, 2 no
#define StopBGM                     ((void (*)(int seq, int fade))(0x02005EB4 | 1))
u8 LONG_CALL TextPrinterCheckActive(u8 printer);

enum {
    STEP_BEFORE_ANIMATION = 6, // the Pokemon has cried and the music starts, nothing has changed yet
    STEP_STOPPED_EVOLVING = 43,
    // the scene's own steps stop at 45
    STEP_ASK = 0x40,
    STEP_ASK_WAIT,
    STEP_ASK_INPUT,
};

#define SEQ_EVOLUTION      0x3F3
#define TIMER_JUST_STARTED 0x14 // what the scene itself sets

// lines in data/text/197.txt
#define MSG_YES 1840
#define MSG_NO  1841

static const u16 sQuestions[][4] = {
    // evolves from,    into,               form, question
    { SPECIES_EEVEE,    SPECIES_ESPEON,     0, 1842 },
    { SPECIES_EEVEE,    SPECIES_UMBREON,    0, 1843 },
    { SPECIES_EEVEE,    SPECIES_SYLVEON,    0, 1844 },
    { SPECIES_QUILAVA,  SPECIES_TYPHLOSION, 0, 1845 },
    { SPECIES_QUILAVA,  SPECIES_TYPHLOSION, 1, 1846 },
    { SPECIES_ROCKRUFF, SPECIES_LYCANROC,   0, 1847 },
    { SPECIES_ROCKRUFF, SPECIES_LYCANROC,   1, 1848 },
    { SPECIES_COSMOEM,  SPECIES_SOLGALEO,   0, 1849 },
    { SPECIES_COSMOEM,  SPECIES_LUNALA,     0, 1850 },
};

static int GetQuestion(struct EvolutionScene *scene)
{
    int form = (gEvolutionSceneOverride[1][0] == scene->target) ? gEvolutionSceneOverride[1][1] : 0;

    for (u32 i = 0; i < NELEMS(sQuestions); i++) {
        if (sQuestions[i][0] == scene->species && sQuestions[i][1] == scene->target && sQuestions[i][2] == form) {
            return sQuestions[i][3];
        }
    }
    return 0;
}

// returns TRUE when the scene's own step has to be skipped this frame
BOOL EvolutionPrompt_Run(struct EvolutionScene *scene)
{
    switch (scene->step) {
    case STEP_BEFORE_ANIMATION:
        if (scene->timer != TIMER_JUST_STARTED || GetQuestion(scene) == 0) {
            return FALSE;
        }
        scene->step = STEP_ASK;
        return TRUE;
    case STEP_ASK:
        scene->textPrinter = EvolutionScene_PrintMessage(scene, GetQuestion(scene));
        scene->step = STEP_ASK_WAIT;
        return TRUE;
    case STEP_ASK_WAIT:
        if (!TextPrinterCheckActive(scene->textPrinter)) {
            void *msgData = *(void **)&scene->unk_00[8];
            EvolutionScene_ShowYesNo(scene, 1);
            // the same buttons as for moves, with other words on them
            EvolutionScene_PrintButton(scene, scene->yesWindow, msgData, MSG_YES);
            EvolutionScene_PrintButton(scene, scene->noWindow, msgData, MSG_NO);
            scene->step = STEP_ASK_INPUT;
        }
        return TRUE;
    case STEP_ASK_INPUT:
        switch (EvolutionScene_CheckYesNo(scene)) {
        case 1:
            scene->timer = TIMER_JUST_STARTED - 1; // so it does not ask again
            scene->step = STEP_BEFORE_ANIMATION;
            break;
        case 2:
            StopBGM(SEQ_EVOLUTION, 0);
            scene->step = STEP_STOPPED_EVOLVING;
            break;
        }
        return TRUE;
    }
    return FALSE;
}

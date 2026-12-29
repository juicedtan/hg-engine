#include "../../include/types.h"

#include "../../include/config.h"
#include "../../include/constants/file.h"
#include "../../include/constants/sndseq.h"
#include "../../include/map_events_internal.h"
#include "../../include/pokemon.h"
#include "../../include/script.h"
#include "../../include/sound.h"
#include "../../include/weather.h"

// custom: how ash, sandstorms, meteor showers and lightning look on the field

// the game still has ash flakes, sand and coloured haze from Diamond and Pearl, but nothing that uses them.
// bytereplacement gives them to weather 2, 4 and 7, routinepointers starts the tasks below

#define TASK_FADE_IN_START 0
#define TASK_FADE_IN       1
#define TASK_START         2 // everything at once, the screen is black
#define TASK_RUN           3
#define TASK_FADE_OUT      4
#define TASK_STOP          5
#define CONT_FADE_OUT      5

#define FOG_SET_ENABLE     1
#define FOG_SLOPE_0x8000   0
#define FOG_SLOPE_0x1000   3
#define FOG_OFFSET         0x726F
#define PLANEMASK_BG2      4
#define HAZE_FRAMES        30
#define RGB5(r, g, b)      ((r) | ((g) << 5) | ((b) << 10))
#define PIXELS(n)          ((n) * 4096)

struct FieldParticleStyle {
    void (*add)(WEATHER_SYS_WORK *work, int num);
    void (*move)(WAETHER_OBJ_DATA *object);
    u16 fogColor;
    u8 haze;       // of 16
    u8 num;        // new ones every wait + 1 frames
    u8 wait;
    u8 startNum;   // how many are there when the map appears
    u8 startMoves; // how far apart they are then
};

struct FieldParticleWork {
    WEATHER_SYSW_NORMAL normal;  // the size the game's own code uses
    WEATHER_SYS_MOVE_WORK haze; // 0xDC
};

struct FieldParticle { // the 10 words of an object
    s32 age;
    s32 life;
    s32 speedX;
    s32 speedY;
    s32 sway;
};

static void FieldParticle_Place(WAETHER_OBJ_DATA *object, int x, int y)
{
    VecFx32 position;
    position.x = PIXELS(x);
    position.y = PIXELS(y);
    position.z = 0;
    setClactMatrix(object->clact_w, &position);
}

static void FieldAsh_Add(WEATHER_SYS_WORK *work, int num)
{
    for (int i = 0; i < num; i++) {
        WAETHER_OBJ_DATA *object = addObj(work, sizeof(struct FieldParticle));
        if (object == NULL) {
            return;
        }
        struct FieldParticle *p = object->work;
        u32 size = gf_rand() % 4;
        CLACT_AnmFrameSet(object->clact_w, size);
        p->age = 0;
        p->life = 170;
        p->speedX = -PIXELS(1) / 4 - (s32)(gf_rand() % 1600);
        p->speedY = PIXELS(1) + (s32)(gf_rand() % 3000) + (s32)size * 500;
        p->sway = gf_rand() % 48;
        FieldParticle_Place(object, gf_rand() % 300, -8);
    }
}

static void FieldAsh_Move(WAETHER_OBJ_DATA *object)
{
    struct FieldParticle *p = object->work;
    VecFx32 position = getObjMat(object);
    // drifts from side to side
    position.x += p->speedX + ((p->age + p->sway) % 48 < 24 ? 1400 : -1400);
    position.y += p->speedY;
    if (++p->age > p->life || (position.y > PIXELS(200) && position.y < PIXELS(240))) {
        destObj(object);
        return;
    }
    setClactMatrix(object->clact_w, &position);
}

static void FieldSand_Add(WEATHER_SYS_WORK *work, int num)
{
    for (int i = 0; i < num; i++) {
        WAETHER_OBJ_DATA *object = addObj(work, sizeof(struct FieldParticle));
        if (object == NULL) {
            return;
        }
        struct FieldParticle *p = object->work;
        CLACT_AnmFrameSet(object->clact_w, gf_rand() % 5);
        p->age = 0;
        p->life = 60;
        p->speedX = -PIXELS(7) - (s32)(gf_rand() % PIXELS(5));
        p->speedY = PIXELS(1) / 2 + (s32)(gf_rand() % PIXELS(2));
        p->sway = 0;
        FieldParticle_Place(object, 260 + gf_rand() % 40, -40 + (int)(gf_rand() % 220));
    }
}

static void FieldSand_Move(WAETHER_OBJ_DATA *object)
{
    struct FieldParticle *p = object->work;
    VecFx32 position = getObjMat(object);
    position.x += p->speedX;
    position.y += p->speedY;
    if (++p->age > p->life || position.x < -PIXELS(10)) {
        destObj(object);
        return;
    }
    setClactMatrix(object->clact_w, &position);
}

// one long streak at a time that shoots down to the left and burns up
static void FieldMeteor_Add(WEATHER_SYS_WORK *work, int num UNUSED)
{
    if (gf_rand() % 6 != 0) {
        return;
    }
    WAETHER_OBJ_DATA *object = addObj(work, sizeof(struct FieldParticle));
    if (object == NULL) {
        return;
    }
    struct FieldParticle *p = object->work;
    CLACT_AnmFrameSet(object->clact_w, gf_rand() % 3);
    p->age = 0;
    p->life = 12 + gf_rand() % 14;
    p->speedY = PIXELS(8) + (s32)(gf_rand() % PIXELS(4));
    p->speedX = -p->speedY; // the streaks are drawn at 45 degrees
    p->sway = 0;
    FieldParticle_Place(object, 60 + gf_rand() % 250, -60 + (int)(gf_rand() % 30));
}

static void FieldMeteor_Move(WAETHER_OBJ_DATA *object)
{
    struct FieldParticle *p = object->work;
    VecFx32 position = getObjMat(object);
    position.x += p->speedX;
    position.y += p->speedY;
    if (++p->age > p->life || position.x < -PIXELS(50) || position.y > PIXELS(180)) {
        destObj(object);
        return;
    }
    setClactMatrix(object->clact_w, &position);
}

static const struct FieldParticleStyle sFieldAsh = { FieldAsh_Add, FieldAsh_Move, RGB5(13, 12, 12), 5, 1, 2, 50, 3 };
static const struct FieldParticleStyle sFieldSand = { FieldSand_Add, FieldSand_Move, RGB5(24, 19, 11), 5, 3, 1, 45, 1 };
static const struct FieldParticleStyle sFieldMeteors = { FieldMeteor_Add, FieldMeteor_Move, RGB5(7, 8, 16), 0, 1, 3, 0, 0 };

// a weather without haze has no picture for that layer, so it has to stay off
static void FieldParticle_SetHaze(const struct FieldParticleStyle *style, int alpha)
{
    if (style->haze != 0) {
        WeatherBGAlphaDef(alpha, 16 - alpha);
    }
}

static void FieldParticle_ShowHaze(const struct FieldParticleStyle *style)
{
    if (style->haze != 0) {
        GX_EngineAToggleLayers(PLANEMASK_BG2, 1);
    }
}

// the same steps as the game's snow, with haze over the screen like its fog
static void FieldParticle_Run(WEATHER_SYS_WORK *work, const struct FieldParticleStyle *style)
{
    struct FieldParticleWork *data = work->work;
    WEATHER_SYSW_NORMAL *normal = &data->normal;
    WEATHER_SYS_OBJ_FADE *fade = &normal->objFade;
    void *fog = work->pWSysCont->fsys->fog_data;
    int objects, haze, fogDone;

    switch (work->Sequence) {
    case TASK_FADE_IN_START:
        weatherSysObjFadeInit(fade, work, 1, 12, style->num, style->wait, -1, 1, 1, style->add);
        weatherSysFogFadeInInitPack(&normal->fogWithFade, &normal->fogFade, fog, FOG_SLOPE_0x1000, FOG_OFFSET, style->fogColor, 1, work->fog_use);
        WeatherMoveReq(&data->haze, 0, style->haze, HAZE_FRAMES);
        FieldParticle_SetHaze(style, 0);
        FieldParticle_ShowHaze(style);
        work->Sequence = TASK_FADE_IN;
        break;

    case TASK_FADE_IN:
        objects = weatherSysObjFade(fade);
        haze = WeatherMoveMain(&data->haze);
        FieldParticle_SetHaze(style, data->haze.x);
        fogDone = weatherSysFogFadeInMainPack(&normal->fogWithFade, (void *)&normal->fogFade, work->fog_use);
        if (objects == 3 && haze && fogDone == 1) {
            work->Sequence = TASK_RUN;
        }
        break;

    case TASK_START:
        weatherSysObjFadeInit(fade, work, style->num, style->wait, style->num, style->wait, -1, 1, 1, style->add);
        if (work->fog_use) {
            normal->fogFade.Fog = fog;
            weatherSysFogParamSet(fog, FOG_SLOPE_0x1000, FOG_OFFSET, style->fogColor);
            weatherSysFogSet(&normal->fogFade);
        }
        FieldParticle_SetHaze(style, style->haze);
        FieldParticle_ShowHaze(style);
        weatherDustObj(work, style->add, style->startNum, 1, style->startMoves, style->move);
        work->Sequence = TASK_RUN;
        break;

    case TASK_RUN:
        if (--normal->work[0] < 0) {
            normal->work[0] = style->wait;
            style->add(work, style->num);
        }
        if (work->ContFlag == CONT_FADE_OUT) {
            if (work->fog_use) {
                weatherSysFogFadeInit(&normal->fogFade, 1, FALSE);
            }
            WeatherMoveReq(&data->haze, style->haze, 0, HAZE_FRAMES);
            work->Sequence = TASK_FADE_OUT;
        }
        break;

    case TASK_FADE_OUT:
        haze = WeatherMoveMain(&data->haze);
        FieldParticle_SetHaze(style, data->haze.x);
        fogDone = work->fog_use ? weatherSysFogFade(&normal->fogFade) : 1;
        // the next weather waits for the last one of these
        if (work->Dummy.pNext != &work->Dummy) {
            destObj(work->Dummy.pNext);
        } else if (haze && fogDone == 1) {
            work->Sequence = TASK_STOP;
        }
        break;

    case TASK_STOP:
        if (work->fog_use) {
            SetFogData(fog, FOG_SET_ENABLE, FALSE, 0, FOG_SLOPE_0x8000, 0);
        }
        stopWeatherWork_local(work->pWSD);
        return;
    }

    if (work->Sequence != TASK_STOP) {
        moveFuncObj(&work->Dummy, style->move);
        scrollObj(work, NULL, NULL);
    }
}

void WeatherTask_FieldAsh(void *task UNUSED, WEATHER_SYS_WORK *work)
{
    FieldParticle_Run(work, &sFieldAsh);
}

void WeatherTask_FieldSand(void *task UNUSED, WEATHER_SYS_WORK *work)
{
    FieldParticle_Run(work, &sFieldSand);
}

void WeatherTask_FieldMeteors(void *task UNUSED, WEATHER_SYS_WORK *work)
{
    FieldParticle_Run(work, &sFieldMeteors);
}

// lightning: one soft flash every 8 to 24 seconds that fades away, then thunder. work[0] belongs to the rain
#define REG_MASTER_BRIGHT_A  (*(vu16 *)0x0400006C)
#define MASTER_BRIGHT_WHITE  0x4000
#define THUNDER_AFTER_FLASH  24

void LONG_CALL WeatherTask_Rain(void *task, WEATHER_SYS_WORK *work); // ov01_021EC94C

void WeatherTask_FieldStorm(void *task, WEATHER_SYS_WORK *work)
{
    static const u8 sFlash[] = { 5, 8, 7, 6, 5, 4, 3, 2, 1, 0 };
    WEATHER_SYSW_NORMAL *normal = work->work;

    if (normal != NULL && work->Sequence == TASK_RUN) {
        s32 *next = &normal->work[5], *flash = &normal->work[6], *written = &normal->work[7];
        if (*next == 0) {
            *next = 240 + gf_rand() % 480;
        }
        (*next)--;
        if (*next == THUNDER_AFTER_FLASH && REG_MASTER_BRIGHT_A == 0) { // not while the screen fades to black or white
            *flash = 1;
            *written = 0;
        }
        if (*flash != 0) {
            if (REG_MASTER_BRIGHT_A != *written) {
                *flash = 0; // something else changes the brightness now, leave it alone
            } else {
                u32 level = sFlash[*flash - 1];
                *written = level != 0 ? (MASTER_BRIGHT_WHITE | level) : 0;
                REG_MASTER_BRIGHT_A = *written;
                *flash = level != 0 ? *flash + 1 : 0;
            }
        }
        if (*next == 0) {
            PlaySE(SEQ_SE_DP_T_KAMI);
        }
    } else if (normal != NULL && normal->work[6] != 0) { // the rain ends in the middle of a flash
        if (REG_MASTER_BRIGHT_A == normal->work[7]) {
            REG_MASTER_BRIGHT_A = 0;
        }
        normal->work[6] = 0;
    }
    WeatherTask_Rain(task, work);
}

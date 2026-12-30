// custom: battle sprites of up to 96x96.
//
// The game draws a Pokemon from an 80x80 cell and has a second cell for its other animation frame. A big sprite has no
// second frame: the first cell holds the middle of the picture, and the second one the 8 pixels on the left and right
// and the 16 on top. scripts/bigsprite.py cuts a 96x96 picture up like that and leaves a mark in the corner of the
// second cell, which tells the code below to put the pieces together again.

#include "../include/types.h"
#include "../include/constants/species.h"
#include "../include/pokepic.h"
#include "../include/system.h"

#define RAW_CHAR_DATA(manager) (*(u8 **)((u8 *)(manager) + 0x2FC))

static void (*const DrawSpriteFast)(s16 x, s16 y, int z, s16 w, s16 h, int u0, int v0, int u1, int v1) = (void *)0x020B7418;

// the call above moves and scales the drawing position and leaves it like that
#define REG_MTX_PUSH (*(volatile u32 *)0x04000444)
#define REG_MTX_POP  (*(volatile u32 *)0x04000448)

struct BigPiece {
    u8 x, y, w, h; // in the 96x96 picture
    u8 cell, u, v; // where it is kept
};

static const struct BigPiece sPieces[] = {
    { 0, 16, 8, 80, 1, 0, 0 },
    { 88, 16, 8, 80, 1, 8, 0 },
    { 0, 0, 64, 16, 1, 16, 0 },
    { 64, 0, 32, 16, 1, 16, 16 },
    { 8, 16, 4, 1, 1, 64, 40 }, // the game unlocks a sprite with its first 4 pixels, those always have to be empty
    { 8, 16, 80, 80, 0, 0, 0 }, // the middle comes last and leaves things the way the game expects
};

// these keep switching between their two pictures while they stand still, so that what floats around them never stops
static const u16 sFloatingSpecies[] = {
    SPECIES_MEGA_TYPHLOSION_HISUIAN, // its spirit flames
    SPECIES_MEGA_MINIOR, // its asteroid belt
};

static BOOL IsFloating(Pokepic *pic)
{
    for (u32 i = 0; i < NELEMS(sFloatingSpecies); i++) {
        if (pic->template.charDataID / 6 == sFloatingSpecies[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

// a = x, y, z, w, h, u0, v0, u1, v1 of the 80x80 picture (or the part of it that shows), uv = the two cells
void __attribute__((long_call)) BigSprite_Draw(int *a, Pokepic *pic, void *manager, const int (*uv)[4])
{
    const u8 *mark = RAW_CHAR_DATA(manager) + (uv[1][1] + 79) * 128 + uv[1][0] / 2;
    BOOL flipped;

    if (mark[36] == 0xA5 && mark[37] == 0xC3 && mark[38] == 0x1F && mark[39] == 0xE8) {
        flipped = FALSE;
    } else if (mark[3] == 0x5A && mark[2] == 0x3C && mark[1] == 0xF1 && mark[0] == 0x8E) {
        flipped = TRUE;
    } else {
        if (!pic->animActive && pic->whichAnim == 0 && gSystem.vblankCounter % 48 >= 24 && IsFloating(pic)) {
            for (u32 i = 5; i < 9; i++) {
                a[i] += uv[1][(i - 5) & 1] - uv[0][(i - 5) & 1];
            }
        }
        DrawSpriteFast(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]);
        return;
    }

    int x = a[0], y = a[1], w = a[3], h = a[4];
    int left = -8, right = 88, top = -16, bottom = 80;

    if (pic->drawParam.visible) { // only a part shows, like when it faints
        int xo = pic->drawParam.xOffset2, yo = pic->drawParam.yOffset2;
        if (xo != 0) left = xo;
        if (xo + w < 80) right = xo + w;
        if (yo != 0) top = yo;
        if (yo + h < 80) bottom = yo + h;
        x -= xo;
        y -= yo;
        w = 80;
        h = 80;
    }

    for (u32 i = 0; i < NELEMS(sPieces); i++) {
        const struct BigPiece *p = &sPieces[i];
        int x0 = (flipped ? 96 - p->x - p->w : p->x) - 8, x1 = x0 + p->w;
        int y0 = p->y - 16, y1 = y0 + p->h;
        int u = uv[p->cell][0] + (flipped ? 80 - p->u - p->w : p->u) - x0;
        int v = uv[p->cell][1] + p->v - y0;

        if (x0 < left) x0 = left;
        if (x1 > right) x1 = right;
        if (y0 < top) y0 = top;
        if (y1 > bottom) y1 = bottom;
        if (x0 >= x1 || y0 >= y1) continue;

        int sx0 = x0 * w, sx1 = x1 * w, sy0 = y0 * h, sy1 = y1 * h;
        // round the same way on both sides of 0, so that no gaps open between the pieces
        sx0 = (sx0 + 8000) / 80 - 100; sx1 = (sx1 + 8000) / 80 - 100;
        sy0 = (sy0 + 8000) / 80 - 100; sy1 = (sy1 + 8000) / 80 - 100;
        if (sx0 == sx1 || sy0 == sy1) continue;
        if (p->cell) REG_MTX_PUSH = 0;
        DrawSpriteFast(x + sx0, y + sy0, a[2], sx1 - sx0, sy1 - sy0, u + x0, v + y0, u + x1, v + y1);
        if (p->cell) REG_MTX_POP = 1;
    }
}

// The title screen's logo patch cut down to the logo. The title's picture with its logo (0x3E, src/game/config.cpp says
// how the title shows it) comes in with a patch over the logo's area, (28, 29) to (290, 111) of the game's 320x240: a
// 32-bit picture of that area without the logo (file 0xE001B, func_80105280_3D77A0_TitleScreenAndIntro's, at
// D_801110E0), drawn by func_80104778_3D6C98_TitleScreenAndIntro, whose pixels' alpha the logo's entrance takes from a
// 64x64 wipe as it grows (func_8010D684_3DFBA4_TitleScreenAndIntro, at D_80112144), uncovering the logo. The patch's
// scenery is softer than the picture's own, painted over, so as the patch was drawn at a high resolution, the scenery
// round the logo, and the stars above it, changed as the logo came, sharper where it was uncovered.
//
// Here, once the picture's tiles under the patch are in, each of the patch's pixels is compared with the picture's
// under it: the logo, and the white cloud it sits on, differ from the patch by far more than its painting does. The
// region of those connected to the patch's middle row, a pixel wider and with its holes filled, is the logo's; the
// rest of the patch (the scenery round the cloud, and stray pixels of it the painting changed) is made clear, so the
// picture shows there from the start, and kept clear as the wipe sets alpha there, so it uncovers only the logo's region.
// Inside that region the pixels that don't differ take the picture's own colours, so its edge doesn't show.
//
// The game draws the patch in blocks of 32x16 texels, then a column of the 6 left at its right and a strip of the 2
// left at its bottom, and loads each with a texel more to its right and below, for its filter's neighbours. Past the
// patch's last column that texel is the next row's first, and past its last row it is whatever lies after the patch
// in memory. At 1:1 on a console the filter never reaches it; drawn at the window's resolution (us.toml's
// gEXForceUpscale2D), the bottom half of the patch's last row blends that memory in, a dotted line across the title
// at its row 110. So each block's load and tile end at the patch's last row and column, and its tile clamps there,
// as a console's tile with no mask does (title_patch_tiles).

#include "patches.h"

#define PATCH_X 28
#define PATCH_Y 29
#define PATCH_WIDTH 262
#define PATCH_HEIGHT 82
// A pixel differs from the picture's where one of its colours is this far from it (of 255): the patch's painting
// is within it but at the cloud's faintest edge.
#define DIFFERS 24

#define CUT_DIFFERS 1
#define CUT_NEAR 2
#define CUT_LOGO 4
#define CUT_OUTSIDE 8

s32 board_back_pixel(f32 x, f32 y, u16* pixel);

// The overlay's own: the patch and its size.
#define PATCH (*(u8**)0x801110E0)
#define PATCH_W (*(s32*)0x80111D64)
#define PATCH_H (*(s32*)0x80111D68)

static u8 cut[PATCH_HEIGHT][PATCH_WIDTH];
// The patch the cut is for, NULL until it is made.
static u8* cut_patch;

static s32 cut_ready(void) {
    return (cut_patch != NULL) && (cut_patch == PATCH);
}

// One sweep each way: a pixel with `through` and without `mark` is marked where a neighbour is. 1 if any was.
static s32 spread(u8 through, u8 mark) {
    s32 changed = 0;
    s32 pass, n, x, y;

    for (pass = 0; pass < 2; pass++) {
        for (n = 0; n < PATCH_WIDTH * PATCH_HEIGHT; n++) {
            s32 at = (pass == 0) ? n : (PATCH_WIDTH * PATCH_HEIGHT - 1 - n);
            y = at / PATCH_WIDTH;
            x = at % PATCH_WIDTH;
            if (((cut[y][x] & through) == 0) || (cut[y][x] & mark)) {
                continue;
            }
            if (((x > 0) && (cut[y][x - 1] & mark)) || ((x < PATCH_WIDTH - 1) && (cut[y][x + 1] & mark)) ||
                ((y > 0) && (cut[y - 1][x] & mark)) || ((y < PATCH_HEIGHT - 1) && (cut[y + 1][x] & mark))) {
                cut[y][x] |= mark;
                changed = 1;
            }
        }
    }
    return changed;
}

static s32 differs(u8* rgba, u16 pixel) {
    s32 c, picture, d;

    for (c = 0; c < 3; c++) {
        picture = (pixel >> (11 - c * 5)) & 0x1F;
        picture = (picture << 3) | (picture >> 2);
        d = rgba[c] - picture;
        if ((d > DIFFERS) || (d < -DIFFERS)) {
            return 1;
        }
    }
    return 0;
}

// From us.toml's hooks as func_80104778_3D6C98_TitleScreenAndIntro draws the patch and as the wipe
// (func_8010D684_3DFBA4_TitleScreenAndIntro) has set its alpha: the cut made, once the picture's tiles are in, and the
// scenery's pixels kept clear.
void title_patch_cut(void) {
    u8* patch = PATCH;
    s32 x, y;
    u16 pixel;

    if ((patch == NULL) || (PATCH_W != PATCH_WIDTH) || (PATCH_H != PATCH_HEIGHT)) {
        return;
    }
    if (!cut_ready()) {
        for (y = 0; y < PATCH_HEIGHT; y++) {
            for (x = 0; x < PATCH_WIDTH; x++) {
                if (!board_back_pixel(PATCH_X + x + 0.5f, PATCH_Y + y + 0.5f, &pixel)) {
                    return;
                }
                cut[y][x] = differs(&patch[(y * PATCH_WIDTH + x) * 4], pixel) ? (CUT_DIFFERS | CUT_NEAR) : 0;
            }
        }
        // A pixel wider.
        for (y = 0; y < PATCH_HEIGHT; y++) {
            for (x = 0; x < PATCH_WIDTH; x++) {
                if (((x > 0) && (cut[y][x - 1] & CUT_DIFFERS)) ||
                    ((x < PATCH_WIDTH - 1) && (cut[y][x + 1] & CUT_DIFFERS)) ||
                    ((y > 0) && (cut[y - 1][x] & CUT_DIFFERS)) ||
                    ((y < PATCH_HEIGHT - 1) && (cut[y + 1][x] & CUT_DIFFERS))) {
                    cut[y][x] |= CUT_NEAR;
                }
            }
        }
        // The region connected to the middle row's.
        for (x = 0; x < PATCH_WIDTH; x++) {
            if (cut[PATCH_HEIGHT / 2][x] & CUT_NEAR) {
                cut[PATCH_HEIGHT / 2][x] |= CUT_LOGO;
            }
        }
        while (spread(CUT_NEAR, CUT_LOGO)) {
        }
        // And its holes: outside is what the patch's edges reach without crossing it.
        for (y = 0; y < PATCH_HEIGHT; y++) {
            for (x = 0; x < PATCH_WIDTH; x++) {
                if (!(cut[y][x] & CUT_LOGO)) {
                    cut[y][x] |= CUT_NEAR;
                    if ((x == 0) || (y == 0) || (x == PATCH_WIDTH - 1) || (y == PATCH_HEIGHT - 1)) {
                        cut[y][x] |= CUT_OUTSIDE;
                    }
                } else {
                    cut[y][x] &= ~CUT_NEAR;
                }
            }
        }
        while (spread(CUT_NEAR, CUT_OUTSIDE)) {
        }
        // Inside the logo's region, where the patch is only the painting, the picture's own colours: else the region's
        // edge shows faintly over the sky while the logo is awaited.
        for (y = 0; y < PATCH_HEIGHT; y++) {
            for (x = 0; x < PATCH_WIDTH; x++) {
                u8* rgba = &patch[(y * PATCH_WIDTH + x) * 4];
                s32 c, value;
                if ((cut[y][x] & (CUT_DIFFERS | CUT_OUTSIDE)) ||
                    !board_back_pixel(PATCH_X + x + 0.5f, PATCH_Y + y + 0.5f, &pixel)) {
                    continue;
                }
                for (c = 0; c < 3; c++) {
                    value = (pixel >> (11 - c * 5)) & 0x1F;
                    rgba[c] = (value << 3) | (value >> 2);
                }
            }
        }
        cut_patch = patch;
    }
    for (y = 0; y < PATCH_HEIGHT; y++) {
        for (x = 0; x < PATCH_WIDTH; x++) {
            if (cut[y][x] & CUT_OUTSIDE) {
                patch[(y * PATCH_WIDTH + x) * 4 + 3] = 0;
            }
        }
    }
}

// From us.toml's hook as func_80105234_3D7754_TitleScreenAndIntro frees the patch: the next one, wherever it is, is cut
// anew.
void title_patch_forget(void) {
    cut_patch = NULL;
}

// Where the patch's blocks begin in the display list, from us.toml's hook after func_80104778_3D6C98_TitleScreenAndIntro's
// set-up.
static u32* tiles_from;

void title_patch_tiles_begin(u32* dl) {
    tiles_from = dl;
}

// From us.toml's hook at func_80104778_3D6C98_TitleScreenAndIntro's end, with the display list's end: each block's
// LoadTile and SetTileSize (its texture image's place in the patch says which block) cut at the patch's last row and
// column, and its tile (G_SETTILE of tile 0, the one its rectangle draws with) clamped at them.
void title_patch_tiles(u32* end) {
    u32* g;
    s32 row = -1, col = -1;

    if ((tiles_from == NULL) || (PATCH == NULL) || (PATCH_W != PATCH_WIDTH) || (PATCH_H != PATCH_HEIGHT) ||
        (end <= tiles_from) || (end - tiles_from > 0x4000)) {
        tiles_from = NULL;
        return;
    }
    for (g = tiles_from; g < end; g += 2) {
        u32 w0 = g[0], w1 = g[1];
        switch (w0 >> 24) {
            case 0xFD: { // G_SETTIMG
                s32 at = ((u8*)w1 - PATCH) / 4;
                if (((u8*)w1 >= PATCH) && (at < PATCH_WIDTH * PATCH_HEIGHT)) {
                    row = at / PATCH_WIDTH;
                    col = at % PATCH_WIDTH;
                } else {
                    row = col = -1;
                }
                break;
            }
            case 0xF5: // G_SETTILE: tile 0's S and T clamped
                if ((row >= 0) && (((w1 >> 24) & 7) == 0)) {
                    g[1] = w1 | (2 << 18) | (2 << 8);
                }
                break;
            case 0xF4: // G_LOADTILE
            case 0xF2: // G_SETTILESIZE
                if (row >= 0) {
                    u32 lrs = (w1 >> 12) & 0xFFF, lrt = w1 & 0xFFF;
                    u32 max_s = (u32)(PATCH_WIDTH - 1 - col) << 2, max_t = (u32)(PATCH_HEIGHT - 1 - row) << 2;
                    if (lrs > max_s) {
                        lrs = max_s;
                    }
                    if (lrt > max_t) {
                        lrt = max_t;
                    }
                    g[1] = (w1 & 0xFF000000) | (lrs << 12) | lrt;
                }
                break;
        }
    }
    tiles_from = NULL;
}

#include "patches.h"
#include "rt64_extended_gbi.h"

// Lights Out's (overlay 0x15) dark: the room's black, with a soft round light at each player.
//
// The game draws it as one 320x240 4-bit picture it fills on the CPU each frame (func_8010B648_178FD8_LightsOut): all
// black, then a 64x64 light (the I4 image at LIGHT, 0 at its middle out to 15 past its edge) ANDed in where each
// player stands, projected to the screen. func_8010335C_170CEC_LightsOut draws that picture over the scene as texture
// rectangles. RT64 draws its frames between the game's by moving matrices, and never moves what a picture's pixels
// show, so drawn that way the lights stood at the game's newest frame and the room around them between the last two:
// the lights led the players. So the game was held at its own rate while it played, every other frame on a 60 Hz
// display the last one again.
//
// Here the same dark is drawn from the same numbers, each light a square of triangles moved by a matrix of its own, so
// RT64 moves the lights between frames with the players:
// - the lights: at each player, its light's texels at each level L from 0 to 14 (alpha compare against 15 - L) write
//   depth DEPTH_LIGHT(L) where it is at most L, nearest first, so each pixel's depth tells the least of the lights
//   over it, as the game's AND tells (the two differ by a step where two lights' soft edges cross).
// - the dark: 15 black layers as wide as the window, layer k drawn where the depth is past DEPTH_DARK(k), between
//   DEPTH_LIGHT(k) and DEPTH_LIGHT(k + 1). A pixel whose least light is v gets v of them, past every light all 15,
//   each blended so that n of them leave 1 - fade * n / 15 of the scene, as the game's picture at v = n.
// - the depth the lights wrote set back to the farthest, so what the game draws after the dark is not hidden there.
// The scene's own depth is all past the lights' few steps from the nearest.

#define SCREEN_W 320
#define SCREEN_H 240
#define FRAMES 4
#define PLAYERS 4
#define LIGHT_SIZE 64
#define LEVELS 15
#define DEPTH_LIGHT(level) (2 * (level) + 2)
#define DEPTH_DARK(layer) (2 * (layer) + 3)
#define DEPTH_FARTHEST 0x7FFF
// The matrix groups RT64 matches across frames: a light's, then the same light's again setting the depth back.
#define LIGHT_GROUP 0x4C4F5500
#define RESET_GROUP 0x4C4F5510
// The dark as wide as any window: past 320x240's sides by this much.
#define FAR (SCREEN_W * 2)
// The screen's 320x240 to the clip space's -1..1 (lib/mario-party-engine's patches/board_back.c's).
#define PROJECTION_SCALE 480.0f

#define LIGHTS_ON (*(s32*)0x8010CD04)
#define LIGHTS_FADE (*(u16*)0x8010CC88)
#define LIGHTS_Y ((f32*)0x8010CCD8)
#define LIGHTS_X ((f32*)0x8010CCE8)
#define LIGHTS_SHOWN ((s16*)0x8010CCF8)
#define LIGHT ((void*)0x8010C278)

// The commands the game's own draw starts with, the state it leaves for what it draws next.
static const u32 game_start[][2] = {
    { 0xE7000000, 0x00000000 }, // gDPPipeSync
    { 0xE3000A01, 0x00000000 }, // 1-cycle
    { 0xD9C0F9FB, 0x00000000 }, // geometry mode cleared...
    { 0xD9FFFFFF, 0x00200404 }, // ...and set
    { 0xE3000C00, 0x00000000 }, // no texture perspective
    { 0xFA000000, 0x00000000 }, // primitive colour (its alpha the fade's, below)
    { 0xE200001C, 0x005041C8 }, // render mode
    { 0xFC119623, 0xFF2FFFFF }, // combiner
    { 0xE3001001, 0x00000000 }, // no TLUT
};

#define COMMANDS 640

static Gfx lists[FRAMES][COMMANDS];
static Mtx moves[FRAMES][PLAYERS];
static Mtx identity;
static Mtx projection;
static Vp viewport = { { { SCREEN_W * 2, SCREEN_H * 2, G_MAXZ / 2, 0 }, { SCREEN_W * 2, SCREEN_H * 2, G_MAXZ / 2, 0 } } };
static s32 list_index;

void guOrtho(Mtx* m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void guMtxF2L(float mf[4][4], Mtx* m);

// A texel is a coordinate over 32 (10.5) at gSPTexture's 0xFFFF, which is 1.
#define CORNER(x, y) { { { x, y, 0 }, 0, { (x) << 5, (y) << 5 }, { 0, 0, 0, 0xFF } } }
static Vtx light_square[4] = {
    CORNER(0, 0),
    CORNER(LIGHT_SIZE, 0),
    CORNER(LIGHT_SIZE, LIGHT_SIZE),
    CORNER(0, LIGHT_SIZE),
};
static Vtx dark_square[4] = {
    { { { -FAR, 0, 0 }, 0, { 0, 0 }, { 0, 0, 0, 0xFF } } },
    { { { SCREEN_W + FAR, 0, 0 }, 0, { 0, 0 }, { 0, 0, 0, 0xFF } } },
    { { { SCREEN_W + FAR, SCREEN_H, 0 }, 0, { 0, 0 }, { 0, 0, 0, 0xFF } } },
    { { { -FAR, SCREEN_H, 0 }, 0, { 0, 0 }, { 0, 0, 0, 0xFF } } },
};

static void translation(Mtx* m, f32 x, f32 y) {
    f32 mf[4][4];
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            mf[i][j] = (i == j) ? 1.0f : 0.0f;
        }
    }
    mf[3][0] = x;
    mf[3][1] = y;
    guMtxF2L(mf, m);
}

// The light's square at a player, in a matrix group of its own so RT64 moves it between frames.
static void light_at(Gfx** gfx, Mtx* move, u32 group) {
    gEXMatrixGroupDecomposed((*gfx)++, group, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_COMPONENT_INTERPOLATE,
                             G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
                             G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE,
                             G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
    gSPMatrix((*gfx)++, move, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH);
    gSPVertex((*gfx)++, light_square, 4, 0);
}

static void light_end(Gfx** gfx) {
    gSPPopMatrix((*gfx)++, G_MTX_MODELVIEW);
    gEXPopMatrixGroup((*gfx)++, G_MTX_MODELVIEW);
}

// Texels at most level pass the alpha compare: (1 - texel) is at least 15 - level's, less half a step.
static void at_most(Gfx** gfx, s32 level) {
    gDPSetBlendColor((*gfx)++, 0, 0, 0, 255 - 17 * level - 8);
}

// @recomp Lights Out's dark, drawn so RT64 moves its lights between the game's frames (above).
RECOMP_PATCH void func_8010335C_170CEC_LightsOut(Gfx** game_gfx) {
    Gfx* gfx;
    Gfx* list;
    u32 fade;
    s32 shown[PLAYERS];
    s32 i, level, layer;
    u32 k;

    if (LIGHTS_ON == 0) {
        return;
    }
    fade = LIGHTS_FADE;
    if (fade > 0xFF) {
        fade = 0xFF;
    }
    gfx = *game_gfx;
    for (k = 0; k < sizeof(game_start) / sizeof(game_start[0]); k++) {
        gfx->words.w0 = game_start[k][0];
        gfx->words.w1 = game_start[k][1] | ((game_start[k][0] == 0xFA000000) ? fade : 0);
        gfx++;
    }
    if (fade == 0) {
        *game_gfx = gfx;
        return;
    }

    list = lists[list_index];
    gSPDisplayList(gfx++, list);
    *game_gfx = gfx;

    if (projection.m[0][0] == 0) {
        guOrtho(&projection, 0, SCREEN_W, SCREEN_H, 0, -1, 1, PROJECTION_SCALE);
        translation(&identity, 0.0f, 0.0f);
    }
    for (i = 0; i < PLAYERS; i++) {
        // The game's own place for the light: its top left at the player less 32, x down to an even pixel.
        shown[i] = (LIGHTS_SHOWN[i] == 0);
        if (shown[i]) {
            s32 left = (s32)(LIGHTS_X[i] - LIGHT_SIZE / 2);

            translation(&moves[list_index][i], (f32)(left & ~1), (s32)(LIGHTS_Y[i] - LIGHT_SIZE / 2));
        }
    }

    gEXEnable(list++);
    gEXPushScissor(list++);
    gEXSetScissor(list++, G_SC_NON_INTERLACE, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, 0, SCREEN_H);
    gEXPushViewport(list++);
    gSPViewport(list++, &viewport);
    gEXPushProjectionMatrix(list++);
    gEXMatrixGroup(list++, G_EX_ID_IGNORE, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_PROJECTION, G_EX_COMPONENT_SKIP,
                   G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
                   G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE, G_EX_ASPECT_ADJUST,
                   G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
    gSPMatrix(list++, &projection, G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gEXPushGeometryMode(list++);
    gSPClearGeometryMode(list++, G_ZBUFFER | G_CULL_BOTH | G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(list++, G_SHADE | G_SHADING_SMOOTH);
    gSPTexture(list++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gDPPipeSync(list++);
    gEXPushOtherMode(list++);
    gEXPushCombineMode(list++);
    gEXPushPrimColor(list++);
    gEXPushBlendColor(list++);
    gDPSetCycleType(list++, G_CYC_1CYCLE);
    gDPSetTexturePersp(list++, G_TP_PERSP);
    gDPSetAlphaDither(list++, G_AD_DISABLE);
    gDPSetDepthSource(list++, G_ZS_PRIM);
    gDPLoadTextureBlock_4b(list++, LIGHT, G_IM_FMT_I, LIGHT_SIZE, LIGHT_SIZE, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    // The lights: the least light's level as depth, the colour left as it was.
    gDPSetAlphaCompare(list++, G_AC_THRESHOLD);
    gDPSetRenderMode(list++,
                     Z_CMP | Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c1(G_BL_CLR_IN, G_BL_0, G_BL_CLR_MEM, G_BL_1),
                     Z_CMP | Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c2(G_BL_CLR_IN, G_BL_0, G_BL_CLR_MEM, G_BL_1));
    gDPSetCombineLERP(list++, 0, 0, 0, PRIMITIVE, 1, TEXEL0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, 1, TEXEL0, PRIMITIVE, 0);
    gDPSetPrimColor(list++, 0, 0, 0, 0, 0, 255);
    for (i = 0; i < PLAYERS; i++) {
        if (!shown[i]) {
            continue;
        }
        light_at(&list, &moves[list_index][i], LIGHT_GROUP + i);
        for (level = 0; level < LEVELS; level++) {
            at_most(&list, level);
            gDPSetPrimDepth(list++, DEPTH_LIGHT(level), 0);
            gSP2Triangles(list++, 0, 1, 2, 0, 0, 2, 3, 0);
        }
        light_end(&list);
    }

    // The dark: layer k where the least light is past k, so n layers over a pixel whose light is n.
    gDPPipeSync(list++);
    gDPSetAlphaCompare(list++, G_AC_NONE);
    gDPSetRenderMode(list++,
                     Z_CMP | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c1(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA),
                     Z_CMP | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c2(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA));
    gDPSetCombineMode(list++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gEXMatrixGroupNoInterpolate(list++, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
    gSPMatrix(list++, &identity, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH);
    gSPVertex(list++, dark_square, 4, 0);
    for (layer = 0; layer < LEVELS; layer++) {
        // n layers of these leave 1 - fade * n / 15 of the scene: each leaves (15 - fade (k + 1)) / (15 - fade k).
        u32 alpha = (u32)((fade * 255.0f) / (15.0f * 255.0f - fade * layer) + 0.5f);

        gDPSetPrimColor(list++, 0, 0, 0, 0, 0, (alpha > 255) ? 255 : alpha);
        gDPSetPrimDepth(list++, DEPTH_DARK(layer), 0);
        gSP2Triangles(list++, 0, 1, 2, 0, 0, 2, 3, 0);
    }
    gSPPopMatrix(list++, G_MTX_MODELVIEW);
    gEXPopMatrixGroup(list++, G_MTX_MODELVIEW);

    // The lights' depth set back to the farthest.
    gDPPipeSync(list++);
    gDPSetAlphaCompare(list++, G_AC_THRESHOLD);
    gDPSetRenderMode(list++,
                     Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c1(G_BL_CLR_IN, G_BL_0, G_BL_CLR_MEM, G_BL_1),
                     Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | FORCE_BL |
                         GBL_c2(G_BL_CLR_IN, G_BL_0, G_BL_CLR_MEM, G_BL_1));
    gDPSetCombineLERP(list++, 0, 0, 0, PRIMITIVE, 1, TEXEL0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, 1, TEXEL0, PRIMITIVE, 0);
    gDPSetPrimColor(list++, 0, 0, 0, 0, 0, 255);
    gDPSetPrimDepth(list++, DEPTH_FARTHEST, 0);
    at_most(&list, LEVELS - 1);
    for (i = 0; i < PLAYERS; i++) {
        if (!shown[i]) {
            continue;
        }
        light_at(&list, &moves[list_index][i], RESET_GROUP + i);
        gSP2Triangles(list++, 0, 1, 2, 0, 0, 2, 3, 0);
        light_end(&list);
    }

    gDPPipeSync(list++);
    gEXPopBlendColor(list++);
    gEXPopPrimColor(list++);
    gEXPopCombineMode(list++);
    gEXPopOtherMode(list++);
    gEXPopMatrixGroup(list++, G_MTX_PROJECTION);
    gEXPopGeometryMode(list++);
    gEXPopProjectionMatrix(list++);
    gEXPopViewport(list++);
    gEXPopScissor(list++);
    gSPEndDisplayList(list++);
    list_index = (list_index + 1) % FRAMES;
}

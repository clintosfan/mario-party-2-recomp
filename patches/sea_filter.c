#include "patches.h"
#include "rt64_extended_gbi.h"

// Bombs Away's sea (overlay 0x2B), smooth at a high resolution (n64hub/mario-party-2-recomp#356). Behind the 3D is a
// sprite as wide as the screen, a 160 x 170 picture (CI8 with a 256-colour RGBA16 palette) of sky, clouds and a sea
// darkening toward the horizon, and the 3D sea over it is translucent, so the picture's sea shows through it. Its
// artists shaded that sea with an ordered dither: each row of it two or three close colours in a pattern that repeats
// every two, three or four texels, shifted from row to row. On a TV each texel was a dot under the blur, but in a
// window 4096 wide each is some 25 pixels, and RT64's Texture Filtering = Original draws a texture with the N64's
// 3-point filter, which turns each texel of such a pattern into a diagonal ridge: rows of slanted dashes across all
// the water, through the 3D sea.
//
// While Bombs Away plays, a sprite as wide as the screen is drawn with true bilinear (G_EX_BILERP_ALL, since RT64's
// G_EX_BILERP_ONLY takes only a bilerp texture), from SprDisp's start to its end (us.toml's hooks on it), as Mario
// Party 1 Recompiled draws its own Bombs Away's sea, and nothing else is: the 3D, the HUD's sprites and any other
// scene keep the filter they had. At Texture Filtering = Original, the picture is drawn from a full-colour copy
// (RGBA32, in the patches' memory) in which the dither is smoothed out: the rows dithered across most of the picture
// (a texel is in a dither where the 7 texels about it in its row change colour at least 3 times and are all within 3
// steps, of 32, of its own colour in each channel) mark the band of the picture its sea is, and each texel from the
// band's first row to its last is averaged with the 2 on either side of it, along its row and then its column (weighted
// 1 3 4 3 1, which takes out a pattern that repeats every 2 or 3 texels), leaving out any neighbour further than 3
// steps from its own colour (an edge) or transparent. Above the band (the sky and its clouds, whose shading is drawn by
// hand) every texel keeps its colour. The copy is made again only when the picture's texels or palette change.
//
// The sprite is drawn by the game as strips (a load of 12 rows of the picture, then a rectangle of it), which the HUD
// then shapes for the window (lib/mario-party-engine's hud.cpp), so the commands are rewritten after it, at the
// sprite's end: copied into a list of the patches' own, which the game's list calls in their place, with the picture's
// CI8 loads and its palette's lookup (G_TT_RGBA16, set back after) replaced by loads of the copy. RT64 keeps the
// console's 4 KB of texture memory, which holds 1024 texels of RGBA32, so a strip wider than that is drawn as
// rectangles side by side, each loading its columns and one more on either side for the filter. A sprite drawn any
// other way (a flipped or RT64 rectangle, a load the rewrite doesn't know) or with no dithered rows is left as the game
// drew it. At Nearest, RT64 points every texture, and the picture is drawn as it is, its dither the console's own.
#define BOMBS_AWAY 0x2B

s32 recomp_texture_filter_original(void);
s32 widescreen_current_overlay(void);

static s32 sea_sprite = FALSE;
static Gfx* dither_start = NULL;

// SprDisp(gfx, sprite)'s start: a sprite's frames at 0x84 (their first word, 12 bytes each), the one shown an s16 at
// 0x90, its width a u16 at 4 of it, times the sprite's x scale, a float at 0x18.
void sea_filter_sprite(Gfx** gfx, u8* sprite) {
    u8* frames;
    u8* frame;

    sea_sprite = FALSE;
    dither_start = NULL;
    if (widescreen_current_overlay() != BOMBS_AWAY) {
        return;
    }
    frames = *(u8**)(sprite + 0x84);
    if (frames == NULL) {
        return;
    }
    frame = *(u8**)frames + *(s16*)(sprite + 0x90) * 12;
    if (*(u16*)(frame + 4) * *(f32*)(sprite + 0x18) >= 320.0f) {
        sea_sprite = TRUE;
        gEXEnable((*gfx)++);
        gEXForceTrueBilerp((*gfx)++, G_EX_BILERP_ALL);
        if (recomp_texture_filter_original()) {
            dither_start = *gfx;
        }
    }
}

// The full-colour copy, at most 160 x 192 texels, two so the one the last frame drew from is never rewritten under it.
#define DITHER_TEXELS (160 * 192)
// The commands of a sprite's draw the rewrite takes, and the list it makes of them (two, one a frame).
#define DITHER_COMMANDS 512
#define DITHER_LIST 1024
// G_SETOTHERMODE_H of G_MDSFT_TEXTLUT, its 2 bits.
#define DITHER_TEXTLUT 0xE3001001
#define DITHER_CI8 ((G_IM_FMT_CI << 2) | G_IM_SIZ_8b)
// How far apart, in steps of 32 per channel, two colours of one dither are at most.
#define DITHER_CLOSE 3
// The texels on either side of one, in its row, a dither is looked for in, and the changes of colour it takes.
#define DITHER_REACH 3
#define DITHER_CHANGES 3

static u32 dither_textures[2][DITHER_TEXELS] __attribute__((aligned(64)));
static u32 dither_rows[DITHER_TEXELS];
static u32 dither_sums[2];
static u32 dither_keys[2][3];
static s32 dither_texture_slot = -1;
static Gfx dither_lists[2][DITHER_LIST] __attribute__((aligned(8)));
static s32 dither_list_slot = 0;
static const u32 dither_weights[5] = { 1, 3, 4, 3, 1 };

// An address the sprite's commands give, through the segments they set (the game loads the picture from segment 2), or
// 0 for one in a segment they didn't set.
static u32 dither_address(u32 address, u32* segments) {
    u32 segment = (address >> 24) & 0xF;

    if ((address >= 0x80000000) || (segment == 0)) {
        return (address & 0x00FFFFFF) | 0x80000000;
    }
    if (segments[segment] == 0) {
        return 0;
    }
    return ((segments[segment] + (address & 0x00FFFFFF)) & 0x00FFFFFF) | 0x80000000;
}

static u32 dither_channel(u32 colour, s32 shift) {
    u32 c = (colour >> shift) & 0x1F;

    return (c << 3) | (c >> 2);
}

// Whether two RGBA16 colours are both opaque and at most DITHER_CLOSE steps apart in each of red, green and blue.
static s32 dither_close(u32 a, u32 b) {
    s32 shift;

    if (!(a & 1) || !(b & 1)) {
        return FALSE;
    }
    for (shift = 1; shift <= 11; shift += 5) {
        s32 d = (s32)((a >> shift) & 0x1F) - (s32)((b >> shift) & 0x1F);
        if ((d > DITHER_CLOSE) || (d < -DITHER_CLOSE)) {
            return FALSE;
        }
    }
    return TRUE;
}

// Whether the texel at x in a row is in a dither (the header says what that is).
static s32 dither_texel(u8* row, u16* palette, s32 width, s32 x) {
    s32 lo = (x - DITHER_REACH < 0) ? 0 : x - DITHER_REACH;
    s32 hi = (x + DITHER_REACH >= width) ? width - 1 : x + DITHER_REACH;
    u32 colour = palette[row[x]];
    s32 changes = 0;
    s32 i;

    for (i = lo; i <= hi; i++) {
        if (!dither_close(colour, palette[row[i]])) {
            return FALSE;
        }
        if ((i < hi) && (row[i] != row[i + 1])) {
            changes++;
        }
    }
    return changes >= DITHER_CHANGES;
}

// One texel of the band averaged along its row (step 1) or column (step width), from the colours in from, leaving out a
// neighbour whose own colour (in the picture) isn't close to its own.
static u32 dither_average(u32* from, u8* texels, u16* palette, s32 i, s32 at, s32 size, s32 step) {
    u32 centre = palette[texels[i]];
    u32 sum[3] = { 0, 0, 0 };
    u32 weight = 0;
    s32 k;
    s32 c;

    for (k = -2; k <= 2; k++) {
        s32 n = at + k;
        s32 j;

        n = (n < 0) ? 0 : ((n >= size) ? size - 1 : n);
        j = i + (n - at) * step;
        if (!dither_close(centre, palette[texels[j]])) {
            continue;
        }
        for (c = 0; c < 3; c++) {
            sum[c] += ((from[j] >> (24 - c * 8)) & 0xFF) * dither_weights[k + 2];
        }
        weight += dither_weights[k + 2];
    }
    if (weight == 0) {
        return from[i];
    }
    return (((sum[0] + weight / 2) / weight) << 24) | (((sum[1] + weight / 2) / weight) << 16) |
           (((sum[2] + weight / 2) / weight) << 8) | 0xFF;
}

// The copy, or NULL where the picture has no dithered rows.
static u32* dither_texture(u8* texels, u16* palette, s32 width, s32 height) {
    s32 count = width * height;
    u32 sum = 0x811C9DC5;
    u32* out;
    s32 slot;
    s32 first = -1;
    s32 last = -1;
    s32 i;
    s32 x;
    s32 y;

    for (i = 0; i < count; i++) {
        sum = (sum ^ texels[i]) * 0x01000193;
    }
    for (i = 0; i < 256; i++) {
        sum = (sum ^ palette[i]) * 0x01000193;
    }
    slot = dither_texture_slot;
    if ((slot >= 0) && (dither_sums[slot] == sum) && (dither_keys[slot][0] == (u32)texels) &&
        (dither_keys[slot][1] == (u32)palette) && (dither_keys[slot][2] == (u32)((width << 16) | height))) {
        return dither_textures[slot];
    }

    // The band: from the first row dithered across three quarters of the picture to the last.
    for (y = 0; y < height; y++) {
        s32 dithered = 0;

        for (x = 0; x < width; x++) {
            dithered += dither_texel(&texels[y * width], palette, width, x);
        }
        if (dithered * 4 >= width * 3) {
            if (first < 0) {
                first = y;
            }
            last = y;
        }
    }
    if (first < 0) {
        return NULL;
    }

    slot = (slot == 0) ? 1 : 0;
    out = dither_textures[slot];
    for (i = 0; i < count; i++) {
        u32 c = palette[texels[i]];
        out[i] = (dither_channel(c, 11) << 24) | (dither_channel(c, 6) << 16) | (dither_channel(c, 1) << 8) |
                 ((c & 1) ? 0xFF : 0);
        dither_rows[i] = out[i];
    }
    // Along the band's rows, into dither_rows, then down its columns, from them.
    for (y = first; y <= last; y++) {
        for (x = 0; x < width; x++) {
            i = y * width + x;
            if (palette[texels[i]] & 1) {
                dither_rows[i] = dither_average(out, texels, palette, i, x, width, 1);
            }
        }
    }
    for (y = first; y <= last; y++) {
        for (x = 0; x < width; x++) {
            i = y * width + x;
            if (palette[texels[i]] & 1) {
                out[i] = dither_average(dither_rows, texels, palette, i, y, height, width);
            }
        }
    }

    dither_sums[slot] = sum;
    dither_keys[slot][0] = (u32)texels;
    dither_keys[slot][1] = (u32)palette;
    dither_keys[slot][2] = (u32)((width << 16) | height);
    dither_texture_slot = slot;
    return out;
}

// The screen x (10.2) where texel column c starts in a rectangle from ulx with s at s0 (S10.5) and dsdx (S5.10), on a
// whole pixel.
static s32 dither_x(s32 c, s32 ulx, s32 s0, s32 dsdx) {
    s32 x = ulx + ((c * 32 - s0) * 128) / dsdx;

    return ((x + 2) >> 2) << 2;
}

// One of the sprite's rectangles (G_TEXRECT and its two halves), from the copy's columns cs to ce and rows ct to et (the
// game's tile 0), as rectangles side by side that each fit the texture memory.
static Gfx* dither_rect(Gfx* out, Gfx* limit, u32 image, s32 width, s32 cs, s32 ct, s32 ce, s32 et, Gfx* rect) {
    u32 w0 = rect[0].words.w0;
    u32 w1 = rect[0].words.w1;
    u32 half1 = rect[1].words.w1;
    u32 half2 = rect[2].words.w1;
    s32 lrx = (w0 >> 12) & 0xFFF;
    s32 lry = w0 & 0xFFF;
    s32 ulx = (w1 >> 12) & 0xFFF;
    s32 uly = w1 & 0xFFF;
    s32 s0 = (s16)(half1 >> 16);
    s32 dsdx = (s16)(half2 >> 16);
    s32 cap = 1024 / (et - ct + 1);
    s32 piece;
    s32 c0;
    s32 c1;

    if ((((w1 >> 24) & 7) != G_TX_RENDERTILE) || (dsdx <= 0) || (cap < 3)) {
        return NULL;
    }
    piece = (ce - cs + 1 <= cap) ? ce - cs + 1 : cap - 2;
    for (c0 = cs; c0 <= ce; c0 = c1) {
        s32 x0;
        s32 x1;
        s32 l0;
        s32 l1;
        s32 s;
        u32 line;

        c1 = c0 + piece;
        if (c1 > ce + 1) {
            c1 = ce + 1;
        }
        x0 = (c0 == cs) ? ulx : dither_x(c0, ulx, s0, dsdx);
        x1 = (c1 > ce) ? lrx : dither_x(c1, ulx, s0, dsdx);
        x0 = (x0 < ulx) ? ulx : ((x0 > lrx) ? lrx : x0);
        x1 = (x1 < ulx) ? ulx : ((x1 > lrx) ? lrx : x1);
        if (x1 <= x0) {
            continue;
        }
        if (out + 11 > limit) {
            return NULL;
        }
        l0 = (c0 - 1 < cs) ? cs : c0 - 1;
        l1 = (c1 > ce) ? ce : c1;
        s = s0 + ((x0 - ulx) * dsdx) / 128;
        line = (((l1 - l0 + 1) * G_IM_SIZ_32b_LINE_BYTES) + 7) >> 3;

        gDPPipeSync(out++);
        gDPSetTextureImage(out++, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, image);
        gDPSetTile(out++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0, 0);
        gDPLoadSync(out++);
        gDPLoadTile(out++, G_TX_LOADTILE, l0 << 2, ct << 2, l1 << 2, et << 2);
        gDPPipeSync(out++);
        gDPSetTile(out++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 0, 0, G_TX_CLAMP, 0,
                   0);
        gDPSetTileSize(out++, G_TX_RENDERTILE, l0 << 2, ct << 2, l1 << 2, et << 2);
        out->words.w0 = (G_TEXRECT << 24) | (x1 << 12) | lry;
        out->words.w1 = (G_TX_RENDERTILE << 24) | (x0 << 12) | uly;
        out++;
        out->words.w0 = G_RDPHALF_1 << 24;
        out->words.w1 = ((s & 0xFFFF) << 16) | (half1 & 0xFFFF);
        out++;
        out->words.w0 = G_RDPHALF_2 << 24;
        out->words.w1 = half2;
        out++;
    }
    return out;
}

// The sprite's commands, start to end, drawn from the copy (the header says how), or left as they are.
static void dither_sprite(Gfx* start, Gfx* end) {
    s32 count = end - start;
    Gfx* list = dither_lists[dither_list_slot];
    Gfx* limit = list + DITHER_LIST - 8;
    Gfx* out = list;
    u32 image = 0;
    u32 palette = 0;
    u32 last_image = 0;
    u32 last_w0 = 0;
    s32 width = 0;
    s32 height = 0;
    s32 rects = 0;
    u32 last_tile[2] = { 0, 0 };
    u32 load_image[2] = { 0, 0 };
    u32 load_tile[2] = { 0, 0 };
    u32 load_tlut[2] = { 0, 0 };
    u32 lookup = 0;
    s32 lookup_set = FALSE;
    s32 cs = -1;
    s32 ct = 0;
    s32 ce = 0;
    s32 et = 0;
    u32 segments[16];
    u32* texture;
    s32 i;

    if ((count < 2) || (count > DITHER_COMMANDS)) {
        return;
    }
    for (i = 0; i < 16; i++) {
        segments[i] = 0;
    }
    // What it draws: one CI8 picture, its palette, and rectangles of it, among commands the rewrite knows.
    for (i = 0; i < count; i++) {
        u32 w0 = start[i].words.w0;
        u32 w1 = start[i].words.w1;

        switch (w0 >> 24) {
            case G_SETTIMG:
                if (((w0 >> 19) & 0x1F) == DITHER_CI8) {
                    u32 address = dither_address(w1, segments);

                    if ((address == 0) || ((image != 0) && (image != address))) {
                        return;
                    }
                    image = address;
                    width = (w0 & 0xFFF) + 1;
                }
                last_image = dither_address(w1, segments);
                last_w0 = w0;
                break;
            case G_LOADTLUT:
                if (((last_w0 >> 19) & 3) != G_IM_SIZ_16b) {
                    return;
                }
                palette = last_image;
                if (palette == 0) {
                    return;
                }
                break;
            case G_LOADTILE:
                if ((w1 & 0xFFF) >> 2 >= (u32)height) {
                    height = ((w1 & 0xFFF) >> 2) + 1;
                }
                break;
            case G_TEXRECT:
                if ((i + 2 >= count) || ((start[i + 1].words.w0 >> 24) != G_RDPHALF_1) ||
                    ((start[i + 2].words.w0 >> 24) != G_RDPHALF_2)) {
                    return;
                }
                rects++;
                i += 2;
                break;
            case RT64_EXTENDED_OPCODE:
                if (((w0 & 0xFFFFFF) != G_EX_FORCETRUEBILERP_V1) && ((w0 & 0xFFFFFF) != G_EX_SETRECTASPECT_V1) &&
                    ((w0 & 0xFFFFFF) != G_EX_FORCEUPSCALE2D_V1)) {
                    return;
                }
                break;
            case G_NOOP:
            case G_SPNOOP:
            case G_SETOTHERMODE_L:
            case G_SETOTHERMODE_H:
            case G_RDPLOADSYNC:
            case G_RDPPIPESYNC:
            case G_RDPTILESYNC:
            case G_SETSCISSOR:
            case G_SETTILE:
            case G_SETTILESIZE:
            case G_SETCOMBINE:
            case G_SETPRIMCOLOR:
            case G_SETENVCOLOR:
            case G_SETBLENDCOLOR:
            case G_SETFOGCOLOR:
            case G_TEXTURE:
            case G_GEOMETRYMODE:
            case G_MOVEWORD:
                if (((w0 >> 16) & 0xFF) == G_MW_SEGMENT) {
                    segments[((w0 & 0xFFFF) / 4) & 0xF] = w1;
                }
                break;
            default:
                return;
        }
    }
    if ((image == 0) || (palette == 0) || (rects == 0) || (width > 1024) || (width * height > DITHER_TEXELS) ||
        (width < 3) || (height < 3)) {
        return;
    }
    texture = dither_texture((u8*)image, (u16*)palette, width, height);
    if (texture == NULL) {
        return;
    }

    // The list: the picture's loads and its palette's lookup left out, each rectangle drawn from the copy.
    for (i = 0; i < count; i++) {
        u32 w0 = start[i].words.w0;
        u32 w1 = start[i].words.w1;

        if (out >= limit) {
            return;
        }
        switch (w0 >> 24) {
            case G_SETTIMG:
                if (((w0 >> 19) & 0x1F) == DITHER_CI8) {
                    continue;
                }
                last_image = w1;
                last_w0 = w0;
                break;
            case G_SETTILE:
                if (((w0 >> 19) & 0x1F) == DITHER_CI8) {
                    continue;
                }
                last_tile[0] = w0;
                last_tile[1] = w1;
                break;
            case G_LOADTILE:
                continue;
            case G_SETTILESIZE:
                if (((w1 >> 24) & 7) == G_TX_RENDERTILE) {
                    if (((w0 | w1) & 0x3003) != 0) {
                        return;
                    }
                    cs = (w0 >> 14) & 0x3FF;
                    ct = (w0 >> 2) & 0x3FF;
                    ce = (w1 >> 14) & 0x3FF;
                    et = (w1 >> 2) & 0x3FF;
                    if ((ce < cs) || (et < ct) || (ce >= width) || (et >= height)) {
                        return;
                    }
                }
                continue;
            case G_LOADTLUT:
                load_image[0] = last_w0;
                load_image[1] = last_image;
                load_tile[0] = last_tile[0];
                load_tile[1] = last_tile[1];
                load_tlut[0] = w0;
                load_tlut[1] = w1;
                break;
            case G_SETOTHERMODE_H:
                if (w0 == DITHER_TEXTLUT) {
                    lookup = w1;
                    lookup_set = TRUE;
                    out->words.w0 = w0;
                    out->words.w1 = G_TT_NONE;
                    out++;
                    continue;
                }
                break;
            case G_TEXRECT:
                if (cs < 0) {
                    return;
                }
                out = dither_rect(out, limit, (u32)texture, width, cs, ct, ce, et, &start[i]);
                if (out == NULL) {
                    return;
                }
                i += 2;
                continue;
        }
        out->words.w0 = w0;
        out->words.w1 = w1;
        out++;
    }
    // The copy filled the texture memory the palette was loaded into: it's loaded again for what follows, and the
    // lookup set back.
    if (load_tlut[0] != 0) {
        out->words.w0 = load_image[0];
        out->words.w1 = load_image[1];
        out++;
        gDPTileSync(out++);
        out->words.w0 = load_tile[0];
        out->words.w1 = load_tile[1];
        out++;
        gDPLoadSync(out++);
        out->words.w0 = load_tlut[0];
        out->words.w1 = load_tlut[1];
        out++;
        gDPPipeSync(out++);
    }
    if (lookup_set) {
        out->words.w0 = DITHER_TEXTLUT;
        out->words.w1 = lookup;
        out++;
    }
    gSPEndDisplayList(out++);

    gSPDisplayList(start, list);
    for (i = 1; i < count; i++) {
        start[i].words.w0 = G_NOOP << 24;
        start[i].words.w1 = 0;
    }
    dither_list_slot ^= 1;
}

// Its end, the same list.
void sea_filter_sprite_drawn(Gfx** gfx) {
    if (sea_sprite) {
        sea_sprite = FALSE;
        if (dither_start != NULL) {
            dither_sprite(dither_start, *gfx);
            dither_start = NULL;
        }
        gEXForceTrueBilerp((*gfx)++, G_EX_BILERP_NONE);
    }
}

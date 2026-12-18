// A message box's text, hidden while the box opens and closes (the General tab's Message Box Text, at Hide During
// Animation; at Original the game's own). The rule is lib/mario-party-engine's patches/window_text.c, the same in the
// three games; here are this game's calls to it.
//
// A message box (D_800F920C_F9E0C's slots) is a group of 22 sprites: the frame is member 0, the text member 1 (a
// picture the game draws the text into, which it shows as it draws), the arrow member 2. Each step of a box opening or
// closing sets its scale through func_80089764_8A364, which keeps it in the box's +0xEC and +0xF0 and sets it on all 22
// sprites, or func_8008980C_8A40C, the same leaving members 4 to 11: the board's openings (a host's box swinging in,
// func_80057534_58134, and out, func_8005762C_5822C, while member 0 turns) and the boxes that grow from a line. So those
// two tell the engine each box's height scale, and the sprite manager's show (SprAttrReset) and hide (SprAttrSet) ask
// it about the text.
//
// func_80089764_8A364, func_8008980C_8A40C, SprAttrReset and SprAttrSet are not in the decomp (INCLUDE_ASM); the ones
// here do what the game's do (their recompiled code). The game's show and hide take the attributes' full word.

#include "patches.h"
#include "engine_names.h"
#include "../lib/mario-party-engine/patches/window_text.h"

void SprScaleSet(s16 group, s16 member, f32 sx, f32 sy);

#define WINDOW_SPRITES 0x16

static s16 scale_box(s16 winId, f32 sx, f32 sy) {
    u8* win = WINDOW_TEXT_BOX(winId);

    *(f32*)(win + 0xEC) = sx;
    *(f32*)(win + 0xF0) = sy;
    return *(s16*)(win + 0x6C);
}

RECOMP_PATCH void func_80089764_8A364(s16 winId, f32 sx, f32 sy) {
    s16 group = scale_box(winId, sx, sy);
    s16 i;

    for (i = 0; i < WINDOW_SPRITES; i++) {
        SprScaleSet(group, i, sx, sy);
    }
    window_text_scaled(winId, group, sy);
}

// The same, leaving members 4 to 11.
RECOMP_PATCH void func_8008980C_8A40C(s16 winId, f32 sx, f32 sy) {
    s16 group = scale_box(winId, sx, sy);
    s16 i;

    for (i = 0; i < 4; i++) {
        SprScaleSet(group, i, sx, sy);
    }
    for (i = 12; i < WINDOW_SPRITES; i++) {
        SprScaleSet(group, i, sx, sy);
    }
    window_text_scaled(winId, group, sy);
}

// Shows a sprite: takes attr off its attributes.
RECOMP_PATCH void SprAttrReset(s16 group, s16 member, s32 attr) {
    u8* sprite = WINDOW_TEXT_SPRITE(group, member);
    s32 value;

    attr = window_text_showing(group, member, attr);
    value = *(s32*)(sprite + 0x5C) & ~attr;
    *(s32*)(sprite + 0x5C) = value;
    *(s32*)(sprite + 0x24) = value;
}

// Hides a sprite: puts attr on its attributes.
RECOMP_PATCH void SprAttrSet(s16 group, s16 member, s32 attr) {
    u8* sprite = WINDOW_TEXT_SPRITE(group, member);
    s32 value;

    window_text_hiding(group, member, attr);
    value = *(s32*)(sprite + 0x5C) | attr;
    *(s32*)(sprite + 0x5C) = value;
    *(s32*)(sprite + 0x24) = value;
}

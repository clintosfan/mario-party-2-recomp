// Rainbow Run's backdrop, the clouds and the land far under them, is a picture func_80102F3C_1448CC_RainbowRun draws
// behind the rainbow in strips five rows high, each its own texture load and rectangle, from where the course has
// scrolled it to down the screen, a strip carried to the top less the scissor's bottom (239) once it starts past that.
// A strip that starts above the scissor's bottom and ends below it is drawn there only, cut off by the scissor, so the
// rows it ran past the bottom were never drawn at the top, and the next strip started that far down: the top 1 to 5
// rows stayed black, changing as the course scrolled from one section to the next, over the rainbow's 3D in front
// (n64hub/mario-party-2-recomp#203). A TV's overscan hid those rows. mp2_rainbow_run_wrap_strip draws that strip
// again carried up, its rows past the bottom at the top.

#include <cstdint>

#include "recomp.h"

// The strip's ten commands func_80102F3C_1448CC_RainbowRun has just written, and where its rectangle's are.
#define STRIP_BYTES 0x50
#define STRIP_RECT 0x38
#define STRIP_TEXCOORDS 0x40
#define STRIP_STEPS 0x48

// mp2_rainbow_run_wrap_strip(gfx, top, height, wrap): after a strip's last command, its rectangle's top and height in
// the screen's pixels and the scissor's bottom row the backdrop wraps at; gfx is the address of the place of the
// display list's next command. Where the strip ends past wrap, writes its ten commands again with the rectangle
// carried up by wrap, cut at the screen's top as the game cuts one there (its top at 0, its texture's T moved down by
// as much).
extern "C" void mp2_rainbow_run_wrap_strip(uint8_t* rdram, gpr gfx, float top, float height, int32_t wrap) {
    // The rectangle's edges carried up, in the 10.2 fixed point a rectangle's are (the game's own truncation).
    int32_t bottom = (int32_t)((top + height - (float)wrap) * 4.0f);
    int32_t up_top = (int32_t)((top - (float)wrap) * 4.0f);
    if (bottom <= 0 || up_top > 0) {
        return;
    }
    gpr to = (gpr)MEM_W(0, gfx);
    gpr strip = to - STRIP_BYTES;
    if (((uint32_t)MEM_W(STRIP_RECT, strip) >> 24) != 0xE4 || ((uint32_t)MEM_W(STRIP_TEXCOORDS, strip) >> 24) != 0xE1 ||
        ((uint32_t)MEM_W(STRIP_STEPS, strip) >> 24) != 0xF1) {
        return;
    }
    for (int i = 0; i < STRIP_BYTES; i += 4) {
        MEM_W(i, to) = MEM_W(i, strip);
    }
    // gSPTextureRectangle: E4, its right and bottom; then its tile, left and top; then E1, its S and T (10.5).
    uint32_t rect0 = (uint32_t)MEM_W(STRIP_RECT, to);
    MEM_W(STRIP_RECT, to) = (int32_t)((rect0 & ~0xFFFu) | ((uint32_t)bottom & 0xFFF));
    uint32_t rect1 = (uint32_t)MEM_W(STRIP_RECT + 4, to);
    MEM_W(STRIP_RECT + 4, to) = (int32_t)(rect1 & ~0xFFFu);
    uint32_t coords = (uint32_t)MEM_W(STRIP_TEXCOORDS + 4, to);
    uint32_t t = (coords + (uint32_t)(-up_top * 8)) & 0xFFFF;
    MEM_W(STRIP_TEXCOORDS + 4, to) = (int32_t)((coords & 0xFFFF0000u) | t);
    MEM_W(0, gfx) = (int32_t)(to + STRIP_BYTES);
}

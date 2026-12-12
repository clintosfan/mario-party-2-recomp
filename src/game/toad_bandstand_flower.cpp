// Toad Bandstand's jungle (overlay 0x18): above Luigi a big orange flower dances, its petals each a quad of a picture,
// and a small white flower, a quad too, stands behind the lower right one. That petal and the white flower lie in one
// plane: at each pixel of the white flower under the petal their depths are the same, or the white flower's nearer by
// one of the depth's 18 bits, a rounding. The white flower is drawn after the petal, in an opaque render mode that
// passes where it is nearer than the depth already there. The console keeps a depth of 14 bits a pixel, so what it
// reads back is the petal's depth rounded down, by up to 63 of those units at that distance, and the white flower is
// never nearer than that: the petal hides it. RT64 keeps the depth whole, and whether the white flower is nearer at a
// pixel goes by how its interpolation rounds there: some frames it was in front of the whole petal, others in
// horizontal stripes of it, part in front and part behind (n64hub/mario-party-2-recomp#268).
//
// So the white flower is drawn a hair further from the eye: its part's modelview matrix (the camera's view and its
// place, which gives the position in the eye's space) is replaced with a copy scaled by 1 + 1/8192 about the eye. The
// eye's space scaled about the eye projects to the same pixels, so the flower stays where it is on screen, and its
// distance grows by an 8192th, 0.62 of the 5,045 units it stands from the eye: about 52 of the depth's units there,
// under the 63 the console's rounding hides it by. The petals in front of it are 431 units and more nearer than it,
// the jungle behind it far behind.
//
// The models' queue (func_800322BC_32EBC) writes a part's gSPMatrix (a modelview load, at its matrix of the queue's
// place) and then draws its display list through func_800319EC_325EC: its material's list, then its shape's. The hook
// before that draw (us.toml) keeps where the list's next command was; the one after it, if the part's material is the
// white flower's picture, copies the matrix into the frame's display list behind a branch past it, scaled, and points
// the part's gSPMatrix at the copy. The copy is in the frame's list, so each frame scales its own matrix once.

#include <cstdint>

#include "recomp.h"

namespace {
    // The overlay running (0x800FA63C), Toad Bandstand's.
    constexpr gpr OVERLAY = (gpr)(int32_t)0x800FA63C;
    constexpr int32_t TOAD_BANDSTAND = 0x18;

    constexpr gpr GFX = (gpr)(int32_t)0x800FDBCC;
    constexpr gpr GFX_START = (gpr)(int32_t)0x800FDBD0;
    constexpr gpr GFX_SIZE = (gpr)(int32_t)0x8010116E;

    // gSPMatrix of a modelview load, no push (F3DEX2's flags, the push bit inverted), and a display list's call and
    // branch.
    constexpr uint32_t MATRIX_LOAD = 0xDA380003;
    constexpr uint8_t OP_DL = 0xDE;
    constexpr uint32_t BRANCH = 0xDE010000;
    constexpr uint8_t OP_ENDDL = 0xDF;
    // The material's palette (G_SETTIMG of RGBA16) and picture (CI, loaded as 16 bits).
    constexpr uint32_t SET_PALETTE = 0xFD100000;
    constexpr uint32_t SET_PICTURE = 0xFD500000;
    // The white flower's picture, 16x32 texels of 4 bits, and its 16 colours, by their bytes' FNV-1a hash.
    constexpr int PICTURE_BYTES = 256;
    constexpr int PALETTE_BYTES = 32;
    constexpr uint32_t PICTURE_HASH = 0x486D960F;
    constexpr uint32_t PALETTE_HASH = 0x5C455E5B;
    // The longest material list read, in commands: the jungle's are 14.
    constexpr int MAX_MATERIAL = 32;
    // The branch and the matrix's 64 bytes.
    constexpr uint32_t COPY_BYTES = 8 + 64;
    // The scale about the eye: 1 + 1/8192.
    constexpr int SCALE_SHIFT = 13;

    gpr start = 0;

    uint32_t k0(uint32_t addr) {
        return ((addr & 0xFF000000u) == 0) ? (addr | 0x80000000u) : addr;
    }

    bool in_rdram(uint32_t addr, uint32_t bytes) {
        uint32_t at = k0(addr);
        return ((at & 0xFF800000u) == 0x80000000u) && (((at & 0x7FFFFFu) + bytes) <= 0x800000u);
    }

    uint32_t hash(uint8_t* rdram, uint32_t addr, int bytes) {
        uint32_t h = 0x811C9DC5u;
        gpr at = (gpr)(int32_t)k0(addr);
        for (int i = 0; i < bytes; i++) {
            h = (h ^ MEM_BU(i, at)) * 0x01000193u;
        }
        return h;
    }

    // Whether a list draws with the white flower's picture: one that sets its palette and picture before it ends.
    bool white_flower(uint8_t* rdram, uint32_t list) {
        if (!in_rdram(list, MAX_MATERIAL * 8)) {
            return false;
        }
        uint32_t palette = 0, picture = 0;
        for (int i = 0; i < MAX_MATERIAL; i++) {
            gpr at = (gpr)(int32_t)(k0(list) + i * 8);
            uint32_t w0 = (uint32_t)MEM_W(0, at);
            uint32_t w1 = (uint32_t)MEM_W(4, at);
            if ((w0 >> 24) == OP_ENDDL) {
                break;
            }
            if (w0 == SET_PALETTE) {
                palette = w1;
            } else if (w0 == SET_PICTURE) {
                picture = w1;
            }
        }
        return (palette != 0) && (picture != 0) && in_rdram(palette, PALETTE_BYTES) && in_rdram(picture, PICTURE_BYTES) &&
            (hash(rdram, picture, PICTURE_BYTES) == PICTURE_HASH) && (hash(rdram, palette, PALETTE_BYTES) == PALETTE_HASH);
    }

    // The matrix at from, in N64's fixed point (the 16 elements' whole parts, then their fractions, a row at a time),
    // written at to with the first three columns (the eye's x, y and z) scaled. Rounded to the nearest 65536th.
    void scaled_copy(uint8_t* rdram, gpr from, gpr to) {
        for (int i = 0; i < 16; i++) {
            int32_t value = (int32_t)(((uint32_t)(uint16_t)MEM_H(i * 2, from) << 16) | (uint16_t)MEM_HU(32 + i * 2, from));
            if ((i & 3) != 3) {
                int64_t scaled = (int64_t)value + (((int64_t)value + (1 << (SCALE_SHIFT - 1))) >> SCALE_SHIFT);
                value = (int32_t)scaled;
            }
            MEM_H(i * 2, to) = (int16_t)((uint32_t)value >> 16);
            MEM_H(32 + i * 2, to) = (int16_t)((uint32_t)value & 0xFFFF);
        }
    }
}

// mp2_toad_flower_begin(): before the queue's draw of a part's display list, where the list's next command is. Its
// gSPMatrix is the command before.
extern "C" void mp2_toad_flower_begin(uint8_t* rdram) {
    start = 0;
    if (MEM_W(0, OVERLAY) != TOAD_BANDSTAND) {
        return;
    }
    start = (gpr)MEM_W(0, GFX) - 8;
}

// mp2_toad_flower_end(): after it. If the part is the white flower, its gSPMatrix is pointed at a copy scaled about the
// eye, written at the list's next command behind a branch past it.
extern "C" void mp2_toad_flower_end(uint8_t* rdram) {
    if (start == 0) {
        return;
    }
    gpr from = start;
    start = 0;
    uint32_t gfx = (uint32_t)MEM_W(0, GFX);
    uint32_t end = (uint32_t)MEM_W(0, GFX_START) + ((uint32_t)MEM_HU(0, GFX_SIZE) << 6);
    // Room for the copy, and for what the queue writes after the part (a few commands).
    if ((gfx <= (uint32_t)from) || (gfx - (uint32_t)from > 64 * 8) || (end < gfx) || (end - gfx < COPY_BYTES + 64 * 8)) {
        return;
    }
    gpr matrix_command = 0;
    bool white = false;
    for (gpr at = from; (uint32_t)at < gfx; at += 8) {
        uint32_t w0 = (uint32_t)MEM_W(0, at);
        if ((w0 == MATRIX_LOAD) && (matrix_command == 0)) {
            matrix_command = at;
        } else if (((w0 >> 24) == OP_DL) && (matrix_command != 0) && white_flower(rdram, (uint32_t)MEM_W(4, at))) {
            white = true;
            break;
        }
    }
    uint32_t matrix = (matrix_command != 0) ? (uint32_t)MEM_W(4, matrix_command) : 0;
    if (!white || !in_rdram(matrix, 64)) {
        return;
    }
    gpr to = (gpr)(int32_t)gfx;
    MEM_W(0, to) = (int32_t)BRANCH;
    MEM_W(4, to) = (int32_t)(gfx + COPY_BYTES);
    scaled_copy(rdram, (gpr)(int32_t)k0(matrix), to + 8);
    MEM_W(4, matrix_command) = (int32_t)((gfx + 8) & 0x1FFFFFFFu);
    MEM_W(0, GFX) = (int32_t)(gfx + COPY_BYTES);
}

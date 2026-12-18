// Online play: this game's part of the engine's netplay (lib/mario-party-engine/src/netplay/engine_native.h), filled in
// before the first frame (marioparty2::init_netplay). patches/netplay.c is the patch half: func_80016F54_17B54, the pad
// flush, hands the engine this PC's controllers and the frame's facts and plays every PC's.
//
// - The noise list: the game memory two PCs in step may hold differently without the game differing (the screen
//   buffers, the sound, the threads' stacks and queues), each range with why. The desync checker leaves it out.
// - The dynamic noise, worked out each frame from game memory: background tiles on their way, the drawing lists and
//   sprite matrices a window's shape changes, and the heaps' free blocks.
// - The settings two PCs must share to stay in step: Board Movement, Map Scrolling and Character Models change what
//   the game does, and 2D Backgrounds what the zoomed scenes write (a PC whose differ is refused).
// - The natives patches/netplay.c calls, and the play widening us.toml's hooks that move what stays in game memory
//   read (mp2_play_widening).
//
// Desktop builds only (online play has no web build); the web build has the natives as stubs that say "off".
//
// After drwienerful's online play for these games (GPL-3.0): his Mario Party 3 mod's noise list and dynamic noise,
// through mario-party-3-recomp's and mario-party-recomp's src/game/netplay.cpp. His Mario Party 2 mod wasn't readable
// here, so this game's ranges are found from its memory map and this game's test runs, each with its reason.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "recomp.h"
#include "marioparty2.h"

namespace mp_display_list {
float play_aspect();  // the engine's src/aspect_ratio.cpp: the match's shape, out of one the window's
}

#ifndef __EMSCRIPTEN__

#include "recompui/config.h"
#include "engine_native.h"

namespace {

using netplay::NoiseRange;
using netplay::Range;

constexpr uint32_t KSEG0 = 0x80000000u;
constexpr uint32_t RDRAM_END = 0x80800000u;

// A range by its addresses (end excluded), when (-1 always, else the bit of patches/netplay.c's noise mask: 0 a
// board's tile loader runs) and why.
NoiseRange noise(uint32_t start, uint32_t end, int when, const char* reason) {
    NoiseRange r;
    r.range.start = start - KSEG0;
    r.range.end = end - KSEG0;
    r.when = when;
    r.reason = reason;
    return r;
}

std::vector<NoiseRange> noise_list() {
    return {
        // @@NOISE@@
    };
}

// Game memory as the game sees it (RDRAM's words are the host's byte order, so a halfword or byte is the word's).
struct Mem {
    const uint8_t* rdram;
    bool in(uint32_t addr, uint32_t size) const { return addr >= KSEG0 && addr < RDRAM_END && RDRAM_END - addr >= size; }
    uint32_t w(uint32_t addr) const {
        uint32_t v;
        std::memcpy(&v, rdram + (addr - KSEG0), 4);
        return v;
    }
    uint16_t h(uint32_t addr) const {
        uint16_t v;
        std::memcpy(&v, rdram + ((addr ^ 2) - KSEG0), 2);
        return v;
    }
    uint8_t b(uint32_t addr) const { return rdram[(addr ^ 3) - KSEG0]; }
};

void add(std::vector<Range>& dynamic, uint32_t addr, uint32_t size) {
    uint32_t start = (addr - KSEG0) & ~3u;
    uint32_t end = ((addr - KSEG0) + size + 3) & ~3u;
    if (addr < KSEG0 || addr >= RDRAM_END || end > RDRAM_END - KSEG0 || end <= start) {
        return;
    }
    dynamic.push_back(Range{start, end});
}

uint32_t frame_mask;

// A board's background tile on its way fills its slot's packed bytes (the loader thread, from the ROM) and then its
// pixels (the decompressing thread) at real-time moments, so a while one PC has them and another not yet; they end the
// same everywhere, and the game only takes the tile at the drain, which waits for every tile sent
// (patches/background.c). So while a slot's tile is on its way (its packed bytes still held, on the game's heap) both
// are left out. The game's 50 slots (D_800DF9D8_E05D8, 0x14 bytes each: the pixels at 0x4, 0x1800 bytes; the packed
// bytes at 0x8 and their size at 0xC), read only while the loader runs (noise mask bit 0); the slots past the game's
// are patch memory, outside what is compared.
void tiles_on_their_way(const Mem& m, std::vector<Range>& dynamic) {
    constexpr uint32_t SLOTS = 0x800DF9D8, COUNT = 50;
    if (!(frame_mask & 1u)) {
        return;
    }
    for (uint32_t i = 0; i < COUNT; i++) {
        uint32_t e = SLOTS + i * 0x14;
        uint32_t pixels = m.w(e + 0x4), packed = m.w(e + 0x8), size = m.w(e + 0xC);
        if (packed == 0 || size > 0x10000 || !m.in(packed, size)) {
            continue;
        }
        add(dynamic, packed, size);
        if (m.in(pixels, 0x1800)) {
            add(dynamic, pixels, 0x1800);
        }
    }
}

// @@DRAWING@@ (a stub for the first harness runs)
void drawing(const Mem&, std::vector<Range>&) {}

// The heaps' free blocks (the perm heap's at 0x800DEFD0, the temp heap's at 0x800DEFE0: a ring of 0x10-byte headers,
// the size with the header at 0, 0xA5 at 4, in use at 5, the next at 0xC): leftovers of what was there, some of it
// written as real time passed (a process's dead stack, below where it slept), or by the window's shape (a sprite's
// matrices). A new owner writes a block before use; anything read unwritten would show once the block is in use again,
// where it is compared.
void free_blocks(const Mem& m, std::vector<Range>& dynamic) {
    for (uint32_t heap_at : {0x800DEFD0u, 0x800DEFE0u}) {
        uint32_t first = m.w(heap_at);
        uint32_t node = first;
        for (uint32_t steps = 0; steps < 65536 && m.in(node, 0x10); steps++) {
            uint32_t size = m.w(node);
            if (m.b(node + 4) != 0xA5 || size < 0x10 || !m.in(node, size)) {
                break;  // not a block's header: this heap's walk ends
            }
            if (m.b(node + 5) == 0 && size > 0x10) {
                add(dynamic, node + 0x10, size - 0x10);
            }
            node = m.w(node + 0xC);
            if (node == first || node == 0) {
                break;
            }
        }
    }
}

std::string value_text(const recomp::config::ConfigValueVariant& value) {
    return std::visit(
        [](const auto& v) -> std::string {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::string>) {
                return v;
            } else if constexpr (std::is_arithmetic_v<T>) {
                return std::to_string(v);
            } else {
                return "?";
            }
        },
        value);
}

bool in_match() {
    netplay::Session* s = mp_netplay::session();
    return s != nullptr && s->error().empty();
}

// The overlay playing: D_800FA63C_FB23C, the halfword omOvlGotoEx last set (the menus, the boards, a minigame's
// instructions, the minigames).
constexpr uint32_t OMOVL = 0x800FA63C;

// The overlay log, for tests (np_test.py's runs, whose copies have MPNET_LOG): each change of the overlay playing, as
// "<frame> <overlay>" lines in MPNET_LOG/overlays.txt, so a run's pads can be timed by it and its report can say what
// the match went through.
void log_overlay(const uint8_t* rdram) {
    static FILE* file = nullptr;
    static bool opened = false;
    static uint32_t last = ~0u;
    netplay::Session* s = mp_netplay::session();
    if (s == nullptr) {
        return;
    }
    if (!opened) {
        opened = true;
        const char* dir = std::getenv("MPNET_LOG");
        if (dir != nullptr && *dir != '\0') {
            file = std::fopen((std::string(dir) + "/overlays.txt").c_str(), "w");
        }
    }
    if (file == nullptr) {
        return;
    }
    uint32_t overlay = Mem{rdram}.h(OMOVL);
    if (overlay != last) {
        last = overlay;
        std::fprintf(file, "%u 0x%02x\n", s->frame_number(), overlay);
        std::fflush(file);
    }
}

// For tests: np_test.py's emulated pads never press Start (a pause menu would end a run's play), and a minigame's
// instructions begin it only on Start: with the other buttons they practise it, or go back, and a run's board never
// went past its first minigame. MP2_NP_TEST_START lists overlays ("0x70", or several, "0x5f,0x70") on whose screens
// every port taps Start: once the overlay has played 30 frames, for 4 frames in every 60, and nothing else. The tap
// replaces the readings the engine agreed on (patches/netplay.c), not this PC's own: those play an input delay later.
// The overlay is the game's, the same on every copy the same frame, so every copy replaces alike. Unset, nothing.
// test_start_buttons's word: set while a listed overlay runs, when patches/netplay.c replaces every port's agreed
// readings (buttons and stick) with the test's buttons alone.
constexpr uint32_t TEST_ALONE = 0x80000000u;

uint32_t test_start_buttons(const uint8_t* rdram) {
    static std::vector<uint32_t> overlays;
    static bool read = false;
    static uint32_t last = ~0u, played = 0;
    if (!read) {
        read = true;
        if (const char* list = std::getenv("MP2_NP_TEST_START")) {
            for (const char* p = list; *p != '\0';) {
                char* end = nullptr;
                unsigned long v = std::strtoul(p, &end, 0);
                if (end == p) {
                    break;
                }
                overlays.push_back(uint32_t(v));
                p = (*end == ',') ? end + 1 : end;
            }
        }
    }
    if (overlays.empty() || !in_match()) {
        return 0;
    }
    uint32_t overlay = Mem{rdram}.h(OMOVL);
    played = (overlay == last) ? played + 1 : 0;
    last = overlay;
    if (std::find(overlays.begin(), overlays.end(), overlay) == overlays.end()) {
        return 0;
    }
    return TEST_ALONE | ((played >= 30 && played % 60 < 4) ? 0x1000u : 0u);  // START
}

}  // namespace

void marioparty2::init_netplay() {
    mp_netplay::Hooks& h = mp_netplay::hooks();
    h.noise = noise_list();
    h.dynamic_noise = [](const uint8_t* rdram, std::vector<Range>& dynamic, uint32_t& noise_mask) {
        Mem m{rdram};
        noise_mask = frame_mask;
        tiles_on_their_way(m, dynamic);
        drawing(m, dynamic);
        free_blocks(m, dynamic);
    };
    h.settings = []() {
        std::vector<std::pair<std::string, std::string>> out;
        auto& general = recompui::config::get_general_config();
        for (const char* key : {"board_movement", "map_scrolling", "character_detail"}) {
            out.emplace_back(key, value_text(general.get_option_value(key)));
        }
        // 2D Backgrounds: Zoom to Fill zooms a scene's camera and moves its sprites (patches/widescreen.c's
        // scene_zoom, patches/background.c's zoom_to_fill), which stay in the game's memory.
        out.emplace_back("bg_zoom_2d", value_text(recompui::config::get_graphics_config().get_option_value("bg_zoom_2d")));
        return out;
    };
}

// void mp2_netplay_noise_mask(u32 mask): this frame's noise mask, from patches/netplay.c's func_80016F54_17B54, once a
// frame just before the flush (which is why the overlay log is kept here).
extern "C" void mp2_netplay_noise_mask(uint8_t* rdram, recomp_context* ctx) {
    log_overlay(rdram);
    frame_mask = uint32_t(ctx->r4);
}

// u32 mp2_netplay_facts_age(void): how many frames back the facts mp_netplay_flush just gave were taken (the engine's
// mp_netplay::facts_age, the same on every PC; 0 out of a match). Not this PC's input delay: each PC reports with its
// own, and counting back by it, PCs whose delays differed answered "did this sound start after the facts?" apart.
extern "C" void mp2_netplay_facts_age(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mp_netplay::facts_age();
}

// u32 mp2_netplay_test_buttons(void): buttons for patches/netplay.c to give every port's agreed readings this frame,
// in the low half, and TEST_ALONE when they replace them (test_start_buttons); 0 outside a test.
extern "C" void mp2_netplay_test_buttons(uint8_t* rdram, recomp_context* ctx) {
    // Sign-extended, as a MIPS register holds a 32-bit word: the patch tests bit 31 as a sign.
    ctx->r2 = gpr(int32_t(test_start_buttons(rdram)));
}

#else  // __EMSCRIPTEN__: no online play.

void marioparty2::init_netplay() {}

extern "C" void mp_netplay_flush(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

extern "C" void mp2_netplay_noise_mask(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    (void)ctx;
}

extern "C" void mp2_netplay_facts_age(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

extern "C" void mp2_netplay_test_buttons(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

// The engine's native (src/netplay/engine_native.cpp, not in the web build): the window's shape, with no match.
extern "C" void mp_play_aspect_ratio(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->f0.fl = mp_display_list::play_aspect();
}

#endif

// float mp2_play_widening(void): how many times wider than 4:3 the game plays, for us.toml's hooks whose result stays
// in the game's memory (Shy Guy Says' Lakitu's x). In a match the shape every copy agreed at connect, so copies with
// windows of different shapes keep the same game; out of one, the window's own, as mp_picture_widening. The patches
// read the same through the engine's native mp_play_aspect_ratio (the engine's docs/netplay.md, Window shapes in a
// match).
extern "C" float mp2_play_widening() {
    float aspect = mp_display_list::play_aspect();
    return aspect > 4.0f / 3.0f ? aspect / (4.0f / 3.0f) : 1.0f;
}

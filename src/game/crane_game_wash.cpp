// Crane Game's tractor beam lights what it holds and the pipe under it: func_801082F4_151E14_CraneGame draws the
// pipe's model again, over the pipe, in a decal (ZMODE_DEC) that blends a light texture over it. The model is the whole
// pipe, the inside of its far wall too, and near the pipe's edges that wall is close behind the near one, where the
// near wall is at a grazing angle: within the depth's slope there, so the decal passes on both and blends the light
// twice, which draws a light line down each edge (n64hub/mario-party-2-recomp#117). So the wash is drawn after
// gEXSetDecalFront, which passes a decal behind the surface under it only within the depth's precision. Graphics'
// See-Through Models setting (src/game/config.cpp) turns it off: Original draws the wash as the console does.

#include <cstdint>

#include "recomp.h"

#define F3DEX_GBI_2
#include "rt64_extended_gbi.h"

extern "C" int mp2_see_through_smooth(void);

// mp2_crane_wash_decal_front(gfx, front): writes gEXEnable and gEXSetDecalFront(front) to the display list whose next
// command's place is at gfx, after the wash's render mode (front 1) and after its model (0). The 0 is written whatever
// the setting, so a change between the two leaves no decal after the wash in front.
extern "C" void mp2_crane_wash_decal_front(uint8_t* rdram, gpr gfx, int front) {
    if (front && !mp2_see_through_smooth()) {
        return;
    }
    gpr to = (gpr)MEM_W(0, gfx);
    GfxCommand command;
    gEXEnable(&command);
    MEM_W(0, to) = (int32_t)command.values.word0;
    MEM_W(4, to) = (int32_t)command.values.word1;
    gEXSetDecalFront(&command, front);
    MEM_W(8, to) = (int32_t)command.values.word0;
    MEM_W(12, to) = (int32_t)command.values.word1;
    MEM_W(0, gfx) = (int32_t)(to + 16);
}

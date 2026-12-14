#include "patches.h"

// A move from one place to another over so many frames, with no stop at its end: a player's walk from space to space
// on a board above all.
//
// func_80056E34_57A34(player, n) takes a player to the next space in n frames, 10 for a walk from func_800650F0_65CF0
// (5 with Board Movement at Fast, us.toml's hook) and 15 for board 0x4C's jump. It starts a mover through
// func_80056D80_57980(from, to, out, n) and waits for it, as do board events, the coaster and a few minigames, which
// start the same mover for their own moves. The game's mover (func_80056CB4_578B4) puts `out` n times, at 1/n of the
// way to 2/n and so on to `to`, sleeping after each, then wakes once more only to end. The walk goes on when it has
// ended, so a hop takes n + 1 of the game's frames and the player stands still on the space for the last of them. At
// 30 frames a second on a console that is a short pause within the walk. Here the frames drawn between the game's own
// make the walk smooth, and the still frame stands out: the player, and the camera following them, stop on every
// space for a moment (Pirate Land's walks, at 60, held one frame in every 21 or 22, one a space).
//
// The mover here puts `out` n + 1 times instead, at 1/(n + 1) of the way to 2/(n + 1) and so on, the last at `to` on
// the frame it ends rather than sleeping first: what it moves moves on every frame and reaches `to` on the frame the
// game's mover ended, so each move takes as long as it did, and the sounds and events after it come on the same
// frames. Its count of frames left (the data's 0x1C) goes down as the game's does, to 0 before its last sleep, and a
// count of 0 ends it at once, as in the game.

// The mover's data (func_80056D80_57980's, 0x20 bytes).
typedef struct {
    /* 0x00 */ Vec from;
    /* 0x0C */ Vec to;
    /* 0x18 */ Vec* out;
    /* 0x1C */ s32 left;
} Move;

static void move_put(Move* move, f32 t) {
    move->out->x = (move->to.x - move->from.x) * t + move->from.x;
    move->out->y = (move->to.y - move->from.y) * t + move->from.y;
    move->out->z = (move->to.z - move->from.z) * t + move->from.z;
}

// @recomp n + 1 steps over the game's n + 1 frames, ending on the last.
RECOMP_PATCH void func_80056CB4_578B4(void) {
    Move* move = HuPrcCurrentGet()->user_data;

    if (move->left != 0) {
        f32 step = 1.0f / (f32)(move->left + 1);

        while (move->left != 0) {
            move_put(move, 1.0f - step * (f32)move->left);
            move->left--;
            HuPrcVSleep();
        }
        move_put(move, 1.0f);
    }
    omDelPrcObj(NULL);
}

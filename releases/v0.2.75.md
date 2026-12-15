**New:**

- **Character Models, on the General tab**: High Detail, the default, draws each character with its high-detail model everywhere: the board's pieces in their costumes on the five costume boards, the screens around a party and every minigame, faces and eyes included. The game drew the pieces on a board, and many minigames, with its low-detail models; Original keeps that. The game has 1 MB more memory for the larger models, so a minigame with four of the largest, such as Tipsy Tourney with Mario, Peach, Donkey Kong and Yoshi, still has room. A change applies from the next scene.

**Fixed:**

- **Play no longer gets slower and slower over a long game**: some texture loads left entries in the renderer's list of what each part of texture memory holds that it never removed, and every later texture load went through all of them. Where that happened, play slowed more each turn and stayed slow: on a Mario Party 3 board, from 30 to about 4 frames a second within three turns, with the list at 34,032 entries. The renderer now removes them with the rest of what a load overwrites, and the same board holds 30 frames a second with the list at 11 entries at most.
- **Toad in the Box fills a wide window again**: its stage, with the curtains and floor, is now zoomed with the 3D scene instead of staying 4:3 in the middle, where the scene's sky clouds showed at both sides. At 16:9 and 32:9 the stage now reaches both sides of the scene, which is zoomed to 1.5:1.

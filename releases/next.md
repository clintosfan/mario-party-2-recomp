**New:**

- **See-Through Models is back, on the Graphics tab**: Smooth draws a model the game draws see-through, such as a Boo, blended once, without the light and dark lines Original draws where its surfaces overlap and at its edges. It was taken out in v0.2.70 because it cost frame rate. It no longer does: at 4K and 120 Hz, Skateboard Scamper, Totem Pole Pound, Bumper Balls and Toad in the Box show 116 to 118 frames a second with Smooth, the same as with Original, where they showed 36 to 83 before. Original, as on the console, stays the default.

**Fixed:**

- **Slot Car Derby's player names and speeds sit in the corners of a wide window**: each player's name and speed (or MAX) stayed where 4:3 has it, inside the screen, over the track and its turn signs. At 16:9 they now sit in the window's corners, as far in from the edge as at 4:3, and the timer stays in the middle of the top. In a window wider than 16:9 they go to 16:9's corners, like the other minigames' corner scores ([#310](https://github.com/n64hub/mario-party-2-recomp/issues/310)).
- **Speed Hockey's brick walls reach the sides of a wide window**: with 2D Backgrounds at Zoom to Fill, the rink is zoomed to fill the window up to 1.55:1, and a wider window showed black beside the stadium's brick walls. Those walls now go on to the window's sides, top to bottom, their slanted bricks lined up with the game's, and the rink, the players and the scores are as before ([#313](https://github.com/n64hub/mario-party-2-recomp/issues/313)).

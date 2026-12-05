**Fixed:**

- Mario Land's menu sign stays whole as it slides up past the top of the screen: at a frame rate above 30 the frames between the game's own drew it torn into thin strips, stretched rows and gaps.
- **Lights Out at 16:9 (Expand):** the room (its wall, lamps, floor and front railing) was stretched across the wide window while the four players stayed in their places, so the railing no longer lined up with them and a dark copy of it showed out of place. The room is now drawn at the game's own 4:3 width, lined up with the players, and its left and right edges are carried out to the sides of the window; the darkness covers the whole window the same way ([#172](https://github.com/n64hub/mario-party-2-recomp/issues/172)).

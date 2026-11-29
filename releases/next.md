**Fixed:**

- In Bobsled Run at a frame rate above the game's own 30 a second, the ice walls and the track no longer show dark gaps and black lines at their seams, nor wobble apart, on the frames drawn between the game's own. The course is drawn by the minigame itself rather than through the usual model walk, so its pieces went unmatched between frames and some were drawn at the wrong place ([#112](https://github.com/n64hub/mario-party-2-recomp/issues/112)).
- In a wide window, the characters in a board's opening parade now run off past the window's edges. Before, they vanished short of the right edge and left their shadows behind, and Toad stopped at 4:3's left edge with the others piled up beside him, running on the spot ([#98](https://github.com/n64hub/mario-party-2-recomp/issues/98)).

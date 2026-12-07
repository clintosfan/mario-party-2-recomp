**Fixed:**

- **Entering Mini-Game Land** at a high refresh rate (60 Hz and up): a white gap opened for a moment between the hub's blue carpet and the foot of the staircase, then closed. The camera, turning toward the archway, carries the landing and the floor beside it past its own side, and between the game's frames those were drawn where the next frame has them while the carpet was drawn partway. They are now drawn partway too, so the carpet and the stairs meet ([#207](https://github.com/n64hub/mario-party-2-recomp/issues/207)).
- In Bowl Over and Rainbow Run in a large window, the 3D reaches the window's bottom edge. Before, a thin black strip ran along the bottom: the game's view stops one line short of the console's screen, a line a TV hid at its edge.

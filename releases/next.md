**Fixed:**

- **No black bars as Totem Pole Pound fades in**: in a window wider than 1.8:1, the first two frames of the minigame's fade-in had a black bar down each side of the window (59 pixels of a 2340x1234 window). The canyon is widened to the window's edges in a wide window, but those two frames were drawn before the widening reached the picture's edges. The canyon is now widened as it is made, and the minigame is that wide from the moment it loads ([#350](https://github.com/n64hub/mario-party-2-recomp/issues/350)).

**Changed:**

- Texture Filtering, on the Graphics tab, is Nearest by default: every texture is drawn sharp, its pixels square, 3D models' too. Original, the default before, draws each texture as the console does, most sprites and backgrounds sharp but some of them, and most 3D models, smoothed.
- Settings are saved only where you changed them, on Windows and Linux as on the web, so a later change to a default reaches you too. A settings file from an earlier version is read with Texture Filtering at Nearest: if you had chosen Original, choose it again on the Graphics tab.

**Fixed:**

- **Totem Pole Pound:** thin black lines flashed across the screen from time to time as the camera moved, one at each place where the canyon backdrop is joined (it is drawn in strips, and only some of them were smoothed between frames). It now moves as one piece. And in a window wider than 16:9 the tan rock walls at the sides stopped short of the edges, with the backdrop showing past them (at 16:9 a sliver of it showed in the bottom corners). The canyon now reaches every edge at wide aspect ratios; 4:3 is unchanged ([#194](https://github.com/n64hub/mario-party-2-recomp/issues/194)).

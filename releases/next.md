**Fixed:**

- **Cake Factory:** the conveyor belts stepped about every 12 game frames instead of scrolling smoothly. The game makes a belt look endless by moving it back a stripe's length every few frames, and at each of those moves the frame drawn between the game's own frames either jumped the belt ahead and held it, or swept it backwards and forwards again. Those in-between frames now carry the belt on by one ordinary step, so it scrolls evenly the whole way through, including when the belts speed up ([#199](https://github.com/n64hub/mario-party-2-recomp/issues/199)).

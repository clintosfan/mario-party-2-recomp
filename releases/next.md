**Fixed:**

- **Lava Tile Isle at wide aspect ratios (Expand):** the lava ended inside a wide window, leaving black corners at the top left and top right. It now reaches the window's edges; 4:3 is unchanged ([#191](https://github.com/n64hub/mario-party-2-recomp/issues/191)).
- **Bobsled Run's mist:** at a frame rate above the game's, the lower player's view flashed white for a moment a few times a race. The course's banks of mist pass the camera in a single game frame, and the frames between drew them right at the camera; a bank that passes the camera is now drawn where the game puts it next. The game's own puff of mist as the camera goes through a bank is still there, as on the console.
- **Bobsled Run's walls:** a cell of the course that the game's next frame leaves out is kept in the frames between, as in Mario Party 1's courses.

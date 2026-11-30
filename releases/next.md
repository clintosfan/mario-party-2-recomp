**Fixed:**

- In Filet Relay and Dungeon Dash in a window wider than 4:3 with Aspect Ratio Expand, each team's half of the screen now reaches out to the window's side, its view seeing further to each side, and Dungeon Dash's haze reaching out with it, instead of both halves sitting at 4:3 with black at the window's sides. The halves still meet at the middle, and Filet Relay's meter column and Dungeon Dash's chain stay there between them ([#100](https://github.com/n64hub/mario-party-2-recomp/issues/100)).
- In a wide window, the characters in a board's opening parade now run off past the window's edges. Before, they vanished short of the right edge and left their shadows behind, and Toad stopped at 4:3's left edge with the others piled up beside him, running on the spot ([#98](https://github.com/n64hub/mario-party-2-recomp/issues/98)).
- As the Mario Party 2 logo appears on the title screen, the sky, stars and clouds round it no longer shift a little and turn blurrier. The game draws a patch of the scene over the logo's area, which it uncovers to bring the logo in; that patch was drawn at the console's resolution and was a softer painting of the scenery than the picture under it. It is now drawn at the window's resolution and cut down to the logo and the cloud it sits on, so the scenery round them stays the picture's own ([#93](https://github.com/n64hub/mario-party-2-recomp/issues/93)).

**New:**

- **Title Screen Background** on the menu's General tab. While it waits for its logo the title shows another picture of its scene, repainted a little, and swaps in its own as the logo appears, so the whole scene changes faintly at that moment. Seamless shows the title's own picture as soon as the opening's zoom ends. Original, the default, plays as the console does.

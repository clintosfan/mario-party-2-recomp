# Minigames

Every minigame's state in this recomp, as of v0.2.47 (2026-12-07): how it fills a window wider than 4:3, its issues here
on GitHub, and what play it has had. Work that changes one (a fix, a widening, a play of it) updates its row in the
same PR.

How to read it:
- **Widescreen**, with Aspect Ratio Expand (`patches/widescreen.c` gives each special case's reason):
  - *fills*: the 3D reaches the window's edges by showing more of the stage, never stretched, and a backdrop as wide
    as the screen is stretched with it. The timer, scores and text stay in the 4:3 middle unless the cell says
    they are placed.
  - *narrower: N*: the stage's 3D ends short, so it is drawn out to an aspect of N:1 and black past it. A 16:9 window
    is 1.78:1 and 21:9 is 2.33:1, so a cap above the window's aspect shows no black.
  - *4:3 held*: drawn at 4:3 with black at the sides, for the reason given: mostly a 2D picture the size of the
    screen, which a stretch would distort and the 3D stands on.
  - *widening filed* / *under way*: work to carry it past 4:3 is planned / in progress.
- **Open issues** and **Fixed**: this repo's issues. "gone": closed because the fault no longer showed.
- **Tested**:
  - *auto-played*: the page's shader recording opens it as a board does, and computer players play it to its end.
    It reaches every frame of it, but nobody looked at the picture: nothing more is on record.
  - *played for a fix (vX)* / *played for #N (vX)*: someone played it in the recomp to check a fix that shipped in
    that release.
  - *no record*: no play of it is on record.

| Minigame | Widescreen | Open issues | Fixed | Tested |
|---|---|---|---|---|
| Bowser Slots (0x01) | fills | #171 (freeze) | | auto-played |
| Roll Out the Barrels (0x02) | narrower: 2.1 | | | auto-played |
| Coffin Congestion (0x03) | 4:3 held: the room is a screen-size picture | #171 (freeze) | #197 lamp glow (v0.2.42) | played for a fix (v0.2.42) |
| Hammer Slammer (0x04) | fills | | | auto-played |
| Give Me a Brake! (0x05) | 4:3 held: desert picture ends at 4:3; widening filed | #206 (train jitter) | | auto-played |
| Mallet-Go-Round (0x06) | 4:3 held: ruins end at 4:3; widening filed | | #111 (v0.2.24) | played for a fix (v0.2.24) |
| Grab Bag (0x07) | fills | | arena lines (v0.2.34), title rows (v0.2.37) | played for a fix (v0.2.37) |
| Lava Tile Isle (0x08) | fills (lava widened) | | #191 (v0.2.41) | played for a fix (v0.2.41) |
| Bumper Balloon Cars (0x09) | 4:3 held: sand picture | | | auto-played |
| Rakin' 'em In (0x0A) | 4:3 held: pit picture | | HUD kept in 4:3 (v0.2.6) | auto-played |
| Day at the Races (0x0B) | fills (lawn extended) | | #200 (v0.2.44) | played for a fix (v0.2.44) |
| Hot Rope Jump (0x0C) | fills | | | auto-played |
| Hot Bob-omb (0x0D) | fills | | | auto-played |
| Bowl Over (0x0E) | fills (backdrop strips stretched) | | drawn wide (v0.2.39) | played for a fix (v0.2.39) |
| Rainbow Run (0x0F) | fills (sky wrapped to the top) | | #203 (v0.2.45) | played for a fix (v0.2.45) |
| Crane Game (0x10) | fills | | #117 beam (v0.2.30) | played for a fix (v0.2.30) |
| Move to the Music (0x11) | 4:3 held: night-sky picture; widening filed | | | auto-played |
| Bob-omb Barrage (0x12) | fills | | | auto-played |
| Look Away (0x13) | fills | | | auto-played |
| Shock, Drop or Roll (0x14) | fills | | | auto-played |
| Lights Out (0x15) | fills except front railing/dark (4:3, edges carried) | | #172 (v0.2.38), lights on players (v0.2.4) | played for a fix (v0.2.38) |
| Filet Relay (0x16) | fills (halves to the window sides) | #202 (banner flicker) | #100 (v0.2.23, v0.2.28) | played for a fix (v0.2.28) |
| Archer-ival (0x17) | 4:3 held: wall picture; widening filed | | | auto-played |
| Toad Bandstand (0x18) | 4:3 held: stage picture, leaves past it | | | auto-played |
| Bobsled Run (0x19) | fills (stacked views, bar stretched) | | #112 (v0.2.26), #201 (v0.2.43), mist/walls (v0.2.41) | played for a fix (v0.2.43) |
| Handcar Havoc (0x1A) | fills | | #113 (v0.2.25) | played for a fix (v0.2.25) |
| Balloon Burst (0x1B) | 4:3 held: platforms and gauges picture | | #114 (v0.2.23) | played for a fix (v0.2.23) |
| Sky Pilots (0x1C) | fills (stacked views, cloud strip stretched) | | #115 (v0.2.24), #198 (v0.2.43) | played for a fix (v0.2.43) |
| Speed Hockey (0x1D) | 4:3 held: rink picture, score lights | | #116 (v0.2.24) | played for a fix (v0.2.24) |
| Cake Factory (0x1E) | 4:3 held: wall picture; widening filed | | #199 belts (v0.2.47) | played for a fix (v0.2.47) |
| Dungeon Dash (0x1F) | fills (halves and haze widened) | | side-by-side views (v0.2.28) | played for a fix (v0.2.28) |
| Magnet Carta (0x20) | 4:3 held: coin-room picture, scoreboards | | | auto-played |
| Face Lift (0x21) | 4:3 held: faces picture; widening filed | | | auto-played |
| Shell Shocked (0x22) | fills (quarters to the window sides) | | #99 (v0.2.19, v0.2.27) | played for a fix (v0.2.27) |
| Crazy Cutters (0x23) | 4:3 held: tiled picture; widening filed | | #118 (v0.2.24) | played for a fix (v0.2.24) |
| Toad in the Box (0x24) | 4:3 held: stage picture | | | auto-played |
| Mecha-Marathon (0x25) | narrower: 2.05, far-grass colour past it | | #192 (v0.2.45) | played for a fix (v0.2.45) |
| Roll Call (0x26) | fills | | | auto-played |
| Abandon Ship (0x27) | fills (sky stretched) | | #193 (v0.2.43) | played for a fix (v0.2.43) |
| Platform Peril (0x28) | fills | | | auto-played |
| Totem Pole Pound (0x29) | narrower: 1.8, canyon widened | | #194 (v0.2.45) | played for a fix (v0.2.45) |
| Bumper Balls (0x2A) | narrower: 1.65, lava arena widened | | lava arena (v0.2.1) | auto-played |
| Bombs Away (0x2B) | fills (Bloopers moved out) | | #204 (v0.2.46) | played for a fix (v0.2.46) |
| Tipsy Tourney (0x2C) | 4:3 held: starry picture; widening filed | | quarters to 4:3 sides (v0.2.30) | auto-played |
| Honeycomb Havoc (0x2D) | fills | #195 (lines, running in place) | | auto-played |
| Hexagon Heat (0x2E) | 4:3 held: lava's far edge short of 4:3; widening filed | | | auto-played |
| Skateboard Scamper (0x2F) | narrower: 1.8 | | | auto-played |
| Slot Car Derby (0x30) | fills | | | auto-played |
| Shy Guy Says (0x31) | narrower: 2 | | #109 (v0.2.23), #196 (v0.2.42) | played for a fix (v0.2.42) |
| Sneak 'n' Snore (0x32) | narrower: 1.45 | | | auto-played |
| Driver's Ed (0x33) | fills | | | auto-played |
| Looney Lumberjacks (0x35) | fills | | | auto-played |
| Dizzy Dancing (0x36) | fills | | | auto-played |
| Tile Driver (0x37) | fills (dim plane widened) | | #205 (v0.2.46) | played for a fix (v0.2.46) |
| Quicksand Cache (0x38) | 4:3 held: rock ring about 4:3 wide | | | auto-played |
| Bowser's Big Blast (0x39) | 4:3 held: side walls end at 4:3 | | | auto-played |
| Torpedo Targets (0x3A) | fills (stacked views) | | stacked sides (v0.2.36) | played for a fix (v0.2.36) |
| Destruction Duet (0x3B) | narrower: 1.5 | | | auto-played |
| Deep Sea Salvage (0x3C) | 4:3 held: sea picture (3D 2% wider) | #171 (freeze) | #110 rocks (v0.2.21) | played for a fix (v0.2.21) |
| Western Land duel (0x3F) | fills | | | no record |
| Pirate Land duel (0x42) | fills | | | no record |
| Horror Land duel (0x44) | fills | | | no record |
| Space Land duel (0x46) | fills | | | no record |
| Mystery Land duel (0x48) | 4:3 held: its camera is cut 8 pixels inside the screen | | | no record |
| Bowser Land duel (0x4A) | fills | | | no record |

Not minigames: Chance Time (0x34) is a board event and fills; Mini-Game Land and the Mini-Game Coaster are scenes.
#171 (the freeze) is one issue across item minigames.

Open work not on GitHub:
- Carry the 4:3-held backdrops past 4:3: Move to the Music, Tipsy Tourney, Cake Factory, Archer-ival, Give Me a
  Brake! and Mallet-Go-Round, and widen Hexagon Heat's lava.
- Face Lift: draw it to the window's edges, its four faces' views moved to the wider quarters.
- Crazy Cutters: draw its tiled backdrop to the window's edges.
- Bobsled Run: in a wide window the game's own frame leaves out a wall cell still in view at the window's edge.
- Bobsled Run: a sled passing right over the upper camera is smeared across that view in the frame between, above
  30 fps.

**Fixed:**

- See-through characters and props, such as whoever Crane Game's beam lifts, no longer show light and dark lines along their seams and edges, and the light the beam casts on the pipe no longer draws white lines down the pipe's sides ([#117](https://github.com/n64hub/mario-party-2-recomp/issues/117)). The console draws those lines too, a pixel wide, which a higher resolution made many pixels wide: Graphics' new See-Through Models option, Smooth by default, brings them back with Original.
- In a wide window, the 3D of Torpedo Targets' and Bobsled Run's top views and of Tipsy Tourney's four quarters now reaches 4:3's sides, instead of stopping 8 pixels short of them with dark strips beside it, where a TV's edge used to hide the gap.

**Added:**

- Graphics: Texture LOD. Sharp, the default, picks each texture's detail by the output resolution, as before; Original picks it as the console does at its own resolution, so distant textures blur as they did there.

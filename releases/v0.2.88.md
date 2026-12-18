**Fixed:**

- **Players behind see-through models stay visible on Direct3D 12**: in Sneak 'n' Snore, the outer-lane players and their barrels vanished while they crossed the window light beams, and other see-through models could hide what was behind them the same way. The renderer's step that keeps what lies behind a see-through model never ran on Direct3D 12; it does now, as it already did on Vulkan. Thanks to clintosfan for the report ([#357](https://github.com/n64hub/mario-party-2-recomp/issues/357)).

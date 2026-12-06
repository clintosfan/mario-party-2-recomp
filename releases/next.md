**New:**

- If the game crashes on Windows, it no longer just freezes for a few seconds and closes without a word. It writes two files into its config folder, `crash-<date>-<time>.txt` (what went wrong and where) and `crash-<date>-<time>.dmp` (a snapshot of the game at that moment), and a box names both before the game closes. The Windows build's debug information is now published beside the zip as a `.pdb` (you don't need it to play), so a report can be read down to the function and line that failed. If it happens to you, please attach both files to an issue with a few words about what was on screen.

**Fixed:**

- **Bobsled Run at wide aspect ratios (Expand):** the progress bar between the two views stopped at the 4:3 bounds, with dark gaps at its left and right. It now spans the whole window, with the finish line, the flag and the racers' icons placed along it in proportion; 4:3 is unchanged ([#201](https://github.com/n64hub/mario-party-2-recomp/issues/201)).
- **Sky Pilots at wide aspect ratios (Expand):** a white band ran along the bottom edge under the lower view, and one team's heads sat beside their cart on the cloud strip in the middle. The lower view now reaches the window's bottom, and both teams' heads ride on their carts ([#198](https://github.com/n64hub/mario-party-2-recomp/issues/198)).
- **Abandon Ship in a wide window:** in the finish shot the sky stopped a little short of the window's right edge, leaving a dark blue strip down the right of the sky and through the sea. The game slides the sky a few pixels left as the camera follows the winner; the sky now reaches the edge ([#193](https://github.com/n64hub/mario-party-2-recomp/issues/193)).

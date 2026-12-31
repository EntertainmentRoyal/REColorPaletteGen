# RE Color Palette Gen 0.11.1

## Palette Studio

Open Atlas > Palette Studio or use the Palette menu. Drag the root on the wheel to change hue and saturation. Adjust Value separately, type a hex color or choose From cell. Set Colors from 1 to 128. The wheel markers and preview update together. Colors that differ only in brightness can share a marker.

Choose from 24 schemes, including adjacent, complementary, triadic, split complementary, rectangular, square, compound, golden angle and custom arc. Extra colors in a fixed-size harmony cycle through lighter and darker variants. Warm, cool and achromatic schemes keep your original root.

Click a swatch to edit its color. Editing a secondary swatch pins it. Pinned colors stay in place as the root moves. Capture row takes the base color of each column from the active row and pins the secondary colors. Unpin all restores the procedural scheme.

## Devgan Chroma

Jayansh Devgan's signature shading uses five tones of one hue. Bright highlight and highlight mix 48% and 25% white into each base color. Shadow and deep shadow mix 25% and 52% black. Adjust each slider independently within its tone pair. Turn Devgan Chroma off to apply flat colors.

## Apply and randomize

Apply to sheet replaces unlocked gradients and bypasses their modifier stacks. Ctrl+Z undoes the application. Locked rows, columns and cells keep their contents. Existing columns repeat the palette in order. Match columns to color count rebuilds the grid to fit the swatches when there are no locks and the dimensions allow it. This can remove excess columns and reset custom weights.

Fix palette for Randomize restricts Randomize (Shift+R), seeded fills and Variations to the active palette. Each pass shuffles the base colors without replacement before repeating. With Devgan Chroma on, the derived ramp follows each base. The Fixed palette checkbox on the Atlas shelf switches this constraint on or off for the current sheet. Manual editing remains available.

## Palette resources

Name a palette, choose the destination and press Save palette. Click a saved entry to preview it. Apply to sheet commits it to the atlas. Use a new name to save a variation.

- Project keeps the palette inside the .recolor file. Save the project to keep changes.
- Library stores reusable palettes on this computer in Palettes.json in the app preferences folder.
- Session keeps palettes across project changes until the app closes.

A saved resource is a snapshot. Changing or removing it does not alter sheets that already use it. The active recipe travels with the sheet in a saved project.

## Compatibility

Extract the full ZIP. Windows x64 is unsigned. Linux x64 needs SDL2. The experimental Apple silicon build needs macOS 15 or later and is not notarized. Windows and macOS were cross-compiled without runtime tests on those systems. This update extends the native C++ editor and uses the existing Blood core for painting and seeded randomization.

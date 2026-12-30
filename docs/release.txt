# RE Color Palette Gen 0.7.0

Royal Entertainment • Windows x64 and Linux x64

## Compare six palettes

Open Palette > Variations in the Atlas workspace or press Ctrl+Shift+R. Click a preview to apply it, choose Six more to compare another set, or cancel to keep your current atlas. Locked colors stay in place. Undo restores the previous palette.

## Fit UVs to a swatch

Select an atlas color, switch to UV Editor with F3, and select faces or an island. In Atlas assignment, choose Use atlas selection or enter a column and row. Alt+1 fits the selection into one cell. Alt+2 uses the full column. The editor fits the selected faces together, including complete faces touched by selected edges or vertices.

Keep proportions preserves the shape in texture pixels. Turn it off to fill both axes. The inset is measured from the region edge in pixels, with an extra half pixel for texel centers. Very small regions may require a smaller inset. Ctrl+Z undoes the UV change.

## Menus and startup

Files, Edit, View, Palette, Mesh and Help now share an in-window desktop menu bar. Help > Release notes reopens the startup dialog. Check Don't show again for this version to hide it until the next release. Uncheck it to restore the dialog.

## Installation and testing

Extract the entire ZIP. On Windows run RE-Atlas.exe with both DLLs alongside it. The build is unsigned and was cross-compiled without a Windows runtime test. On Linux run ./RE-Atlas with librecore.so and the SDL2 runtime. Built on Debian 13. Use Zenity or KDialog for Linux file dialogs. The Blood core tests and Linux desktop self-test passed.

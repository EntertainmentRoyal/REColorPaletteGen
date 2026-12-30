# RE Color Palette Gen 0.8.0

## Texture packing

Open Maps with Ctrl+Shift+E. Pick a template or add an output. The texture-set table now takes about 60% of the available work area, with the input maps and compact preview below.

- Drag a grayscale source or a single channel onto R, G, B or A.
- Drag Base RGB, Normal RGB or Glow RGB onto a slot to replace the three color channels while keeping alpha. Custom RGBA replaces all four.
- Drag a slot to another output to copy its routing and inversion. Right-click a slot to invert, reset or pick another source.
- Click a channel to inspect it. Use 1–4 to isolate RGBA and 0 for RGB.
- Check the outputs to export, choose a folder and use Write maps. JPEG requires white alpha. Use PNG or TGA for transparency.

## Navigation

Alt + middle mouse now orbits in the opposite direction on both axes in 3D Preview, the UV model pane and Render. Pan and Ctrl+Alt zoom are unchanged.

## Desktop packages

Extract the full archive before launching. Windows x64 is unsigned. Linux x64 requires SDL2 and was tested on Debian 13. The experimental macOS build targets Apple silicon on macOS 15 or later. It has no Developer ID signature or notarization and Gatekeeper may block it. The Windows and macOS builds were cross-compiled and have not been runtime-tested on those platforms.

The Linux self-test exercises a mouse drag from Roughness to an output channel, group routing, inversion, preset loading, channel export and image readback.

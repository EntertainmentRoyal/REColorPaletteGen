# RE Color Palette Gen 0.9.0

## Maps

Open Maps with Ctrl+Shift+E. Tick Edit beside each row you want to change. The checkbox beside the output name controls export separately.

Under Bulk edit, select a format, assign a source to one channel, toggle inversion, enable or disable export, or set white alpha for JPEG. Apply to selected edits only the marked outputs. Select all, Clear and Reverse change the selection.

The Invert boxes now share a fixed column. Up and Down reorder the active output. Ctrl+Z and Ctrl+Y in Maps step through up to 64 output edits, including routing, formats, names, template changes and reordering. This history excludes imported images, folder settings and files already exported.

The inspector checks output names, duplicates and JPEG alpha. Write maps also checks the destination and existing files before export.

## World navigation

Scroll over a model to zoom toward the pointer. Hold Shift for finer orbit, zoom and pan. Double-click the middle button to recenter and reset zoom. Alt + middle mouse orbits with an upright horizon and stops at the poles.

## Lighting and cameras

Add a point light or select a spot light in Render. With Show handles on, drag the red X, green Y or blue Z arrow to move along a world axis. Hold Ctrl for 0.1-unit snapping or Shift for precision. Drag the bulb for free movement. Directional lights use a direction handle because their position does not affect lighting.

Camera lens adds 65, 45 and 25 degree presets, yaw, pitch, horizontal and vertical shift, reset and a thirds overlay. Guides and handles stay out of exported images. Capture view stores your free view as the fixed camera.

## Compatibility

Extract the full ZIP. Windows x64 is unsigned. Linux x64 needs SDL2. macOS requires Apple silicon and macOS 15+, with no Developer ID signing or notarization. Gatekeeper may block the experimental Mac build. Windows and Mac builds were cross-compiled and have not been run on those operating systems. This update uses the existing 0.8 Blood runtime and changes the native editor.

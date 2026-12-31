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

# RE Color Palette Gen 0.11.0

This release combines the 0.10 atlas tools and 0.11 mesh and UV update.

## Atlas sheets

Open Atlas sheets above Color. Create, duplicate, rename and switch between up to 32 sheets. Save a .recolor project to keep them together. Normal image exports and Maps use the active sheet. Export sheets as UDIM PNG writes Royal.1001.png, Royal.1002.png and so on in sheet order. Choose a folder without matching files.

Open Gradient stops to add up to 16 custom colors per cell. Drag the round handles or type a position. Use Per cell for independent ramps. Mirror tile repeats the gradient symmetrically on both axes. Cell gutter extends edge pixels into a protective border. A value of -1 inherits the atlas setting.

Color studio adds HSV, HSL and OKLCH editing with sRGB clipping. Save cell preset stores the complete gradient and stack in a project swatch. Click to apply or right-click to remove. Modifier stacks now support bypass, copy, paste and clear.

Generator adds square and split complementary harmonies, hue offset and ranges for saturation and value. Keep the seed to repeat a palette. Locked cells are skipped.

## Mesh editing

Use Mesh > Import or drop a file onto the editor. OBJ replaces the active mesh. FBX, glTF and GLB append static geometry as separate parts by material slot or primitive, normalized together to fit the viewport. Open Objects and slots to switch, clone or remove parts. Each part can preview clay, atlas or cell color. Render all uses one active atlas for the entire scene, including any existing primitives. Save OBJ exports the active edited part.

Import supports up to 32,768 faces per file and 128 parts per project. Use triangulated uncompressed glTF with local buffers. Rigging, animation, embedded materials and textures are excluded. Set Meters/unit to account for import normalization before measuring density.

Subdivide a face up to three levels. During bevel and extrusion, hold Shift for fine changes or Ctrl for 0.05 steps. Knife now has adjustable snap radius and angle increments.

## UV analysis

In UV Editor, expand UV analysis. Scan overlaps marks intersecting faces in red. Rescan after edits. A partial scan warning appears for unusually dense layouts. Density error compares faces with the target in px/m. Stretch compares edge scaling within each face.

Select two neighboring islands and stitch one shared edge at a time. Use Pack into tile to move selected islands into UDIM 1001 through 1100. Select tile uses face centers. The UV canvas displays the current atlas on the chosen tile. This release does not automatically bind separate textures to each tile during rendering.

## Compatibility

Save a new copy of older projects before editing. Switching sheets clears atlas undo. Switching parts clears mesh undo. Use the current version to reopen updated projects.

Extract the full ZIP. Windows x64 is unsigned. Linux x64 requires SDL2. The experimental Apple silicon build requires macOS 15 or later and is not notarized. Windows and macOS were cross-compiled and have not been runtime-tested on those systems.

The native editor uses the existing Blood core for gradient evaluation, modifiers, geometry operations and rendering. This update extends the C++ editor and includes ufbx and cgltf.

## Previous releases and build reference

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
## Changes in 0.7.0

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
Extract the entire archive. On Windows x64, launch RE-Atlas.exe beside recore.dll and SDL2.dll. The build is unsigned. On Linux x64 use ./RE-Atlas beside librecore.so with the SDL2 runtime installed. This build was linked on Debian 13. Linux file dialogs use Zenity or KDialog. Files can also be dropped on the window. No web runtime is used.

## Files and direct entry

Use the Files menu on the top bar. Ctrl+O opens a file. Open Recent remembers the last ten project, palette and image paths on this computer. Hover to check the full path. Clear list forgets those paths.

Ctrl+S saves the current project. On first save choose a destination. Ctrl+Shift+S saves a separate copy. Save before opening a different project or choosing Exit, which closes the application directly.

Project files and recovery snapshots use unencrypted CBOR with the RENAT003 header. They contain atlas settings, the mesh and UVs, light rig, fixed camera and environment controls. HDRI images and imported packing textures are external resources. To import an older RENAT002 file, select it normally and enter its original password. Then choose a new destination when saving. The legacy read path is the only reason for the Monocypher dependency. The earlier browser format is unsupported.

Double-click the slider track or handle, type a number and press Enter. Values stay inside the slider range. Display labels may round while the stored value retains additional precision.

## Navigation and lights

3D pan and orbit use inverted mouse deltas in 3D Preview, Render and the UV editor's linked model. Light handle drags are inverted too, including Shift-drag depth. The wheel and 2D sheet controls retain their previous direction. Bulbs in the light list and viewport use each light's tint. A crossed bulb is disabled. Light denotes a directional emitter.

## UV editing in 0.6

* W moves. Drag the center square for free movement or a colored handle for a single axis. Red U is horizontal and green V is vertical.
* E rotates. Drag around the ring. A toggles angle snapping. Snap degrees in UV transform defaults to 15. The numeric Rotate selection action uses the same increment.
* R scales. Drag the center vertically for uniform scale or pull an axis handle. Live readouts show offsets, angles or scale.
* V toggles vertex snapping. Start the move near the selected UV vertex you want to align. Bring it within 12 screen pixels of an unselected vertex. A cyan marker indicates the target. Zoom for finer control. Axis locks keep the other coordinate fixed. A vertex match takes priority over pixel snapping.
* Under Unwrap and pack, Cylindrical and Spherical wrap around Y. Box 3 x 2 separates the six sides. From view uses the linked model orientation. These projections apply to selected faces or the entire mesh when nothing is selected. Faces crossing a wrap seam may extend outside the main tile to preserve interpolation. Inspect and pack as needed. These are projections, so curved or concave models may still need manual seam adjustments.

## Quick start

F1 opens Atlas, F2 opens 3D Preview, and F3 opens UV Editor. In the 3D view drag with the middle mouse button to pan, Alt + middle to orbit, Ctrl + Alt + middle to zoom, or use the wheel. Z fits the view.

Hover over any assigned control for its shortcut. Selected tools expand to an illustrated tip after 1.05 seconds. Hold Ctrl and the left button on a control for 1.25 seconds. Release both, press the desired key combination and choose Apply. Conflicting keys show their owner. Use Unbind to free a key. Keys lists defaults and controls encountered so far. Bindings are stored locally. Field shortcuts focus the control. Panel-specific shortcuts can require that panel to be open. Mouse navigation, modal actions and Escape are fixed. In Interface, Reset theme and Reset shortcuts work independently.

## Render workspace

Press F5 to view the current mesh and UV-mapped atlas in perspective. Use Load OBJ to replace the mesh. Orbit with Alt + middle drag, pan with middle drag, and dolly with the wheel. Under Camera lens, adjust vertical field of view and distance. Keys 1–4 change the free view orientation.

### Fixed camera

Frame your shot, then press Capture view (Ctrl + numeric keypad 0). The lower right inset shows the captured framing with live materials and lighting. Orbit freely to adjust lights. Press Fixed camera (numeric keypad 0) to look through the captured camera with navigation locked. Double-clicking the inset also activates it. In fixed mode, lens edits affect that camera. Match camera copies the saved framing to the free perspective view. Capture view always replaces the stored shot with the free view.

F9 saves the active view without handles, inset or UI. For the inset composition first switch to Fixed camera. Select 1080p, 4K, square or custom dimensions. Each side must be 16 to 8192 pixels with at most 16 megapixels. Use PNG or TGA for transparency.

### Independent lights

Start with the three directional lights, or delete any or all of them. Choose Add light for a point light or Duplicate light for a copy. Select a numbered viewport handle or list entry to edit it. Up to 64 lights are supported. Hide the handles to review the shot.

* Directional lights use azimuth and elevation. Drag their handles to rotate the light.
* Point lights have world XYZ coordinates, source size and range. Drag a handle in the camera plane. Shift-drag to change depth. Handles outside the viewport clamp to its edge. Use Position for precise or offscreen placement.
* Spot lights add cone angle, feather and aim. Use Place at eye and Aim at origin to start from the current view.
* Adjust color, power, diffuse and specular response independently. Source size broadens highlights. Environment controls are in the collapsed Environment panel. Load an equirectangular Radiance .hdr or drop one into the window. EXR is unsupported.

Save rig stores one local lighting setup, the captured camera and environment controls. Load rig keeps the current HDRI image. Projects also save these settings, with external maps managed separately. The new rig format has its own preference file. Earlier three-light rigs are not imported.

The CPU renderer has perspective-correct UV interpolation and near-plane clipping. It handles one mesh with approximate environment lighting, a stylized ground shadow and nearest-surface transparency. It has no ray tracing, per-light shadow maps or area emitters. Final frames sample the full atlas. The interactive preview uses a reduced texture. Imported packing maps are for export only.

## Texture export

1. In Atlas, expand Channels and set roughness, metallic, emission and opacity for the selected cells. Set output dimensions in Atlas layout.
2. Press Ctrl+Shift+E for Maps. Pick a template. The template replaces the current list. Save preset stores one local custom list, recalled with My preset.
3. Select a file row. Change its suffix, format and R/G/B/A sources on the right. Inv flips that channel. Add, duplicate or remove outputs and uncheck Include in batch to skip one. The RGB preview ignores transparency. Use A to inspect alpha.
4. Load optional AO, height, normal or custom RGBA images. AO and height read the red channel. Images stretch to the atlas with nearest sampling. Missing inputs use white AO, black height, a flat normal and zero custom channels. These are placeholders. No maps are baked from geometry.
5. Choose a folder, set a prefix and press F10. Existing files are protected by default. Files are written sequentially. An I/O failure can leave a partial batch. Use PNG or TGA for data maps. JPEG is lossy and requires constant white alpha. The exporter writes raw 8-bit channel values without color management.

| Template | Main output |
| --- | --- |
| Unreal ORM | AO, roughness, metallic, white |
| HDRP Mask | Metallic, AO, white detail mask, smoothness |
| Metal + Gloss | Metallic in RGB and smoothness in alpha |
| Separate PBR | Separate roughness, metallic, AO, height and opacity |
| RE MREA | Metallic, roughness, emission intensity, opacity |

The first four also output base color with opacity, normal and emissive color. Smoothness is one minus roughness. Emissive RGB multiplies base color by emission intensity. Change Normal G inversion if your target needs the opposite convention.

## Workspace shortcuts in 0.4.1

| Workspace | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Atlas | Column | Row | Cell | All |
| UV Editor | Vertex | Edge | Face | Island |
| 3D Preview | Clay | Atlas mapping | Solid color | Unassigned |
| Render | Front | Side | Top | Three quarter |
| Maps | Red | Green | Blue | Alpha |

Press 0 for RGB in Maps. Workspace keys act only in the active tab. For example, F5 opens Render and then F9 saves the image. Open Maps before pressing F10. Tab switching, Open, Save project, Undo, Redo, Fit, Float and Keys remain global.

Press Ctrl+K to see global bindings and the current workspace. Enable Show other workspaces to edit other tabs. A key can be used once per workspace. Global bindings reserve their key in every workspace. Version 0.4.1 reads earlier 0.4 customizations when no workspace preference file exists. Reset shortcuts restores all workspaces.

## More shortcuts

| Action | Keys |
| --- | --- |
| UV move, rotate, scale | W, E, R |
| Horizontal, vertical, free | F6, F7, F8 |
| Island, checker, pixel snap | 4, C, S |
| Select UVs, deselect, pack | Ctrl+A, Ctrl+D, Ctrl+P |
| Extrude, randomize | Shift+E, Shift+R |
| Wireframe, grid | F4, G |
| Render, save image | F5, F9 |
| Maps, write batch | Ctrl+Shift+E, F10 |
| Key bindings, floating inspector | Ctrl+K, Ctrl+F |



## UV Editor

1. Load OBJ or start with the sample cube. The default cube uses overlapping UVs. Choose Auto seams for box projection or Pack islands to separate the existing islands. Packing uses a grid and changes density.
2. Use Checker to inspect distortion. Click a face on the linked model or select vertices, edges, faces or islands on the sheet. Drag on empty space for a box. Ctrl adds and Alt subtracts. W moves, E rotates and R scales. Click an axis handle to constrain movement or scale. Press F8 to unlock both axes. Hold Shift during a free drag for dominant-axis movement. In UV transform enter a pixel offset and click Move selection. Positive U moves right and positive V moves up. Numeric actions use all UVs if none are selected. Use Pixel snap for alignment.
3. Enter Meters/unit for the source mesh. Use 1 for meters or 0.01 for centimeters. Density in pixels per meter is the square root of total UV area in pixels divided by total surface area in square meters. It uses complete selected faces, or the mesh when nothing is selected. Enter Target px/m and choose Apply density. This scales around the selection center. Check for overlaps and UVs outside the tile afterward. Repacking or changing resolution will change the result.
4. Save OBJ to export geometry and UVs. This editor targets a single tile. There is no full Unwrap UVW parity, material round trip, arbitrary seam path solver or automatic overlap repair. Triangulate complex polygons before import. Use models under 32768 faces with local coordinates below 100 in magnitude.

## 3D Preview

* Clay shows geometry clearly. Atlas maps your current output to the mesh, with optional triplanar projection. Solid color previews one base color on the whole object. Only Solid color has the swatch strip.
* Fit restores the camera. Choose a brush on the left, hover over a face to highlight it, then left click or drag. A click without dragging uses the amount on the right.
* Subdivide splits one face into four. Divide all splits every face. This is flat subdivision. Inset adds an inner face. Drag horizontally to set its size. Extrude moves a face along its normal and builds walls. Bevel lifts and narrows a face with three sloped rings. Drag vertically for depth and horizontally for bevel width. Hold Alt to reverse depth. Escape cancels a drag.
* Ctrl+Z and Ctrl+Y operate on the current workspace. Mesh undo stores geometry only. Rebuild replaces the mesh using the Base grid. Use F5 for the dedicated render workspace.

### Knife in 3D Preview

Press F2 and K. Click points to plan connected cuts or drag out a segment. Right click to stop one chain and start another. Double click to close. Enter or Space commits the paths together. Escape cancels. Ctrl+Z removes a pending point. After confirmation Ctrl+Z undoes the entire operation.

| Control | Action |
| --- | --- |
| Shift | Snap to nearby edge midpoint |
| Ctrl | Temporarily ignore snapping |
| A | Toggle 15-degree increments |
| X / Y / Z | Constrain to a projected world axis |
| C | Toggle cutting through occluded faces |
| V | Include hidden edges when snapping |
| S | Display screen distance and angle |

This is an independent implementation informed by Blender's [Knife source](https://github.com/blender/blender/blob/main/source/blender/editors/mesh/editmesh_knife.cc) and [default keymap](https://github.com/blender/blender/blob/main/scripts/presets/keyconfig/keymap_data/blender_default.py). The native editor uses screen-space strokes on triangles and quads. Interior cuts may add supporting triangles. There is no general n-gon reconstruction, reference-edge angle cycling or exact visibility solver. The camera stays still during a pending path. Limit each confirmation to 256 points. Complex paths can take time on large meshes.

## Atlas

Use 1 Column, 2 Row, 3 Cell or 4 All to set selection scope. Shift selects ranges. Ctrl toggles more selections. L locks or unlocks that scope. Row and column locks combine. Protected cells skip color changes and randomization. Choose a resolution preset or enter custom Width and Height. With locks, weight edits redistribute space within free spans only. Edits that would move or resize a protected rectangle are rejected. Unlock before changing resolution, grid counts or inset. The wheel zooms and middle drag pans.
Use the color picker or HEX field. Gradient settings control top, base position, bottom, angle and curve. The optional color stop can be repositioned. Modifier stack changes only matching slots of selected cells. Atlas layout supports custom resolution, equal distribution on count changes, per-column widths, per-cell height weights and inset padding. Maximum size is 32 megapixels with up to 8192 cells. Generator provides six harmonies and an editable seed.
Channels includes base, roughness, metallic, emission, alpha and packed M/R/E/A. Export as PNG, JPEG or TGA. YAML uses flow syntax compatible with JSON, including UV centers. Open reads the native palette format, whitespace-separated #RRGGBB files and images sampled into the current grid. Loading replaces the current document or sampled colors. Save changes before opening another file or exiting.
Enable Autosave under Output and project to keep one local recovery snapshot. Recover snapshot opens it as a copy.

## Implementation and limits

The application entry is recolorpalettegen.main in studio.blood. A native C++ bootstrap passes it a synchronous platform port. Blood controls startup, frame order, workspace dispatch and shutdown. It also handles map channel routing, pending knife commands, atlas synthesis, modifiers, quad edits UV projection in unwrap.blood, and the perspective visibility and lighting passes in perspective.blood. SDL2, Dear ImGui, the file codecs, mesh and UV storage, intersection logic, camera controls and the orthographic editing viewport remain in C++. C++ still accounts for more source lines. There is no browser runtime.

This is a face editing preview. Local subdivision may introduce T-junctions. It does not weld topology or prevent self-intersections. Bevel operates on a face perimeter, not arbitrary edges. Extruded walls inherit boundary UVs. Use triplanar to reduce stretching. The mesh is limited to 32768 faces. The preview has no production sculpting, topology repair, continuous surface painting or rigging. Only one inspector can float inside the app. The earlier variation gallery, batch export, color vision filters, additional color models, multiple custom stops and complete theme controls are not ported yet.

## Build from source

Use Blood 0.0.26 plus its LLVM toolchain, CMake 3.20+, C++17 and SDL2 development files with CMake config. For Windows build from a Visual Studio x64 developer prompt with SDL2_DIR set. For macOS, install SDL2 and use the source project. macOS and the provided CMake build recipe have not been verified. The two provided binaries were built directly with GCC and LLVM-MinGW on Linux, with the Blood Windows target linked against MinGW's UCRT libraries.

    blood check
    blood test --engine vm
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Run RE-Atlas --test from a writable directory for an offline regression test. It creates Atlas.png, Preview.png, Bevel.png, Knife.png, UV.png, Holding.png, Conflict.png, Shortcut.png, Render.png, Maps.png, Files.png and Hover.png in the current directory and replaces existing files with these names. The test runs SDL's dummy video backend. It exercises native rendering, plain project roundtrip, repeated saves, recent paths, projection bounds, vertex and angle snapping, double-click slider input, atlas locks, four export/import paths, face operations, simulated mouse input, undo, redo, constrained UV edits, HDR rotation, light settings, PNG render readback, transparent output, preset recall and packed pixel checks. Tested on Linux x64. Windows compiled and its dependencies checked, with no Windows runtime test.

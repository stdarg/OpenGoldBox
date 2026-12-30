# Replacement Art Creator

For the shared local installation layout, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`
in the shell before launching. The tool uses the game's folder finder; an explicit
Pool of Radiance folder can also be supplied as documented below. See
[local game locations](../../docs/CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

This separate Godot tool lists 210 technical appearance IDs, stores independent
briefs, imports newly created PNGs, projects each appearance into the ten
renderer slots, previews a synthetic corridor, and exports replacement sets.
The game's new wall art in [`asset-pack/walls`](../../asset-pack/walls) covers all
168 appearances visible in the current map catalog, with ten new perspective
PNGs per appearance. Four earlier pilot appearances are retained. Their prompts and
hashes are in [`data/provenance.json`](data/provenance.json); the 45 new source
PNGs and exact Codex imagegen prompts are recorded in
[`data/source_art_provenance.json`](data/source_art_provenance.json).

The **Reference** tab decodes original artwork from your local game files with
the existing Tile Art Viewer extension. It shows all ten source pieces for the
selected appearance and lets you edit the corresponding description in the
existing [`tile_art_catalog.csv`](../tile_art_viewer/data/tile_art_catalog.csv).
The **Create** tab keeps its independent brief and prompt fields separate.
Original pixels and catalog descriptions are never inserted into prompts or
replacement exports. Use the reference to verify a broad function such as
wall, door, or passage; do not use original PNGs as image-generation inputs or
trace their distinctive ornament, silhouette, or color arrangement.

## Run

From the repository root, run:

```bash
./dev_tools/replacement_art_creator/run.sh
```

This builds the native extension, registers it with Godot on first run, and
opens the creator. For the Reference tab it finds Pool of Radiance's files as
the game does. A folder passed as an argument, like `OPENGOLD_GAME_DIR`, is
looked in first. Set `GODOT_BIN` if Godot is outside `PATH` and the standard
macOS app location:

```bash
./dev_tools/replacement_art_creator/run.sh /path/to/POOLRAD
```

The manual commands to build the shared native decoder and register it with
this Godot project are:

```bash
cmake -S . -B build/tile-art-viewer -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DOPENGOLD_BUILD_GODOT=ON -DOPENGOLD_BUILD_TESTS=OFF
cmake --build build/tile-art-viewer --target opengold_replacement_art_creator -j6
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --editor --path dev_tools/replacement_art_creator/godot --import --quit
OPENGOLD_GAME_DIR=/path/to/POOLRAD /Applications/Godot_mono.app/Contents/MacOS/Godot --path dev_tools/replacement_art_creator/godot
```

On Windows, run
`run.sh` from Git Bash. On Linux,
substitute the installed `godot` executable. The creator needs Godot 4.5 or
newer. A first headless editor import may crash on exit after registering the
extension; the viewer's README describes the same behavior. If Pool of
Radiance's files are not found, the Create tab still works and the Reference
tab explains why original art is unavailable.

## Review and correct a description

The appearance list puts **UNUSED** before an appearance when none of its ten
pieces is visible in the Art Catalog's available maps and profiles. Partly used
appearances show a count such as **3/10 used**. Use the menu above the list to
show all, used, or unused appearances. The Create tab repeats the selected
appearance's status, and the Reference tab marks each unused perspective piece.
This can help prioritize new art: the current catalog has 42 wholly unused and
37 partly used appearances. "Unused" describes the available map inspection
profiles; it does not prove that no conditional or future game path can use the
art. The creator still allows you to work on an unused appearance intentionally.

1. Select an appearance on the left, then open **Reference**. Its ten thumbnails
   are the original perspective pieces from your local game files.
2. Select a piece. The large preview, source size, map-use label, and existing
   Art Catalog description update together.
3. Edit the description and press **Save descriptions to CSV**. Changes to
   several pieces can be saved together. Saving updates the existing Art
   Catalog CSV in this checkout; no original PNG is written to the repository.
   If another window changes the CSV meanwhile, reopen the creator before
   saving so those edits are not overwritten.

Descriptions are per perspective piece, so the ten pieces of one appearance
may have separate text. The selected appearance remains the same when switching
between Reference and Create.

## Create a replacement

1. Choose an appearance on the left. Used appearances have assigned new art;
   wholly unused appearances remain blank.
2. Write a new title and brief, choose the appropriate art kind, and
   press **Save brief**. **Copy wall prompt** and **Copy feature prompt** copy
   source-independent prompts for Codex's built-in imagegen. The image
   generation runs through Codex, outside this app.
3. Import a square new wall-material PNG. Doors, passages, and landmarks can
   also import an isolated PNG with transparency as their feature overlay.
   The app copies imports into its `godot/art` directory and records those paths
   when it saves the brief.
4. Press **Build ten views**. Select a perspective piece to inspect it; use
   Far, Middle, and Near above the synthetic corridor to check alignment and
   transparent openings. **Export to game** writes ten PNGs and a manifest to
   `asset-pack/walls/<appearance>/`, replacing that appearance's earlier set; the
   game and the Tile Art Viewer show it from there. **Export selected set…**
   writes a copy into a subfolder of a directory you choose instead, where
   repeated exports create numbered folders.

The logical first-person canvas is 88 × 88. New art works at 4× resolution:
352 × 352 pixels for a composed view and 4× the original width and height for
each perspective slot. The geometry follows
`src/OpenGold.Core/src/exploration_view.cpp`; the imported material and feature
are new art. The tool builds front views by nearest-neighbor scaling and side
views by projecting the same wall onto tapered side planes. Passage forms cut
an independent opening in the wall before projection. These are a first art
pipeline, so inspect every exported view and refine the source art when seams,
feature distortion, or unwanted repetition appear.

## Review in a real map

The Tile Art Viewer loads `asset-pack/walls` at startup with the game's own
loader and composer, so its map preview is what the game shows. Its **Show new
art** toggle controls both Art Catalog and Map Browser; it starts on. Restart
the viewer after **Export to game** to review the new set. Appearances without
a new set display the user's locally decoded original art, enlarged four
times, as the game does; `asset-pack/walls` has sets for every appearance marked
used by the current catalog. It contains only new art.
Click a visible piece in either view to inspect it, then use **See in Art
Catalog** to open its entry. Turn off **Show new art** to compare with the
original artwork.

To build and run the viewer on macOS:

```bash
cmake -S . -B build/tile-art-viewer -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DOPENGOLD_BUILD_GODOT=ON -DOPENGOLD_BUILD_TESTS=OFF
cmake --build build/tile-art-viewer --target opengold_tile_art_viewer -j6
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --editor --path dev_tools/tile_art_viewer/godot --import --quit
OPENGOLD_GAME_DIR=/path/to/POOLRAD /Applications/Godot_mono.app/Contents/MacOS/Godot --path dev_tools/tile_art_viewer/godot
```

The viewer's first headless import may crash on exit after writing its
GDExtension registration; its existing README describes this behavior.

## Checks

```bash
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/replacement_art_creator/godot -- --creator-check=/tmp/opengold-replacement-pilot
python3 dev_tools/replacement_art_creator/assign_used_art.py --check-pack
OPENGOLD_GAME_DIR=/path/to/POOLRAD /Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/replacement_art_creator/godot -- --reference-check=/tmp/opengold-reference-check
OPENGOLD_GAME_DIR=/path/to/POOLRAD /Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/replacement_art_creator/godot -- --usage-check
OPENGOLD_GAME_DIR=/path/to/POOLRAD /Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/tile_art_viewer/godot -- --replacement-check=/tmp/opengold-replacement-review
```

The first check builds four complete pilot sets, validates their dimensions and
the arch transparency, and writes previews to `/tmp`. The reference check
loads all original pieces and saves a description into a temporary CSV copy.
The usage check verifies the list filters, appearance status, and unused-piece
labels against the catalog metadata.
The pack audit checks all 168 used appearances, 168 manifests, and 1,680
perspective PNG dimensions in `asset-pack/walls`. The viewer check loads that
folder, renders it at a mapped location, and checks that switching back
restores the original inspector. `opengold_wall_art_replacements_tests` checks
the folder as the game reads it.

To rebuild every used set from the source sprites and briefs, export them into
the game's folder; each set replaces the one already there:

```bash
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/replacement_art_creator/godot -- --export-used=$PWD/asset-pack/walls
```

The 42 appearances marked wholly unused by current inspection profiles have
no replacement sets. Conditional or future map paths may require more art.

<a id="replacement-art-creator"></a>
## Usage and workflow

The [Replacement Art Creator](README.md) is a
standalone Godot tool for new wall and feature art. Its **Reference** tab shows
locally decoded original pieces and their catalog descriptions. Its **Create**
tab stores independent briefs, imports new PNGs, projects each appearance into
ten perspective slots, previews a synthetic corridor, and exports a replacement
set. Original game pixels are not image-generation inputs.

From the repository root, launch it with:

```bash
./dev_tools/replacement_art_creator/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

The Create tab works without the original game files; the Reference tab
needs them. The tool finds them as the game does; the optional folder, like
`OPENGOLD_GAME_DIR`, is looked in first. The launcher accepts `GODOT_BIN` for a different Godot executable.
On Windows, run it from Git Bash.


<a id="replacement-art-creator-files-and-workflow"></a>
### Files and workflow

- [`data/briefs.json`](data/briefs.json) records the appearance briefs and source-art choices. [`data/appearance_index.csv`](data/appearance_index.csv) maps appearance IDs.
- [`godot/art/`](godot/art) holds imported new source PNGs. [`data/provenance.json`](data/provenance.json) and [`data/source_art_provenance.json`](data/source_art_provenance.json) record prompt and source-image provenance.
- **Export to game** writes the selected set to [`asset-pack/walls`](../../asset-pack/walls), replacing that appearance's earlier set. The game shows these sets in place of the original appearances, and the Tile Art Viewer reads the same folder for map-context review.
- [`assign_used_art.py`](assign_used_art.py) assigns or checks replacement coverage for used appearances; `--check-pack` audits the pack.

The [tool README](README.md) gives the full
description-editing and creation steps, export behavior, and headless checks
(`--creator-check`, `--reference-check`, `--usage-check`, and `--export-used`).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#wall-art-walkthrough).


<a id="wall-art-walkthrough"></a>
## Detailed creation walkthrough

<a id="replacement-art-creator-walkthrough-choose-an-appearance"></a>
### Walkthrough: choose an appearance

1. Start the creator. The left column lists appearances by technical ID, such
   as `WALLDEF1.DAX:1:4`, and any saved new title. The number below the list
   shows how many appearances already have new wall art.
2. Use the menu above the list to choose **All appearances**, **Used**, or
   **Unused**. The search field narrows the list by archive, record,
   appearance, or saved title.
3. Select an appearance. Its selection stays in place as you switch between
   **Reference** and **Create**.

The usage labels help you choose work that will appear in the map preview:

| Label | Meaning |
| --- | --- |
| No prefix on a used entry | All ten pieces have a visible map location in the available inspection profiles. |
| `3/10 used` (the number varies) | That many of its ten perspective pieces have a visible location. |
| `UNUSED` | None of its ten pieces has a visible location in the available maps and profiles. |
| `UNKNOWN` | The tool could not load usage information from the Art Catalog CSV. |

**Unused** is limited to the maps and inspection profiles the tools can
currently inspect. It does not prove that conditional paths or future content
will never use the art. You can still create a replacement for an unused
appearance. On a partly used appearance, the Reference tab marks unused
individual pieces.


<a id="replacement-art-creator-walkthrough-inspect-and-correct-the-reference"></a>
### Walkthrough: inspect and correct the reference

1. Select an appearance and open **Reference**. The left side of this tab shows
   ten original perspective thumbnails decoded from your local game files.
2. Select a thumbnail. The right side shows a larger preview, the view name,
   original pixel dimensions, map-use status, and the Art Catalog description.
   A used piece also names one map in which it can be seen.
3. If a description is inaccurate, edit **Art Catalog description for this
   piece**. You may inspect and edit several pieces before saving.
4. Press **Save descriptions to CSV**. The tab reports the save result.

Descriptions are stored per perspective piece in
[`dev_tools/tile_art_viewer/data/tile_art_catalog.csv`](../tile_art_viewer/data/tile_art_catalog.csv).
This action changes that CSV in your checkout; it does not change the original
game files. The creator detects an external CSV change and asks you to reopen
before saving, so another editor's changes are not overwritten.
The Art Catalog's **Flag for Regen** switch records a per-piece review request
in the same CSV. The creator preserves that flag when saving descriptions; it
does not regenerate flagged art automatically.

Use this tab to understand a piece's broad function, such as a wall, door, or
passage. Write the replacement brief as a new design. Original pixels and
catalog descriptions are not inserted into generated prompts or replacement
exports.


<a id="replacement-art-creator-walkthrough-create-new-art"></a>
### Walkthrough: create new art

1. Open **Create** with an appearance selected. The 168 appearances used by
   the current maps already have new art; an untouched appearance starts
   without a wall image.
2. Enter a **New title**, choose the **Form**, and write an **Independent
   creative brief**. The form choices are **Solid**, **Door**, **Opening**, and
   **Landmark**. Describe the materials, mood, and distinguishing new design
   elements. Click **Save brief** to keep the text for the next session.
3. Click **Copy wall prompt**. Paste the clipboard text into a Codex chat that
   can generate images, generate a square wall material, and save the resulting
   PNG locally. The prompt asks for a plain wall without the door, opening, or
   landmark. Image generation runs outside this tool.
4. For **Door**, **Opening**, or **Landmark**, also click **Copy feature prompt**.
   Generate and save an isolated feature on a genuinely transparent PNG
   background. **Solid** does not need a feature image, and its feature prompt
   button is disabled.
5. Click **Import wall PNG…** and choose the new wall image. If you made a
   feature, click **Import feature PNG…** and choose it. The tool copies each
   image into its `godot/art` directory and saves its path in the brief record.
   The **Wall** and **Feature** line shows the current imports.
6. Click **Build ten views**. The right-hand grid contains the generated Far,
   Middle, Near, left, right, and extension pieces. Select each piece for a
   larger preview and its pixel dimensions.
7. Switch **Synthetic corridor** between **Far**, **Middle**, and **Near**.
   Inspect seams, projection, repetition, and transparency. If the result needs
   work, revise the new source PNG, import it again, and rebuild.
8. Click **Export to game**. The creator writes ten PNGs and a `manifest.json`
   to `asset-pack/walls/<appearance>/` (for example `WALLDEF1_DAX_1_4`),
   replacing that appearance's earlier set. The game now shows it, and so does
   the Tile Art Viewer after a restart. Commit the folder to keep the change.
   To keep a copy outside the game instead, click **Export selected set…** and
   choose a parent folder; exporting the same appearance there again creates a
   numbered child folder.

The logical first-person canvas is 88 × 88 pixels. The creator exports each
perspective piece at four times its original dimensions and composes a 352 ×
352 corridor preview. Check all ten pieces before relying on the export;
projection can expose distortion or seams that are hard to see in the input.


<a id="replacement-art-creator-walkthrough-preview-the-export-in-a-map"></a>
### Walkthrough: preview the export in a map

Build and import the Tile Art Viewer once if needed:

```bash
cmake --build build/tile-art-viewer --target opengold_tile_art_viewer -j6
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --editor \
  --path dev_tools/tile_art_viewer/godot --import --quit
```

Launch it with the same game-file directory:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD \
  /Applications/Godot_mono.app/Contents/MacOS/Godot \
  --path dev_tools/tile_art_viewer/godot
```

1. Open **Map Browser** and choose a map. The viewer automatically loads the
   game's new art from `asset-pack/walls` and starts with **Show new art**
   enabled. After **Export to game**, restart the viewer to see the new set.
2. The first-person view is composed exactly as the game composes it: new art
   where `asset-pack/walls` has a set, and locally decoded originals, enlarged
   four times, for missing appearances.
3. Navigate with the arrow keys: **Left** and **Right** turn, **Up** moves
   forward, and **Down** turns around. You can move through walls in this
   inspection tool. You can also click the top-down map to jump to a cell.
4. Click a visible piece in either view to inspect its details. Press **See in
   Art Catalog** to open the matching entry. Turn off **Show new art** to compare
   the original piece at the same location.

See the [Tile Art Viewer guide](../tile_art_viewer/README.md) for its
Art Catalog, map controls, and source-piece export features.


<a id="replacement-art-creator-where-your-work-goes"></a>
### Where your work goes

| Action | File or location |
| --- | --- |
| Save brief | `dev_tools/replacement_art_creator/data/briefs.json` |
| Import a new PNG | `dev_tools/replacement_art_creator/godot/art/` and its path in `briefs.json` |
| Save a reference description | `dev_tools/tile_art_viewer/data/tile_art_catalog.csv` |
| Export to game | `asset-pack/walls/<appearance>/`, replacing that appearance's set |
| Export selected set… | A new child folder inside the parent folder you choose |

The source game files are read from the Pool of Radiance folder the tool finds;
these operations do not write to that directory. The imported images and brief file are in your
checkout, so check your Git changes if you want to keep or share them. The
game's `asset-pack/walls` contains only new art and each set's manifest.


<a id="replacement-art-creator-common-problems"></a>
### Common problems

- **Reference art is unavailable:** Check that the original `WALLDEF*.DAX`
  files are where the game looks, or set `OPENGOLD_GAME_DIR` to their folder,
  then relaunch.
- **`WallArtCatalog` cannot be found:** Run the one-time native build and Godot
  import commands above for this checkout.
- **Usage information is unavailable:** Check that the Art Catalog CSV exists
  and has its expected columns. The Reference tab reports loading errors.
- **A description will not save:** Descriptions cannot be empty. If the CSV
  changed outside this window, close and reopen the creator before editing
  and saving again.
- **Build reports an incomplete set:** Confirm the imported wall file is a
  readable PNG. Reimport any missing or damaged feature PNG, then build again.
- **New art is absent in Map Browser:** Press **Export to game** for the
  appearance, restart the viewer, enable **Show new art**, and visit a map
  location that uses that appearance.
  The **Unused** label can help explain why an appearance is hard to find.

For developer details and optional headless checks, see the
[Replacement Art Creator README](README.md).

## Consolidated topics

The dated splash prompts and provenance below are historical generation records.
Their `art/...` and `asset-pack/...` paths are relative to the repository root;
other adjacent-file references refer to the original source directory named by
each section's source link. Current game lettering and languages are described
in [localization](../../docs/PROJECT-REFERENCE.md#docs-localization).

- [Full HD splash generation prompts](#art-opengoldboxscreensfullhd-prompts)
- [Reference-style splash lettering](#art-opengoldboxscreenslettering-prompts)
- [OpenGoldBox splash artwork provenance](#art-opengoldboxscreensprovenance)
- [Spanish splash lettering](#art-opengoldboxscreensspanish-prompts)
- [OpenGold screen review assets](#art-opengoldscreensprovenance)
- [OpenGoldBox new art](#asset-pack-readme)
- [New close-up animations](#asset-pack-closeups-readme)
- [New wall art](#asset-pack-walls-readme)


<a id="art-opengoldboxscreensfullhd-prompts"></a>
## Full HD splash generation prompts

Built-in image generation was used. The final background is derived from the
fresh engine composition below by removing its lettering. Both runtime screens
share that single resulting PNG; their text is rendered separately in Godot.
The requested canvas was 1920 x 1080; actual generated dimensions were
1672 x 941. No local resampling, cropping, or warping was applied to the source.

<a id="art-opengoldboxscreensfullhd-prompts-fresh-composition-prompt"></a>
### Fresh composition prompt

Generate a NEW original production game splash screen. Mandatory output canvas: exactly 1920 pixels wide by 1080 pixels high (Full HD 16:9 landscape). Compose the scene natively for this canvas. High-detail painterly fantasy illustration: an ancient dark stone dungeon wall, a burning iron torch and burgundy red banner with muted gold sun emblem on the left, an ominous dragon-shaped shadow across the upper right wall, luminous blue water along the bottom with dark foreground rocks. Warm amber lighting on the left contrasts with cool deep blue lighting on the right. Centered large elegant beveled gold classical serif main title exactly 'OpenGoldBox' on one line around 40 percent height. Centered warm ivory serif subtitle below on two balanced lines exactly 'An open-source role-playing game engine for Gold Box games.' Typography clean, correctly spelled, sharply legible at Full HD. Comfortable margins around the title and subtitle, natural proportions for every object and every letter. Art fills the entire 1920x1080 canvas, no border, no frame, no interface buttons, no extra lettering. Recreate the established atmospheric stone-wall/torch/dragon-shadow/blue-pool visual direction as a fresh composition for 1920x1080.

<a id="art-opengoldboxscreensfullhd-prompts-shared-text-free-background-prompt"></a>
### Shared text-free background prompt

Remove ALL lettering from this image and reconstruct the stone wall naturally behind every letter. Remove the large OpenGoldBox title and the full two-line subtitle. Preserve the entire rest of this background composition: the torch and banner on the left, stone walls, dragon shadow, arched doorway at right, water and rocks, skull and props, warm/cool lighting. Output ONE text-free static background for two game splash screens that will share this exact same file. Do not add anything new, especially no text, lettering, logos, symbols or UI elements. Keep the natural proportions and wide landscape composition. Target canvas 1920x1080 if supported; do not warp the scene.

<a id="art-opengoldboxscreensfullhd-prompts-generator-outputs"></a>
### Generator outputs

- Fresh composition: `exec-52862522-513a-404d-b0f1-72f065da9186.png`.
- Final shared background: `exec-eee56565-7e71-414c-85ef-33195362b517.png`,
  copied unchanged to `art/OpenGoldBoxSplashBackground.png`.
- Both outputs were saved under the built-in tool session
  `01a0a759-0ed9-7300-a3ee-61d2e1fa4d28`.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/OpenGoldBoxScreens.fullhd-prompts.md).

<a id="art-opengoldboxscreenslettering-prompts"></a>
## Reference-style splash lettering

Generated with the built-in image generation tool on 2026-09-15.
Reference: `C:/Users/imper/.codex/generated_images/01a0a759-0ed9-7300-a3ee-61d2e1fa4d28/exec-ea5a6b9d-cb6e-4113-b9c6-366dda33d13c.png`.
The shared background is unchanged. Both overlays are 1672 x 941 RGBA PNGs
with genuine transparency, copied unmodified into `art/` and proportionally
rendered by Godot. The 1920 x 1080 screen previews are game captures.

<a id="art-opengoldboxscreenslettering-prompts-engine-prompt"></a>
### Engine prompt

Create a transparent PNG lettering overlay from the attached reference for the OpenGoldBox engine splash. Match its typography extremely closely: elegant classical Roman serif with small-cap proportions, large polished textured metallic gold letters, bright beveled rims, dark extruded edges and restrained soft black shadow; slender warm ivory serif supporting text, NOT bold. Preserve exact text: 'OpenGoldBox' and 'An open-source role-playing game engine for Gold Box games.' Use the SAME relative lettering position, sizes and line breaks as the reference: title centered across roughly x16%-84%, y34%-48%; subtitle centered at y51%-62%, two lines 'An open-source role-playing game' / 'engine for Gold Box games.'. Canvas 1920x1080 landscape, or same wide aspect as reference. ALL background must be genuinely TRANSPARENT alpha=0: no wall, water, torch, banner, dragon, rectangle, checkerboard, or any scenery. Only the gold title and ivory subtitle with their local soft shadows remain visible. Everything around and between the letters must be transparent. This overlay will sit atop an existing background. Do not include extra text or objects.

<a id="art-opengoldboxscreenslettering-prompts-game-prompt"></a>
### Game prompt

Create a genuinely TRANSPARENT PNG lettering overlay for a Pool of Radiance splash, using the attached OpenGoldBox title as the exact typography style reference. Match the reference elegant classical Roman serif with small-cap proportions, polished textured metallic GOLD faces, luminous beveled rims, dark extruded edges and restrained soft black shadow. Supporting text must be slender warm IVORY serif like the reference, NOT bold. Wide 1920x1080 landscape canvas, or same wide aspect as reference. Centered title on two lines exactly 'POOL OF' then 'RADIANCE', around x23%-77%, y21%-50%, very large gold lettering. Centered ivory subtitle at y54%-60% exactly 'An unofficial adaptation powered by OpenGoldBox'. Centered small but legible ivory footer around y79%-83% exactly 'Not affiliated with or endorsed by Wizards of the Coast.' All text with comfortable margins. Everything except letters and their local soft shadows must be transparent alpha=0, including spaces and counters inside letters. NO backdrop, no stone, no scenery, no water, no torch, no dragon, no checkerboard, no colored rectangle. This is only a typography overlay to place on an existing shared background. Output a transparent PNG.

<a id="art-opengoldboxscreenslettering-prompts-outputs"></a>
### Outputs

- `exec-20146514-183f-4897-af00-77a2a9343488.png` -> `art/OpenGoldBoxEngineLettering.png`.
- `exec-7a898be4-689e-47d7-8d88-bd7e1882b987.png` -> `art/OpenGoldBoxGameLettering.png`.
- Both generated files are in session `01a0a759-0ed9-7300-a3ee-61d2e1fa4d28`.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/OpenGoldBoxScreens.lettering-prompts.md).

<a id="art-opengoldboxscreensprovenance"></a>
## OpenGoldBox splash artwork provenance

<a id="art-opengoldboxscreensprovenance-current-game-presentation---2026-09-15"></a>
### Current game presentation - 2026-09-15

The game targets **1920 x 1080**. Both splash screens use exactly the same
`OpenGoldBoxSplashBackground.png` texture, loaded once by `StartupView`.
Only the transparent lettering overlay changes when the user advances. This guarantees
pixel-identical background rendering without independent AI variations.

- `OpenGoldBoxSplashBackground.png`: the shared, text-free background, generated
  with the built-in image tool. Actual source dimensions: 1672 x 941. The tool
  did not produce the requested 1920 x 1080 raster. This file is unmodified;
  Godot fits it uniformly to the display, preserving natural proportions.
- `OpenGoldBoxSplash.png`: 1920 x 1080 capture of the final engine screen.
- `OpenGoldBoxPoolOfRadiance.png`: 1920 x 1080 capture of the final game screen.
  These two files are review snapshots. Runtime uses the shared background
  and transparent lettering overlays, not separate screen textures.

The engine screen reads "OpenGoldBox" and "An open-source role-playing game
engine for Gold Box games." The game screen reads "POOL OF RADIANCE",
"An unofficial adaptation powered by OpenGoldBox", and "Not affiliated with
or endorsed by Wizards of the Coast."

Typography uses generated transparent overlays, matching the user's reference
`exec-ea5a6b9d-cb6e-4113-b9c6-366dda33d13c.png`: textured metallic gold,
beveled rims and dark shadows, with slender ivory supporting text.
`OpenGoldBoxEngineLettering.png` and `OpenGoldBoxGameLettering.png` are both
1672 x 941 RGBA PNGs, copied unchanged from the built-in generator. Godot
fits them proportionally with comfortable margins over the existing backdrop.
No system fonts or local image resampling are used.
See [lettering prompts](README.md#art-opengoldboxscreenslettering-prompts) for the exact
prompts and source filenames.

Spanish uses separate `.es.png` lettering overlays and the same unchanged
background. The approved Spanish game title is **Estanque de Resplandor**.
See [Spanish prompts and hashes](README.md#art-opengoldboxscreensspanish-prompts) and
[localization architecture](../../docs/PROJECT-REFERENCE.md#docs-localization).

See [generation prompts](README.md#art-opengoldboxscreensfullhd-prompts) for the exact
fresh composition and text-removal prompts. The design continues the earlier
user-supplied `art/TitleScreen.png` direction: stone wall, left torch and red
banner, dragon shadow, blue water, and warm/cool lighting.

The earlier independently generated full-screen images were superseded to meet
the user's requirement that only the text change between screens. The rendered
startup check hides the text and compares the entire background pixel buffer
across both screens.

The five runtime PNGs are tracked in the repository. The build copies the
shared backdrop and lettering overlays into the game package. Background rights and
trademark clearance have not been independently verified; provenance is not
legal clearance.

`OpenGoldBoxIcon.png`, the app icon, is the dragon-shadow corner of
`OpenGoldBoxSplashBackground.png` cropped to a square, enlarged to 824 x 824 and
given rounded corners on a transparent 1024 x 1024 canvas, the margin macOS
expects. It carries the same unverified rights status as the background.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/OpenGoldBoxScreens.provenance.md).

<a id="art-opengoldboxscreensspanish-prompts"></a>
## Spanish splash lettering

Generated with the built-in imagegen tool on 2026-09-15. The edit targets were
the approved English transparent overlays. Both selected PNGs are 1672 × 941
RGBA, copied unchanged into `art/`; no local image processing or warping was
performed. Corner alpha is zero. The background was not regenerated or edited.

<a id="art-opengoldboxscreensspanish-prompts-engine-overlay"></a>
### Engine overlay

Target: `art/OpenGoldBoxEngineLettering.png`

Prompt:

> Edit this transparent lettering overlay for the Spanish localization of the same game. Preserve the exact approved large beveled luminous gold Roman serif OpenGoldBox logo, its proportions, and composition. Replace only the ivory subtitle with this exact Spanish text on two centered lines: 'Un motor de código abierto para juegos de rol' and 'de la serie Gold Box.' Preserve the thin ivory serif style and modest dark local letter shadows. Background must be genuinely transparent alpha, no black rectangle, no checkerboard baked in, no scenery. This is lettering ONLY to overlay on a separate shared background. Match source canvas aspect ratio 16:9 and generous transparent margins; do not stretch or warp the lettering. Deliver transparent PNG.

Generated source: `C:/Users/imper/.codex/generated_images/01a0a759-0ed9-7300-a3ee-61d2e1fa4d28/exec-3fcc93fe-3796-4bf2-9dde-5d806e807b38.png`

Selected asset: `art/OpenGoldBoxEngineLettering.es.png`

SHA-256: `4ab5a0cae80161739f99cd59c8fc41b0b61676a7748e41d730e918fd0f24f5bd`

<a id="art-opengoldboxscreensspanish-prompts-game-overlay"></a>
### Game overlay

Target: `art/OpenGoldBoxGameLettering.png`

The user explicitly selected **Estanque de Resplandor** for the Spanish title.

Prompt:

> Create the Spanish-localized version of this transparent gold game-title lettering overlay. The new exact title must be 'ESTANQUE DE' on first line and 'RESPLANDOR' on second line, in the same magnificent beveled metallic gold Roman serif style. Keep roughly the same central composition and generous margins, fit the longer letters naturally without warping or stretching. Exact ivory thin-serif subtitle below: 'Una adaptación no oficial creada con OpenGoldBox'. Exact smaller ivory disclaimer below: 'Sin afiliación ni respaldo de Wizards of the Coast.' Output LETTERING ONLY on genuinely transparent alpha background, no black rectangle or baked checkerboard, no scenery. Keep letter-local modest dark shadows, 16:9 canvas, fully visible lettering within margins. The separate unchanged shared background is supplied at runtime. Transparent PNG.

Generated source: `C:/Users/imper/.codex/generated_images/01a0a759-0ed9-7300-a3ee-61d2e1fa4d28/exec-7d7df4e3-0414-4129-a3cf-9d078859e6c8.png`

Selected asset: `art/OpenGoldBoxGameLettering.es.png`

SHA-256: `d34542584f4556b44aa02e71661148ad72134b4bd11df5005561eadd15e18afb`

<a id="art-opengoldboxscreensspanish-prompts-shared-backdrop"></a>
### Shared backdrop

`art/OpenGoldBoxSplashBackground.png` remains byte-for-byte unchanged.
SHA-256: `70a9ad488839fb4b6633caf08d44df15ec19bfaf6c0aa227aa39e24fe70b6b54`.
The game fits it uniformly to the viewport and never swaps it when advancing
between splash screens. Text fades change the lettering alpha only.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/OpenGoldBoxScreens.spanish-prompts.md).

<a id="art-opengoldscreensprovenance"></a>
## OpenGold screen review assets

These two static review images were generated with the built-in image generation
tool from user-supplied `art/TitleScreen.png`. They are not integrated into the game.
The user explicitly requested matching screens with that image's background.
The original files are unchanged.

- `OpenGoldSplash.png`: single-line OpenGold lettering.
- `OpenGoldTitle.png`: larger, stacked OPEN / GOLD lettering.

The source background's authorship and distribution rights have not been verified.
Removing franchise branding does not establish clearance for the retained artwork.
AI editing preserved the composition but introduced small texture differences.

<a id="art-opengoldscreensprovenance-prompts"></a>
### Prompts

<a id="art-opengoldscreensprovenance-splash"></a>
#### Splash

Edit the supplied TitleScreen.png into an OpenGold opening splash screen. Preserve the exact existing background composition, stone wall, red banner, torch on left, dragon shadow on upper right, blue water and rocks, lighting, colors and wide 16:9 framing. Remove ALL existing lettering, title, subtitles, trademark symbols and their shadows, reconstructing matching stone behind them. Add only the exact text "OPENGOLD" in elegant readable gold beveled classical serif capitals, a restrained single line centered horizontally at 43% height, about 44% of image width. No subtitle, no other words, no logos, no buttons, no copyright notices, no border. This is the first of two matching screens. Keep the background as unchanged as possible. Produce a single full-screen landscape image, not a contact sheet.

<a id="art-opengoldscreensprovenance-title"></a>
#### Title

Edit the supplied OpenGold splash into its matching main title screen. Preserve the background precisely: same stone wall, red banner, left torch, dragon shadow upper right, blue water, rocks, camera, framing and lighting. Change ONLY the title lettering area: replace current single-line OpenGold lettering with the exact two-line text "OPEN" then "GOLD", centered horizontally, in the same gold beveled classical serif style, grand and large but with comfortable margins. Text block occupies roughly x=27% to 72%, y=25% to 61%. Reconstruct stone wherever previous letters are removed. No other words, no franchise or publisher branding, no symbols, no subtitle, no buttons, no border. Single full-screen 16:9 image, not a contact sheet. The two screens must visibly share the same background.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/OpenGoldScreens.provenance.md).

<a id="asset-pack-readme"></a>
## OpenGoldBox new art

Open **Options → Interface → Manage asset packs**. Choose a game and use
**Browse** to download a pack from the [signed catalog](https://github.com/stdarg/OpenGoldBox-Packs/releases).
**Add local pack** accepts a release ZIP or an existing v1 folder. Existing
folders stay in place. The game works offline with installed packs or with
the original art alone. For developer runs, `OPENGOLD_NEW_ART_DIR` still
overrides the saved choices.

A download or installation carries on in the background when you leave the
screen, and the new art appears once no fight or event is running. If the
game closes first, the installation starts again by itself at the next
start, and a download continues from where it stopped. **Cancel** ends it
and deletes what it downloaded.

In **Load order**, priority 1 wins for each replacement. Newly installed or
re-enabled packs go last. Updates keep their position and enabled state.
Select a pack to compare overlapping artwork and see its creators. Use
**Move up**, **Move down**, **Disable** and **Enable** to change the order.
**Uninstall** deletes a pack the game installed, after asking; for a folder
you added it reads **Remove** and only takes the folder out of the list.
Back or Escape applies the active game's changes. Finish a fight or event
before changing packs. The **Original** choice for a category overrides
every pack. A missing or unusable replacement falls through to the next
usable pack, then to the original game. Profiles are separate from saves.

The profile for each game lives under `user://asset-packs/<game-folder>.json`.
OpenGoldBox reads the last verified catalog there and checks GitHub when
Browse opens after six hours. Refresh catalog requests a fresh copy. The
first collection targets `POOLRAD`. A separate profile exists for each of
the twelve game identifiers. Publish only for games whose rendering path
and asset identifiers you have checked.

- `asset-pack.json`: what this folder is (`format`) and its `version`.
- `walls/`: the 3D view's wall pieces, one folder per original appearance.
- `closeups/`: animated close-ups drawn from the original's descriptions.
- `missiles/`: missiles in a fight, such as `boulder.png`.
- `monsters/`: each exported creature's weapon-set poses, in the folder named
  like its `data/monsters` record (`monsters/mon2cha_dax_4/<set>/ready.png`).
  The creature's name, gear and size stay with the game in `data/monsters`.
- `portraits/`: the characters' portraits (`portraits.json` lists them),
  `NPCs/` for the characters a script brings in, and `shops/` for the
  shopkeepers and temple priests.

### Packaging and credits

Start with [the example manifest](../../asset-pack/asset-pack.json).
Use a stable lowercase `id`, three numeric version components, a short
`name`, `description`, default `author`, `license`, a `source` link, and a
`games` list using [game folder IDs](../../src/OpenGold.Formats/include/opengold/gold_box_game.h).
List up to four group keys in `previews`. The same keys in `credits` override
the default artist for a whole image, wall set, animation or pair of poses.
Credit collaborators together if they shared a group. For example, a pack
with several artists could include this fragment.

```json
{
  "author": "Example Studio",
  "credits": {
    "portraits/human-female-wizard-01.png": "A. Artist",
    "walls/WALLDEF1_DAX_1_4": "B. Painter",
    "monsters/mon1cha_dax_107/item_001__one_hand": "C. Artist and D. Artist"
  }
}
```

Keep the existing runtime paths. A player portrait needs its entry in
`portraits/portraits.json` with `Gender`, `Class` and `Race`. Each wall set
requires all ten views. Monster variants need both 128 × 128 frames for
an existing equipment set. Use static PNGs at most 2048 pixels per side
and 16 MiB per file. The pack may contain up to 10,000 runtime files and
must fit below 2 GiB. Check ownership and redistribution rights before
submission. Omit original game data, source prompts and executable content.

From the repository root, with Python 3.11 or later and Pillow installed,
run the following command with your source and output directories.

```sh
python3 tools/asset_packs.py build asset-pack --tag art-001 --out "$out"
```

The tool validates the groups, creates a reproducible stored ZIP and emits
a catalog entry with previews, artist names, coverage, sizes and SHA-256.
The installer accepts the tool's ZIP layout. Repacking in a desktop archive
utility can change that layout. Test with **Add local pack** before sending
the entry and source link to the [pack repository](https://github.com/stdarg/OpenGoldBox-Packs).

### Maintainer release

Review each entry and its art. Use a fresh release tag and a new version for
each changed pack, then follow
[the release steps](../../docs/ASSET-PACKS.md#asset-packs-releasing). Check the
public download without credentials and compare its digest.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/new-art-pack/README.md).

<a id="asset-pack-closeups-readme"></a>
## New close-up animations

The game plays these in the 3D view in place of the original's animated
close-ups (`PIC1.DAX` to `PIC8.DAX`): the monster that has come up to the party,
or a picture a script shows. Each was drawn only from the written description in
the Combat Sprite Catalog's **Close-ups** tab, never from the original picture.

Each folder is one original record, named after its archive and record:
`pic2_dax_4` is `PIC2.DAX` record 4. It holds `frame_0.png`, `frame_1.png` and
so on, one 352 × 422 PNG for each frame the original holds on screen, in order:
the 3D view's 5:6 shape, so the game shows it without stretching.
The new frames keep the original's timing. A close-up with no folder, or one
whose folder is incomplete, shows the original; for an incomplete folder the
game's log names the file it could not use.

Do not edit this folder by hand. The catalog's **Export to game** writes it from
`dev_tools/combat_sprite_catalog/closeups/art`; see
[the catalog's guide](../combat_sprite_catalog/README.md#close-ups).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/new-art-pack/closeups/README.md).

<a id="asset-pack-walls-readme"></a>
## New wall art

The game's first-person view shows these sets in place of the original wall
appearances. Each folder is one original appearance, named after its key with
`.` and `:` written as `_`: `WALLDEF1_DAX_1_4` is appearance 4 of
`WALLDEF1.DAX` record 1. A folder holds ten PNGs, each four times the original
piece's size: `far_front`, `far_left`, `far_right`, `middle_front`,
`middle_left`, `middle_right`, `near_front`, `near_left`, `near_right`, and
`far_extension`. Its `manifest.json` records the brief the set was made from.

An appearance without a folder keeps its original art from the player's game
files, enlarged four times. With 3D view art set to Original (Options,
Interface) every wall shows its original art. A folder the game cannot use,
such as one with a missing or unreadable piece or a piece of the wrong size,
is left out: that appearance shows its original art, and the game's log names
the file. The other folders load as usual.

The [Replacement Art Creator](README.md)
writes these folders with **Export to game**, and the
[Tile Art Viewer](../tile_art_viewer/README.md) shows them as
the game does. Every image here is new art; none is copied from the original
game.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/new-art-pack/walls/README.md).

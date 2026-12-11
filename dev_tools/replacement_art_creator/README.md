# Replacement Art Creator

This separate Godot tool lists 210 technical appearance IDs, stores independent
briefs, imports newly created PNGs, projects each appearance into the ten
renderer slots, previews a synthetic corridor, and exports replacement sets.
The game's new wall art in [`new-art-pack/walls`](../../new-art-pack/walls) covers all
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
   `new-art-pack/walls/<appearance>/`, replacing that appearance's earlier set; the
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

The Tile Art Viewer loads `new-art-pack/walls` at startup with the game's own
loader and composer, so its map preview is what the game shows. Its **Show new
art** toggle controls both Art Catalog and Map Browser; it starts on. Restart
the viewer after **Export to game** to review the new set. Appearances without
a new set display the user's locally decoded original art, enlarged four
times, as the game does; `new-art-pack/walls` has sets for every appearance marked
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
perspective PNG dimensions in `new-art-pack/walls`. The viewer check loads that
folder, renders it at a mapped location, and checks that switching back
restores the original inspector. `opengold_wall_art_replacements_tests` checks
the folder as the game reads it.

To rebuild every used set from the source sprites and briefs, export them into
the game's folder; each set replaces the one already there:

```bash
/Applications/Godot_mono.app/Contents/MacOS/Godot --headless --path dev_tools/replacement_art_creator/godot -- --export-used=$PWD/new-art-pack/walls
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
- **Export to game** writes the selected set to [`new-art-pack/walls`](../../new-art-pack/walls), replacing that appearance's earlier set. The game shows these sets in place of the original appearances, and the Tile Art Viewer reads the same folder for map-context review.
- [`assign_used_art.py`](assign_used_art.py) assigns or checks replacement coverage for used appearances; `--check-pack` audits the pack.

The [tool README](README.md) gives the full
description-editing and creation steps, export behavior, and headless checks
(`--creator-check`, `--reference-check`, `--usage-check`, and `--export-used`).

[Historical decisions and verification](../../docs/DOCUMENTATION-HISTORY.md#wall-art-walkthrough).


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
   to `new-art-pack/walls/<appearance>/` (for example `WALLDEF1_DAX_1_4`),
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
   game's new art from `new-art-pack/walls` and starts with **Show new art**
   enabled. After **Export to game**, restart the viewer to see the new set.
2. The first-person view is composed exactly as the game composes it: new art
   where `new-art-pack/walls` has a set, and locally decoded originals, enlarged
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
| Export to game | `new-art-pack/walls/<appearance>/`, replacing that appearance's set |
| Export selected set… | A new child folder inside the parent folder you choose |

The source game files are read from the Pool of Radiance folder the tool finds;
these operations do not write to that directory. The imported images and brief file are in your
checkout, so check your Git changes if you want to keep or share them. The
game's `new-art-pack/walls` contains only new art and each set's manifest.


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

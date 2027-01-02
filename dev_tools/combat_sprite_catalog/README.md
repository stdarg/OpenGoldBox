# Combat Sprite Catalog

For the shared local installation layout, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`
in the shell before launching. The tool uses the game's folder finder; an explicit
Pool of Radiance folder can also be supplied as documented below. See
[local game locations](../../docs/CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

Launch the standalone Godot tool with `./dev_tools/combat_sprite_catalog/run.sh`.
It finds Pool of Radiance's files as the game does; a folder passed as its only
argument, or `OPENGOLD_GAME_DIR`, is looked in first. Set `GODOT_BIN` if Godot is outside `PATH` and the standard
macOS app location. On Windows, run it from Git Bash. The launcher builds its native extension and imports the
Godot project on first run. Original game art is loaded locally and never copied
into the repository.

The **Monsters and NPCs** tab lists all records from the eight `MONnCHA.DAX`
archives, including records with no art match, plus unmatched `CPIC` ready/action
pairs. **Auto swap frames** starts on and alternates ready and action every
second. Press **Show action frame** or **Show ready frame** to pause swapping and
inspect the other pose; turn **Auto swap frames** back on to resume. Script-linked
`LOAD MONSTER` icons take precedence. Without such evidence, a same-ID,
same-bank pair is tried, followed by a same-ID pair from another bank and a
same-name alias. These weaker matches are labeled as candidates. Records with
usable character-component fields show a candidate assembled
icon; unresolved records remain visible with a clear message. Weapons and
gear come from the corresponding `MONnITM.DAX` record through the game's native
`CreatureCatalog`; readied items are marked. The **Hide unused monsters / NPCs**
filter hides records with no reference in decoded ECL evidence. Dynamic script
paths may be unresolved, so “unused” means no reference found by that analysis.
Type any part of a monster or NPC name into **Filter by name** above the list
to narrow it as you type. Matching ignores letter case and works together with
**Hide unused monsters / NPCs**. Clear the field to show all names again.

The monster pane is also an editor for independent replacement art metadata.
Edit **Name** and press **Rename** to save a catalog-only name. Enter a name and
press **Copy as new monster** to create an independent JSON record and copy all
available replacement PNGs into its own art directory. Copies reappear on later
launches, including when unused records are hidden. These actions do not change
the supplied game files or the game's runtime monster catalog.
The read-only **Monster ID** field beside the copy button identifies the selected
monster, weapon set, and current animation frame in one copyable value. For
example, `MON3CHA.DAX:84/item_000__ranged/action` identifies this fighter's
javelin action frame, while `MON3CHA.DAX:84/item_001__two_hand/action` identifies
its sword action frame. The prefix before the first slash is the saved monster
source key (`CUSTOM:...` for a copy). The field follows the selected weapon set
and the displayed ready/action frame. Select it and use Command+C on macOS,
Ctrl+C on Linux or Windows, or its Copy context-menu command. It identifies the
selected art slot even if the preview shows original fallback art; the source
message below the preview identifies that fallback. The suffix is derived from
the saved variant ID and frame, so it needs no separate JSON field.
Enter a description, edit the decoded equipment list, set **Flag for regeneration**
when art needs another pass, and press **Save monster data**. The first save
creates `dev_tools/combat_sprite_catalog/json/<source-key>.json` (lowercase,
with punctuation replaced by underscores); each monster
or unidentified sprite has its own file, even when names repeat. The JSON records
the monster name, original creature and art source files/records, description,
regeneration flag, equipment, and image variants. Unsaved edits remain available
while switching between records during the current session.

Set **Sprite size (combat squares)** to the decoded game-art footprint and save
it with the other monster data. The dropdown offers Unknown, 1 × 1, 1 × 2 tall,
2 × 1 wide, 2 × 2, and 3 × 3. JSON stores the choice in `sprite_size` as
`width_squares` and `height_squares`; Unknown stores `null`. The 199 built-in
records are initialized from the dimensions of the game's currently displayed
original ready/action icons. See the [size audit and renderer distinction](README.md#combat-sprite-catalog-how-sprite-sizes-were-assigned).
The adjacent **Humanoid height** dropdown records Small, Normal, Tall, or
N/A (non-humanoid) in JSON as `humanoid_size`. It guides consistent apparent
body height across ready/action frames and weapon sets; it does not change
combat-square dimensions or game rules. Do not substitute SRD creature space
for the source-art dimensions. Art preparation includes the saved
height tier in its prompts and requires reviewers to check it. The adjacent
**Small humanoid art height (feet)** control stores a concrete `height_feet`
target for Small records. The saved `height_reference` preserves the species
range and source or identifies an estimate. The [height lookup](README.md#combat-sprite-catalog-humanoid-height-and-art-consistency)
lists every Small-tier monster and NPC. The monster/NPC
preview always shows the same 3 × 3 dotted combat grid, with the selected
footprint shaded from its lower-left corner. Ready and action use one fixed
scale and planted-base anchor; neither pose is automatically fitted to its own
bounds. A message below the grid reports opaque pixels outside the selected
footprint. See the [fixed preview and height targets](README.md#combat-sprite-catalog-fixed-combat-square-preview).
Replacement art normally anchors the ready frame's lowest visible pixel to the
bottom of the footprint. A saved `preview_vertical_alignment: "top"` instead
anchors its highest visible pixel to the top; the action keeps the same canvas
position. This is used for the flying Stirge and does not change `sprite_size`.

Every built-in monster/NPC template and extra combat-icon row has a saved JSON
record. Descriptions include the original inventory and wealth where a creature
record exists. `wealth` preserves the seven original character fields in order:
`copper`, `silver`, `electrum`, `gold`, `platinum`, `gems`, and `jewelry`.
These are amounts on the creature template, not treasure awarded by an encounter
script. A shared combat icon has no single inventory or wealth; inspect its
linked creature records instead. `description_sources` distinguishes original
record evidence, Cluebook PDF pages, and general appearance references. The
Cluebook and modern creature references inform descriptions only; they do not
add items or change combat rules. Copied monsters retain their source wealth
snapshot in their independent metadata.

The viewer selects original combat icons from decoded ECL `LOAD MONSTER`
instructions: the creature ID and icon ID are separate operands. If a creature
has several script-linked icons, the viewer uses the most referenced candidate,
preferring its archive bank on ties, and lists alternatives in the source label.
Previously unidentified `CPIC` rows show linked creature names, or identify an
icon shared by several creatures. A uniquely linked icon uses that creature's
`MONnITM.DAX` gear. When the original record has no items, the viewer says so;
it does not infer inventory from the picture. These are static script bindings,
so dynamic encounters can remain uncertain. Original item type 87 is **Boulder**,
identified by name component 244 in the supplied `START.EXE` word table.

Unlinked archive copies can also be identified by comparing both complete,
decompressed ready/action records with other `CPIC` pairs. Exact duplicates show
their shared art identity, matching archive records and known users in the list
and source details. The catalog keeps the original archive/record and its own
usage status: a duplicate of used art can still show **Unused** when no direct
script reference was found for that copy. Shared artwork does not imply shared
inventory; select a named creature to edit its gear.

The JSON `source` stores these relationships as `identical_art_keys` and
`shared_art_creature_keys`, separately from direct `linked_creature_keys`.
`direct_script_reference_found` records whether that archive copy has a decoded
script reference. User names and descriptions remain editable. See
[the identified duplicate copies](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/npc-art-identification.md#identical-combat-art-in-other-archives)
for the five formerly unidentified entries.

The equipment editor labels each item **1H weapon**, **2H weapon**, **Ranged**,
**Shield**, or **Gear** from the original item data. Click an item's type button
to correct it. **Add item** adds one of the original's weapon, armor or shield
types, named for it; the game carries it, drops it after a fight and, for a
weapon, hits with it. **Other gear (art only)** adds a named item with no type,
which only changes the art. The **Weapon set** dropdown sits directly above the monster
image, with complete setups such as **Mace + Shield** and **Bow**.
Each one-handed weapon pairs with each available shield, and neither is offered
alone when both are present. Ranged and two-handed weapons are separate setups;
a lone one-handed weapon is offered alone when there is no shield. Each setup
swaps the existing monster preview to its own ready/action images. Changing
the dropdown does not change the monster's gear. A creature without a weapon setup has one
**Default** pair. Put
independently created PNGs at
`dev_tools/combat_sprite_catalog/art/<source-key>/<variant-id>/ready.png` and
`action.png`. The JSON's `variants` entries contain these relative paths.

### Replacement combat sprite art specification

For every bipedal monster generation/regeneration, follow the
[generation and review workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme). It supplies the mandatory
screen-right front three-quarter facing, raised melee ready guard, late-strike
action, loaded/released projectile poses, original pose guide, prompt preparation
and acceptance checks. The guide's user approval status is tracked separately.

- Export each ready and action image as a **128 x 128 pixel transparent PNG** in
  a **pixel art style**. This is the final game asset size; larger working images
  may be used while creating the art.
- Keep the character's scale and foot position consistent across ready/action
  poses and every weapon set for that monster. Draw the equipped weapon and
  shield for the selected set in both poses.
- Review the exported images at normal combat zoom as well as in the catalog.
  Each fixed-grid combat square represents 5 × 5 feet. Apparent foot-to-head
  heights should be 2–4 feet (0.4–0.8 square) for Small, using each saved
  `height_feet` target, a full 5 feet (one square) for Normal humanoids such as
  orcs, and about 1.7 squares for Tall
  when their saved footprint permits. The complete ready silhouette, including
  its weapon, stays inside the selected footprint. In action, only the moving
  attack weapon may cross that tile boundary; all pixels remain inside the PNG.
  The inspected original tactical icons are 24 x 24 pixels; the game fits their
  visible bounds to about 90% of a combat cell and draws exported art at the
  catalog's fixed scale. Detail must remain readable when the 128 x 128 image
  is displayed at combat size.

The generated monster set and its selection criteria are documented in
[replacement art inventory](README.md#dev_tools-combat_sprite_catalog-art-readme).

**Show new art when available** starts enabled; turn it off to inspect the
original art. A missing or invalid PNG falls
back to that monster's original pose, and the source label names the selected
set and missing pose. Replacing a PNG while the tool is open refreshes the
preview on its next update. Turn off **Show new art when available** to inspect
the original image and binding in the source label. This tool prepares and
previews art; it does not generate replacement images.
**Reload all artwork** beside the frame controls rereads both replacement PNGs
for every weapon set of the selected monster or NPC, then refreshes the visible
frame without changing its ready/action selection. The preview status below the
grid reports the number loaded and any missing or unreadable frames. It leaves
unsaved metadata edits in place and does not write art or JSON.

After removing a weapon or shield changes the selected set, the last replacement
art remains visible as **Previous new art** until art for the new set is created.
The fallback survives Save and a later launch, and the label warns that the
pictured gear may be outdated.

The **Character sprites** tab uses the game's `CharacterArt` compositor and
combat-body assignment catalog. Its controls fill the pane, following the
game's Combat appearance screen: step through 14 heads and the distinct body
looks with the arrow buttons, choose Short, Regular, or Large, then select a
Color 1 or Color 2 part and click a palette swatch. Weapon and shield choices
sit beside Head, Body, and Size. Ready and Action poses stay visible together.
The swatch control and palette values match character creation. Weapon and
shield combinations are available even when game rules would forbid equipping
them; missing art mappings display the existing unarmed fallback and a status
label.

### Close-ups

The **Close-ups** tab lists every close-up the original animates in the 3D
view: a `PIC1.DAX` to `PIC8.DAX` record that holds two or more frames on
screen, such as a monster that has come up to the party or a picture a script
shows. There are 74, one row per archive record, in archive and record order;
a row names any other records holding the identical picture. Type part of a
record or title into the filter to narrow the list.

The preview plays the selected close-up in a loop with its own timing, in the
3D view's 5:6 shape, as the game shows it. Each row has a **Title** and a
**Description**: a written account of the subject, its framing, setting,
colors and mood, then each held frame in order and how the loop reads.
**Save description** writes them to `closeups/json/<folder>.json`, where the
folder is named after the record (`pic2_dax_4` for `PIC2.DAX` record 4).
Unsaved edits stay while you switch rows.

New art for a close-up is drawn **only from its description**, never from the
original picture; that is how it replaces the original without copying it.
This tool does not draw it. Put the frames in `closeups/art/<folder>/`:
`frame_0.png`, `frame_1.png` and so on, one opaque **352 × 422** PNG (the 3D
view's 5:6 shape) for each frame the original holds on screen, in order. The
text under the preview lists the files and how long each is held; the new art
keeps the original's timing. **Show new animation** plays the new art as the
game will, or says why it cannot: a missing frame, an extra frame, or a frame
of another size. Turn it off to play the original again.

**Export to game** copies every art folder to [`asset-pack/closeups`](../replacement_art_creator/README.md#asset-pack-closeups-readme),
which the game reads; so does the headless `--export-to-game` mode. The game
plays a close-up's new art in its place unless the Options screen's **3D view
art** is Original, and shows the original for a close-up with no usable art.

After building, run the focused check with:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD godot --headless \
  --path dev_tools/combat_sprite_catalog/godot -- --catalog-check
```

It checks the complete displayed catalog, both monster poses, the unused and
name filters, and character ready/action previews across every weapon with shield.
It also checks the in-pane Head and Body buttons, color swatches, Large size,
and that the character pane has no scrolling selection panel. For every built-in
monster and combat-icon row, it also checks that saved descriptions have at
least 80 characters and saved wealth matches the decoded creature record. For
the Close-ups tab it checks that every listed close-up animates and has a saved
title and description, that any new art in `closeups/art` can be used and is
exported, that the Slums orc plays with the game's timing, and, on a temporary
folder, the toggle's messages, new art playing with the original's timing,
saving and export.

### Export to game

**Export to game** writes every saved record of a `MONnCHA` creature, and
every copy: its name, sprite size, humanoid height and equipment to
[`data/monsters`](README.md#data-monsters-readme), which the game ships, and each
weapon set's PNGs to `asset-pack/monsters`, the separate new art download,
in the folder of the same name. Unsaved edits are not exported. A record flagged for regeneration exports
its data but no art, and a set missing a 128 × 128 pose is left out. Records of
shared `CPIC` icons are not exported. The headless `--export-to-game` mode does
the same without the game files, and `--catalog-check` fails when the export is
out of date. So does `opengold_monster_export_check` in the game's ctest suite,
which needs neither the game files nor this tool's native library: after
changing the catalog's records or art, export and commit `data/monsters` and
`asset-pack/monsters` with them. The same export, button and checks cover the Close-ups tab's art and
[`asset-pack/closeups`](../replacement_art_creator/README.md#asset-pack-closeups-readme).

Run `--metadata-check` in place of `--catalog-check` to verify JSON persistence,
draft retention, paired one-handed setups, separate ranged and two-handed setups,
replacement preview, and original fallback.

<a id="combat-sprite-catalog"></a>
## Usage and workflow

The [Combat Sprite Catalog](README.md) is a standalone
Godot tool for inspecting original and replacement combat art. Its **Monsters
and NPCs** tab lists creature records and additional combat-icon pairs, shows
ready/action images alternating every second by default, and edits catalog
metadata. **Auto swap frames** turns the animation on or off. The manual frame
button pauses automatic swapping and switches to the other pose.
**Reload all artwork** beside those controls rereads every ready/action
replacement PNG for the selected monster or NPC, across its weapon sets, and
refreshes the displayed frame. It reports missing or unreadable files without
discarding unsaved metadata edits. The **Character sprites** tab previews
composed character bodies, weapons, shields, and colors. The **Close-ups** tab
plays every animated close-up of the 3D view beside a written description of
it, and plays the new art drawn only from that description in its place; see
[Close-ups](README.md#close-ups). The catalog loads
original game art locally; its replacement PNGs
are reviewed here but are not generated by the catalog.

From the repository root, launch it with:

```bash
./dev_tools/combat_sprite_catalog/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

The tool needs Pool of Radiance's files and finds them as the game does
([Technical architecture](../../docs/PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)). The optional folder,
like `OPENGOLD_GAME_DIR`, is looked in first. The launcher accepts `GODOT_BIN`
for a different Godot executable.
On Windows, run it from Git Bash.


<a id="combat-sprite-catalog-files-and-workflow"></a>
### Files and workflow

- [`json/`](json) has one saved record per monster, NPC, or extra icon. Records hold descriptions, source identity, equipment, wealth, regeneration flags, and image variants. **Save monster data** writes edited metadata here.
- The read-only **Monster ID** field shows the selected source key, weapon set, and frame. Click it to select the ID and copy with Command+C on macOS, Ctrl+C on Linux or Windows, or the context menu. A copied monster receives its own `CUSTOM:...` ID.
- **Sprite size (combat squares)** sits above the description in the monster editor. Choose **1 × 1**, **1 × 2 tall**, **2 × 1 wide**, **2 × 2**, or **3 × 3**, then press **Save monster data**. The selected `sprite_size` is stored in that record's JSON as `width_squares` and `height_squares`. **Unknown** stores `null` when a source cannot establish the size. Copied monsters inherit the chosen size and can change it independently.
- **Humanoid height** sits below Sprite size in the monster editor. Choose **Small**, **Normal**, **Tall**, or **N/A (non-humanoid)** and press **Save monster data**. JSON stores the choice as `humanoid_size`: `small`, `normal`, `tall`, or `na`. Copies inherit it and can change it independently.
- **Small humanoid art height (feet)** is an editable foot-to-head target beside the height tier. For Small records, JSON stores `height_feet` and a `height_reference` with the source range, link, and qualification. A copied monster inherits these fields. Other height tiers leave `height_feet` unset; this control does not change combat occupancy.
- [`art/`](art) holds replacement `ready.png` and `action.png` pairs under each source key and weapon-set variant. Missing pairs fall back to locally decoded original art. See the [art inventory](README.md#dev_tools-combat_sprite_catalog-art-readme).
- One-handed weapons pair with available shields; ranged and two-handed weapons have separate sets. A monster with a shield and a bow or crossbow also has each one-handed weapon alone, for after it takes the shield off to shoot. Include unready weapons when planning art. Each set needs its own reviewed ready/action pair.
- The [generation and review workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme) and [rules](generation/rules.txt) govern new sprite art. Keep body scale and planted foot/base coordinates fixed between frames; review the actual 128 x 128 images alternating in the catalog before clearing a regeneration flag. The [pose guide](README.md#dev_tools-combat_sprite_catalog-art-pose-guide-readme) covers the approved bipedal attack poses.
- For a bare-handed monster with arms, ask whether its action is a punch or a two-arm grab unless the user has already chosen for that exact sprite. A grab reaches down and right with both arms and open hands while the upper body lowers and leans toward the target. Humanoid shape and an inferred description do not decide the attack.
- [`closeups/`](closeups) holds the Close-ups tab's descriptions (`json/`, one per `PIC` record) and the new art drawn from them (`art/`, 352 × 422 frames), exported to `asset-pack/closeups`.
- [`godot/`](godot) contains the standalone UI and workflow script; [`native/`](native) contains its Godot extension.

The [tool README](README.md) describes original-art
bindings, metadata editing, character previews, and the `--catalog-check` and
`--metadata-check` commands. The generation workflow documents its separate
`prepare`, `check`, and `accept` commands and visual acceptance requirements.


<a id="combat-sprite-catalog-how-sprite-sizes-were-assigned"></a>
### How sprite sizes were assigned

The catalog reads the game's current combat-icon binding and both original poses.
The game's [CPIC decoder](../../src/OpenGold.Formats/src/formats.cpp) preserves
each image's pixel width and height; assembled character icons use the game's
24 × 24 character compositor. One combat-art square is 24 × 24 original pixels.
The larger dimension of the two poses determines the initial dropdown choice:
24 × 24 → 1 × 1; 24 × 48 → 1 × 2 tall; 48 × 24 → 2 × 1 wide; and 48 × 48 →
2 × 2. The saved choice is editable and is not overwritten on load.

All 199 current monster, NPC, and extra-icon records had a decodable ready/action
pair: 158 are 1 × 1, 20 are 1 × 2 tall, 19 are 2 × 1 wide, and 2 are 2 × 2.
There are no records whose **displayed source sprite dimensions** could not be
determined. Some creature-to-icon matches are labeled candidate or shared in
the catalog, so those sizes describe the currently displayed icon rather than
proving a unique historical icon for the creature.

The saved footprint must match the **decoded game art**, including both poses.
The 199 current records have the same distribution as the source-icon audit
above. In particular, ogres, trolls, ettins, efreeti, minotaurs, hill giants,
and fire giants use 24 × 48 art and therefore have a 1 × 2 sprite footprint.
Tyranthraxus and the wyvern use 48 × 48 art and have a 2 × 2 footprint. Do not
convert SRD Large/Huge creature spaces into sprite dimensions: those rules
describe controlled ground area, not the source image's width and height.

The game's [battlefield renderer](../../src/OpenGoldBox/godot/scenes/combat_battlefield.gd)
fits an original monster icon inside the squares the creature fills, and draws
[exported art](README.md#data-monsters-readme) at the catalog's fixed scale,
which uses the saved footprint for non-humanoids, standing on the bottom edge
of those squares. The dropdown records the **game-art sprite footprint** for
art preparation. The squares a creature fills in a fight come from byte 108 of
its original record, which gives the same shape as its art
([FOOT-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)). Run the read-only
[source-size audit](godot/scripts/source_size_audit.gd)
after changing footprint JSON; it checks every saved size against both decoded
original poses and fails if any record disagrees:

```bash
OPENGOLD_GAME_DIR="$HOME/POOLRAD" /Applications/Godot_mono.app/Contents/MacOS/Godot \
  --headless --path dev_tools/combat_sprite_catalog/godot \
  --script res://scripts/source_size_audit.gd
```


<a id="combat-sprite-catalog-fixed-combat-square-preview"></a>
### Fixed combat-square preview

The monster/NPC preview has a permanent **3 × 3 dotted grid**. Each square is
128 logical pixels; its origin, cell boundaries and bottom ground line stay at
the same coordinates when switching records, weapon sets, and ready/action
poses. The selected `sprite_size` shades a footprint starting at the lower-left
square. The art is centered over that footprint and registered by the ready
frame's planted-foot/base row. The same scale and base anchor are used for the
action frame, so a badly registered pair visibly jumps instead of being
recentered independently. The tool window is 1600 × 1000 to retain the grid,
editor and source details together.

Replacement PNGs use one scale per height tier, never a fit-to-image transform:
Small 1.0, Normal 1.45, Tall 2.1. Non-humanoids use the larger side of the saved
footprint as their canvas scale. Original icons use their source pixel dimensions
at 24 pixels per square, with Small originals reduced to 70% for the height
comparison. These are **canvas display scales**, not assertions that every old
painting already has the right body height. The tool reports when opaque pixels
fall outside the selected footprint; correct the art or its intended footprint
instead of silently shrinking a frame. Changing a dropdown immediately updates
the preview, but saving is still required to write the JSON.

Run the read-only [art-fit audit](godot/scripts/art_fit_audit.gd)
to list every installed replacement pose that crosses its selected footprint:

```bash
OPENGOLD_GAME_DIR="$HOME/POOLRAD" /Applications/Godot_mono.app/Contents/MacOS/Godot \
  --headless --path dev_tools/combat_sprite_catalog/godot \
  --script res://scripts/art_fit_audit.gd
```

The audit counts both poses of every weapon-set variant, reports missing
replacement poses that currently fall back to original art, and lists each
installed pose that crosses its selected footprint. The resulting list is an
art-correction queue, not an animation approval or a reason to recenter either
frame.


<a id="combat-sprite-catalog-humanoid-height-and-art-consistency"></a>
### Humanoid height and art consistency

`humanoid_size` is a **visual height tier**, separate from `sprite_size` and
from the SRD creature-type tag. The [SRD 5.2.1 creature-size rules](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf)
name Tiny, Small, Medium, Large, Huge, and Gargantuan; the catalog's simpler
Small/Normal/Tall choices group these for art direction. A goblin or kobold is
Small, human-scale figures are Normal, and an ogre or hill giant is Tall.
This includes humanoid-shaped creatures even when the current SRD calls their
game type Fey, Dragon, Giant, Undead, or another type. Non-humanoid body plans
use N/A. The tiers do not change tactical occupancy or creature rules.

The initial values for the 199 saved records are 14 Small, 143 Normal, 18 Tall,
and 24 N/A. Comparable SRD stat blocks or species entries informed the values
where available. Named Pool of Radiance characters, Quicklings, the giant
skeleton, and forms without exact SRD matches use the catalog description and
currently bound art as visual evidence. Tyranthraxus's dragon-form icon is N/A;
its separate humanoid-form icon is Normal. These are editable art-direction
choices rather than inferred rule statistics.

All 14 saved Small-tier records were checked by name. The chosen heights are
individual **art targets**, not exact measurements supplied by the game or SRD:

| Creature | Records | Published range or basis | Regular art height | Leader art height |
| --- | ---: | --- | ---: | ---: |
| Goblin | 5 | 3–4 ft in *Volo's Guide to Monsters* [race data reproduced on D&D Beyond](https://www.dndbeyond.com/forums/d-d-beyond-general/bugs-support/37376-attempting-to-select-goblin-as-a-races-causes-a) | 3.5 ft | 4 ft |
| Kobold | 8 | 2–3 ft in *Volo's Guide to Monsters* [quoted on D&D Beyond](https://www.dndbeyond.com/forums/dungeons-dragons-discussion/rules-game-mechanics/8948-kobolds) | 2.5 ft | 3 ft |
| Quickling | 1 | [Current D&D listing](https://www.dndbeyond.com/monsters?filter-search=&filter-type=3&filter-type=8&page=3&sort=cr) calls it a Tiny Fey but supplies no height in feet; 2 ft is an estimate for this older game's humanoid-shaped sprite | 2 ft | — |

The [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf)
marks its goblin and kobold monsters Small but gives no individual foot height.
Its Small species examples vary: halflings are about 2–3 feet, gnomes about
3–4 feet, and Small humans about 2–4 feet. That is why the tier allows 2–4 feet
while the saved species ranges and art targets are more specific. The Quickling
is included here because its existing catalog **visual** tier is Small; its
current D&D creature type and size are Fey and Tiny, respectively.

For humanoid art, measure apparent body height from planted feet to the head,
without counting weapons, raised arms, horns, or effects. Small figures must
read shorter than Normal figures, and Tall figures taller; specifically,
goblins < human-scale fighters < hill giants. Keep the same body height and
planted-foot coordinates in ready/action frames and every weapon set for a
creature. The [generation rules](generation/rules.txt)
carry the saved tier into each prompt, and the review checklist requires a
visual height comparison. Each fixed-grid combat square represents **5 × 5
feet**. The visual targets measured foot to head are **2–4 feet** (0.4–0.8
square) for Small, using the record's `height_feet`; a **full 5 feet** (one
square) for Normal humanoids including orcs; and about **1.7 squares** for Tall
when the saved footprint permits.
Orcs rendered at 3–4 feet are too short. The height target measures only the
body, not a weapon or raised arm. A raised ready weapon may extend above the
selected footprint and render over the combat sprite in the square above; it
must stay within the side and bottom boundaries. In action, the moving attack
weapon may cross a dotted tile boundary. The body, feet, shield, and other gear
remain inside the footprint in both poses.
Every visible pixel stays inside the 128 × 128 PNG canvas. Existing PNGs are
not automatically resized or treated as correct merely because their canvas
is 128 × 128.

For every named leader, compare its body against the regular creature of the
same kind in the same game archive (and against other regular records of that
kind when the archive has more than one). The leader must read as **a little
larger and more imposing**, never smaller: aim for a modest increase in
foot-to-head height and body mass while retaining the same humanoid height tier.
Distinctive clothing and gear may reinforce the rank, but a larger weapon,
helmet, horns, or raised arm cannot substitute for a larger body. Check both
ready and action poses and **every weapon set** at the fixed catalog zoom.
Preserve the game-derived `sprite_size` and keep the body inside its footprint.
Do not shrink a correctly sized 5-foot Normal creature to make a taller leader
fit. If that footprint cannot contain both the required Normal body height and
a taller leader, flag the conflict for review before generating either pair.


<a id="combat-sprite-catalog-lessons-from-localized-art-corrections"></a>
### Lessons from localized art corrections

<a id="combat-sprite-catalog-thrown-object-release-check"></a>
#### Thrown-object release check

For a boulder, javelin, or other thrown object, identify the actual throwing
arm in ready by following the object to its hand, wrist, elbow, and shoulder.
On a separate planning copy, mark that arm and its intended screen-right
follow-through. In action, the **same** arm must end with an empty hand extended
past the torso toward screen right; the other arm pointing right does not
count. Keep the planted feet and body scale registered. Review the final two
PNG files at combat size and alternating in the catalog, and write the arm
identity and observed release path into the hash-bound `review.json` notes.
Reject and regenerate any frame where the throwing hand drops or the arm's
connection is ambiguous. The [generation workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme)
contains the full gate and prompt rules.

The MON1CHA.DAX:7 longsword revision exposed review failures that the normal
PNG file check could not catch. Translate a request into the exact record,
weapon set, frames, and visible acceptance criterion before editing. A longsword
must read as a full sword in **both** ready and action; do not accept a dagger or
short sword silhouette merely because the saved equipment says `Longsword`.

Keep a narrow weapon fix narrow. Preserve the accepted figure, shield, body
height, planted feet, and other weapon sets. An alpha mask must actually erase
pixels to transparency; painting black or disabling alpha can leave opaque
rectangles and wedges. Review the **final saved PNGs** on light, dark, and
contrasting backgrounds, at 128 × 128 combat size and enlarged, then alternate
them in the catalog. Check the blade, hand connection, transparency, foot anchor,
and in-place motion. A file check is necessary but cannot prove visual quality.

Record visual approval only for the exact hashes inspected. If the catalog
shows older art, verify its selected record, weapon set, loaded paths, and
hashes and refresh the preview; do not treat a cached view as proof about the
saved files. Follow the [generation and review workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme)
before installing a corrected pair or clearing a regeneration flag.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#combat-sprite-catalog).

## Consolidated topics

- [Additional combat heads](#art-heads-readme)
- [Additional portrait heads](#data-art-portraits-readme)
- [Companions](#data-companions-readme)
- [Encounter data](#data-encounters-readme)
- [Exported monsters](#data-monsters-readme)
- [Claude handoff: combat sprite work outside `dev_tools/`](#dev_tools-claude_combat_sprite_work)
- [Replacement monster combat sprites](#dev_tools-combat_sprite_catalog-art-readme)
- [MON4CHA.DAX:23 female vampire natural-attack pair](#dev_tools-combat_sprite_catalog-art-mon4cha_dax_23-default-readme)
- [Bipedal pose guide](#dev_tools-combat_sprite_catalog-art-pose-guide-readme)
- [Monster combat sprite generation and review](#dev_tools-combat_sprite_catalog-generation-readme)
- [MON4CHA.DAX:22/default both-arm reach candidate](#dev_tools-combat_sprite_catalog-review_candidates-mon4cha_dax_22-default-readme)
- [Creature edits: from the editor to the game](#dev_tools-docs-creature-edits-import)
- [Creature Stats Editor: interface with the game](#dev_tools-docs-creature-stats-editor-interface)
- [Creature Stats Editor: requirements](#dev_tools-docs-creature-stats-editor-requirements)
- [Creature Stats Editor](#dev_tools-docs-creature-stats-editor)
- [Humanoid combat sprite height audit](#dev_tools-docs-humanoid-height-audit)
- [Codex: combat sprite work](#docs-codex_combat_sprite_work)
- [Combat artwork assignments](#docs-combat-body-assignments)
- [Combat sprite scale demo](#docs-sprite-demo)
- [Character portraits](#asset-pack-portraits-readme)
- [Shop and temple portraits](#asset-pack-portraits-shops-readme)


<a id="art-heads-readme"></a>
## Additional combat heads

Paths in this imported section are relative to `art/heads/` at the repository root.

Ten original head designs for Tieflings, Goliaths, Gnomes, Dragonborn, and Orcs.
Each transparent source sheet contains two right-facing heads, ordered left to
right. These are combat head components, separate from the chest-up artwork in
`asset-pack/portraits`.

<a id="art-heads-readme-source-artwork"></a>
### Source artwork

| Species | Source sheet | Left design | Right design |
| --- | --- | --- | --- |
| Tiefling | [tiefling.png](../../art/heads/sources/tiefling.png) | `tiefling-01`: upright horns | `tiefling-02`: swept horn |
| Goliath | [goliath.png](../../art/heads/sources/goliath.png) | `goliath-01`: diagonal temple marking | `goliath-02`: brow and cheek markings |
| Gnome | [gnome.png](../../art/heads/sources/gnome.png) | `gnome-01`: swept hair | `gnome-02`: short beard |
| Dragonborn | [dragonborn.png](../../art/heads/sources/dragonborn.png) | `dragonborn-01`: swept crest | `dragonborn-02`: blunt horn and longer snout |
| Orc | [orc.png](../../art/heads/sources/orc.png) | `orc-01`: topknot | `orc-02`: shaved scalp and marking |

These identifiers name artwork variants; they are not assigned game record IDs.
The source PNGs preserve the generator's original resolution and alpha.

<a id="art-heads-readme-native-exports"></a>
### Native exports

There are **40 indexed PNG components** in this directory: ten designs, each
with tall/short and ready/action versions. For example,
`goliath-01-tall-ready.png` is a 24 × 8 head overlay. The corresponding action
head has identical pixels; the body provides the change of pose.

[review.png](../../art/heads/review.png) shows all twenty design/size combinations at 10× and
1×. It contains only the new head artwork. The checkerboard belongs to the
review sheet; each component has real transparency.

[heads.json](../../art/heads/heads.json) is the editable source for the final native pixels.
It records source crop bounds, component offsets, filenames, semantic pixel
rows, and default feature/skin colors. Crop bounds use exclusive right/bottom
edges. Pixel rows use `.` for transparency, `f` for features, `#` for black, and
`s` for skin. The exporter places these rows at their cataloged offsets inside
the component canvas.

The game does not yet register or load these additional combat heads. These
exports provide assets and metadata for that integration. When reading the PNGs
for customization, retain their palette **indices**, not just their preview RGB
values. PNG index 8 is black even though character-color choice 8 is dark gray.
The catalog's default colors are character-color choices, separately from the
semantic indices in the images. Dragonborn crest previews use the existing
dark-gray color choice; the generated source used a darker green outside that
palette.

<a id="art-heads-readme-native-component-constraints"></a>
### Native component constraints

- Each design has components for both short and tall bodies, with ready and action
  variants. The existing composer overlays nonzero head pixels onto the top
  rows of a 24 × 24 body.
- Tall head canvases are **24 × 8 pixels**; short head canvases are **24 × 10
  pixels**. Preserve the neck position and transparent canvas padding.
- **Goliath heads must be the same native size as human heads.** The inspected
  human reference has a 5 × 6 visible footprint at `(10, 2)` on the tall canvas
  and a 7 × 5 footprint at `(9, 5)` on the short canvas. Coordinates are
  zero-based; both footprints reach their canvas's bottom edge. Do not enlarge
  the Goliath head asset because the character is taller.
- Horns, ears, and crests must fit within the component canvas. Check the tiny
  silhouettes after reduction; generated pixel-art styling does not guarantee
  a uniform native pixel grid.
- Preserve semantic combat indices: `0` is transparent, `8` is opaque black,
  `4` is the head's Color-1 region, and `12` is its Color-2 region. Hair, horns,
  or facial markings belong to the feature region; skin belongs to the skin
  region. Do not collapse black outlines into transparency or use body-region
  indices for head shading.
- All components end with skin at canvas columns 11 and 12, aligning the neck
  with the existing body components.
- Keep head placement stable between ready and action poses. The inspected
  original head pairs use identical pixels for these poses; the body supplies
  the action animation.

The native asset dimensions above are separate from the game's approved
[whole-sprite Goliath rendering](../../docs/PROJECT-REFERENCE.md#docs-tech-goliath-combat-sprites-and-draw-order).
The composer and color-region mapping are in
[`character_art.cpp`](../../src/OpenGold.Core/src/character_art.cpp); the combat
image format is documented in [Pool of Radiance EGA encounter and combat images](../../docs/PROJECT-REFERENCE.md#docs-graphics-format).

<a id="art-heads-readme-provenance-and-checks"></a>
### Provenance and checks

Created on 2026-09-18 using the built-in image generator, one call per species
source sheet. [prompts.json](../../art/heads/prompts.json) records the exact prompts. No original
game images were supplied as generation inputs or copied into this directory.

All five PNGs were visually inspected. Their PNG chunk checksums, decoded pixel
data lengths, RGBA format, and actual transparent and opaque pixels were
verified.

Native preparation used Python/Pillow with user approval: split and crop the
two source heads, reduce with nearest-neighbor sampling, map to semantic
colors, then adjust individual pixels for readable species silhouettes, eyes,
horns, markings, and neck joins. The reviewed rows in `heads.json` preserve
these final adjustments; regeneration does not require another model call.

All 40 exports passed dimension, palette, transparency, neck-alignment,
Goliath human-size, design-uniqueness, and ready/action consistency checks.
All twenty design/size combinations were visually checked as individual
heads and composed with original bodies 0 and 31 in both ready/action poses.
The body-composition review is local only at
`../../user-data/head-review/body-composition.png`; it is not distributed.

<a id="art-heads-readme-reproduce-and-verify"></a>
### Reproduce and verify

`export.py` is an offline asset utility, requiring Pillow 10.1 or newer; it is
not part of the game runtime. With Pillow available in your Python environment,
run from the repository root:

```bash
python3 art/heads/export.py --check
```

To regenerate the 40 component PNGs and the review sheet from `heads.json`, run
the same command without `--check`. This intentionally replaces these derived
exports and leaves the generator's source sheets untouched. Native preparation
was performed with Pillow 12.3.0.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/art/heads/README.md).

<a id="data-art-portraits-readme"></a>
## Additional portrait heads

Paths in this section are relative to `data/art/portraits/` at the repository root.

Ten new portrait heads inspired by the DOS Pool of Radiance portraits,
generated with the built-in image generation tool. Each PNG contains one adult
head on a black background, facing slightly right, without a body or costume.

| Species | Man | Woman |
| --- | --- | --- |
| Gnome | [Portrait](../../data/art/portraits/gnome-male.png) | [Portrait](../../data/art/portraits/gnome-female.png) |
| Orc | [Portrait](../../data/art/portraits/orc-male.png) | [Portrait](../../data/art/portraits/orc-female.png) |
| Goliath | [Portrait](../../data/art/portraits/goliath-male.png) | [Portrait](../../data/art/portraits/goliath-female.png) |
| Tiefling | [Portrait](../../data/art/portraits/tiefling-male.png) | [Portrait](../../data/art/portraits/tiefling-female.png) |
| Dragonborn | [Portrait](../../data/art/portraits/dragonborn-male.png) | [Portrait](../../data/art/portraits/dragonborn-female.png) |

The Goliath pair now uses slate-blue skin, russet-brown markings and amber
eyes. The color revision preserves their faces and framing; its edit prompts
are recorded alongside the original generation prompts.

The male Orc, Goliath, Tiefling and Dragonborn were subsequently edited with
the built-in image generation tool to straighten their necks and provide flat
bases. The Orc's full chin now has neck space below it before the armor join;
its former runtime crop has been removed. The exact edit prompts are recorded
in [neck-revision-prompts.json](../../data/art/portraits/neck-revision-prompts.json). These four updated
PNGs replace the previous versions at the same paths and retain their IDs.

These enlarged source PNGs are now used by the native character creator.
The game build copies them into `src/OpenGoldBox/godot/bin/portraits/`, and Godot
imports those copies as resources. At load time, native code fits each
head into the 88 x 40 panel with nearest-neighbor sampling and trims it at a
measured neck baseline. When a body is selected, native composition aligns the
head to its neck opening and fits the lowest neck rows to its width. Faces and
horns retain their horizontal proportions. The source PNGs stay intact. Their
approved colors are retained; they are not restricted to exactly sixteen EGA colors.

The portrait dropdown and head arrows include all ten new heads alongside the
original game's heads. Race/gender choices suggest a matching head until the
player makes a manual selection. See [Character creation](../../docs/PROJECT-REFERENCE.md#docs-character-creation).

The original portraits were used only as a local style/framing reference and
are not included here. [prompts.json](../../data/art/portraits/prompts.json) preserves the exact prompt
for each image. The PNGs preserve the generation outputs without resampling.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/art/portraits/README.md).

<a id="data-companions-readme"></a>
## Companions

The original's NPCs who join the party through `ADD NPC`, as SRD characters.
The game reads `companions.json`. Edits made in the
[Creature Stats Editor](README.md#dev_tools-docs-creature-stats-editor-requirements)
reach it through `opengold_import_edits`
([guide](README.md#dev_tools-docs-creature-edits-import),
[interface](README.md#dev_tools-docs-creature-stats-editor-interface)).

Format `opengold-companions-v1`; one entry per companion:

- `bank` and `record`: the `MONnCHA.DAX` record `ADD NPC` names. A record has
  one companion at most.
- `name`, `race`, `gender`, `class`, `alignment` and `background`: the
  character creation rules' keys, such as `human`, `fighter`, `lawful_good` and
  `soldier`.
- `rolled`: the six scores rolled, 3 to 18, from Strength to Charisma, before
  the background's increase.
- `background_increase`: the abilities the background raises by 2
  (`plus_two`) and by 1 (`plus_one`).
- `level`: 1 to 15. The companion is made at level 1 and reaches it with the
  rules' default choice at each level, as the scores in each `note` assume.
- `items`: added in order after advancing; each a `key`, a `name`, a
  `quantity` (1 when left out) and the original's item type
  (`original_type`) where it has one. The companion joins with them on.
- `spells`: may be left out. The cantrips and level-1 spells a caster has when
  it is made, by the rules' spell keys; a choice the list leaves short takes
  the rules' first other options. Each later level chooses its own, so a
  caster who joins at level 1 needs the list to have any (New Phlan's
  Acolyte).
- `race` and `gender` may be omitted for a generated companion. The campaign
  chooses from the creation rules' candidates compatible with its class. Supplied
  values are retained; editor previews use the first compatible candidate.
- `note`: where the values come from.

The game builds a companion when a script adds the NPC. A companion who has
joined is the character in the save; a change applies to the next one who
joins.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/companions/README.md).

<a id="data-encounters-readme"></a>
## Encounter data

The game reads these files. Edits made in the
[Creature Stats Editor](README.md#dev_tools-docs-creature-stats-editor-requirements)
reach them through `opengold_import_edits`
([guide](README.md#dev_tools-docs-creature-edits-import),
[interface](README.md#dev_tools-docs-creature-stats-editor-interface)). They hold
OpenGoldBox's own values and references to the original's records, never
copies of those records, which stay in the player's install.

<a id="data-encounters-readme-conversionsjson"></a>
### conversions.json

What each area's original creature records fight as. Format
`opengold-conversions-v1`; one entry per area:

- `scripts`: the area scripts the entry is for. Valjevo Castle's four scripts
  (3, 4, 5 and 7) share one entry. A script is in one entry at most, and each
  is an area of the game's area table in the entry's bank, or New Phlan's own
  script 0 in bank 3 ([fights in New Phlan](../../docs/CAMPAIGN-GUIDE.md#phlan-fights-in-new-phlan)).
- `bank`: the `MONnCHA.DAX` archive the records are in.
- `name`, and `audit`, where the area's audit is recorded, if it has one. The
  audits are frozen historical records, linked from the `docs-audits-*` sections
  of [the project reference](../../docs/PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance).
- `creatures`: for each `record`, its `combat.rules` stat line
  (`definition`), the XP that sizes the fight (`fit_xp`) and the experience it
  awards (`award_xp`), each a whole number up to 1,000,000. A record appears
  once per entry.

A map holds its own script's creatures and those of the scripts that share it
(the castle's quarters, and the old town's map that the castle's script 5 also
loads); a record keeps its first conversion. A record the scripts load that has
no entry stops the game ("Encounter needs an explicit supported creature
conversion"). The Slums creatures' experience follows
[Exploration and encounter conversion](../../docs/CAMPAIGN-GUIDE.md#expedition); the set-encounter creatures added
later and Kuto's Well award each stat block's XP, a leader double
([Kuto's Well audit (2026-10-08)](../../docs/PROJECT-REFERENCE.md#docs-audits-kutos-well)).

<a id="data-encounters-readme-overridesjson"></a>
### overrides.json

What a script's `LOAD MONSTER` loads instead of the original's. Optional:
without the file every fight is the original's. Format
`opengold-encounter-overrides-v1`; one entry per instruction:

```json
{"site": "ECL5.DAX:7:0xA60D", "original": {"record": 85, "count": 12},
 "count": 6, "reason": "Why, also written to docs/PROJECT-REFERENCE.md"}
```

- `site`: the script's archive, its record and the instruction's address in
  hex, as `opengold_scripts --inspect GAME_DIR ECL5.DAX 7` lists it.
- `original`: the record and count the instruction loads. The game checks them
  against the player's script when it loads, and refuses an override at an
  instruction that is not a `LOAD MONSTER` of them. An instruction that reads
  its record or count from the script's variables, as table-rolled fights do,
  cannot be overridden.
- `record`, `count` and `icon`: what the instruction loads now; one left out
  stays the original's. The record must be converted on every map its script
  loads. A changed record keeps the instruction's icon unless `icon` names
  another; a creature with art in `data/monsters` shows that art either way.
- The count is still sized to the party, as the original's is: it is the most
  the party can meet.
- `reason`: why, in one line.

<a id="data-encounters-readme-chancesjson"></a>
### chances.json

The numbers an original script sets a wandering encounter's chance with, read
in place of the original's. Optional: without the file every chance is the
original's. Format `opengold-encounter-chances-v1`; one entry per number:

```json
{"site": "ECL2.DAX:20:0x9B60", "operand": 1, "original": 12, "value": 13,
 "reason": "Fewer street groups"}
```

- `site` and `operand` (0 or 1): the instruction and the number's place in it.
  It must be a `RANDOM`'s range (operand 0), either side of a `COMPARE`, or the
  value of a `SAVE` into the rest check's interval (0x6DD2) or chance in
  percent (0x6DD3).
- `original`: the number the player's script holds there, checked when the
  game loads; `value`: the new one, 0 to 255.
- The script's bytes, which saves keep, stay the original's: the game reads the
  new number as it decodes the instruction.

Which numbers make up each area's chance is in the
[interface](README.md#dev_tools-docs-creature-stats-editor-interface-6-wandering-encounter-chances-chancesjson).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/encounters/README.md).

<a id="data-monsters-readme"></a>
## Exported monsters

The [Combat Sprite Catalog](README.md)
writes these folders with **Export to game** or `--export-to-game`; the game
reads them and nothing in `dev_tools/` ([#274](https://github.com/stdarg/OpenGoldBox/issues/274)).
Each folder is one creature, named like its catalog record (`mon2cha_dax_4` is
`MON2CHA.DAX` record 4, `custom_...` a copy the catalog made). It holds
`monster.json`. Each weapon set with reviewed art has its `ready.png` and
`action.png`, 128 × 128 pixels, in the new art download, in the folder of the
same name under its `monsters/` (`asset-pack/monsters` in the repository);
the paths in `monster.json` are relative to that folder. Without the new art a
creature keeps its name, gear and size and shows its original combat icon.

`monster.json` gives the creature's original record, its name, its sprite
size and humanoid height, its equipment and its weapon sets:

- **Name.** A creature the game stages fights and is logged under this name.
- **Art.** The game shows the weapon set of what the creature readies (an
  archer's bow), alternating its ready and action poses, at the catalog's
  fixed scale with both poses' feet on the square. Once it attacks, it shows
  the set it attacks with and keeps it until its next attack: a melee attack
  shows its melee weapon's set, with its readied shield where a set has it,
  and a shot or throw its ranged weapon's. A creature whose art has no set for
  the attack keeps the set it shows. A creature without art here keeps its
  original combat icon, with the icon's action pose. So does a creature whose
  folder the game cannot use (a `monster.json` it cannot read, a pose missing
  or not 128 × 128): the game's log names the file, and the other creatures
  load as usual.
- **Equipment.** Each original item names its `MONnITM` slot
  (`source_index`); one the catalog left out is not carried into a fight and
  is not left behind after it. Gear added in the catalog has `source_index`
  -1. With an original item type (`source_type`) it is left behind as a plain
  item of that type, copied from New Phlan's shop lists (a type they lack is
  not); without one it only picks the art.
- **Weapons.** A creature drawn at a humanoid height hits with the weapon it
  holds, original or added: its readied melee weapon (else its first), and its
  readied ranged weapon (else its first). The weapon's dice and damage type
  replace its stat block's; the stat block keeps its bonuses. Without a ranged
  weapon it cannot shoot or throw, unless its stat block's ranged attack is no
  carried weapon (`innate_ranged` in
  [combat.rules](../../data/rules/srd-5.2.1/combat.rules): a spell or a thrown rock).
  One holding its readied shield spends its Action taking it off before it shoots
  a weapon that needs both hands, and has 2 lower Armor Class with it off. Its melee
  weapon then shows from the set without the shield, `<weapon>__one_hand`, where
  the art has one.
- **Forms.** Wild Shape's and Polymorph's Beast forms and summoned creatures
  wear the art of the creature drawn with their original icon (a Wolf form,
  `mon4cha_dax_106`'s).
- **Copies** keep their own name, gear and art; no encounter places them yet.
- **Original art.** With Combat art set to Original (Options, Interface), a
  fight shows each creature's original icon instead; names, gear and weapons
  stay as exported.

A record flagged for regeneration exports its data but no art. Do not edit
these files; change the catalog and export again. The catalog's
`--catalog-check` fails when this folder is out of date, and
`opengold_monster_bundle_tests` reads it as the game does. Every image here
is new art; none is copied from the original game.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/monsters/README.md).

<a id="dev_tools-claude_combat_sprite_work"></a>
## Claude handoff: combat sprite work outside `dev_tools/`

**Historical handoff, checked against the repository on 2026-12-11.** The original
task order and ownership boundaries below remain a record of that assignment;
they do not authorize restarting completed work. `MON5CHA.DAX:55` is exported,
its regeneration flag is clear, and the current `art_pending` set contains only
`MON6CHA.DAX:101`. The MON2 boulder-action correction described below is also
installed: the catalog and exported action hashes both match the recorded hash.
Use the current [generation workflow](#dev_tools-combat_sprite_catalog-generation-readme)
for a newly authorized art task.

Read `dev_tools/combat_sprite_catalog/README.md` for the complete task order, monster IDs,
approval gates, export procedure, and checks. This file assigns only the work
outside `dev_tools/` to Claude. Codex owns catalog JSON, replacement art, and
art review inside `dev_tools/`. Coordinate one monster at a time; do not export
or change tests until the user has approved the exact final ready/action PNGs
for every required set on that monster.

<a id="dev_tools-claude_combat_sprite_work-per-monster-delivery"></a>
### Per-monster delivery

After Codex has finished review and the user has approved the exact images:

1. Confirm the approved catalog state is present, including the appropriate
   regeneration flag state and all required pairs. Use the export script in
   `dev_tools/combat_sprite_catalog/README.md` to write `data/monsters`. Do not hand-edit
   exported monster data, and do not use the catalog's `--export-to-game` flag.
2. Check `git status --short data/monsters`. Only the current monster's folder
   may change. Stop and report any other changed monster folder.
3. For `MON5CHA.DAX:55`, remove that ID from `art_pending` in
   `tests/monster_bundle_tests.cpp`. For `MON6CHA.DAX:101`, remove that ID.
   Do not change this set for `MON6CHA.DAX:48`, `MON5CHA.DAX:56`, or any of the
   shield-off pairs. Never add an ID merely to make the test pass.
4. Run the targeted checks and full suite specified in the source handoff on
   the integrated catalog, art, export, and test changes. Keep the current
   monster's work in one commit and push it before starting the next monster,
   as directed there. Report the commit, test results, and any limitation.

The `art_pending` line at the original 2026-11-02 handoff was:

```cpp
const std::set<std::string> art_pending{"MON5CHA.DAX:55", "MON6CHA.DAX:101"};
```

Recheck it when taking over; other sessions may have changed it. Do not edit
other C++, rules, `combat.rules`, scenes, or other monsters for this handoff.

<a id="dev_tools-claude_combat_sprite_work-game-behavior-check"></a>
### Game behavior check

For the first shield-off pair delivered in task 5, fight that monster in the
game, let it remove its shield for a bow or crossbow attack, then have it strike
in melee. Report which sprite appeared. This check belongs with Claude because
it exercises the game outside `dev_tools/`. Any game-code fix discovered by the
check is a separate task requiring user authorization.

<a id="dev_tools-claude_combat_sprite_work-mon2-hill-giant-boulder-action-correction"></a>
### MON2 Hill Giant Boulder action correction

The user identified `MON2CHA.DAX:55/item_000__ranged/action.png` as an incorrect
drop pose and requested the throwing action used by `MON5CHA.DAX:55`. Codex's
catalog art correction changes only the MON2 ranged action and its review
metadata; the MON2 ready image and Club set remain unchanged. The original handoff asked Claude to integrate
`codex/mon2-hill-boulder-throw`, export `MON2CHA.DAX:55`, and verify the exported
action. That export is present on `main`; this is no longer a branch to merge.
The corrected
action SHA-256 is
`18d57fb90c604f6f9f2d4a4024a65d8d6240d9c46b420caaa2d7accc41554542`.
Do not change `art_pending` for this correction. Keep
`MON5CHA.DAX:55`'s separate regeneration flag until its own review and user
approval are complete.

<a id="dev_tools-claude_combat_sprite_work-coordination-boundary"></a>
### Coordination boundary

Codex can prepare and review art entirely in `dev_tools/`. Claude handles
`data/monsters`, `tests/monster_bundle_tests.cpp`, game verification, and the
integrated commit, checks, and push for each approved monster. Keep the source
handoff's task order: Hill Giant, 5th Lvl Fighter, Dwarven Fighter, Fire Giant,
then the 18 shield bearers. If export or tests fail for a reason outside this
boundary, report it rather than changing unrelated code.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/CLAUDE_COMBAT_SPRITE_WORK.md).

<a id="dev_tools-combat_sprite_catalog-art-readme"></a>
## Replacement monster combat sprites

**For new generation/regeneration:** follow the
[generation and review workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme). Its bipedal facing and
pose requirements supersede this historical generation summary. Existing images
have not been certified against the new specification. The new original
[pose guide](README.md#dev_tools-combat_sprite_catalog-art-pose-guide-readme) was approved by the user on 2026-10-17.

This set contains 128 x 128 transparent pixel-art PNGs for the **72 referenced
monster records** in the local Pool of Radiance catalog: **81 complete weapon
sets**, each with `ready.png` and `action.png` (162 images). The paths match the
`variants` entries in `../json/*.json`, so the Combat Sprite Catalog loads them
automatically when **Show new art when available** is enabled.

The selection excludes records with no decoded game reference, human and named
NPC records, and unidentified `CPIC` image pairs. The original character data
sets its NPC flag on all named monster records, so selection used creature type
and names, including the Hobgoblin and Lizardman records whose type field is
zero. NPC art remains for a later pass.

The artwork was made with Codex's built-in image generator from the monster
name, editable text description, and the selected equipment set in the catalog
JSON. No original game image was supplied as a visual reference. For each set,
the action pose uses its newly generated ready pose as a reference; a second
weapon set uses the first new ready pose to retain the same creature identity.
The prompt set calls for one original full-body fantasy monster, crisp pixel-art
color clusters, a transparent square canvas, complete visible equipment, and
consistent scale and foot placement. The generated working images were exported
to 128 x 128 with point sampling. The ready and action images were reviewed in
contact sheets at their final size.

The game never reads this folder: **Export to game** copies the reviewed sets
into `asset-pack/monsters`, the separate new art download, and each record's
name, gear and size into [`data/monsters`](README.md#data-monsters-readme),
which the game ships.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/combat_sprite_catalog/art/README.md).

<a id="dev_tools-combat_sprite_catalog-art-mon4cha_dax_23-default-readme"></a>
## MON4CHA.DAX:23 female vampire natural-attack pair

This is the selected `default` ready/action pair for the female vampire. The
catalog record has no equipped bow or selectable weapon setup, following the
user's 2026-10-24 direction to drop the bow. The older bow images remain in
`item_000__ranged/` as unselected history and are not referenced by this record.

- `ready.png`: female aristocratic vampire in a composed, predatory stance,
  facing screen right with empty hands.
- `action.png`: same planted feet and lower body, modest upper-body lean,
  both arms reaching right, mouth open with fangs.
- Both frames fit the fixed 1 × 1 footprint in the catalog preview. Final
  files were inspected at combat size and on light gray, magenta, and dark
  backgrounds. The recorded 2026-10-25 review reports matching lower 52 rows, including both planted feet.
- Generated with the built-in image tool using only the approved
  `art/pose-guide/bipedal-v1.png` as a reference; no original game art input.
- The prompt files and [review record](art/mon4cha_dax_23/default/review.json) in
  `art/mon4cha_dax_23/default/` document the installed pair and its later torso correction.

Ready SHA-256: `84e33b2a1bc6c28f16f4849f535efa4800a684e3deedc9a3eca57a7b5aed648e`

Action SHA-256: `046de4c073064edbb423265e9e1f161d822a510aa9b34f8f358efdd47b1d492a`

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/combat_sprite_catalog/art/mon4cha_dax_23/default/README.md).

<a id="dev_tools-combat_sprite_catalog-art-pose-guide-readme"></a>
## Bipedal pose guide

**Status: approved by the user on 2026-10-17 for production generation.**
The approval applies to this exact image, identified by its SHA-256 hash in
[approval.json](art/pose-guide/approval.json). The written facing/pose requirements were also
approved on 2026-10-17.

![Original pose guide: ready and action examples](art/pose-guide/bipedal-v1.png)

This original illustration was generated with Codex's built-in image generator
on 2026-10-17 from [this exact prompt](art/pose-guide/prompt.txt), with no input images. It shows
one-handed melee, two-handed melee, and bow examples. It is a pose/camera guide,
not a character design to copy, and not a 128 x 128 game asset. Crossbows, slings
and thrusting weapons follow the written specification with weapon-appropriate
mechanics; do not substitute the sword/bow equipment shown here.

The explicit user approval is recorded as `status: "approved"`, `approved_by`
and `approved_at` in [approval.json](art/pose-guide/approval.json). Keep `image_sha256` matched
to the approved PNG. Changing the image invalidates approval and requires review
again. Never approve a changed guide based only on the generator's self-review.

The [generation workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme) supplies the authoritative
text rules, prompts, file checks and per-pair visual review requirements.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/combat_sprite_catalog/art/pose-guide/README.md).

<a id="dev_tools-combat_sprite_catalog-generation-readme"></a>
## Monster combat sprite generation and review

This is the required workflow for generating or regenerating **bipedal monster
combat sprites**, including a request that only says "regenerate the flagged
monsters." It uses the existing catalog JSON and Godot; no API key, new runtime,
game code or catalog UI changes are required. Other body plans need their own
pose decision; do not force a quadruped into this guide.
The weapon-set coverage rule below applies to **every monster**, regardless of
body plan.

<a id="dev_tools-combat_sprite_catalog-generation-readme-approved-requirements"></a>
### Approved requirements

The authoritative prompt text is [rules.txt](generation/rules.txt). The user approved the
pose requirements on 2026-10-17 and clarified the height and footprint limits
on 2026-10-22:

- Face **screen right, front three-quarter view, chest partly visible**, in both
  poses. "Right" is the viewer's right edge of the image.
- Melee ready: weapon **held up, ready to strike**, with the appropriate one- or
  two-handed grip. This supersedes the earlier suggestion of a lowered weapon.
- Melee action: near the **end of a swing or thrust**, not the windup.
- Projectile ready: weapon **loaded** (nocked arrow, loaded bolt, stone in sling).
  Action: **just after release**, with the projectile no longer loaded.
- Preserve identity, selected equipment, camera, scale and ground alignment.
  Export 128 x 128 transparent pixel-art PNGs, readable at normal combat zoom.
- Register both frames to the same planted-foot x/y coordinates. Animate the
  attack in place; never slide the whole figure between frames.
- Inspect the monster's gear and create a ready/action pair for **every weapon
  set**, including both ranged and melee alternatives (confirmed 2026-10-17).
- Take `sprite_size` from the decoded original game combat art: 24 source pixels
  per tile, using the larger width and height of ready/action. SRD creature
  space is not sprite width or height. Do not enlarge a 1 × 2 source sprite to
  2 × 2 merely because its creature is Large.
- Each square on the fixed 3 × 3 combat guide represents **5 × 5 feet**. Use
  the saved `humanoid_size` and, for Small figures, `height_feet` to keep body
  height consistent: Small humanoids stand **2–4 feet** (0.4–0.8 square), with
  goblins typically 3–4 feet and kobolds 2–3 feet; Normal figures,
  including orcs, stand a **full 5 feet** (one square), never 3–4 feet; Tall
  figures such as hill giants aim for about 1.7 squares when their footprint
  permits. Measure planted feet to head, excluding weapons and raised arms.
  N/A is for non-humanoid body plans. Do not shrink a Normal body to clear a
  weapon or make a leader appear taller.
- In **ready**, a raised weapon may extend above the record's `sprite_size`
  footprint into the combat square above. In **action**, the moving attack
  weapon may cross the footprint boundary during its strike. The body, feet,
  shield and other gear remain within the footprint in both poses. The ready
  weapon must not cross a side or bottom boundary. Draw the raised weapon over
  any combat sprite in the square above. Both images still keep every visible
  pixel inside their 128 × 128 PNG canvas with transparent margin.
- For a leader, compare every pose and weapon set against the regular creature
  of its kind in the same archive. Make the leader broader and visually more
  impressive, with richer treatment of its saved armor and weapons. Within a
  1 × 1 Normal footprint, both regular and leader bodies stand 5 feet tall;
  do not shrink the regular creature or push the leader's head above its square.
  Where the saved height tier and footprint leave room, a leader may also be
  modestly taller. Do not invent gameplay equipment to signal rank.

The independently generated [pose guide](README.md#dev_tools-combat_sprite_catalog-art-pose-guide-readme) was
**approved by the user on 2026-10-17** for production generation. Acceptance
checks its recorded approval against the exact guide image hash; a changed guide
requires fresh user approval. This workflow does not certify existing replacement
sprites retrospectively.

<a id="dev_tools-combat_sprite_catalog-generation-readme-animation-registration"></a>
### Animation registration

Ready and action are consecutive pictures of **one stationary character**. As
described by [Aseprite's frame-copy workflow](https://www.aseprite.org/docs/new-frame/),
start the next frame from the current one. Use an overlay or
[onion skinning](https://www.aseprite.org/docs/onion-skinning/) to compare them at
the same pixel coordinates. [Godot plays the images as successive sprite
frames](https://docs.godotengine.org/en/stable/classes/class_animatedsprite2d.html);
a changing silhouette does not imply that the character's ground position should
change. The fixed-foot rule below is this project's specific requirement.

- Choose the 128 x 128 canvas, common body scale and one planted-foot anchor
  before creating ready. Leave enough space for the action's weapon sweep.
- Use ready as the action edit target. The planted feet must remain at the same
  **x and y pixel positions**. Keep the hips and most of the torso registered;
  animate the weapon and arms, with only a modest upper-body follow-through.
- If a generated action moves the base, a deterministic pixel composite may
  transfer its attacking arm and weapon onto the ready figure while retaining
  the ready lower body and planted feet at their exact pixels. Use only newly
  generated character art for this composite. Reject a splice with doubled
  gear, a visible seam, displaced head/body height, or an inconsistent limb.
  Apply any final canvas translation or scale equally to both frames.
- **Torso continuity gate:** Prefer an action edited from the complete ready
  figure. Never attach an independently generated upper-body cutout at a straight
  horizontal waist or chest boundary. If compositing is necessary, retain a
  continuous ready torso from hips through neck and change only the attacking
  arm and its shoulder, or redraw the transition by hand across an overlapping
  region. Inspect the final action enlarged around the neck, chest, abdomen,
  waist, hips and garment folds. Trace both outer contours and the central
  clothing/skin details through that region; reject any offset, gap, doubled
  edge, abrupt pattern break or apparent severing, even if the feet register.
  Then inspect at normal combat size and alternate with ready. A technical PNG
  check, matching silhouette or identical lower-body pixels cannot clear a
  failed torso-continuity gate.
- **Throwing-arm identity gate:** Before editing a thrown-weapon action, mark
  the ready frame's weapon hand and trace that arm back to its shoulder. Mark
  the other arm separately. In action, trace the *same shoulder and arm* to the
  empty hand at the end of the throw; the offhand must not become the apparent
  throwing arm. An extended empty hand alone is insufficient. Reject an action
  that extends the offhand while leaving the former weapon arm cocked or at the
  waist. Check this in the final ready/action pair at combat size, using an
  enlarged annotated comparison when the arm path is hard to read.
- Do not center each silhouette independently, shift the whole cutout, crop to
  its changing bounds, or fit either pose separately into the canvas. Matching
  only the lowest occupied row does not prevent a horizontal shuffle.
- The approved pose guide shows facing and attack mechanics. Its feet are **not**
  the registration target: its example action figures have different horizontal
  foot positions. The generated ready sprite establishes the anchor for its pair.
- Inspect an exact-coordinate overlay, both 128 x 128 frames side by side, and
  one-second alternation in the catalog. Reject any visible movement of the
  planted base, even if file checks pass. Review other weapon sets against the
  same character scale and ground position.

<a id="dev_tools-combat_sprite_catalog-generation-readme-1-prepare-from-the-current-json"></a>
### 1. Prepare from the current JSON

Before **every** combat-sprite generation or regeneration, including one frame
of an existing pair, put the **exact full text you will send to the image
generator** in that monster's saved `description`. Include the selected monster,
variant, frame, attack motion, body and equipment constraints, and the roles of
attached reference images. Keep source identity facts in the description too.
Save the description before preparing the packet or generating an image. The
`ready-prompt.txt` and `action-prompt.txt` files are review records, not a
substitute for the monster description. If the image prompt changes on a retry,
save the revised full text in `description` and prepare a fresh packet before
the next image request. Preparation refuses a description without an
`IMAGEGEN PROMPT` block.

Save description and equipment edits in the Combat Sprite Catalog first. Inspect
the **entire current equipment list**, including weapons not currently readied,
then compare the JSON's `variants` with the complete weapon sets it should offer.
Do not silently omit a weapon because it is missing from `variants` or classified
as ordinary gear. Resolve uncertain classification or set membership with the
user before generating art.

A weapon set is the complete setup wielded together for one combat art pair:

- **One-handed weapon + shield:** one unit when a shield is available. Do not
  generate extra shield-only or weapon-without-shield alternatives for that unit,
  with one exception: a monster with a shield and a bow or crossbow takes the
  shield off to shoot, so each of its one-handed weapons also has a set without
  the shield, `<weapon id>__one_hand`.
- **One-handed weapon without a shield:** its own set when no shield is available.
- **Ranged weapon:** its own set, separate from melee equipment.
- **Two-handed weapon:** its own set, separate from the ranged or one-handed set.

| Monster's gear | Required sets | Required images |
| --- | --- | --- |
| Bow, mace, shield | Bow; mace + shield; mace alone | 3 ready/action pairs (6 PNGs) |
| Bow, sword, no shield | Bow; sword | 2 ready/action pairs (4 PNGs) |
| Crossbow, greatsword | Crossbow; greatsword | 2 ready/action pairs (4 PNGs) |
| Bow, mace, shield, greatsword | Bow; mace + shield; mace alone; greatsword | 4 ready/action pairs (8 PNGs) |

Enumerate all sets as a completion checklist before generation. For multiple
one-handed weapons or shields, follow the catalog's existing set list (each
one-handed weapon paired with each available shield); ask if an unusual loadout
makes a combination unclear. Generate, review and accept **both images for each
set**. A currently selected or readied set does not limit generation coverage.
Use the complete archive-qualified Monster ID, weapon-set ID, and frame when
tracking work; never select a monster by its numeric record alone. If an art
request does not name a frame, it covers **both ready and action**. If it names
only a monster, inspect its saved gear and cover every weapon set. An explicit
single-frame request changes only that frame, followed by review of the pair.

Resolve conflicts between the description and equipment with the user. Before
generating or regenerating a bare-handed monster with arms, ask the user whether
that exact monster and variant should **punch** or **reach forward with both arms**, unless
the user already explicitly chose. Do not decide from its humanoid shape, an
inferred saved description, or earlier art. In **either** action, lean the upper
body toward screen right into the attack. A punch extends a striking fist
toward the target. A two-arm reach extends **both arms forward** toward screen
right. The ready pose prepares the chosen motion;
both poses keep the feet fixed and the body at the same scale. For an
unspecified magical or other unusual attack, ask for the ready/action behavior.
A saved wand classified as gear remains gear; show it in a spellcaster's
default casting pair when present rather than silently omitting it.

From the repository root, in bash on macOS:

```bash
godot_bin="${GODOT_BIN:-/Applications/Godot_mono.app/Contents/MacOS/Godot}"
tool_dir="$PWD/dev_tools/combat_sprite_catalog"
metadata_path="$tool_dir/json/mon1cha_dax_6.json"
review_dir="$PWD/build/sprite-review/hobgoblin-long-sword-v1"

"$godot_bin" --headless --path "$tool_dir/godot" \
  --script res://scripts/sprite_art_workflow.gd -- \
  prepare "$metadata_path" item_000__one_hand "$review_dir"
```

Set `GODOT_BIN` to your Godot 4 executable on other installations. No extension
build, editor import or original-game files are needed for these commands.
Use absolute metadata/staging paths. Choose a **new** staging directory each
time; preparation refuses to overwrite existing work.
Run preparation separately for **every enumerated set**, using its variant ID
and its own staging directory. The command prepares one pair at a time.

The command reuses the catalog's equipment-set builder and writes:

- `ready-prompt.txt` and `action-prompt.txt`: the full shared specification,
  current monster description, selected equipment and pose-specific instructions.
  Other weapon sets are excluded. Reuse the entire prompt on every attempt.
- `review.json`: source/set identifiers, intended install paths, input hashes,
  and an initially incomplete visual checklist. It is separate from the editable
  monster JSON, so the catalog cannot accidentally discard review information.

The commands never write the catalog JSON, clear regeneration flags or install
art. The monster's current JSON stays authoritative. A changed description or
equipment list requires a fresh packet and review before acceptance.

<a id="dev_tools-combat_sprite_catalog-generation-readme-2-generate-and-inspect-the-pair"></a>
### 2. Generate and inspect the pair

1. Read the specification and approved guide. Use the built-in image generator,
   requesting a genuine transparent background. Do not supply any original game
   sprite, extracted image, or original-art contact sheet as a reference.
2. Generate **ready** with the complete ready prompt. Attach the approved guide
   as a pose reference. For another weapon set, also attach this monster's first
   approved **new** ready sprite as the identity reference. Name each reference's
   role explicitly. A filename in prompt text does not attach an image.
3. Inspect ready for facing, raised melee guard or loaded projectile, grip,
   equipment and identity. Retry until it passes before creating action.
4. Derive **action** by editing this set's approved new ready sprite with the
   complete action prompt and the guide as pose reference. Keep the canvas
   origin and planted-foot pixels fixed. Change the weapon, arms and only the
   modest upper-body motion needed for a late strike or just-released projectile.
   Reject a newly composed figure that merely resembles ready or shifts as a
   whole. Inspect identity, facing and gear as well as attack timing.
   For a thrown weapon, first mark the ready frame's object, gripping hand,
   elbow, and shoulder on a separate planning copy. Draw an arrow from that
   shoulder toward screen right for the intended empty-hand follow-through.
   Use the unmarked ready sprite as the art reference; a marked copy can guide
   arm identity but its marks must never appear in the export. If a two-handed
   grip is shown, name the primary throwing arm and the supporting arm.
5. Before export, compare the full silhouettes and the body landmarks in both
   working images. Set the common scale from whichever pose occupies more space,
   then place both poses on the same canvas with transparent margins. Keep the
   head and torso the same apparent size and keep the planted feet at the same
   x/y pixels. A shared baseline without horizontal registration is not enough.
   If one generated figure is intrinsically smaller, regenerate that frame; a
   shared export transform cannot fix mismatched character proportions. A raised
   ready weapon may cross only the top tile-footprint boundary; the moving
   action weapon may cross the footprint during its strike. Both bodies remain
   inside the footprint. All pixels stay inside the PNG.
   Do not recenter, crop, translate or rotate either pose independently. Export
   `ready.png` and `action.png` with nearest-neighbor sampling and preserved
   alpha. Never crop or fit the two poses independently to their visible bounds.
6. Save any added attack-specific prompt text in the prompt files. Inspect the
   final 128 x 128 exports, not only the larger working images. Reject defects
   and regenerate the failing frame. Regenerating ready also requires rechecking
   action against the new reference.

A prompt cannot guarantee a correct first attempt. The required review and
retry loop determine whether a result is accepted.

<a id="dev_tools-combat_sprite_catalog-generation-readme-3-run-file-checks-and-review-visually"></a>
### 3. Run file checks and review visually

```bash
"$godot_bin" --headless --path "$tool_dir/godot" \
  --script res://scripts/sprite_art_workflow.gd -- check "$review_dir"
```

The check returns a nonzero exit code for missing or invalid PNGs, wrong
dimensions, no real transparency, empty images, occupied border pixels (possible
clipping), or identical ready/action pixels. It prints each file's SHA-256 hash.
**It does not recognize facing, grip, anatomy, correct alpha cutouts or poses.**
Those require visual review; a technical pass is not acceptance.

For a localized weapon correction, start with the exact monster ID, weapon set,
and requested ready/action frames. Keep the accepted body, shield, scale, and
planted-foot pixels registered; compare the unchanged lower body pixel for
pixel after compositing. Do not alter another weapon set to solve this one.
Preserve source alpha through every crop and composite: an erased area must
have alpha zero, not opaque black RGB, and a pasted weapon must retain its
original cutout. Disabling alpha or painting a mask black can create opaque
wedges and boxes even when the PNG passes file checks.

Review the pair overlaid at native pixel coordinates, side by side at normal
combat size, and alternating every second in the catalog. Confirm the planted
feet stay at the same x/y coordinates and the whole body does not slide or jump.
For a thrown weapon, explicitly apply the throwing-arm identity gate above;
do not infer success from the projectile being absent or from an empty extended
hand without tracing which shoulder it belongs to.
For any action made with an edit or composite, apply the torso continuity gate
above to the **exported action PNG** on a contrasting background before recording
the visual review. Reopen the saved PNG after the last export or alpha operation;
reviewing only a working image can miss a newly introduced waist seam.
For every thrown-weapon pair, trace the ready frame from the thrown object
through its gripping hand, wrist, elbow, and shoulder. Then trace that **same**
shoulder through the action elbow and empty hand. Its hand must reach past the
torso toward screen right near shoulder height or higher. Reject the action if
this hand drops, if only the opposite hand extends, if the object remains in
the hand, or if the arm connection is unclear. Record the identified arm and
observed release path in `review.json` notes beside the inspected image hashes;
do not attest `action_late_strike_or_after_release` until this passes. The
technical PNG check cannot establish arm identity or direction.
Inspect the **final exported files**, not an earlier draft, over light gray,
magenta, and dark backgrounds. A dark-only preview can hide black boxes, seams,
halos, and stray opaque pixels. For a sword correction, check the visible
guard-to-tip blade length, shape, and hand connection in **both** frames at
combat size; the equipment label alone does not prove it reads as a sword.
Compare other weapon sets for identity, scale and foot position. For a humanoid,
also compare its foot-to-head height with the saved height tier and other art
of that species. Check the stationary dotted grid and any footprint-overflow
warning in both poses; the preview never shrinks a frame to suppress overflow.
A ready warning is acceptable only when the raised weapon alone crosses the top
tile line. An action warning is acceptable only when the moving weapon alone
crosses a tile line. The preview cannot identify which pixels belong to the
weapon, so inspect this visually. A correct 128 x 128 canvas is not proof of
consistent height.
To preview before installation, use a separate worktree/copy of the catalog,
copy the staged images to that copy's `install_paths`, and run its existing
`./dev_tools/combat_sprite_catalog/run.sh`. Keep the main checkout's accepted art
until the staged pair passes. The catalog already reloads changed PNGs.
If the preview still shows old art, confirm the selected monster and weapon set,
the loaded file paths and hashes, and reload or restart the preview before
drawing a conclusion from it.

In `review.json`, set each `visual_checks` entry to `true` **only after inspecting
it**. Enter `reviewer`, an ISO date/time in `reviewed_at`, and the exact inspected
`ready_sha256` and `action_sha256` from the check. Use `notes` for relevant pose
decisions, references and comparisons. Review every weapon set independently.
Changing either image after review invalidates that attestation; recheck the
final bytes and inspect them again before recording approval.

<a id="dev_tools-combat_sprite_catalog-generation-readme-4-accept-then-install"></a>
### 4. Accept, then install

```bash
"$godot_bin" --headless --path "$tool_dir/godot" \
  --script res://scripts/sprite_art_workflow.gd -- \
  accept "$review_dir" "$metadata_path"
```

Acceptance requires passing file checks, explicit user approval of the exact
pose-guide image, unchanged specification and source JSON, matching source/set
and destination paths, complete visual attestations, and matching PNG hashes.
Replacing an image invalidates its previous review. The command verifies recorded
review; it cannot determine whether a reviewer truthfully inspected the art.

After acceptance, copy the pair together to the two `install_paths` (relative to
`dev_tools/combat_sprite_catalog`), and keep the prompts and `review.json` beside
the installed pair. Run acceptance again against the installed directory and
current JSON. Preserve the previous accepted pair until this succeeds. Clear
**Flag for Regen** through the catalog's Save only after the full weapon-set
checklist is complete: **every set has an accepted ready AND action image**.
An explicitly requested single-set revision leaves other outstanding sets on
the checklist. This later flag-only JSON change naturally invalidates the earlier
input hash; the saved review remains a historical record of the generation input.
Future regeneration always prepares from the then-current JSON.

<a id="dev_tools-combat_sprite_catalog-generation-readme-natural-attacks-for-other-body-plans"></a>
### Natural attacks for other body plans

The user approved natural, in-place attacks with a fixed base on 2026-10-18 for
unarmed, magical, and non-biped creatures. For a quadruped or invertebrate,
establish every planted foot or walking-leg contact in `ready.png` and keep those
contacts, the body, camera, and scale registered in `action.png`. Animate only
the attacking jaw, claw, pincer, stinger, or other local part. Reserve enough
transparent space for the larger pose before exporting **both** frames with the
same canvas transform. A leap, step, body slide, or independently recentered
silhouette fails review.

For four-legged animals, show a forward bite lunge in action: the head and neck
reach toward screen right and the mouth opens wide. Keep the paws planted and
the rear body registered; the lunge is an upper-body motion, not a translation
of the whole animal. Use the same bite motion for the six-legged Displacer Beast,
while retaining all six legs and both shoulder tentacles in both frames.

The `bipedal-v1` pose guide and `accept` checklist have human-specific fields
such as a visible chest and raised weapon. They do not certify quadrupeds or
invertebrates. For those body plans, run the same `check` command, inspect the
exact 128 x 128 PNG hashes side by side and alternating in the catalog, and save
`ready-prompt.txt`, `action-prompt.txt`, and a `natural-in-place-v1` `review.json`
beside the pair. Record the planted contacts, localized attack, complete
silhouette, readability, equipment, source identity, reviewer, review time, and
both hashes. Clear the regeneration flag only after every set is reviewed.

<a id="dev_tools-combat_sprite_catalog-generation-readme-regression-checks"></a>
### Regression checks

```bash
"$godot_bin" --headless --path "$tool_dir/godot" \
  --script res://../generation/test_workflow.gd
```

These synthetic tests require no original game art or native extension. They
exercise prompt preparation, paired equipment selection, file rejection, pending
guide approval, complete acceptance and invalidation after image/input changes.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/combat_sprite_catalog/generation/README.md).

<a id="dev_tools-combat_sprite_catalog-review_candidates-mon4cha_dax_22-default-readme"></a>
## MON4CHA.DAX:22/default both-arm reach candidate

The accepted ready frame remains byte-for-byte unchanged and fits the saved
1x2 combat footprint at Tall preview scale. This candidate changes only action:
both bony arms reach screen right while the upper ribcage, shoulders, spine and
skull lean forward from the fixed pelvis. Action arms may cross the right
footprint boundary; every visible pixel remains inside the 128x128 PNG canvas.

The PNG check passes. Inspect the exact pair at normal combat size and
alternating in the Combat Sprite Catalog. Verify both arms, lean, continuous
neck-to-pelvis skeleton, exact planted feet, and allowed action-only overflow.
The final action's rows 88..127 match ready byte-for-byte. Check the lower-shin
junction on light, dark, and magenta backgrounds before attesting `review.json`,
running `accept`, and installing the pair. The currently installed art remains.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/combat_sprite_catalog/review_candidates/mon4cha_dax_22/default/README.md).

<a id="dev_tools-docs-creature-edits-import"></a>
## Creature edits: from the editor to the game

How changes made in the
[Creature Stats Editor](README.md#dev_tools-docs-creature-stats-editor-requirements) reach the game,
and how to use the tools that carry them. The
[interface specification](README.md#dev_tools-docs-creature-stats-editor-interface) records the
design and each file's rules in full; this guide is the working reference.

The [editor](README.md#dev_tools-docs-creature-stats-editor) (`dev_tools/creature_stats_editor/`)
runs this importer in process: its Publish button does steps 2 and 3 below.
This guide describes the importer itself, which also runs from the command
line and in scripts.

<a id="dev_tools-docs-creature-edits-import-how-it-fits-together"></a>
### How it fits together

```
Creature Stats Editor (Godot, dev_tools/)
  │  writes its pending changes
  ▼
dev_tools/creature_stats_editor/edits/edits.json
  │  opengold_import_edits: checks every edit with the game's own code,
  │  then applies all of them, or none
  ▼
data/rules/srd-5.2.1/combat.rules      stat lines: Hit Points, spellcasting
data/encounters/conversions.json       what each original record fights as
data/encounters/overrides.json         what a fight loads instead
data/encounters/chances.json           wandering and rest chances
data/companions/companions.json        the NPCs who join the party
srd5.cpp, docs/CAMPAIGN-GUIDE.md, docs/PROJECT-REFERENCE.md  the bookkeeping
  │  opengoldbox_game_data: copies data/ into the game project
  ▼
src/OpenGoldBox/godot/data/            what the game reads when it starts
```

- The game never reads `dev_tools/`. Each value has one home in `data/`, which
  the game and the importer both use.
- The editor never writes `data/` itself, and never works out a game result
  itself; the importer and the game's loaders decide what is valid.
- Monster gear is the exception: it is edited in the
  [Combat Sprite Catalog](README.md#combat-sprite-catalog), whose own export writes
  `data/monsters/`, so there is one gear editor.

<a id="dev_tools-docs-creature-edits-import-quick-start"></a>
### Quick start

From the repository root, with the original game at `$OPENGOLD_GAME_DIR`:

1. Make the changes in the editor, which keeps them in
   `dev_tools/creature_stats_editor/edits/edits.json`, or write that file.
2. Preview them. Nothing is written:

   ```sh
   build/macos-universal/opengold_import_edits --check
   ```

3. Import them and copy the result into the game:

   ```sh
   cmake --build build/macos-universal --target opengoldbox_import_edits
   ```

4. Start the game from its Godot project (`src/OpenGoldBox/godot`) and play
   the changed fight. A game already running keeps what it read when it
   started.
5. Clear the editor's edits list, run the full test suite, and commit the
   changed files (CLAUDE.md).

<a id="dev_tools-docs-creature-edits-import-the-edits-file"></a>
### The edits file

`dev_tools/creature_stats_editor/edits/edits.json`, written by the editor:

```json
{
  "format": "opengold-creature-edits-v1",
  "edits": [
    {"change": "hit_points", "definition": "castle-knight", "from": 52, "to": 60,
     "reason": "Sturdier guards"}
  ]
}
```

Every edit has:

- `change`: one of the seven kinds below.
- `reason`: one line saying why. It goes into `docs/PROJECT-REFERENCE.md` and, for a
  stat line, into a comment above it. An edit without one is refused.
- `from` and `to` (all kinds but `new_stat_line`): the value as the editor
  read it, and the new value.

The edits apply in order, so a later edit can change what an earlier one made,
such as the Hit Points of a stat line copied just before.

<a id="dev_tools-docs-creature-edits-import-from-to-and-conflicts"></a>
#### `from`, `to` and conflicts

The importer compares `from` with what the data holds now:

| The data holds | Result |
| --- | --- |
| `from` | The edit is applied. |
| `to` | Nothing to do: reported as `already applied`. |
| Anything else | The whole import is refused, naming the edit. |

So importing the same file twice changes nothing, and an edit made before
someone else changed the same value is never written over theirs. If the
editor reports a conflict, it reads the files again and lets the user redo the
edit.

For `conversion`, `override`, `chance` and `companion`, `from` and `to` are
each a whole entry, exactly as its data file holds it, or `null` for none:

- `from: null` with an entry in `to` adds the entry;
- an entry in `from` with `to: null` removes it, which for an override or a
  chance restores the original's;
- two entries change one into the other.

The editor takes `from` straight from the file it read, so that the two are
equal member for member. Member order does not matter.

<a id="dev_tools-docs-creature-edits-import-the-seven-changes"></a>
#### The seven changes

**`hit_points`**: a stat line's Hit Points.

| Field | Value |
| --- | --- |
| `definition` | the `combat.rules` creature key, such as `castle-knight` |
| `from`, `to` | whole numbers; `to` from 1 to 10,000 |

**`spell_profile`**: a stat line's spellcasting, chosen from the profiles the
rules already have (such as the nomad shaman's level-4 Wizard profile).

| Field | Value |
| --- | --- |
| `definition` | the creature key |
| `from`, `to` | `{"spell_slots": 4, "casting_bonus": 5, "level": 4}` |

A `to` no creature in `combat.rules` has is refused.

**`new_stat_line`**: a copy of a creature's rows under a new key, for a change
that should affect only some records (requirement 9).

| Field | Value |
| --- | --- |
| `definition` | the new key: one word, not already used |
| `copy_of` | the creature to copy |

Every row of `copy_of` (`creature`, `saves`, `parry`, `multiattack` and the
others) is copied under the new key, after the original's rows. A key that
already exists counts as already applied. Records then use it through a
`conversion` edit.

**`conversion`**: what an original creature record fights as in an area: its
stat line, the XP that sizes its fights, and the experience it awards.

| Field | Value |
| --- | --- |
| `script` | any script of the area's entry in `conversions.json`; Valjevo Castle's 3, 4, 5 and 7 share one entry |
| `record` | the `MONnCHA` record |
| `from`, `to` | `{"record": 85, "definition": "castle-knight", "fit_xp": 700, "award_xp": 700}`, or `null` |

**`override`**: what one of the original's `LOAD MONSTER` instructions loads.

| Field | Value |
| --- | --- |
| `site` | the instruction, such as `ECL5.DAX:7:0xA60D` |
| `from`, `to` | an `overrides.json` entry, or `null` |

```json
{"site": "ECL5.DAX:7:0xA60D", "original": {"record": 85, "count": 12},
 "count": 6, "reason": "Half the guards"}
```

`original` is what the player's script loads there. `record`, `count` (1 to
250) and `icon` are what it loads now; one left out stays the original's. The
game still sizes the count to the party, so `count` is the most it can meet.

**`chance`**: one number an original script sets a wandering encounter's or a
rest's chance with ([Wandering and rest chances](README.md#dev_tools-docs-creature-edits-import-wandering-and-rest-chances)).

| Field | Value |
| --- | --- |
| `site`, `operand` | the instruction and the number's place in it (0 or 1) |
| `from`, `to` | a `chances.json` entry, or `null` |

```json
{"site": "ECL2.DAX:20:0x9B60", "operand": 1, "original": 12, "value": 13,
 "reason": "Fewer street groups"}
```

**`companion`**: an NPC who joins the party.

| Field | Value |
| --- | --- |
| `bank`, `record` | the `MONnCHA` record the script's `ADD NPC` names |
| `from`, `to` | a `companions.json` entry, or `null` |

An entry gives the name, race, gender, class, alignment, background, the six
scores rolled, the background's +2 and +1, the level (1 to 15) and the items
([data/companions](README.md#data-companions-readme)). The game builds the
companion at level 1 and levels it up with the rules' default choices.

<a id="dev_tools-docs-creature-edits-import-the-importer-opengold_import_edits"></a>
### The importer: `opengold_import_edits`

Built with the game (`build/macos-universal/`, and `build/` for the native
build):

```sh
opengold_import_edits [--check] [--repo DIR] [--edits FILE] [--game GAME_DIR]
```

| Option | Meaning |
| --- | --- |
| `--check` | Do everything except write: the preview. |
| `--repo DIR` | The repository to change; by default the one it was built from. |
| `--edits FILE` | The edits file; by default `dev_tools/creature_stats_editor/edits/edits.json`. |
| `--game GAME_DIR` | The original game; by default the Pool of Radiance folder the game finds (`OPENGOLD_GAME_DIR` is looked in first). |

Without an edits file, or with an empty list, it changes nothing.

<a id="dev_tools-docs-creature-edits-import-what-it-does"></a>
#### What it does

1. Reads the edits and the current files.
2. Applies the edits in order, in memory, refusing any whose `from` does not
   match.
3. For each applied edit, adds an entry to `docs/PROJECT-REFERENCE.md`, or replaces
   the one an earlier import wrote for the same value; for a stat line, writes
   the reason in a comment above its `creature` row.
4. If `combat.rules` changed, raises the rules version: `"0.6.N"` in
   `src/OpenGold.Rules.Srd5/src/srd5.cpp` and in `docs/CAMPAIGN-GUIDE.md`, once per
   import.
5. Checks the result as the game would load it:
   - the rules module parses the new `combat.rules`;
   - the game's loaders read the new encounter and companion files;
   - every conversion fights as a stat line `combat.rules` defines;
   - every companion builds;
   - with the original game, the game's areas load. That checks each
     override and chance against the player's scripts and each record against
     the player's `MONnCHA` archives.
6. Unless `--check`, writes each changed file beside itself and renames it into
   place.

If any step fails, nothing is written.

<a id="dev_tools-docs-creature-edits-import-its-report"></a>
#### Its report

On success it prints JSON and exits 0:

```json
{
  "ok": true,
  "edits": [
    {"change": "hit_points", "subject": "castle-knight", "status": "applied", "summary": "Hit Points 52 to 60"}
  ],
  "files_changed": ["data/rules/srd-5.2.1/combat.rules", "src/OpenGold.Rules.Srd5/src/srd5.cpp", "docs/CAMPAIGN-GUIDE.md", "docs/PROJECT-REFERENCE.md"],
  "rules_version": "0.6.276"
}
```

- `status`: `applied` or `already applied`.
- `files_changed`: relative to the repository; with `--check`, the files it
  would change.
- `rules_version`: the new version when `combat.rules` changed, else `null`.

On a refusal it prints `{"ok": false, "error": "..."}`, writes the message to
standard error as well, and exits 1. Bad options print the usage and exit 2.

<a id="dev_tools-docs-creature-edits-import-what-it-writes-in-the-docs"></a>
#### What it writes in the docs

A DEVIATIONS entry goes at the end of "Rules and combat":

```markdown
- **castle-knight** (2026-11-03). Sturdier guards. Creature Stats Editor:
  Hit Points 52 to 60. <!-- creature-edit hit_points castle-knight -->
```

The hidden marker lets a later import of the same value replace the entry.
Edit the entry's wording freely, but keep the marker. The importer does not
update the area audits: they are frozen historical records, linked from
[the project reference](../../docs/PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance).

Above a changed stat line in `combat.rules`:

```
# Creature Stats Editor (2026-11-03): Sturdier guards
creature castle-knight 18 60 0 30 5 2 6 3 2 2 10 0 100 400 0 0 0 1 0
```

<a id="dev_tools-docs-creature-edits-import-getting-the-edits-into-the-game"></a>
### Getting the edits into the game

| Target (`cmake --build build/macos-universal --target ...`) | Does |
| --- | --- |
| `opengoldbox_import_edits` | Runs the importer, then the copy below. A refused edit fails the build and copies nothing. |
| `opengoldbox_game_data` | Copies `data/rules`, `data/encounters`, `data/companions`, `data/monsters` and the new wall art into the game project, in a second or so, without building the game. Use it after a catalog export of gear. |

- The game reads these files once, when it starts. A game started from the
  Godot project (`src/OpenGoldBox/godot`) after the copy plays with the edits.
- The packaged app (`mac-package/OpenGoldBox.app`) gets them with the next
  full build (`./build.sh`).
- A changed `combat.rules` changes the rules identity, but saves made before it
  still load: only the save version decides that
  ([Campaign saves](../../docs/CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration)). AI lab scenario packs
  must be rebuilt ([AI lab](../ai_lab/README.md#ai-lab)). The raised version
  number shows in a game built afterwards; the change itself applies at once.
- Encounter, chance and companion changes do not touch saves. A companion who
  has already joined keeps the character in the save; a change applies the next
  time someone joins.

<a id="dev_tools-docs-creature-edits-import-what-the-game-checks-when-it-starts"></a>
#### What the game checks when it starts

The game checks the same files again as it loads, and stops with a message
naming the file, the entry and the field rather than play with a bad one:

- `conversions.json` must exist; each script must be an area of its entry's
  bank, and each record must be in the player's `MONnCHA` archive.
- An override's site must be a `LOAD MONSTER` of the `original` record and
  count written in the player's script, and every map of that script must
  convert the record it now loads.
- A chance's site must hold its `original` number in a place a chance can be
  changed (below).
- A companion that the rules cannot build stops the game when a script adds
  that NPC.

<a id="dev_tools-docs-creature-edits-import-finding-what-to-edit"></a>
### Finding what to edit

**Stat lines.** `data/rules/srd-5.2.1/combat.rules`: a creature's `creature`
row and the rows that name it. Row 2 of the file names the `creature` row's
fields; Hit Points are the fourth.

**Which records use a stat line.** `data/encounters/conversions.json`, one
entry per area, each record with its `definition`. A stat line used by several
records changes all of them: `castle-knight` is both Tyranthraxus's guards and
Tempus's 8th level fighters in New Phlan.

**Fight sites.** The original's scripts, listed with

```sh
build/opengold_scripts --inspect "$OPENGOLD_GAME_DIR" ECL5.DAX 7
```

Each line is `ADDRESS NAME operands`, an operand `{tag=0,value=85}` (tag 0 or
2) being a number written in the script and `{tag=1,value=...}` a variable.
`0xa60d LOAD MONSTER {tag=0,value=85} {tag=0,value=12} {tag=0,value=11}` loads
12 of record 85 with icon 11, so its site is `ECL5.DAX:7:0xA60D`. A
`LOAD MONSTER` whose record or count is a variable, as in Podol Plaza's
roaming groups, cannot be overridden.

<a id="dev_tools-docs-creature-edits-import-wandering-and-rest-chances"></a>
#### Wandering and rest chances

The original has no single wandering-encounter percentage; each area's script
writes its own numbers:

- **A step.** `RANDOM n` rolls 0 to n into a variable, and a `COMPARE` of that
  variable with a number decides whether a group appears. The Slums roll
  `RANDOM 13` (ECL2:20 0x9B3A) and meet a group above 12 (0x9B60): 1 in 14.
- **A rest.** The script saves the check's interval, in 5-minute steps, into
  cell 28114 (0x6DD2) and its chance in percent into 28115 (0x6DD3):
  `SAVE {tag=0,value=24} {tag=1,value=28115}` is a 24% chance. Some areas set
  several profiles for different places.

A chance edit can change only a `RANDOM`'s range (operand 0), either number of
a `COMPARE` (operand 0 or 1), or the number a `SAVE` writes into 28114 or
28115 (operand 0), each to 0-255. The game reads the new number as it decodes
the instruction. The script's bytes, which saves keep, stay the original's, so
removing the entry restores the original's chance everywhere.

The step rolls traced so far are listed in the
[interface](README.md#dev_tools-docs-creature-stats-editor-interface-6-wandering-encounter-chances-chancesjson):
the Slums, Podol Plaza and the three wilderness maps. In other areas a roll's
variable can decide more than the encounter, such as Podol Plaza's rumours, so
read the script before offering its numbers as a chance. A higher Slums step
chance also makes `opengold_godot_area_crossing` meet monsters more often.

<a id="dev_tools-docs-creature-edits-import-when-the-importer-refuses"></a>
### When the importer refuses

| Message | Meaning and fix |
| --- | --- |
| `edit 2 (hit_points): the data holds 60, not the edit's from 52` | The value changed since the editor read it. Reload and redo the edit. |
| `edit 1 (hit_points): every edit gives its reason (requirement 17)` | Add a `reason`. |
| `combat.rules: no creature tower-knight` | The key is wrong, or the `new_stat_line` that makes it comes later in the list. |
| `edit 3 (spell_profile): no creature in combat.rules casts at level 9 (...)` | Choose a profile some creature has. |
| `edit 4 (conversion): the edit's to is for another entry` | `to` names another record, site or companion than the edit's own fields. |
| `The game would refuse the result (data/encounters): ...` | An entry breaks the file's rules; the rest of the message names it. |
| `The game would refuse the result: Valjevo Castle, record 85 fights as nobody, which combat.rules does not define` | A conversion names a stat line that does not exist. |
| `The game would refuse the result (the original's files): data/encounters/overrides.json: ECL5.DAX:7:0xA60D: the player's script loads no 11 of record 85 here` | The `original` does not match the player's script. Read the site again with `opengold_scripts --inspect`. |
| `... chances.json: ECL2.DAX:20:0x9B47: operand 0 is no RANDOM range, COMPARE number or SAVE of the rest check` | That number is not a chance. |
| `The rules version is not where the importer looks for it ...` | `srd5.cpp` and `../../docs/CAMPAIGN-GUIDE.md` must both have the same `0.6.N`. |

<a id="dev_tools-docs-creature-edits-import-tests"></a>
### Tests

| Test | Covers |
| --- | --- |
| `opengold_creature_edits_tests` | The importer on a copy of the repository: every change kind, previews, repeated imports, conflicts, refusals that write nothing, DEVIATIONS entries, the rules version, and files that come back byte for byte. |
| `opengold_encounter_data_tests` | `conversions.json`, `overrides.json` and `chances.json`: the shipped values and every refusal. |
| `opengold_companion_data_tests` | `companions.json`: each companion built as before the move to data, and every refusal. |
| `opengold_encounter_override_tests` | With the original game: an override met in a Slums fight, chances read by the script machine, and the game's refusals at load. Skipped when Pool of Radiance's files are not found. |

After an import, run at least these and `opengold_slums_creatures_tests`
(`ctest -R "creature_edits|encounter_data|companion_data|encounter_override|slums_creatures"`
in `build/macos-universal`, where the tests find the original game as the game
does), and the full suite
before committing.

<a id="dev_tools-docs-creature-edits-import-not-built-yet"></a>
### Not built yet

- The step rolls of the areas other than the Slums, Podol Plaza and the three
  wilderness maps.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/docs/creature-edits-import.md).

<a id="dev_tools-docs-creature-stats-editor-interface"></a>
## Creature Stats Editor: interface with the game

How the [Creature Stats Editor](README.md#dev_tools-docs-creature-stats-editor-requirements) gets its
edits into the game. For using the importer and its build targets, see
[Creature edits: from the editor to the game](README.md#dev_tools-docs-creature-edits-import). Written 2026-11-03 for Codex; since 2026-11-04 Claude builds the
[editor](README.md#dev_tools-docs-creature-stats-editor) too, and it runs the importer and the game's
code in process. Everything here is built except the parts marked
**game work**.

<a id="dev_tools-docs-creature-stats-editor-interface-principles"></a>
### Principles

- **The tool keeps its edits in `dev_tools/`; the importer puts them in the
  game.** The tool keeps its pending changes in one file,
  `dev_tools/creature_stats_editor/edits/edits.json`
  ([the edits file](README.md#dev_tools-docs-creature-stats-editor-interface-the-edits-file)), and its Publish runs the importer. `opengold_import_edits`, built from the
  game's own code, applies them to `data/`, checks the result with the game's
  loaders, and writes nothing if any edit is refused. The game never reads
  `dev_tools/`.
- **Every value has one home** in `data/`, which the game and the importer
  use. There are no override copies of stat lines, gear or companions.
- **The tool never computes game results itself.** What a creature's AC is,
  how many guards a party meets, what a companion's Hit Points come to: the
  game's code answers ([Reading results](README.md#dev_tools-docs-creature-stats-editor-interface-7-reading-results-toolscreature_datah)).
- **Original data stays in the player's install.** Files in the repository hold
  OpenGoldBox's own values and references to original records, never copies of
  original records.

<a id="dev_tools-docs-creature-stats-editor-interface-the-pieces"></a>
### The pieces

| What the user edits | The edit (`change`) | Where the importer writes it | Format |
| --- | --- | --- | --- |
| Hit Points | `hit_points` | `data/rules/srd-5.2.1/combat.rules` | the rules text format |
| Spellcasting profile | `spell_profile` | `combat.rules` | |
| A new stat line, copied from one | `new_stat_line` | `combat.rules` | |
| Which stat line a record uses, the XP that sizes a fight and the XP it awards | `conversion` | `data/encounters/conversions.json` | `opengold-conversions-v1` |
| A fight's creatures, count and icon | `override` | `data/encounters/overrides.json` | `opengold-encounter-overrides-v1` |
| The chance of a wandering encounter, and a rest's interruption | `chance` | `data/encounters/chances.json` | `opengold-encounter-chances-v1` |
| Companions | `companion` | `data/companions/companions.json` | `opengold-companions-v1` |
| Monster gear | (the catalog's own export) | `data/monsters/` | `opengold-monster-v1` |

The data formats are described beside the files, in
[dev_tools/combat_sprite_catalog/README.md](README.md#data-encounters-readme) and
[dev_tools/combat_sprite_catalog/README.md](README.md#data-companions-readme). The tool reads
them, and `combat.rules`, directly to show the current values.

<a id="dev_tools-docs-creature-stats-editor-interface-1-stat-lines-combatrules"></a>
### 1. Stat lines: `combat.rules`

The importer edits the file in place. A creature is its `creature` row and
every row whose second field names it (`saves`, `parry`, `multiattack` and the
others). Row 2 of the file names the `creature` row's fields:

```
creature key AC HP initiative speed melee_bonus melee_count melee_sides melee_modifier ranged_bonus ranged_count ranged_sides ranged_modifier range long_range second_winds spell_slots casting_bonus level spell_mask
creature castle-knight 18 52 0 30 5 2 6 3 2 2 10 0 100 400 0 0 0 1 0
```

Three kinds of change:

1. **Hit Points** (`hit_points`): field 4 (`HP`) of a `creature` row, 1 to
   10,000.
2. **Spellcasting profile** (`spell_profile`): fields `spell_slots`,
   `casting_bonus` and `level`, set to a profile another `creature` row already
   has, such as the nomad shaman's level-4 Wizard profile. The importer refuses
   a profile no creature has.
3. **A new stat line** (`new_stat_line`): a copy of every row of a creature
   under a new key, inserted after the original's `creature` row and the rows
   that follow it, usually followed by a change of kind 1 or 2. Records then
   point at the new key through a `conversion` edit.

The importer keeps every other line of the file as it was, comments included,
and writes the edit's reason in a comment right above the changed `creature`
row (`# Creature Stats Editor (date): reason`), replacing the one an earlier
import wrote there.

**The rules version.** The rules identity includes the file's content hash; a
changed file no longer makes saves fail to load, since only the save version
decides that ([Campaign saves](../../docs/CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration)). By convention
the version number goes up: when an import changes `combat.rules`, the importer raises
`"0.6.N"` in `src/OpenGold.Rules.Srd5/src/srd5.cpp` and
`` `opengold.srd5` 0.6.N `` in `docs/CAMPAIGN-GUIDE.md`, once per import, and refuses
the import if the two are missing or disagree. The new number shows in a game
built afterwards; the hash change applies at once. The files under
`data/encounters/` and `data/companions/` are not part of the rules identity.

<a id="dev_tools-docs-creature-stats-editor-interface-2-monster-gear-the-catalogs-records"></a>
### 2. Monster gear: the catalog's records

Gear stays where it is: `equipment` in the catalog record
`dev_tools/combat_sprite_catalog/json/` (such as `mon5cha_dax_85.json`), exported to
`data/monsters/<key>/monster.json` ([data/monsters](README.md#data-monsters-readme)).
The editor either opens the catalog's own equipment editor or writes the same
`equipment` list and then runs the catalog's export:

```sh
"$GODOT" --headless --path dev_tools/combat_sprite_catalog/godot -- --export-to-game
```

`opengold_monster_export_check` fails until `data/monsters` matches the
records, so both are committed together. In a fight a monster uses only its
held weapons, potions, wands and scrolls; armor, rings and other worn gear are
loot. The editor shows which item counts (`CreatureData::creature`).

<a id="dev_tools-docs-creature-stats-editor-interface-3-fight-ratings-and-stat-lines-per-record-conversionsjson"></a>
### 3. Fight ratings and stat lines per record: `conversions.json`

The conversion tables that were in `src/OpenGold.Core/src/rolf_tour.cpp` are
in this file, every value kept (188 records in 22 entries). The maps, banks and
`shared_with` lists stay in code. One entry per area:

```json
{
  "format": "opengold-conversions-v1",
  "areas": [
    {
      "scripts": [3, 4, 5, 7],
      "bank": 5,
      "name": "Valjevo Castle",
      "audit": "docs/PROJECT-REFERENCE.md",
      "creatures": [
        {"record": 85, "definition": "castle-knight", "fit_xp": 700, "award_xp": 700}
      ]
    }
  ]
}
```

- `scripts` are the area scripts the entry is for; the castle's four scripts
  share one entry, so a castle record has one rating. `bank` is the `MONnCHA`
  archive number.
- `definition` is a `combat.rules` key. `fit_xp` sizes the fight; `award_xp`
  is the experience the fight gives.
- `audit` names the area's audit, whose conversion table requirement 17 updates.

**The game** (`load_encounter_data`, `src/OpenGold.Core/src/encounter_data.cpp`)
refuses, naming the file, the entry and the field: a missing file, an unknown
format, a script in two entries, a record twice in one entry, a value that is
not a whole number in range (records 0-255, XP 0-1,000,000), and an empty
definition. When it loads the original's files it also refuses a script that
is no area of the entry's bank, and a record missing from the player's
`MONnCHA` archive. A record the scripts load that has no entry still stops the
game when it is loaded.

**Tests:** `opengold_encounter_data_tests` reads the shipped file (record 85 in
the castle is `castle-knight`, 700 and 700), checks that `combat.rules` defines
every `definition`, and refuses broken files. The route tests pass unchanged.

<a id="dev_tools-docs-creature-stats-editor-interface-4-fight-changes-overridesjson"></a>
### 4. Fight changes: `overrides.json`

A fight is one `LOAD MONSTER` instruction in an original script, named by its
archive, record and address: `ECL5.DAX:7:0xA60D` is the instruction that loads
twelve of record 85, with icon 11, against Tyranthraxus.
`opengold_scripts --inspect GAME_DIR ECL5.DAX 7` lists a script's
instructions. An override replaces what that instruction loads:

```json
{
  "format": "opengold-encounter-overrides-v1",
  "overrides": [
    {
      "site": "ECL5.DAX:7:0xA60D",
      "original": {"record": 85, "count": 12},
      "count": 6,
      "reason": "Short reason, also written to docs/PROJECT-REFERENCE.md"
    }
  ]
}
```

- `record`, `count` and `icon` are what the instruction now loads; one left
  out keeps the original's, and at least one is given. A changed record keeps
  the instruction's icon unless `icon` names another; a creature with art in
  `data/monsters` shows its art either way.
- `count` is still sized: the game shrinks it to the party's XP budget and to
  one creature per living member, and then applies the difficulty. So `count`
  is the most the party can meet.
- `original` records what the script loads, as a check.
- Fights whose script reads the record or count from its variables, such as
  Podol Plaza's roaming groups, cannot be overridden in this version. The
  tool lists them as read-only.

**The game** applies the override where `LOAD MONSTER` stages creatures
(`EncounterHost::load_monster`, `encounter_host.cpp`), before the
encounter is sized. The record's conversion, gear and art are the new
record's. A missing file means no overrides. The loader refuses, naming the
site: an unknown format, a malformed site, a site twice, a count outside 1-250,
an override that changes nothing, and one without a reason. When the game
loads the original's files it refuses a site whose script is not an area of
that bank, a site that is not a `LOAD MONSTER` of the `original` record and
count written in the script, and a record that a map of that script does not
convert. So a bad override stops the game as it starts, never in a fight.

**Tests:** `opengold_encounter_data_tests` refuses broken files.
`opengold_encounter_override_tests` (the original files, `OPENGOLD_GAME_DIR`)
overrides the Slums orcs at (13,1), `ECL2.DAX:20:0x9E65`, to goblins and checks
the fight the party meets, and that the game refuses a mismatched original, a
site at another instruction, an unconverted record and the wrong bank.

<a id="dev_tools-docs-creature-stats-editor-interface-5-companions-companionsjson"></a>
### 5. Companions: `companions.json`

The companions that were written in `src/OpenGold.Core/src/companions.cpp`
(Skullcrusher, the mad fighter, Dirten, Fatima, the mystic, Genheeris) are in
this file, each built exactly as before. The eight hirelings of New Phlan's
training hall (`MON3CHA` 108, 103, 122, 36, 111, 112, 109 and 110) joined them
in #1465:

```json
{
  "format": "opengold-companions-v1",
  "companions": [
    {
      "bank": 5,
      "record": 88,
      "name": "Genheeris",
      "note": "Where the values come from",
      "race": "human",
      "gender": "male",
      "class": "wizard",
      "alignment": "neutral_evil",
      "background": "sage",
      "rolled": [10, 10, 9, 14, 10, 10],
      "background_increase": {"plus_two": "intelligence", "plus_one": "constitution"},
      "level": 6,
      "items": []
    }
  ]
}
```

- `bank` and `record` are the `ADD NPC` record the companion replaces.
- `rolled` are the six ability rolls before the background's increase, in the
  order Strength, Dexterity, Constitution, Intelligence, Wisdom, Charisma.
- The game builds the companion at level 1 and advances it to `level` with
  the rules' default choices. Training choices stay the rules' defaults.
- `items` are added after advancing, in order, each as
  `{"key": "mace", "name": "Mace", "quantity": 1, "original_type": 23}` (Dirten's
  mace). `quantity` is 1 when left out; `original_type` is the original's item
  type, or absent.
- `spells`, which may be left out, are the cantrips and level-1 spells the
  companion is made with, as `["guidance", "bless", "cure_wounds"]`. The
  levels after the first choose their own.

**The game** (`load_companions`, `build_companion`,
`src/OpenGold.Core/src/companions.cpp`) reads the file as it starts. The
loader refuses, naming the companion: an unknown format, an empty name, class,
background or alignment, an explicitly empty race or gender, a level outside 1-15, a roll outside
3-18 or not six of them, an unknown ability or the same one twice in
`background_increase`, an item without a key or name, a spell that is not a
key, and a `bank` and `record` given twice. The rules check the keys when the companion is built: an
unknown race, class, background or alignment, or a level the class cannot
reach, stops the game when a script adds that NPC. A companion who has already
joined keeps the character in the save; a change applies to the next time
someone joins. Omitted race and gender values are chosen from the campaign's
class-compatible creation choices. The tools preview the first candidate. NPCs
with no saved portrait receive an exact race/gender/class match from the enabled
portrait packs; no match retains the usual fallback. The chosen identity and
portrait are saved with the character (#1457).

**Tests:** `opengold_companion_data_tests` builds each shipped companion and
compares its level, Hit Points, scores, features, spells and items with what
the code built before the move, builds an edited one at a new level with new
gear and one with its level-1 spells, and refuses broken files.

<a id="dev_tools-docs-creature-stats-editor-interface-6-wandering-encounter-chances-chancesjson"></a>
### 6. Wandering encounter chances: `chances.json`

The original has no single wandering-encounter percentage. Each area's script
sets its own chances with numbers written in its instructions, and that is what
an edit changes:

- **On a step.** The script rolls a `RANDOM n` (0 to n) into a variable and
  meets a group when a `COMPARE` of that variable with a number succeeds, often
  with additions in Search mode. The Slums roll `RANDOM 13` (ECL2:20 0x9B3A)
  and meet a group above 12 (0x9B60): 1 in 14 a step.
- **On a rest.** The script `SAVE`s the rest check's interval into cell 0x6DD2
  (28114) and its chance in percent into 0x6DD3 (28115); the engine rolls d100
  every interval of 5-minute steps. The Slums save 24 and 24 (0x9A3C, 0x9A42):
  a 24% check every 2 hours.

An entry replaces one such number:

```json
{
  "format": "opengold-encounter-chances-v1",
  "chances": [
    {"site": "ECL2.DAX:20:0x9B60", "operand": 1, "original": 12, "value": 13,
     "reason": "Fewer street groups"}
  ]
}
```

- `site` is the instruction and `operand` the number's place in it (0 or 1);
  `original` is the number the player's script holds there, and `value` the new
  one, 0 to 255.
- Only a `RANDOM`'s range (operand 0), either side of a `COMPARE`, or the value
  of a `SAVE` into 0x6DD2 or 0x6DD3 can be changed; the game refuses anything
  else, and an `original` the script does not hold, when it loads.
- The game reads the new number where the script is decoded. The script's
  bytes, which saves keep, stay the original's, so removing the entry restores
  the original's chance in every save.

`opengold_scripts --inspect GAME_DIR ECLn.DAX SCRIPT` lists a script's
instructions with their addresses and operands (`tag=0` or `2` is a written
number). Each area's rest profile is its `SAVE n {tag=1,value=28114}` and
`{tag=1,value=28115}` lines; some areas have several, for different places
(an inn, a cleared camp). The step rolls traced so far:

| Area | Roll | Meets a group | Chance a step |
| --- | --- | --- | --- |
| The Slums (ECL2:20) | `RANDOM 13` at 0x9B3A | above 12 (0x9B60, operand 1); +4 in Search mode (0x9B47), +5 after the fortune teller's murder (0x9B57) | 1 in 14 |
| Podol Plaza (ECL1:18) | `RANDOM 25` at 0x9AEA | off a mission on 0 (0x9B32), above 18 searching (0x9B44); on one, 0-2 is a rumour (0x9AFB) and a group above 21 (0x9B06), above 16 searching (0x9B18); none after 9 wins (0x9B27) | 1 in 26; 4 in 26 on a mission |
| The central wilderness (ECL7:26) | `RANDOM 19` at 0xA0E7 | on 0 (0xA0F3) | 1 in 20 |
| The western wilderness (ECL6:25) | `RANDOM 19` at 0xA0B3 | on 0 (0xA0BF) | 1 in 20 |
| The eastern wilderness (ECL8:27) | `RANDOM 19` at 0x9EA7 | on 0 | 1 in 20 |

A higher Slums step chance also meets the party more often in
`opengold_godot_area_crossing`, which steps from New Phlan into the Slums and
loads its fixture again, up to 8 times, when monsters meet it; raise its
attempts or change its route with such an edit.

The other areas' step rolls are still to be traced (**game work**): a
`RANDOM`'s variable often feeds more than the encounter, such as Podol Plaza's
rumours, so each needs reading before its numbers are offered as a chance.

**Tests:** `opengold_encounter_data_tests` refuses broken files.
`opengold_encounter_override_tests` (the original files) changes the Slums
roll, its threshold and its rest chance, checks that the script machine rolls
and saves the new numbers while the script's bytes stay the original's, and
that the game refuses a wrong `original`, an `ADD` and a `RANDOM`'s destination.

<a id="dev_tools-docs-creature-stats-editor-interface-the-edits-file"></a>
### The edits file

The tool writes its pending changes to
`dev_tools/creature_stats_editor/edits/edits.json`:

```json
{
  "format": "opengold-creature-edits-v1",
  "edits": [
    {"change": "hit_points", "definition": "castle-knight", "from": 52, "to": 60,
     "reason": "Sturdier guards"},
    {"change": "new_stat_line", "definition": "tower-knight", "copy_of": "castle-knight",
     "reason": "The tower's guards alone"},
    {"change": "spell_profile", "definition": "castle-mage",
     "from": {"spell_slots": 4, "casting_bonus": 5, "level": 4},
     "to": {"spell_slots": 4, "casting_bonus": 5, "level": 4}, "reason": "..."},
    {"change": "conversion", "script": 7, "record": 85,
     "from": {"record": 85, "definition": "castle-knight", "fit_xp": 700, "award_xp": 700},
     "to": {"record": 85, "definition": "tower-knight", "fit_xp": 900, "award_xp": 700},
     "reason": "The guards fight as the tower's knights"},
    {"change": "override", "site": "ECL5.DAX:7:0xA60D", "from": null,
     "to": {"site": "ECL5.DAX:7:0xA60D", "original": {"record": 85, "count": 12},
            "count": 6, "reason": "Half the guards"},
     "reason": "Half the guards"},
    {"change": "chance", "site": "ECL2.DAX:20:0x9B60", "operand": 1, "from": null,
     "to": {"site": "ECL2.DAX:20:0x9B60", "operand": 1, "original": 12, "value": 13,
            "reason": "Fewer street groups"},
     "reason": "Fewer street groups"},
    {"change": "companion", "bank": 5, "record": 88, "from": {"...": "the entry now"},
     "to": {"...": "the entry with level 8"}, "reason": "A stronger turncoat"}
  ]
}
```

- Every edit has a `change` and a one-line `reason` (requirement 17).
- **`from` and `to`.** `from` is the value as the tool read it and `to` the new
  one. For `conversion`, `override`, `chance` and `companion` each is the whole
  entry exactly as its data file holds it, or `null` for none: `from: null` adds
  an entry, `to: null` removes it, so removing an override or a chance restores
  the original's. A `conversion` names the area by any of its `scripts`; the
  castle's four scripts share one entry.
- The edits apply in order, so a `new_stat_line` can be followed by edits of
  the new line.
- **Conflicts.** The importer refuses an edit whose `from` is not what the data
  holds, as when someone changed the value since the tool read it, and an edit
  whose `to` is already there counts as applied. So importing the same file
  twice changes nothing, and a stale edit is never applied on top of a newer
  value.

<a id="dev_tools-docs-creature-stats-editor-interface-importing"></a>
### Importing

```sh
cmake --build build/macos-universal --target opengoldbox_import_edits
```

runs `opengold_import_edits` and then copies `data/rules`, `data/encounters`,
`data/companions`, `data/monsters` and the new wall art into the game project
(`src/OpenGoldBox/godot/data/`), in a second or so and without building the
game. A game started afterwards plays with the edits; one already running keeps
the files it read when it started. The packaged app (`OpenGoldBox.app`) gets
them with the next full build. `opengoldbox_game_data` does the copy alone, as
after a catalog export of gear.

The importer can also be run alone:

```sh
build/macos-universal/opengold_import_edits [--check] [--repo DIR] [--edits FILE] [--game GAME_DIR]
```

- `--check` reports what an import would do and writes nothing: the tool runs
  it to show the user the result before saving (requirement 19).
- `GAME_DIR` (default the Pool of Radiance folder the game finds,
  `OPENGOLD_GAME_DIR` looked in first) is the player's install. With it the
  importer also loads the game's areas from the original's files, so a fight
  override, a chance or a record the player's scripts do not match is refused
  at import. Without it those checks wait until the game starts.
- It prints a JSON report and exits 0, or prints `{"ok": false, "error": ...}`
  naming the edit and exits 1, having written nothing:

```json
{
  "ok": true,
  "edits": [
    {"change": "hit_points", "subject": "castle-knight", "status": "applied", "summary": "Hit Points 52 to 60"}
  ],
  "files_changed": ["data/rules/srd-5.2.1/combat.rules", "src/OpenGold.Rules.Srd5/src/srd5.cpp", "docs/CAMPAIGN-GUIDE.md", "docs/PROJECT-REFERENCE.md"],
  "rules_version": "0.6.276"
}
```

`status` is `applied` or `already applied`. Before writing, the importer loads
the edited `combat.rules` with the rules module, the encounter and companion
files with the game's loaders, checks that every conversion's stat line exists,
builds every companion, and with `GAME_DIR` loads the game's areas. It writes
each file beside itself and renames it over the old one.

After a successful import the tool clears its `edits` list. The changed files
are ordinary repository changes: they are committed with the full test suite
passing (CLAUDE.md), and after a `combat.rules` change the AI lab's scenario
packs are rebuilt.

<a id="dev_tools-docs-creature-stats-editor-interface-7-reading-results-toolscreature_datah"></a>
### 7. Reading results: `tools/creature_data.h`

Built 2026-11-04, as a library the editor links in place of the planned
command-line program `opengold_creature_data`. `CreatureData` reads the
repository's `data/` and the player's install with the game's loaders, and
answers each query in JSON:

| Query | Answers |
| --- | --- |
| `creatures()` | Every converted record: area, scripts, bank, record, name, `definition`, `fit_xp`, `award_xp`, the original's Hit Points and AC, the records that share the `definition`, and the entry as `conversions.json` holds it. |
| `creature(script, record)` | The creature as a fight fields it, at each difficulty: AC, Hit Points, initiative, speed, attacks with to-hit and damage, saves and spellcasting (`RulesModule::creature_stats` of `staged_fighter`, after `apply_difficulty`); each gear item and what a fight uses it for. |
| `creature_art(script, record)` | The combat art the area's first fight draws it with. |
| `stat_lines()` | Every `creature` row: key, Hit Points and spellcasting profile. |
| `encounters()` | Every `LOAD MONSTER`: site, area, the fight it belongs to, the record, count and icon written in the script (or the variable each is read from, which makes it read only), and the override. |
| `fight(site, levels, challenge)` | For a party of those levels: at each difficulty, the XP budget and the count met of each group (`staged_groups`, `fit_encounter_to_difficulty`). |
| `companions()` | Each companion built with `build_companion`: level, Hit Points, scores, saves, features, spells and items, with its entry. |
| `chances()` | Every number `chances.json` may change: each `RANDOM`'s range, each `COMPARE` of a rolled variable, each `SAVE` of the rest check, with the entry that changes it. |

For the castle's guards, `fight("ECL5.DAX:7:0xA60D", {10,10,10,10,10,10,10,6}, 33)`
meets 8 at Normal.

The rules for which `LOAD MONSTER` an override can change and which operand a
chance can change are the game's own (`written_load_monster`,
`is_chance_operand` in `encounter_data.h`), used by the game's loader and the
editor alike.

**Tests:** `opengold_creature_data_tests`, with the original files.

<a id="dev_tools-docs-creature-stats-editor-interface-8-documentation-the-importer-writes"></a>
### 8. Documentation the importer writes

- **Change log.** Each applied edit gets an entry at the end of
  [Rules and combat](../../docs/PROJECT-REFERENCE.md#rules-and-combat): `- **Subject** (date). Reason. Creature
  Stats Editor: what changed.`, ending with a hidden marker such as
  `<!-- creature-edit hit_points castle-knight -->`. A later edit of the same
  value replaces that entry instead of adding a second one. An edit already
  applied writes nothing.
- **Comments** above changed stat lines in `combat.rules` (section 1).
- **Audit provenance.** The importer does not rewrite the historical area audits.
  The old `docs/audits/` files are retained through immutable source-record links
  in [the project reference](../../docs/PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance).
  A conversion's `audit` is a provenance label, not an instruction to recreate
  those deleted files. Record new findings in the retained guides.

<a id="dev_tools-docs-creature-stats-editor-interface-order-of-work"></a>
### Order of work

Built 2026-11-03: `conversions.json`, `overrides.json`, `companions.json`,
their loaders and checks, and `opengoldbox_game_data`. Also built
2026-11-03: `chances.json`, the edits file and `opengold_import_edits`, and
`opengoldbox_import_edits`. With them the tool can edit Hit Points,
spellcasting, stat lines, fight ratings, fight creatures and counts, wandering
and rest chances, and companions, and put the edits in the game. Gear goes
through the catalog's export.

Built 2026-11-04: the editor, and the library of section 7 it reads the game
through.

Still to build (**game work**): tracing the step rolls of the areas not in
section 6's table.

Each step is pushed with the full test suite passing, and with no change to
the game's behavior until the tool writes an edit.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/docs/creature-stats-editor-interface.md).

<a id="dev_tools-docs-creature-stats-editor-requirements"></a>
## Creature Stats Editor: requirements

How the edits reach the game: [the interface](README.md#dev_tools-docs-creature-stats-editor-interface)
and [the importer's guide](README.md#dev_tools-docs-creature-edits-import).

Requirements for a developer tool that changes a monster's or NPC's Hit Points,
level and gear, and the encounters they fight in. Written
2026-11-03, after Tyranthraxus's guards had to be lowered from the original's 87
Hit Points to the SRD Knight's 52 by hand
([DEVIATIONS](../../docs/PROJECT-REFERENCE.md#docs-deviations)).

Decided (the user, 2026-11-03): it is a Godot tool, like the
[Combat Sprite Catalog](README.md#combat-sprite-catalog). Encounters are editable
too, including their fight rating. Changed 2026-11-04 (the user): Claude
builds it instead of Codex, linking the game's own code without duplicating
it. Built 2026-11-04: [the editor's guide](README.md#dev_tools-docs-creature-stats-editor) says what
it does and what is not built yet.

<a id="dev_tools-docs-creature-stats-editor-requirements-why"></a>
### Why

Changing one of these numbers today means finding the right file, knowing its
format, and then remembering everything that has to follow the change. For the
guards that meant:

- the stat line in [combat.rules](../../data/rules/srd-5.2.1/combat.rules) and its
  comment;
- the rules version in `srd5.cpp`, and in [Campaign saves](../../docs/CAMPAIGN-GUIDE.md#docs-saves);
- an entry in [Deviations from the original game](../../docs/PROJECT-REFERENCE.md#docs-deviations);
- the conversion table in the area's audit;
- a test.

It also meant knowing what the game actually uses. The guards' saved gear lists
plate armor +2 and a ring of protection +3, but a monster's Armor Class comes
from its stat line, so the armor and the ring change nothing in a fight. The tool
should make all of this visible and do the bookkeeping.

<a id="dev_tools-docs-creature-stats-editor-requirements-where-the-values-live-now"></a>
### Where the values live now

| What | Where | Read by |
| --- | --- | --- |
| A monster's AC, Hit Points, attacks, saves and abilities | `creature` and following rows in `data/rules/srd-5.2.1/combat.rules` | the rules module |
| Which stat line an original record uses, and the XP that sizes the fight and the XP it awards | `data/encounters/conversions.json` (e.g. record 85, `castle-knight`, 700, 700), which was code in `rolf_tour.cpp` until 2026-11-03 | the game |
| A monster's gear: held weapons, potions, wands, scrolls | the Combat Sprite Catalog's `json/` records, exported to `data/monsters/` | the game |
| Metal armor, for Heat Metal | `equipment` rows in `combat.rules` ([CREATURE-EQUIPMENT](../../docs/RECOVERY-GUIDE.md#docs-creature-equipment)) | the rules module |
| A companion's class, level, scores and gear (Genheeris, Dirten, Fatima and the others) | `data/companions/companions.json`, which was code in `companions.cpp` until 2026-11-03 | the game |
| What each difficulty does to Hit Points and counts | `src/OpenGold.Core/include/opengold/difficulty.h` (DIFF-2) | the game |
| Which creatures a fight has, and how many | the original's scripts (`LOAD MONSTER` record and count, e.g. ECL5.DAX:7 at 0xA60D loads twelve of record 85), and a few script tables such as Podol Plaza's roaming groups | the game, from the player's install |
| How many of them the party meets | the encounter sizing: the party's SRD XP budget at the encounter challenge, at most one creature per living member, then the difficulty (`src/OpenGold.Core/src/encounter_budget.cpp`) | the game |

A monster has no level of its own. "Level" applies to:
- companions, who are real characters with a class level;
- the few stat lines that cast spells. A spellcaster's level is its spell slots
  and casting bonus, such as the castle's mages, which use the nomad shaman's
  level-4 Wizard profile.

<a id="dev_tools-docs-creature-stats-editor-requirements-requirements"></a>
### Requirements

<a id="dev_tools-docs-creature-stats-editor-requirements-choosing-a-creature"></a>
#### Choosing a creature

1. List every original creature record the game converts, by area and record
   (`MON5CHA.DAX:85`). Show its catalog name, the stat line it uses and the
   original's Hit Points, read from the player's install.
2. List the companions, with class, level, scores and gear.
3. Search by name, stat-line key or record.

<a id="dev_tools-docs-creature-stats-editor-requirements-showing-what-the-game-uses"></a>
#### Showing what the game uses

4. For a monster, show its effective combat values: AC, Hit Points, attacks with
   to-hit and damage (after its held weapon replaces the stat line's dice), saves
   and abilities. Build these values with the game's own rules module and
   loaders, not by re-reading the files a second way.
5. Mark gear the fight ignores. A monster's armor, rings and other worn items
   do not change its AC; only held weapons, potions, wands and scrolls count.
   The rest shows as loot only.
6. Show Hit Points at each difficulty (Easy 60% to Infernal 320% as of
   2026-11-03) and the fight
   rating (XP) that sizes encounters.
7. List every record that shares the stat line. Changing `slums-goblin` also
   changes Podol Plaza's and the Temple of Bane's goblins.

<a id="dev_tools-docs-creature-stats-editor-requirements-changing-a-creature"></a>
#### Changing a creature

8. Hit Points: set a stat line's Hit Points. Offer the original's value and the
   SRD stat block's value, with their sources (e.g. "original 87", "SRD Knight
   52").
9. Split a stat line: when the change should affect only some records, copy the
   stat line under a new key and point those records at it.
10. Level, for companions: set the class level. The tool rebuilds the companion
    the way the game does, with the rules' default choices for each level it
    reaches, and shows the new Hit Points, features and spells.
11. Level, for spellcasting stat lines: choose a profile level (spell slots and
    casting bonus) from the profiles the rules already define. The tool does not
    invent new profiles.
12. Gear, for monsters: add, remove or replace held weapons, potions, wands and
    scrolls, using the items the game converts. The Combat Sprite Catalog
    already edits this list; the tool either uses the catalog's editor or writes
    the same record and runs the same export. There must not be two gear
    editors that disagree.
13. Gear, for companions: add, remove and equip items from the game's item
    list, as the shop and inventory screens allow.
14. Refuse values the rules would reject: Hit Points of 0, a second armor, a
    third ring, a weapon the creature has no hands for.

<a id="dev_tools-docs-creature-stats-editor-requirements-keeping-the-repository-consistent"></a>
#### Keeping the repository consistent

15. Write only to the files the game reads (`data/`, including the data files of
    requirements 28 to 30). The game never reads `dev_tools/`.
16. When a change alters the rules content, raise the rules version in
    `srd5.cpp` and in `docs/CAMPAIGN-GUIDE.md`, and say that saves made before the
    change can no longer be loaded (pre-1.0 policy).
17. When a value departs from the original's, require a one-line reason and
    add or update the creature's entry in `docs/PROJECT-REFERENCE.md`.
18. Update the comment beside the stat line in `combat.rules`.
19. Show the change as a diff before saving and save nothing until the user
    confirms.

<a id="dev_tools-docs-creature-stats-editor-requirements-measuring-a-change"></a>
#### Measuring a change

20. Offer to replay the fights that use the creature in the
    [AI lab](../ai_lab/README.md#ai-lab), before and after, and show wins and Hit Points left at
    each difficulty. The AI lab's scenario packs carry the rules version, so
    the tool rebuilds the pack, or plays the "before" from the old stat line.

<a id="dev_tools-docs-creature-stats-editor-requirements-encounters"></a>
#### Encounters

21. List every fight the game stages: area, script and place (record and
    address, and the map square where the party meets it), with the original's
    groups, records and counts and the text that announces it. Fights the
    script rolls from tables, such as Podol Plaza's roaming groups, list their
    tables.
22. For a chosen fight and a reference party (a party from an AI lab scenario,
    or levels and size the user enters), show what the game makes of it at each
    difficulty: the XP budget, each group's rating, and how many creatures of
    each group are met. Computed by the game's own sizing code. The
    Tyranthraxus guards were this case: twelve loaded, eight met.
23. Fight rating: edit each creature's two values separately: the XP that sizes
    the fight and the XP the fight awards. Show which encounters each value
    changes.
24. Composition: change a fight's groups (another record, or another stat
    line for a record) and counts. The original's script stays as it is; the
    change is an override the game applies when that script loads the fight.
25. Show every override beside the original's value, and allow removing it to
    go back to the original.
26. An encounter change is a departure from the original, and follows
    requirements 17 and 19. A changed award also changes the party's
    experience, which DEVIATIONS says stays the original encounter's; the tool
    says so before saving.
27. Requirement 20 applies: replay the changed fight in the AI lab before and
    after.

<a id="dev_tools-docs-creature-stats-editor-requirements-changes-the-game-needs-first"></a>
#### Changes the game needs first

Built 2026-11-03 ([interface](README.md#dev_tools-docs-creature-stats-editor-interface)).

28. Companions are code today. Move their definitions (class, level, scores,
    gear, original record) to a data file the game reads, for example
    `data/companions/`, keeping the game's behavior unchanged. Needed for
    requirements 10 and 13.
29. The fight ratings are code today (the conversion tables in `rolf_tour.cpp`).
    Move them to a data file the game reads, keeping every value. Needed for
    requirement 23.
30. The game has no encounter overrides. Add a data file of overrides, keyed by
    script and address, that the game applies when a script loads monsters, and
    rejects an override whose script, address or record does not exist. Needed
    for requirement 24.

Each of these is a change to the game, with its own tests, and comes before the
tool's part that needs it.

<a id="dev_tools-docs-creature-stats-editor-requirements-checks"></a>
### Checks

- A native test loads every stat line the tool can write and builds each
  companion from its data file.
- A round trip: load, change nothing, save; the files are byte for byte the same.
- The tool's displayed values match a fight's values for the same creature: one
  monster per area, staged through the game's encounter code.
- Writing a change to the rules raises the rules version, and the tool will not
  save a departure from the original without its DEVIATIONS entry.
- For every fight, the tool's count of creatures met matches what the game
  stages for the same party, script and difficulty.
- With no overrides, every fight stages exactly as before requirements 29 and
  30 were built.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/docs/creature-stats-editor-requirements.md).

<a id="dev_tools-docs-creature-stats-editor"></a>
## Creature Stats Editor

A Godot tool for changing a monster's Hit Points, stat line, spellcasting and
fight ratings, what a fight loads, the scripts' wandering and rest chances, and
the companions who join the party. It shows what the game makes of each
value and publishes changes straight into the game's data.

Decided 2026-11-04 (the user): Claude builds the editor, and it runs the game's
own code instead of a copy. The [requirements](README.md#dev_tools-docs-creature-stats-editor-requirements)
list what it is for; the [interface](README.md#dev_tools-docs-creature-stats-editor-interface) has
each data file's rules.

<a id="dev_tools-docs-creature-stats-editor-running-it"></a>
### Running it

From the repository root:

```sh
dev_tools/creature_stats_editor/run.sh
```

It finds the original game's files as the game does; a folder passed as its
argument, or `OPENGOLD_GAME_DIR`, is looked in first. Set `GODOT_BIN` if Godot 4.5
or newer is not at `/Applications/Godot_mono.app/Contents/MacOS/Godot`.

The script builds the editor's extension in `build/creature-stats-editor`
from the game's own libraries, stages the editor's Godot project in
`build/creature-stats-editor/project` and opens it. The first run builds
godot-cpp and takes a few minutes; later runs take seconds.

<a id="dev_tools-docs-creature-stats-editor-how-it-works"></a>
### How it works

```
Creature Stats Editor (Godot, dev_tools/creature_stats_editor/godot)
  │  CreatureEditor, the editor's extension (native/creature_editor.cpp)
  ▼
tools/creature_data.cpp      reads data/ and the original's files with the game's
                             loaders; computes values with the game's rules,
                             staging and encounter sizing
tools/creature_edits.cpp     the importer: checks the edits with the game's code
                             and writes data/ and the bookkeeping, all or nothing
  │  Publish
  ▼
data/, srd5.cpp, docs/CAMPAIGN-GUIDE.md, docs/PROJECT-REFERENCE.md
  │  opengoldbox_game_data, run by Publish
  ▼
src/OpenGoldBox/godot/data/  what a game started afterwards reads
```

- **One code path.** The editor computes nothing itself. A monster's AC,
  attacks and Hit Points come from the rules module
  (`RulesModule::creature_stats`) for the creature `staged_fighter` builds, with
  the difficulty `apply_difficulty` applies, exactly as a fight fields it. A
  fight's size comes from `staged_groups` and `fit_encounter_to_difficulty`, as
  the game sizes it. A companion is built with `build_companion`.
- **The importer is the same one** the command line uses
  (`opengold_import_edits`, [guide](README.md#dev_tools-docs-creature-edits-import)); the editor calls
  it in process, with the edits it holds.
- **Pending edits** are kept in
  `dev_tools/creature_stats_editor/edits/edits.json` (the edits file's format),
  so they survive closing the editor. Git ignores that folder. Publishing
  clears it.
- **Monster gear** is shown, with what a fight uses each item for, but edited
  only in the [Combat Sprite Catalog](README.md#combat-sprite-catalog), so there is one
  gear editor.

<a id="dev_tools-docs-creature-stats-editor-the-tabs"></a>
### The tabs

**Creatures.** Every original record an area converts, searchable by name,
stat line, area or record. A record shows:

- its combat art, the original's Hit Points and AC, and the records that share
  its stat line;
- AC, Hit Points, initiative, speed, melee and ranged attacks at each
  difficulty, met by a party of average level 2 and up (below that the harder
  levels come on gradually);
- saves and spellcasting at Normal;
- its gear: what it fights with, what it uses on Hard and above (potions,
  wands, scrolls), and what is loot only.

It can change the stat line's Hit Points (with the original's value one click
away), the two fight ratings, which stat line the record fights as, a copy of
the stat line for this record alone, and the spellcasting profile, choosing
from the profiles the rules already have.

**Fights.** Every `LOAD MONSTER` in the areas' scripts. A fight is the
`LOAD MONSTER`s that follow one another. For a party's levels and the encounter
challenge, it shows each difficulty's XP budget and the creatures met from
each group. It can override the record, the most met and the icon, or remove
an override. Fights whose script reads the record or count from a variable
are read only.

**Chances.** Every number an area's script sets a chance with that
`chances.json` may change: a `RANDOM`'s range, the number a `COMPARE` tests a
rolled variable against, and the rest check's interval and chance. Filter by
area and kind. A `RANDOM`'s variable can feed more than the encounter, so read
the script before changing one ([traced rolls](README.md#dev_tools-docs-creature-stats-editor-interface-6-wandering-encounter-chances-chancesjson)).

**Companions.** Each companion built as the game builds them: Hit Points,
scores, saves, features, spells and items. It can change the level and the
items added after advancing.

**Pending.** The edits in order. **Preview** runs the importer without writing
and shows each edit's result, the new rules version, and a diff of every file
it would change. **Publish** asks first, then writes the files, copies `data/`
into the game project with `opengoldbox_game_data`, and reads the data again.

A second change to the same thing replaces the pending edit and keeps its
`from`; a record's conversion or a companion builds on its pending change, so
fight ratings and a new stat line can be one edit. Every edit needs a
one-line reason, which goes to `docs/PROJECT-REFERENCE.md`.

**Start the game** opens the game's Godot project
(`src/OpenGoldBox/godot`), which plays with published edits. A game already
running keeps the data it read. The packaged app gets the edits with the next
`./build.sh`.

<a id="dev_tools-docs-creature-stats-editor-after-publishing"></a>
### After publishing

The changed files are ordinary repository changes. Run the full test suite and
commit them (CLAUDE.md). After a `combat.rules` change, rebuild the AI lab's
scenario packs ([AI lab](../ai_lab/README.md#ai-lab)).

<a id="dev_tools-docs-creature-stats-editor-checks"></a>
### Checks

- `opengold_creature_data_tests` (in the game's test suite, with Pool of
  Radiance's files found as the game finds them): what the editor shows against the game: the castle's
  guards at each difficulty, eight of twelve met by the reference party, the
  Slums' chances, the companions.
- `opengold_creature_edits_tests`: the importer, including edits held in memory
  and the diffs Preview shows.
- `dev_tools/creature_stats_editor/check.sh`: drives the editor's screen
  headless: the lists, each tab, combining edits, Preview, a stale edit's
  refusal, and Publish into a scratch copy of the repository's files.

<a id="dev_tools-docs-creature-stats-editor-not-built-yet"></a>
### Not built yet

- Replaying a changed fight in the [AI lab](../ai_lab/README.md#ai-lab) before and after
  (requirements 20 and 27).
- A fight's map square and the text that announces it (requirement 21).
- Showing a creature's values with pending edits before they are published;
  Preview shows the files instead.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/docs/creature-stats-editor.md).

<a id="dev_tools-docs-humanoid-height-audit"></a>
## Humanoid combat sprite height audit

The [per-record estimates](../docs/humanoid-height-estimates.csv) cover all 175 saved
humanoid-shaped combat records: 14 Small, 143 Normal, and 18 Tall. Together they
have 221 ready/action weapon-set pairs. Identical image hashes reduce those to
157 distinct pairs; every distinct pair was inspected with both frames side by
side against the same fixed height line. Reused pairs inherit that visual review.

One combat square is 5 feet tall. The review measures the visible body from
planted feet to the top of the head, excluding weapons, raised arms, hair,
horns, and spell effects. Floating figures use their visible lower body or
vapor base. The preview uses the catalog's fixed scales: Small 1.0, Normal
1.45, and Tall 2.1. The ready frame establishes the base anchor for both
frames; the action frame must retain the same body height and position.

- Small: compare with each record's saved `height_feet` target, from 2 to 4 feet.
- Normal: a full 5-foot body, including every Orc.
- Tall: about 1.7 squares, or 8 to 9 feet, where its saved footprint permits.

The CSV's visual estimates are deliberately rounded art-direction judgments,
not anatomical measurements or new creature statistics. Each row gives the
record key, its saved tier and target, the number of reviewed pairs, and the
result. The ready/action review found no remaining clearly wrong-height pair
in the integrated replacement art. File existence and regeneration flags alone
were **not** used as evidence of height correctness.

The old main checkout had displayed a roughly 3-foot Orc because corrected
replacement art had remained on a separate branch. That art and the other
reviewed pairs were integrated into `main` after this visual audit. The
[generation and review workflow](README.md#dev_tools-combat_sprite_catalog-generation-readme)
remains the acceptance procedure for any later art replacement.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/dev_tools/docs/humanoid-height-audit.md).

<a id="docs-codex_combat_sprite_work"></a>
## Codex: combat sprite work

Written 2026-11-02; retained as a historical assignment. The status table below
is that day's plan, not a live task queue. At the 2026-12-11 documentation audit,
Hill Giant `MON5CHA.DAX:55` and Fire Giant `MON5CHA.DAX:56` had clear regeneration
flags; the fifth-level Fighter and Dwarven Fighter remained flagged. The bundle
test's only pending-art exception was `MON6CHA.DAX:101`. These are saved-state
checks, not a new visual approval or authorization to resume art generation.
Follow the current generation workflow and the user's current task scope.

<a id="docs-codex_combat_sprite_work-why-this-work-exists"></a>
### Why this work exists

A monster can fire a ranged attack only when its gear allows it, and it shows a
ranged sprite only when it has exported art for that weapon. These lists can
disagree. When they do, the monster fires while still drawn with the wrong
weapon. The game code is fixed. What remains is art and catalog data, and that is
your job.

<a id="docs-codex_combat_sprite_work-what-to-do-in-order"></a>
### What to do, in order

| # | Monster | Original work | Status at the 2026-11-02 handoff |
|---|---|---|---|
| 1 | Hill Giant, `MON5CHA.DAX:55` | Review existing art, clear flag, export | Ready |
| 2 | 5th Lvl Fighter, `MON6CHA.DAX:101` | Re-review the spear art, clear flag, export | Ready |
| 3 | Dwarven Fighter, `MON6CHA.DAX:48` | Finish the review, clear flag, export | Ready |
| 4 | Fire Giant, `MON5CHA.DAX:56` | Add a boulder and generate new art | Ready |
| 5 | 18 shield-bearers | Melee art without a shield | Ready, after tasks 1 to 4 |

Do one task per commit. Finish and push a task before starting the next.

<a id="docs-codex_combat_sprite_work-rules-you-must-not-break"></a>
### Rules you must not break

1. **Read first.** Read these in full before touching anything:
   `dev_tools/combat_sprite_catalog/README.md`,
   `dev_tools/combat_sprite_catalog/generation/rules.txt` and
   `dev_tools/combat_sprite_catalog/README.md`. They govern every image.
2. **Stay in scope.** Change only the files this document names. Do not change
   C++ (one line of a test in tasks 1, 2 and 4 is the only exception), rules,
   `combat.rules`, scenes, or any other monster.
3. **Never touch art that is not named in your task.** Do not regenerate art
   "while you are there". Do not delete old art folders, such as
   `art/mon5cha_dax_55/default`, `art/mon6cha_dax_101/default` or
   `art/mon6cha_dax_48/item_002__one_hand`.
4. **Never edit `data/monsters` by hand.** It is only ever written by the export.
5. **Never use original game art as a reference.** That includes extracted
   sprites, contact sheets and the `default` art of a record if it came from the
   original.
6. **The user clears the way, not you.** Clearing `flag_for_regeneration` puts the
   art in the game. Before you clear any flag, show the user the final `ready.png`
   and `action.png` for every set on that monster, and wait for their approval.
   Their approval applies only to those exact images. If you change an image, ask
   again.
7. **Tick a review item only if you really inspected it.** A passing file check
   does not prove the art is correct. Do not copy old `review.json` answers, and
   do not set a check to `true` to make `accept` pass.
8. **Do not bypass failures.** No `--no-verify`, no deleting or weakening a test.
   If a check fails and you do not understand why, stop and tell the user.
9. **If an instruction here seems to conflict with the workflow README, stop and
   ask.** Do not choose for yourself.

<a id="docs-codex_combat_sprite_work-set-up-once-per-session"></a>
### Set up, once per session

```bash
cd /Users/edmond/src/OpenGold
git pull --ff-only origin main
git worktree add -b codex/combat-sprite-work ../OpenGold-codex-sprites origin/main
cd ../OpenGold-codex-sprites
```

Before each task, bring the worktree up to date: `git rebase origin/main`.

Set these in every shell you use:

```bash
godot_bin=/Applications/Godot_mono.app/Contents/MacOS/Godot
tool_dir="$PWD/dev_tools/combat_sprite_catalog"
export OPENGOLD_GAME_DIR=/Users/edmond/POOLRAD
```

<a id="docs-codex_combat_sprite_work-how-to-finish-any-task"></a>
### How to finish any task

Do these after the user has approved the art.

1. Clear **Flag for Regen** through the catalog's Save
   (`./dev_tools/combat_sprite_catalog/run.sh`). Confirm with `git diff` that nothing
   else in the JSON moved, except that Save may add the `<weapon id>__one_hand` set
   described in task 5. The 5th Lvl Fighter gains one. Leave its art for task 5, and
   do not hold the fighter's flag for it: the export leaves out a set with no art.
2. Export, using the script in **The export script** below. It must print `Exported`.
3. Check that the export changed only your monster:
   ```bash
   git status --short data/monsters
   ```
   If any other monster's folder appears, **stop**. Do not commit it, and tell
   the user.
4. Update the test, if the task says to (see below).
5. Run the targeted checks:
   ```bash
   cmake --preset macos-universal -DOPENGOLD_GAME_DIR="$OPENGOLD_GAME_DIR"
   cmake --build build/macos-universal
   ctest --test-dir build/macos-universal \
     -R "opengold_monster_bundle_tests|opengold_monster_export_check|opengold_godot_weapon_sets" \
     --output-on-failure
   ```
6. Run the full suite, which the project requires before every push to main:
   ```bash
   ctest --test-dir build/macos-universal -j8 --output-on-failure
   ```
   Every test must pass. Report any failure to the user rather than pushing.
7. Commit the catalog JSON, art, `data/monsters` and the test together, then push:
   ```bash
   git push origin HEAD:main
   ```

<a id="docs-codex_combat_sprite_work-the-export-script"></a>
#### The export script

This rewrites `data/monsters`. Use it and **not** the catalog's `--export-to-game`
flag, which hung for over three minutes in a fresh worktree when tried on 2026-11-02.
On the unchanged catalog, this script changed no file in `data/monsters`.

```bash
mkdir -p build
cat > build/export_monsters.gd <<'SCRIPT'
extends SceneTree

const MonsterExport = preload("res://scripts/monster_export.gd")

func _init() -> void:
    var error: String = MonsterExport.export_all()
    if not error.is_empty():
        printerr(error)
        quit(1)
        return
    print("Exported")
    quit()
SCRIPT
"$godot_bin" --headless --path "$tool_dir/godot" --script "$PWD/build/export_monsters.gd"
```

<a id="docs-codex_combat_sprite_work-the-test-you-must-update"></a>
#### The test you must update

`tests/monster_bundle_tests.cpp` has this line:

```cpp
const std::set<std::string> art_pending{"MON5CHA.DAX:55", "MON6CHA.DAX:101"};
```

It lists monsters that carry a ranged weapon but have no exported art for it. The
test **fails on purpose** when a listed monster gains that art, and also when an
unlisted monster lacks it.

- Task 1: remove `"MON5CHA.DAX:55"`.
- Task 2: remove `"MON6CHA.DAX:101"`.
- Tasks 3 and 4: leave the line alone.

Never add a monster to this list to make the test pass.

<a id="docs-codex_combat_sprite_work-task-1-hill-giant-mon5chadax55"></a>
### Task 1: Hill Giant, `MON5CHA.DAX:55`

**Files:** `json/mon5cha_dax_55.json`, set `item_000__ranged`.

**Facts:**
- It is flagged because the user asked for a new action pose on 2026-10-24: *the
  giant has just thrown the boulder, leaning right, with the throwing arm
  outstretched.*
- Art was installed on 2026-10-25, and `review.json` matches the current PNGs. The
  flag was never cleared.
- The record has one set only. **Do not add a club.** `MON2CHA.DAX:55` has a club;
  this one does not.

**Do this:**
1. Open the pair in the catalog and alternate it for at least a few cycles.
2. Check it against the user's direction above. The boulder must be gone from the
   hand in `action.png`, and the arm that held it in `ready.png` must be the arm
   now outstretched. Apply the throwing-arm identity gate in the workflow README.
3. Show the user the pair and ask for approval.
4. If they approve, follow **How to finish any task**, and remove this monster from
   `art_pending`.
5. If they reject it, stop and ask what to change. This record's description has no
   `IMAGEGEN PROMPT` block, and `prepare` refuses to run without one, so you must
   save the full prompt in the description first.

<a id="docs-codex_combat_sprite_work-task-2-5th-lvl-fighter-mon6chadax101"></a>
### Task 2: 5th Lvl Fighter, `MON6CHA.DAX:101`

**Files:** `json/mon6cha_dax_101.json`, sets `added_5278681468__added_5264957017`
(spear and shield) and `added_5249940073__ranged` (heavy crossbow).

**Facts:**
- This monster currently fires a crossbow with no crossbow sprite. It is the most
  visible bug in this document.
- Its spear `ready.png` was changed on 2026-10-25, after the review. **That set's
  `review.json` does not match the current image**, so its old approval is void.
- The commit that flagged it says the corrected spear grip was staged for catalog
  review. Nobody has recorded that review.
- The spear must read as a melee spear, not a thrown one.
- The crossbow's review matches its PNGs, but inspect it anyway.

**Do this:**
1. Review the spear pair from scratch: grip, spear shape, shield, scale, and planted
   boots at the same pixels in both frames.
2. Compute the current hashes and record them in that set's `review.json` with your
   name, the date and accurate `visual_checks`. Run `check` and `accept` as the
   workflow README describes.
3. Inspect the crossbow pair: loaded bolt in `ready.png`, bolt gone in `action.png`,
   the body at the same scale as the spear set.
4. Show the user both pairs and ask for approval.
5. If they approve, follow **How to finish any task**, and remove this monster from
   `art_pending`.

Two sets must both pass. Do not clear the flag with one done.

<a id="docs-codex_combat_sprite_work-task-3-dwarven-fighter-mon6chadax48"></a>
### Task 3: Dwarven Fighter, `MON6CHA.DAX:48`

**Files:** `json/mon6cha_dax_48.json`, set `added_61186225371__two_hand`.

**Facts:**
- Its `review.json` matches its PNGs, but
  `pair_reviewed_alternating_in_catalog` is `false`, so the review is unfinished.
- It carries no ranged weapon, so it is not in `art_pending` and the shot bug does
  not affect it. It is flagged only because its art is unfinished.
- It is a Small figure, `height_feet` 4. Check that height in both frames.
- It holds **one two-handed battle axe**. No shield, sword or gauntlets.

**Do this:**
1. Alternate the pair in the catalog. Check height, palette, torso continuity and
   planted boots.
2. Set that check to `true` only if you did this and it passed. Update the reviewer
   and date.
3. Show the user the pair and ask for approval.
4. If they approve, follow **How to finish any task**.

<a id="docs-codex_combat_sprite_work-task-4-fire-giant-mon5chadax56"></a>
### Task 4: Fire Giant, `MON5CHA.DAX:56`

The user approved a new boulder-throwing sprite. Today this giant throws boulders
while drawn holding only a halberd.

**Files:** `json/mon5cha_dax_56.json`, new set `added_<digits>__ranged`.

**Do not change:** the halberd set `added_164509205__two_hand`, the `default` folder,
or `innate_ranged fire-giant boulder` in `combat.rules`. The halberd stays readied,
so it stays the sprite the giant starts in.

**Step 1: add exactly one item.** In the catalog, use the add-gear control with the
original item type **Boulder** (type 87). Do not choose "Other gear (art only)": that
item would not count as a ranged weapon. After Save, the new entry must look like
this, and the `added_` number will differ:

```json
{
  "id": "added_1234567890",
  "kind": "weapon",
  "name": "Boulder",
  "readied": false,
  "source_hands": -1,
  "source_range": -1,
  "source_type": 87,
  "weapon_role": "ranged"
}
```

**The catalog will not give you this by default.** It classifies type 87 as `gear` with
no role, so you must change the row to a ranged weapon, as the Hill Giants' first
boulder is. If the catalog has no control for that, stop and ask the user. **`readied`
must be `false`.** Do not add the second "gear" boulder the Hill
Giants have.

Saving rebuilds `variants`. The record must end up with exactly two: the existing
halberd set and the new `added_<digits>__ranged`, with `shield_id` empty. If the
halberd entry changed in any way, stop.

**Step 2: prepare.** Save your exact image prompt in the description, under an
`IMAGEGEN PROMPT` heading, and **keep the description's existing text**. Then:

```bash
metadata_path="$tool_dir/json/mon5cha_dax_56.json"
review_dir="$PWD/build/sprite-review/fire-giant-boulder-v1"
"$godot_bin" --headless --path "$tool_dir/godot" \
  --script res://scripts/sprite_art_workflow.gd -- \
  prepare "$metadata_path" added_<digits>__ranged "$review_dir"
```

Use a new `review_dir` for every attempt.

**Step 3: generate.** Requirements for this pair:

- **The same giant.** Use this record's approved `ready.png` from
  `added_164509205__two_hand` as the identity reference, and name its role in the
  prompt: dark basalt skin with subtle ember cracks, ember-red hair and beard, dark
  forged iron armor. Do not use the Hill Giant as a reference.
- **`ready.png`:** both hands or the throwing hand hold one boulder raised, ready to
  throw. **No halberd anywhere**, not even on its back.
- **`action.png`:** just after release. **The boulder is gone**, because the game
  draws the flying boulder itself. The arm that held it is outstretched toward screen
  right at shoulder height or higher, and the giant leans right.
- **Throwing arm:** apply the throwing-arm identity gate. Trace the same shoulder from
  ready to action, and record that trace in `review.json` `notes`.
- **Size:** Tall, about 1.7 squares high, in a footprint one square wide by two tall.
  The body and feet stay in the footprint in both frames. Compare its height against
  the halberd set: it must not look smaller or larger.
- **Planted feet:** the same x and y pixels in both frames. Make `action.png` by
  editing `ready.png`, not by drawing a new giant.
- **Output:** 128 × 128, real transparency, nothing touching the border. No flames
  on the boulder, effects, ground, shadow, text, or a second figure.

**Step 4: review.** Follow sections 3 and 4 of the workflow README: `check`, the visual
review on light gray, magenta and dark backgrounds, `review.json`, then `accept`.
Install the pair, and run `accept` again against the installed folder.

**Step 5:** Show the user the final pair next to the halberd pair, and ask for
approval.

**Step 6:** If they approve, follow **How to finish any task**. The flag is already
clear on this record, so this JSON's diff is the new item, the new variant and the
description. Do not touch `art_pending`: the test already expects this monster to
have art once it carries a boulder, which is why the item and the art must land in
the **same commit**.

**Step 7: tell the user** the Fire Giant is ready to see in play. Valjevo Castle is
one place it appears.

<a id="docs-codex_combat_sprite_work-task-5-melee-art-without-a-shield"></a>
### Task 5: melee art without a shield

Do this after tasks 1 to 4. The catalog, workflow and game are ready for it.

**Why:** a monster holding a shield takes it off, for the rest of the fight, before it
shoots a bow or crossbow. If it then fights in melee, it shows this new set. Without
the set it wrongly shows the shield it took off.

**How the set gets into the record:** `rebuild_variants` now adds
`<weapon id>__one_hand`, labelled `<weapon> (shield off)`, with `shield_id` empty, to a
monster with a shield and a weapon of original types 41 to 47. Open the record in the
catalog and **Save** to add it. **Do not hand-edit it in**, and do not change
`rebuild_variants`. Do not generate one for a monster not in the table below. If the
set does not appear after Save, stop and ask.

**Do this for one monster at a time, each in its own commit:**

1. Save the record in the catalog, and confirm with `git diff` that the only change is
   the new variant.
2. Save the image prompt in the description, keeping the existing text. Run `prepare`
   for `<weapon id>__one_hand` with a new `review_dir`.
3. Generate `ready.png` from the existing set with the shield as the **identity
   reference**, and name its role in the prompt.
   - The same character, armor, weapon, grip, scale and planted-foot pixels.
   - **No shield anywhere**: not on the arm, on the back or on the ground.
   - The arm that held the shield hangs or balances naturally, with a complete hand.
     No empty shield strap, floating hand or cut-off arm.
   - The weapon is held up ready to strike, as in the existing set.
4. Make `action.png` by editing this set's `ready.png`, near the end of the same swing
   or thrust as the existing set's action.
5. Check the height and the feet against the existing set, then review and accept as
   in sections 3 and 4 of the workflow README.
6. Show the user the pair next to the existing set, and ask for approval.
7. If they approve, follow **How to finish any task**, skipping the flag step: these
   records are not flagged, except the 5th Lvl Fighter if task 2 is not finished.

Do not touch `art_pending` for this task.

**The first time a monster gets this art, look at it in the game.** The game code that
shows these sets has never run with real art. Fight that monster, let it take its shield
off and then strike in melee, and tell the user what it showed.

**The monsters.** Each needs one new pair of the weapon named.

| Catalog file | Monster | Melee weapon | Existing set with shield |
|---|---|---|---|
| `mon1cha_dax_2` | Goblin Guard | Short sword | `item_000__item_001` |
| `mon1cha_dax_3` | Goblin Leader | Short sword | `item_002__item_003` |
| `mon1cha_dax_4` | Orc | Longsword | `added_50856018__added_88447737` |
| `mon1cha_dax_44` | Orc | Short sword | `added_12402564125__added_12435671922` |
| `mon1cha_dax_7` | Hobgoblin Leader | Long sword | `item_000__added_4050213316` |
| `mon2cha_dax_1` | Kobold Leader | Short sword | `item_002__item_003` |
| `mon2cha_dax_4` | Orc | Long sword | `added_12685407688__added_12725666116` |
| `mon3cha_dax_103` | Warrior | Battle axe | `item_003__item_000` |
| `mon3cha_dax_40` | Nomad | Short sword | `item_002__item_003` |
| `mon4cha_dax_4` | Orc | Long sword | `added_13642017509__added_13649870159` |
| `mon6cha_dax_101` | 5th Lvl Fighter | Spear | `added_5278681468__added_5264957017` |
| `mon6cha_dax_102` | Captain | Long sword +4 | `item_001__item_000` |
| `mon6cha_dax_97` | Bandit | Short sword | `item_002__item_003` |
| `mon7cha_dax_1` | Kobold Leader | Short sword | `item_002__item_003` |
| `mon7cha_dax_40` | Nomad | Short sword | `item_002__item_003` |
| `mon7cha_dax_97` | Bandit | Short sword | `item_002__item_003` |
| `mon7cha_dax_98` | Merchant | Short sword | `item_002__item_003` |
| `mon8cha_dax_1` | Kobold Leader | Short sword | `item_002__item_003` |

`cpic7_dax_12` (Nomad combat icon) also holds a shield and a bow, but it is a shared
icon and is not exported to the game, so it is not on this list.

<a id="docs-codex_combat_sprite_work-mistakes-to-avoid"></a>
### Mistakes to avoid

| Do not | Because |
|---|---|
| Clear a flag because the file checks pass | They check pixels and hashes. They cannot see a wrong arm or a floating sword. |
| Flip `flag_for_regeneration` in the JSON and export | That ships unreviewed art to players. |
| Regenerate art that only needed a review | Tasks 1 to 3 need review. Generate only if the user rejects the art. |
| Use a monster's number alone | `MON2CHA.DAX:55` and `MON5CHA.DAX:55` are both Hill Giants with different gear. Always use the full ID and set. |
| Commit the export of other monsters | An unexplained change in `data/monsters` means something else is out of date. Ask. |
| Add the boulder without its art, or its art without the boulder | `opengold_monster_bundle_tests` and `opengold_monster_export_check` will fail. |
| Put a boulder in the Fire Giant's `action.png` | The game draws the flying boulder. A second one would appear. |
| Leave a halberd on the Fire Giant's boulder set | The set shows only what the giant holds for that attack. |
| Crop or center each frame separately | The feet slide and the figure jumps when the frames alternate. |
| Mark `review.json` true without looking | The review is the only thing standing between a bad image and the game. |

<a id="docs-codex_combat_sprite_work-when-you-report-back"></a>
### When you report back

For each task, tell the user:

- which monster and which sets you changed, by full ID
- the commit hash
- the targeted and full test results, with any failure quoted
- anything you skipped, could not check, or were unsure about

Do not say a task is done unless the art is approved, exported, tested and pushed.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CODEX_COMBAT_SPRITE_WORK.md).

<a id="docs-combat-body-assignments"></a>
## Combat artwork assignments

Run from PowerShell at the repository root:

```powershell
.\demos\review-combat-bodies.cmd
```

The reviewer displays one original CBODY.DAX body in four previews: short/tall,
ready/action. Previous/Next cycles through the 35 assignable bodies, including the dagger
variants (33 and 34). Check every complete
combination that the artwork represents, such as Mace and Mace & Shield.
Each checkbox change saves immediately. Filtering only changes the visible
checklist; the summary always lists all assignments for the current body.
An empty assignment is visibly Unreviewed. Original game files are decoded
locally and are not distributed.

<a id="docs-combat-body-assignments-review-tabs"></a>
### Review tabs

- **Review & Assign**: the body previews, navigation and assignment checklist.
- **Unassigned**: combinations with no assigned body.
- **Multiple Assignments**: combinations assigned to more than one body, with
  a review button for each matching body.
- **Manage Combinations**: delete invalid combinations, such as Two-Handed Sword
  & Shield. Deleting removes that combination from all lists and every body;
  it does not delete the plain Two-Handed Sword combination.

Each list has its own filter. Counts and reports update after every edit.
Deletion saves immediately, together with the updated body assignments.

<a id="docs-combat-body-assignments-shared-catalog"></a>
### Shared catalog

`data/art/combat-body-looks.tsv` has 35 body rows: body ID, a tab, then comma-separated
combination IDs (or `unreviewed`). For example:

```text
1	type_41,type_42,type_43,type_44,type_45
```

The options in `data/art/combat-weapon-options.tsv` describe ordinary shop
weapons and Unarmed, each with an optional `_shield` combination. Silver weapons
share ordinary associations. Both the game and reviewer accept the old single
ID format and normalize legacy `silver_N` IDs to `type_N`, preserving shield
suffixes and deduplicating associations. The next checkbox edit writes the
whole catalog in the new format. Saves use a temporary file and replacement;
a failed save keeps the previous assignments.

The original bow body 1 has been visually inspected in both poses and sizes
and shared between the bow options. Other existing assignments are retained;
unclassified bodies remain unreviewed. These are editable art classifications,
not changes to equipment rules.

Body 32 is derived at runtime from original body 21. The gray wand projection is
removed in the short and tall ready/action poses, leaving the shield and hand.
The original archive and body 21 remain intact. Body 32 is assigned to Unarmed
& Shield; body 21 remains available for Wand & Shield. No derived art is stored
in the repository.

The reviewer and game offer Body 33 (Dagger, from Body 7) and Body 34 (Dagger &
Shield, from Body 24). These shorten the blade to approximately half length in
memory for all four size/pose variants, preserving the original sword bodies.
They use the normal assignment controls and shared catalog: Body 33 is assigned
to Dagger and Body 34 to Dagger & Shield. Older 33-body catalogs still load with
the new bodies unassigned. No generated image assets are stored.

Version 3 also stores `deleted` rows, for example `deleted<TAB>type_38_shield`.
These persist removal of individual combinations without changing the weapon
options or equipment rules. The reviewer and native loader both exclude these
combinations. Older catalogs without deleted rows still load unchanged.

<a id="docs-combat-body-assignments-game-use"></a>
### Game use

Player characters and recruited NPCs use the same native equipment resolver in
the party screen, training combat, campaign encounters and combat showcase.
Only equipped inventory items contribute. Encounter creatures keep their own art.

The catalog chooses an equipment pose for the exact weapon/shield combination.
A matching saved body is preferred, otherwise the lowest matching ID wins.
`ResolvedCombatAppearance` retains the complete saved appearance. Its `icon`
method combines the saved anatomy with the selected wielding arms and equipment
through `CharacterArt::equipped_icon`; it never replaces the saved torso or legs
with a robed or trousered donor. The head, colors, size and pose scale remain
stable. Silver names do not select separate artwork.

Original CBODY records contain complete poses, not independent layers. The
runtime separates semantic color regions plus coordinate masks for gray weapon
outlines, which share a palette entry with boots and body outlines. Visible
saved garment pixels take priority; anatomy hidden by the original arm or
weapon is restored from homologous decoded bodies of the same clothing family.
This is done in memory; no original or derived artwork is distributed. Arms
and hands may change pose and naturally cover parts of the torso.

Missing/deleted combinations are reported and rendered unarmed on the saved
body, rather than displaying an unrelated weapon baked into that body. The
reviewer's assignments and deletion rows remain authoritative and unchanged.

The party screen's Ready and Action previews refresh immediately after Equip
or Unequip. Combat uses the same compositor on entry, and equipment remains
locked during combat; a character there also shows its carried bow as it shoots and
its weapon without a shield it took off. All 47 reviewer weapon types now have equipment/rules
conversions; the demo uses a temporary real campaign and the same equip/unequip
operations. See [party equipment](../../docs/CAMPAIGN-GUIDE.md#party) for the SRD equivalents and current
combat limitations.

Rebuild the game after editing to refresh its packaged catalogs. The reviewer
always edits the shared source catalog, not a packaged copy.

If the game cannot load the two catalogs (`combat-body-looks.tsv` and
`combat-weapon-options.tsv`), each party member shows the original combat icon
it was saved with, and the game's log names both files and says why.

<a id="docs-combat-body-assignments-validation"></a>
### Validation

Native party tests cover every enabled catalog combination, equipment changes
for PCs and NPCs, fallback, saved-body preference and campaign save/load. When
they find Pool of Radiance's files, they also compare both showcase poses and verify that
original encounter-creature art remains unchanged.

After building, run this original-data integration check from PowerShell:

```powershell
.\win-package\opengoldbox.exe -- --equipment-art-check --capture
```

It exercises the existing Equip/Unequip controls for a tall PC and short recruited
NPC, compares both preview and combat texture pixels, checks campaign loading,
and checks training and campaign encounters. Success prints
`Equipment artwork checks passed`. Captures are written to `user://checks` as
`equipment-art-*.png`; omit `--capture` when running with `--headless`.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/COMBAT-BODY-ASSIGNMENTS.md).

<a id="docs-sprite-demo"></a>
## Combat sprite scale demo

This standalone review scene belongs to the existing `demos/godot` project and
its C++ `opengold_godot` extension. It uses the original asset decoders and
character customization without launching or extending the game application.

<a id="docs-sprite-demo-launch"></a>
### Launch

Build the demo extension, then launch the demo. From macOS bash at the repository
root:

```bash
cmake -S . -B build/sprite-demo -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DOPENGOLD_BUILD_GODOT=ON -DOPENGOLD_BUILD_GAME=OFF
cmake --build build/sprite-demo --target opengold_godot -j 8
bash demos/review-sprites.sh
```

The launcher locates Godot on PATH or in its standard macOS application folder;
`GODOT_BIN` can select another executable. On Windows, run
`demos\review-sprites.cmd`; it builds and checks the demo extension before
opening the scene so an older DLL cannot hide `CombatSpriteDemo`.

The demo finds the original game files as the game does
([Technical architecture](../../docs/PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)); `OPENGOLD_GAME_DIR` names a
folder to look in first. It has no game startup or settings flow.
You can also launch the scene directly:

```bash
godot --path demos/godot --resolution 1920x1080 res://scenes/combat_sprite_demo.tscn
```

<a id="docs-sprite-demo-controls-and-measurements"></a>
### Controls and measurements

- The map shows short and human players, two labeled Goliath comparisons,
  and five nearby monsters. All nine figures alternate ready/action every second.
- Head, weapon, and both banks of six region colors update all four players.
  Regions absent from both player sizes are disabled. The numbered palette has
  color name tooltips; buttons support keyboard focus and activation.
- **−100%, −10%, +10%, +100%** change zoom by percentage points, from 10% to
  1000%. The initial zoom is 250%. At 100%, one source pixel is one rendered
  viewport pixel. Map and sprites scale together; controls retain their size.
- Scrollbars and the mouse wheel pan the map. Zoom retains the map location at
  the center where the scroll limits allow it.
- The readout lists source and displayed pixel dimensions for every sprite.
  Player measurements also include the visible, nontransparent bounds for the
  current pose. At 250%, a normal 24 × 24 sprite occupies 60 × 60 pixels;
  both Goliaths have a visible height of 75 pixels. The stretched version is
  exactly 60 pixels wide; the proportional version's width follows the art's
  aspect ratio.
- **Ctrl+S** saves a timestamped PNG in `user://sprite-demo-screenshots`.
  Set `OPENGOLD_SCREENSHOT_DIR` to an absolute folder to choose another location.
  The demo exposes `request_capture()` and `capture_completed(path, error)` for
  automated visual checks, without loading the game's screenshot autoload.

<a id="docs-sprite-demo-goliath-comparisons"></a>
### Goliath comparisons

Both Goliaths have a guide one square wide and two squares tall. Their visible
feet sit on the bottom edge, and their visible height is exactly **1.25 squares**:
one full lower square plus the bottom 25% of the upper square. That occupied
portion of the upper square is shaded, with a line at the intended top. Captions
and readout colors identify each version.

1. **Stretched:** scale width and height independently so the visible artwork
   fills one square's width and reaches the target height.
2. **Proportional:** use the same scale on both axes to reach the target height.
   Center the figure horizontally and allow wider artwork to extend beyond the
   guide. There is no width cap or clipping at the guide edges.

The **stretched** treatment was selected for the game. A Goliath occupies only
its lower square; monsters may occupy the square above. The game's combat
sprites render from lower rows to upper rows. See the approved
[occupancy and drawing rules](../../docs/PROJECT-REFERENCE.md#docs-tech-goliath-combat-sprites-and-draw-order).

Each pose is fitted from its own nontransparent bounds, so transparent padding
does not affect foot alignment or height. Head, weapon, and color changes apply
to both comparisons. These are visual sizing experiments within the demo.

<a id="docs-sprite-demo-assets-and-checks"></a>
### Assets and checks

Players reuse the original short/tall `CHEAD.DAX` and `CBODY.DAX` banks and the
same indexed recoloring as character creation. Both banks have a 24 × 24 canvas;
the short figure's visible pixels occupy less of it. Both Goliaths use the same
tall artwork with the two scaling treatments above. Monster dimensions retain
their original proportions.

The authored room uses the normal dungeon battlefield generator and locally
decoded `DUNGCOM.DAX` tiles. The five deliberate `CPIC2.DAX` art-review samples
are records 0, 2, 4, 26, and 31 (Kobold, Goblin, Orc, Basilisk, Troll), with 128
added for action poses. These selections do not change gameplay monster bindings.
Original artwork and screenshots are not included in the repository.

After building the demo extension, build what the other demo checks use, then run them:

```bash
cmake --build build/sprite-demo -j 8 \
  --target opengold_godot opengold_combat_sprite_catalog opengold_census
ctest --test-dir build/sprite-demo -L demo --output-on-failure
```

The `opengold_godot_sprite_demo` check uses wholly synthetic archives. It checks
customization, transparency, both zoom step sizes and limits, Goliath heights,
bottom alignment, proportional width overflow, size readouts, the minimum window
layout, and synchronized one-second poses.
To review those checks with installed art and capture both poses:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD godot \
  --path demos/godot --script ../../tests/combat_sprite_demo_tests.gd \
  -- --installed --capture
```

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SPRITE-DEMO.md).

<a id="asset-pack-portraits-readme"></a>
## Character portraits

The catalog contains 972 pixel-art portraits: three for every combination of
12 classes, nine in-game races, and three genders. The first 324 established
complete coverage, the second 324 added new character designs, and the latest
324 show each class in action. The Character Review demo, character pool, and
party previews use this catalog. The selector can filter by gender, class, and
race.

Every PNG is a 1254 x 1254 square on a black background. Faces stay readable
at the portrait picker's smaller size. The action set keeps both eyes visible
while varying camera angle, pose, clothing, and class activity. Its close-up
framing gives priority to the face and includes hands, tools, weapons, or spell
effects where the action calls for them. Nonbinary portraits are briefed for
androgynous presentation. All characters are adults and fully clothed.

`portraits.json` maps each PNG basename to `Class`, `Gender`, and `Race`, using
the character creator's display names. `prompts.json`,
`roster-prompts.json`, `class-expansion-prompts.json`, and
`full-coverage-prompts.json` record prompts for the first 324.
`second-set-prompts.json` records the second 324. `action-set-prompts.json`
records the action portraits and names the two earlier portraits for the same
race, class, and gender combination in each entry's `prior_portraits` field.
The previous PNGs and their catalog entries remain unchanged.

The four original Orc portraits were revised to visibly green skin at the
user's request; `orc-green-revision-prompts.json` records those edit prompts.
Later Orc portraits were generated with green skin from the start.

All portraits use the built-in image generator. Pixel-art styling does not
imply a mathematically uniform low-resolution pixel grid or a separate,
hand-tuned 88 x 88 asset. Race and gender metadata describe picker options;
they do not impose character-creation rules.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/new-art-pack/portraits/README.md).

<a id="asset-pack-portraits-shops-readme"></a>
## Shop and temple portraits

The [Shop & Temple Manager](../shop_manager/README.md)
exports here the portraits drawn for it in
[`dev_tools/shop_manager/portraits/`](../shop_manager/portraits)
that a `data/shops` record uses: at once when a portrait is chosen, with
**Export portraits to game**, or with `--export-portraits`. It removes copies no
record uses. The new art download holds them as `portraits/shops/`. Do not edit these
copies; redraw the source and export again. `--shop-check` and
`opengold_shop_data_tests` fail when a copy is missing or out of date.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/new-art-pack/portraits/shops/README.md).

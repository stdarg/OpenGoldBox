# Combat Sprite Catalog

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
[the identified duplicate copies](../../docs/npc-art-identification.md#identical-combat-art-in-other-archives)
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
[generation and review workflow](generation/README.md). It supplies the mandatory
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
[`art/README.md`](art/README.md).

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

**Export to game** copies every art folder to [`new-art-pack/closeups`](../../new-art-pack/closeups/README.md),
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
[`data/monsters`](../../data/monsters/README.md), which the game ships, and each
weapon set's PNGs to `new-art-pack/monsters`, the separate new art download,
in the folder of the same name. Unsaved edits are not exported. A record flagged for regeneration exports
its data but no art, and a set missing a 128 × 128 pose is left out. Records of
shared `CPIC` icons are not exported. The headless `--export-to-game` mode does
the same without the game files, and `--catalog-check` fails when the export is
out of date. So does `opengold_monster_export_check` in the game's ctest suite,
which needs neither the game files nor this tool's native library: after
changing the catalog's records or art, export and commit `data/monsters` and
`new-art-pack/monsters` with them. The same export, button and checks cover the Close-ups tab's art and
[`new-art-pack/closeups`](../../new-art-pack/closeups/README.md).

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
([TECH.md](../../docs/TECH.md#finding-the-games-folders)). The optional folder,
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
- [`art/`](art) holds replacement `ready.png` and `action.png` pairs under each source key and weapon-set variant. Missing pairs fall back to locally decoded original art. See the [art inventory](art/README.md).
- One-handed weapons pair with available shields; ranged and two-handed weapons have separate sets. A monster with a shield and a bow or crossbow also has each one-handed weapon alone, for after it takes the shield off to shoot. Include unready weapons when planning art. Each set needs its own reviewed ready/action pair.
- The [generation and review workflow](generation/README.md) and [rules](generation/rules.txt) govern new sprite art. Keep body scale and planted foot/base coordinates fixed between frames; review the actual 128 x 128 images alternating in the catalog before clearing a regeneration flag. The [pose guide](art/pose-guide/README.md) covers the approved bipedal attack poses.
- For a bare-handed monster with arms, ask whether its action is a punch or a two-arm grab unless the user has already chosen for that exact sprite. A grab reaches down and right with both arms and open hands while the upper body lowers and leans toward the target. Humanoid shape and an inferred description do not decide the attack.
- [`closeups/`](closeups) holds the Close-ups tab's descriptions (`json/`, one per `PIC` record) and the new art drawn from them (`art/`, 352 × 422 frames), exported to `new-art-pack/closeups`.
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
[exported art](../../data/monsters/README.md) at the catalog's fixed scale,
which uses the saved footprint for non-humanoids, standing on the bottom edge
of those squares. The dropdown records the **game-art sprite footprint** for
art preparation. The squares a creature fills in a fight come from byte 108 of
its original record, which gives the same shape as its art
([FOOT-1](../../docs/SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)). Run the read-only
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
connection is ambiguous. The [generation workflow](generation/README.md)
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
saved files. Follow the [generation and review workflow](generation/README.md)
before installing a corrected pair or clearing a regeneration flag.

[Historical decisions and verification](../../docs/DOCUMENTATION-HISTORY.md#combat-sprite-catalog).

# Developer tools and reference demos

[Documentation index](OpenGoldBox-Guide.md)

Build and tool reference reviewed against the repository on 2026-12-11
(revision `8d12b8fe9`). Start with [development installation](INSTALL.md) and [the build guide](BUILD.md).

## Contents

- [Reference demos](#reference-demos)
- [Sound board](#sound-board)
- [Native monster/NPC statistics](#native-monsternpc-statistics)
- [ECL script tools](#ecl-script-tools)
- [Map inspector](#map-inspector)
- [Monster art review tool](#monster-art-review-tool)
- [Developer tools](#developer-tools)
- [Build setup](#build-setup)
- [Graphics comparison](#graphics-comparison)

## Reference demos

The scenes below and their launchers are preserved under [`demos/`](../demos/README.md)
for reference. The sound board and the art, map and graphics tools run in the
demo project. The [Rolf, combat and character launchers](PLAYER-OVERVIEW.md#rolfs-tour)
open the game's own scenes, so build the game first. The launchers are Windows CMD scripts.

## Sound board

Play the 19 original PC-speaker effects from your installed `START.EXE`, including
unused effects, with a button for every sound-directory entry. The native demo
decodes everything in memory and includes stop, volume and mute controls.
Its reusable `SoundBank` and `SoundPlayer` classes are independent of Godot;
the scene uses a separate Godot audio adapter.
From PowerShell:

```powershell
.\demos\build-rolf.cmd
.\demos\review-sounds.cmd
```

See [sound data, supported release and verification](sound-format.md).

## Native monster/NPC statistics

`opengold::por::CreatureCatalog` loads all original Pool of Radiance monster/NPC
records, their equipment, and special effects into reusable C++ values. It
provides stored HP, base AC/THAC0, both attack slots, saves, abilities, modifier
contributions and effect descriptions with unknown bytes retained.

`opengold::por::CreatureFactory` reuses that catalog to create independent monster
and NPC instances with mutable HP and consumable attack/movement turn budgets.
Instances share immutable stats and can outlive their factory. See the
[runtime instance API and example](creature-catalog.md#creating-runtime-monsters-and-npcs)
for the boundary between action tracking and combat resolution.

Build and inspect a creature from the repository root:

```powershell
.\build.cmd
.\build\opengold_creatures.exe "D:\path\to\POOLRAD" "TROLL"
```

Omit `"TROLL"` to inspect all records. See [the C++ API and interpretation
limits](creature-catalog.md) for integration, required assets and tests.

## ECL script tools

The [ECL runtime and engine design](SCRIPTS.md) documents the native
script interpreter and resumable engine requests. The game's host runs every
area's location events, building transitions, dialogue, shops and fights;
[ECL coverage](ECL-COVERAGE.md) tracks each command. After building,
run `.\build\opengold_scripts.exe --demo` for a self-contained arithmetic, text,
and menu script. The tool also lists, inspects, and runs installed ECL records;
missing gameplay host capabilities and unbound engine variables produce explicit faults.

## Map inspector

Run `.\build.cmd`, then `.\demos\review-maps.cmd` from PowerShell to browse the original
GEO maps as a top-down grid with walls, doors, and numbered event markers. Click cells or event
locations to inspect their raw data. The demo uses the configured game directory
and the reusable native `MapCatalog` loader. Markers expose potential script
triggers; this inspector does not execute ECL or provide collision-checked player
movement, which the game does.
See [map loading, demo controls, and tests](MAPS.md).

## Monster art review tool

Run `.\demos\review-art.cmd` from PowerShell at the repository root, or:

```powershell
godot --path demos/godot res://scenes/monster_art_review.tscn
```

The review tool is organized around unique art groups rather than monster records.
It groups identical decoded images (including dimensions, category and ordered
poses), retains all archive references, and shows combat pose pairs and encounter
distance variants together. Group counts depend on the installed data and selected categories.

- Filter combat icons, encounter sprites, character components, projectiles,
  or combat effects/miscellaneous, or show every category; use Left / Right to
  browse groups.
- Search all monster records, then Confirm selected or mark the association
  Incorrect. Confirm saves and advances to the next unresolved group in the
  current category, skipping confirmed and Unknown groups and wrapping at the end.
  Use Previous to return and confirm additional monsters for the same group.
- Customizable player character **body** and **head** are separate searchable
  assignment targets, suggested first for CBODY and CHEAD art respectively.
  Confirm these components without assigning them to a named monster. Saved
  associations use stable `PLAYER:BODY` and `PLAYER:HEAD` identifiers.
- Arrow, Hatchet, and Flask projectile are searchable assignment targets. Select
  one and use the assignment-name field to rename it. Flask is available for
  manual assignment; no unverified source record is automatically labeled flask.
- To rename a category filter, choose it and click Rename category. Display
  names are saved in `user://art-category-names.json`; stable category IDs and
  existing review decisions are retained.
- Click Add category and enter a unique name to create a category. Choose it
  directly in the searchable assignment list and Confirm selected, or choose it
  in the destination dropdown and click Move current group to category to
  categorize the displayed art. Categories and group membership persist across
  restarts, preserving existing assignments and review decisions.
- Suggested, confirmed, and rejected links remain distinct. Incorrect links
  leave identity unresolved unless another confirmed assignment exists.
- Unconfirmed art preselects the closest available name to a suggested identity
  in the assignment list. Rejected entries are excluded; selection alone does
  not confirm an association.
- The Script evidence tab shows ECL instructions, dialogue on possible encounter
  paths, NPC recruitment references, and bounded character/icon table lookups.
  Script-based candidates take priority over same-ID guesses. Rolf, Scribe,
  Tavern brawler, Priest of Bane / acolytes, City watch, and Trader / wagon seller
  become searchable when their dialogue is found. One sprite can have several
  identities. Archive banks are inferred; these are not gameplay confirmations.
- Next unreviewed skips confirmed and explicitly Unknown groups. Unknown / skip
  clears active confirmations for that group without erasing rejections.
- Edit a selected monster's name separately; saving a name never confirms art.
- Images use nearest-neighbor integer enlargement to a minimum 48 x 48, with
  no smoothing. Source pixels are unchanged.

Names remain in `user://monster-art-names.json`. Existing per-image Incorrect
marks are read from `user://monster-art-decisions.json` and conservatively applied
to the corresponding grouped association; those files are not rewritten by
migration. Explicit group review can supersede a legacy rejection.
New decisions are saved in `user://art-group-review.json`. A complete regenerated
inventory, source references, names, and effective links/statuses is saved in
`user://art-group-inventory.json`. Save files use temporary-file replacement.
The previous monster-art-associations.json is historical and is not updated by
this new view. Original DAX files are unchanged.

Script evidence is rebuilt from the selected game installation on startup and
saved separately in `user://art-script-evidence.json`. For an offline research
report, run `godot --headless --path demos/godot --script "$PWD/tools/research_ecl_art.gd"`.
This writes the decoded ECL index, evidence JSON, and a report for the saved
unresolved groups under ignored `user-data/`. See [NPC art findings](npc-art-identification.md)
for the discoveries and remaining validation. Run these commands from the repository root in PowerShell or bash. Test with
`godot --headless --path demos/godot --script "$PWD/tests/ecl_art_tests.gd"`.

This review tool covers CPIC, SPRIT, CHEAD, CBODY and COMSPR. It does not
categorize portraits, scene illustrations, walls/terrain or non-image assets.
Other native demos already decode supported portraits, pictures, Phlan wall
art and PC-speaker sounds. Automatic name suggestions use script evidence where
available and fall back to provisional
matching-ID guesses; search allows manual assignment beyond those suggestions.
Save names before closing.

## Developer tools

The tools under [`dev_tools/`](../dev_tools) read your installed DAX files and are
not part of the game; the game never reads them. Most are Godot tools: their
`run.sh` (bash; Git Bash on Windows) builds the tool's native extension and
imports its project on first run. The DOS probe and the AI lab are
command-line programs. The demos' build also builds the tile art viewer's and
the combat sprite catalog's extensions, and every build includes the AI lab.
Each tool's README has its build and self-check commands.

- [Combat sprite catalog](../dev_tools/combat_sprite_catalog/README.md): every
  monster and NPC record with its combat art, weapon sets and record editing.
  Its Close-ups tab plays the 3D view's 74 animated close-ups beside a written
  description of each, and plays new art drawn only from that description.
  Its export is the game's `data/monsters` and `new-art-pack/closeups`.
- [Creature Stats Editor](../dev_tools/docs/creature-stats-editor.md): changes a
  monster's Hit Points, stats, spellcasting and fight ratings, the scripts'
  wandering and rest chances, and the companions who join the party, and
  publishes the changes into the game's data.
- [Combat tester](../dev_tools/combat_tester/README.md): fights one of six Slums
  monster types on any of the game's 29 combat maps with a preset party, on the
  game's own combat screen.
- [Party tester](../dev_tools/party_tester/README.md): a party of up to eight from
  the Character Pool, levelled to a chosen level with the game's level-up
  dialog, fights any monsters and NPCs the areas' scripts load on an area's
  battlefield, on the game's combat screen. Its level sweep takes every class,
  and every pair of classes, from level 1 to 15 through the dialog, checks each
  sheet against SRD 5.2.1's tables and fights at levels 1, 5, 10 and 15.
- [AI lab](../dev_tools/ai_lab/README.md): replays real campaign fights through
  the game's combat and computer play, to measure a change to how the computer
  plays.
- [Tile art viewer and map browser](../dev_tools/tile_art_viewer/README.md): the
  original first-person wall art and exploration maps.
- [Replacement art creator](../dev_tools/replacement_art_creator/README.md):
  briefs, imports and previews for new wall art; see
  [the workflow](../dev_tools/replacement_art_creator/README.md#replacement-art-creator).
- [Shop & Temple Manager](../dev_tools/shop_manager/README.md): the shops' and
  temples' offerings, prices, quantities and portraits.
- [DOS probe](../dev_tools/dos_probe/README.md): a research-only headless PC that
  runs your copy of the original game and records screenshots and script
  traces to compare with OpenGoldBox.

`opengold_magic_items GAME_DIR` lists every magic item the original can give the
party; see [magic items](MAGIC_ITEMS.md).

## Build setup

OpenGoldBox uses CMake to build a portable C++20 native core. The game's Godot
project is `src/OpenGoldBox/godot/`; the reference demos' project is `demos/godot/`.
This section covers the native core and the demos; the game's build is under
[Play the game](PLAYER-OVERVIEW.md#play-the-game).

C++ follows [the coding style](CODING_STYLE.md), kept by clang-format and
clang-tidy. Enable the project's hooks (code style, and no Claude co-author
lines in commit messages) once per checkout with
`git config core.hooksPath tools/git-hooks`.

On macOS and Linux, `./build.sh default --test` builds and tests the native
core; `./build.sh --test-all` builds the game and runs its full suite.
Plain `./build.sh` builds and exports without tests.

Install the prerequisites listed in [docs/INSTALL.md](INSTALL.md), then
configure and build from the repository root:

```powershell
cmake --preset default
cmake --build --preset default
ctest --test-dir build --output-on-failure
```

From a regular VS Code terminal, run the repository-local helper instead. It
initializes Visual Studio and uses its installed CMake directly:

```powershell
.\build.cmd
```

Open `src/OpenGoldBox/godot/project.godot` in Godot 4.x for the game, or
`demos/godot/project.godot` for the reference demos. The native
core is deliberately testable without launching Godot. `.\build-opengoldbox.cmd`
builds the game's C++ GDExtension: the tour/town, character/party and combat
scenes. The native core builds and tests without it. The demos' research tools,
such as the sound board, are built separately with `.\demos\build-rolf.cmd`.
Both build helpers run every test in their build tree, the Godot checks
included; close running native demo scenes before rebuilding the DLL.
The helpers currently expect Visual Studio Build Tools under the hard-coded
`Microsoft Visual Studio\18\BuildTools` path. For other installations, use the
CMake commands in a configured developer terminal and the
[extension build options](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROLF.md#build-boundary).

The game, the demos and the tests find the original game files as described in
[TECH.md](TECH.md#finding-the-games-folders); when they are not found,
installed-data checks may report Skipped. A skipped check is not a pass.
For the standard developer layout, set `OPENGOLD_GOLDBOX_DIR` to `~/GoldBox`
(the expanded absolute path); the installed games are too deep for automatic
search. In bash: `export OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`; in PowerShell:
`$env:OPENGOLD_GOLDBOX_DIR = "$HOME/GoldBox"`.
The `OPENGOLD_GAME_DIR` environment variable names a folder
to look in first, after the game's saved folder. Point it at the directory
containing the DAX files:

```powershell
$env:OPENGOLD_GAME_DIR = 'C:\Games\POOLRAD'
```

The shared party acceptance check exercises creation, the original shop, combat,
level-two advancement, the temple, the inn and interrupted camping:

```powershell
godot --headless --path src/OpenGoldBox/godot res://scenes/character_creation.tscn -- --party-check
```

It requires the built extension and original game data. Individual feature docs
above describe their additional checks and supported data profiles.

## Graphics comparison

The reference demo project’s default scene compares nearest-neighbor, xBR level-2, and Maxim Stepin's HQx
(HQ4x) side by side at 4x. The dropdown defaults to **Combat sprites** (`CPIC*.DAX`,
`COMSPR.DAX`, `CHEAD.DAX`, and `CBODY.DAX`); **Encounter sprites** browses
`SPRIT*.DAX`. Combat starts at `CPIC1.DAX` record 2 when available.
Press Left / Right to browse every stored image across the selected category's
archives, wrapping at either end. Each category remembers its browsing position.
Archives and records are sorted numerically; the status line identifies the
archive, record, image, and overall position. All three panels stay synchronized.
Combat head/body components are shown individually, and combat poses stored in
separate records are browsable individually rather than automatically animated.
All views use the same background-composited image. The xBR shader retains
Hyllian's MIT license notice; the HQ4x shader and lookup table retain their
LGPL-2.1-or-later license and credits in [the HQx folder](../demos/godot/shaders/hqx/README.md).

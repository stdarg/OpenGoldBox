# Creature Stats Editor

For the shared local installation layout, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`
in the shell before launching. The tool uses the game's folder finder; an explicit
Pool of Radiance folder can also be supplied as described below. See
[local game locations](../../docs/CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

A Godot tool for changing a monster's Hit Points, stat line, spellcasting and
fight ratings, what a fight loads, the wandering and rest chances, and the
companions who join the party. It runs the game's own code to show what the
game makes of each value, and publishes changes into the game's data.

Run from the repository root:

```bash
dev_tools/creature_stats_editor/run.sh [POOL_OF_RADIANCE_FOLDER] [GODOT_ARGUMENTS...]
```

It finds the original game files as the game does; a folder passed as the first
argument, or `OPENGOLD_GAME_DIR`, is looked in first. Any further arguments go to
Godot. Set `GODOT_BIN` if Godot 4.5 or newer is not at
`/Applications/Godot_mono.app/Contents/MacOS/Godot`. The script is for bash on
macOS and Linux; there is no Windows launcher. It builds the editor's extension
in `build/creature-stats-editor` from the game's own libraries, stages its Godot
project in `build/creature-stats-editor/project` and opens it. The first run
builds godot-cpp and takes a few minutes.

To run the editor's headless check, which drives its screen and publishes into
a scratch copy of the repository's files:

```bash
dev_tools/creature_stats_editor/check.sh [POOL_OF_RADIANCE_FOLDER]
```

Pending edits are kept in `edits/edits.json`, which git ignores, so they survive
closing the editor. **Publish** runs the importer, `opengold_import_edits`, which
writes them to `data/` and the bookkeeping, all or nothing, and clears the file.

The full guide, with each tab, the data files and the importer, is
[Creature Stats Editor](../combat_sprite_catalog/README.md#dev_tools-docs-creature-stats-editor).

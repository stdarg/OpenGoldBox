# Campaign saves

Saves live in the player's user data folder, `OpenGold`
([CONFIGURATION.md](CONFIGURATION.md)). The game moves the saves of an earlier
build's Godot `app_userdata` folder into it at startup.

The shared character/party/New Phlan flow supports manual named campaign saves.
Exploration beyond New Phlan also supports saving when idle, including
its district map, script continuation and deferred original loot.
Use **Save game** or **Load game** on the party roster or during idle town
exploration. Select an existing slot or enter a new name. Overwriting requires
confirmation and retains a previous version; loading always asks before replacing
the current campaign. The load list also offers previous versions for recovery.

**Quick save** (F5, or the in-game menu under the Menu button) saves at once to
the game's one quick save, replacing the last without asking (its previous
version is kept, as for any overwrite). **Quick load** (F9, or the menu) loads
it without the load screen, after the same question a load asks; with no quick
save it says so. Both are allowed only where Save game and Load game are;
elsewhere, in a fight too, the screen in view says the game cannot be saved
or loaded now. Each
game has its own quick save, a named save like the others (its file name is
`Quick save`), which the load screen lists as "Quick save" in the player's
language.

Loading returns to the party roster. **Begin Adventuring** resumes the saved town
position, facing, visited map and script state. A save made before first entering
town resumes before Rolf's tour. Unfinished character-creator drafts are not part
of a campaign save; add completed characters to the party first.

## Bringing DOS characters into a sequel

On the Original party screen, **Add from …** reads the predecessor's `SAVE` directory.
Choose **Removed DOS characters**, select a character, and use **Add to party**.
For the five games that can transfer an entire DOS party, select **DOS saved party A**
through **J** to preview the members in their saved order. **Load party** replaces
the current roster after confirmation. An empty roster loads immediately.

| Destination | Earlier game | Removed character | Party header | Character sidecars |
| --- | --- | --- | --- | --- |
| Secret of the Silver Blades | Curse of the Azure Bonds | `.GUY` | Individual only | Character file alone |
| Pools of Darkness | Secret of the Silver Blades | `.WHO` | `.DAT` | `.STF` equipment and `.SFX` effects |
| Treasures of the Savage Frontier | Gateway to the Savage Frontier | `.GUY` | `.DAT` | `.SWG` equipment and `.FX` effects |
| Death Knights of Krynn | Champions of Krynn | `.WHO` | `.DAT` | `.STF` equipment and `.SFX` effects |
| The Dark Queen of Krynn | Death Knights of Krynn | `.PC` | `.PTY` | `.JNK` equipment, `.EFF` effects and `.WIZ` spells |
| Matrix Cubed | Countdown to Doomsday | `.WHO` | `.DAT` | `.STF` equipment, `.HID` alternate equipment when `.STF` is absent, and `.SFX` effects |

The AD&D games take eligible PCs. Matrix also accepts companions in a saved
party. The sequel applies its usual rules for a transferred character's levels,
condition, wealth and equipment. Death Knights also receives the Champions
party's bank when loading a group. The source files are opened for reading.
Curse has its own *Add from Pool or Curse* individual-character options.

## The winning party

The user decided on 2026-11-24 that every winning player character and
permanent NPC of a Gold Box game is to be available to the game that follows
it in its series: *Pool of Radiance* → *Curse* → *Secret* → *Pools of
Darkness*; *Gateway* → *Treasures*; *Champions* → *Death Knights* → *Dark
Queen*; *Countdown* → *Matrix Cubed*. *Unlimited Adventures* and each series'
last game bank their winners too, though no game brings them in yet.

The game banks the winners itself (`opengold::WinnerCapture`,
`winner_bank.h`), as the exploration screen shows each change of the game:

- **At the win.** The first moment the session's `game_won` turns on, before
  any Continue or epilogue can take a member away, the party alone is saved
  (`encode_campaign` with no town; a design's save keeps its design's start).
  A game is never saved mid-event, so this save has no world.
- **When the game is idle again.** Once the game may be saved, the party is
  saved again with its world only if its complete party-only encoding is
  byte-identical to the one captured at the win. This includes every native
  character record, spells, equipment, positions and party money. Any change
  leaves the exact save made at the win in place. *Matrix Cubed* wins while
  idle and is saved with its world at once.

A failed durable write keeps its exact encoded payload in memory and retries
it on the next exploration refresh, before encoding a later party. Failed
encoders leave the capture retryable too; if the first encoding failed, no
serialized at-win payload exists, so changes made before a successful retry
cannot be reconstructed. Errors are logged. Pending retries are in memory,
so quitting or loading another campaign does not preserve them.

The save uses the current campaign format and is named
by the game's own files' identity, in the game's save folder as
`winning-party.ogs`. A player's save is named by its name's hexadecimal
digits (`save_slots.cpp`), so the bank never replaces one; a later win
replaces the last bank, its previous version kept as `winning-party.ogs.bak`
by the safe writer below. Load game lists it as "Winning party"; Save game
does not offer it, and Continue never loads it. A game loaded already won is
not banked again until it is won anew.

The next game's party screen (*Add from …*, `earlier_game_dialog.cpp`) lists
"Winning party (banked at the win)" first, above the earlier game's own
saves. A winning party offers its winners (`opengold::winners`): its player
characters in the six PC positions and its permanent NPCs, the living NPCs in
its two NPC positions, marked "(NPC)"; another save offers its player
characters, as before. Each comes across as that game takes one in
(`opengold::bring_into_sequel`, [GAMES.md](GAMES.md)); an NPC joins in one of
the two NPC positions ([DEVIATIONS.md](DEVIATIONS.md#party-and-parley),
Winning NPCs).

`opengold_winner_bank_tests` checks the capture and every link of the
chains, each bank reloading and saving again byte for byte. In the running
game, `opengold_godot_winner_bank_capture` loads the save *Matrix Cubed*'s
earned route makes one step before its win (`OPENGOLD_MATRIX_LAST_STEP_SAVE`),
steps forward and reads the closing scene on to the win: the bank appears in
the game's save folder only then, with its world, and Load game lists it
first as "Winning party"; `opengold_winner_bank_matrix_capture_reload`
reloads it byte for byte and finds every member at the win among its
winners. The view's path is the same for every game; a game won at a prompt
(the Realms and Krynn games, *Countdown*) banks its party alone first, which
the Core check and the earned routes' banks cover. The earned-ending
route tests bank their winners the same way (`OPENGOLD_WINNERS_SAVE=FILE`),
and CTest's fixtures hand them on: *Gateway*'s to *Treasures*' earned ending,
*Champions*' to *Death Knights*' earned opening and ending, whose own winners
are banked for *Dark Queen*; *Countdown*'s earned ending banks its party at
its win for `opengold_winner_bank_matrix_from_countdown`.

## Save versions and migration

A campaign save (`.ogs`) starts with its format version, followed by the
checksum of the body. The current writer uses version 63. Versions 59 through 63 load for every game.
When loading a pre-62 Original Dark Queen save, each owner of an ordinary bow
or crossbow receives one native starter bundle of forty +2 arrows or bolts if
that owner has none of the matching ammunition. If the matching launcher is
readied, the new bundle is readied. Existing matching stacks retain their counts.
The migrated save uses version 62 or later, so spending the last missile does not grant
another bundle on reload.
Version 63 preserves the individual native records inside linked scroll bundles in
campaigns and vaults. Earlier saves retain the equipment they recorded. When a
pre-63 Original save counted spells on an ordinary slot-10 scroll as wand charges,
loading restores the scroll's physical quantity from its native item record.

Original Champions of Krynn saves retain each active character's seven personal
balances for scripted payments such as a knight's tithe. Migration from 59
or 60 divides each pooled denomination evenly among the active party slots,
giving any remainder one coin at a time in party order. New shared income uses
the same division and ordinary pooled spending draws proportionally from the
held balances. Starting and imported money belongs to the character bringing it.

The version 59 reader preserves the party, world
and separate vault. It upgrades the two earlier Buck Rogers character record
layouts with an empty effect list, since those layouts did not store effects.
For Original AD&D, an active version 59 Friends spell moves to the member
who cast it with the saved bonus and remaining minutes. An expired spell is
cleared. The SRD retains its party fields.
UA saves keep each paladin’s weekly cure timer and uses already spent. Characters from
older saves retain their remaining charges. When their timer next expires, the DOS
allowance of one cure plus one per five paladin levels takes effect. Newly created UA
paladins start with one cure.
A later save writes the current format. Unknown versions are refused before
reading their payload. New migrations must verify the checksum of the input
and operate on the fields owned by the changed format.

Only the save version decides whether a save loads. A save keeps the rules
it was made under (`rules::Identity`: module, version, content; currently
`opengold.srd5` 0.6.276, `content.identity` in `srd5.cpp`), but the loader
checks only the module (the original rules or the SRD's), which picks
the rules that read it; a new rules version or new game data (monsters,
spells, prices) refuses nothing. The installed original files are still
checked: a save made with other DAX archives or ITEMS files is refused.

The save version covers everything written into a save, the records kept in
it as text included. Its layout is committed for each version as
`docs/save-schema/v<version>.txt`, made from the codec itself:
`campaign_save_schema` walks the same `field` visits that write and read a
save, recording each value's type in order, one element of each collection
and optional value, and, under its condition, each part only some saves have
(a town, a design, Dark Queen's native state, the vault of the games whose
original keeps one with each saved game, Matrix's victory). The records the
rules modules keep as text include the SRD's `SRD13` with `FX9` effects,
Original AD&D's `combatant14` and `combatant15`, the `combatant16`,
`combatant17` and `rested2` forms retaining DOS effect IDs, and Buck Rogers'
`OGBUCKROGERS 3`. An Unlimited Adventures design uses `UA-STATE 4`. The schema
lists the tags from `srd5::saved_record_formats`, `original::saved_record_formats`
and `ua::UaSession::saved_state_format`.
`opengold_save_tests` fails when the layout it generates differs from the
committed file for the current version, and writes the generated layout
beside the test.

**Any change to what a save holds raises the save version**: a field added,
removed, reordered or retyped, a new part, or a new tag of a record kept as
text. Raise `save_version`, commit the new layout as
`docs/save-schema/v<new version>.txt`, and retain a fixture from the prior writer when adding a migration.
A change inside a record kept as text needs a new tag for that record too,
since the schema sees only its tag; the records without one (the original
rules' `rested` conditions, the history entries in `rules_data`) are covered
by the rule alone.

The script machine's dice are saved as their 624 state words and the
position of the next one (`MersenneTwister::state_text`), the same on every
platform.

A vital state (`SRD13`) keeps one count of a class resource for each class
that has it.

Other save kinds keep their own formats:

- The internal training-combat checkpoint: `OGCOMBAT 77` (`checkpoint_format`
  in `srd5.cpp`); 76 keeps each class's resource counts apart, 77 records
  whether a member attacked its own side (Attack Ally). It also carries the
  SRD's character profile recipe `PC44` (an explicit spell ID list and each
  level's class) and concentration `CN1`.
- The original rules' combat checkpoint: `OGORIGINALCOMBAT 32` for the
  earlier games, and 33 for Native (`combat_checkpoint.cpp`). Both keep each
  square's movement cost and end with whether a member attacked its own side
  (Attack Ally) and the members a win woke, who are dying again if the party
  continues the battle; Native also keeps its starting time and underwater
  state. Formats 30 and Native's 31 still read without that ending, and 27,
  Death Knights' 28 and Native's 29 without movement costs either, preserving
  their original field layouts. An internal Buck Rogers arena with its native
  terrain uses format 34. This records each underlying tile and the first
  artwork slot so a blast and a later reload preserve cover, movement cost
  and the changed picture. Earlier Buck checkpoints retain their stored
  costs and cover. Campaign saves contain no combat checkpoint.
  During a manual AD&D combat move, format 35
  (36 in Dark Queen) adds its starting position, facing and movement allowance
  so Escape works after a reload. Older checkpoints resume at their recorded
  position and begin a new undoable move with the next step.
  Formats 37 (Pools of Darkness and Unlimited Adventures) and 38 (Dark Queen)
  preserve the eligible floor squares for Monster Summoning. The roster keeps
  each reserve's arrival state and side. An older fight resumes with the
  roster recorded in its checkpoint.
  When Disintegrate destroys equipment, format 39 retains the preceding
  checkpoint and the IDs of the combatants whose possessions were destroyed.
  Loading earlier formats retains their recorded equipment.
  Format 40 wraps the entire checkpoint when a combatant carries linked scrolls.
  It stores each child in order, its identification and ready state, and the spells
  spent during the fight. It can wrap an encounter that also uses formats 37–39.
  The campaign separately stores the physical scrolls in save format 63.

A checkpoint using an unsupported format or another rules identity is refused with
"This save was made by an older pre-release version of OpenGoldBox and
can't be loaded."

## Supported boundaries and state

Saving/loading is supported from the party roster and idle exploration anywhere
in the campaign.
Town controls are disabled while dialogue, input, shopping or services are pending.
Combat must finish and return to the roster first. The core also rejects saving
during combat or an unfinished town event. A completed Short Rest spending window
may be saved at the idle boundary. Autosaves, unfinished-script-request saves and mid-combat campaign saves are unsupported.
Campaign progress uses the OpenGoldBox save format. DOS files support character
and party transfer. The standalone tour and combat research demos retain their existing
behavior; these campaign controls belong to the shared party flow.

A campaign save stores:

- Finished character drafts, appearances, levels, advancement choices, training
  selections and acquired feature/feat/training grants,
  stable member and inventory IDs,
  inventory and original item provenance, equipment, the party purse, NPC identities/morale,
  active/reserve membership, selected slot and character-pool candidate identities.
- HP/death state, opaque rules-owned resources, XP, claimed reward IDs, recovery
  timers, campaign minutes/millisecond remainder and service RNG state.
- Lasting effects in the rules-owned SRD13/FX9 state, including individual
  applications, source provenance, fixed DCs, remaining duration and recovery
  schedule. Encounter scope IDs distinguish reused monster IDs across fights.
- A completed Short Rest's spending ticket, eligible members and completion time,
  plus its next session ID. Reload continues after the last committed die without
  replaying the hour or recharge. Malformed/stale/inactive continuations reject.
- No rest in progress: a rest completes in one step or is interrupted, so there
  is no resumable rest activity or dropped gear to save
  ([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
  The camp/inn Rest dialog opens the Save dialog during pending Hit Die choices.
  Loading retains spent resources, clears stale displayed roll messages, and
  reopens choices on returning to the town. See
  [rest controls](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#player-rest-controls-192).
- Current New Phlan script/resource context, private mutable ECL image, bound
  variables/flags, instruction spans, comparison flags, request counter and ECL
  RNG. The completed event is not replayed. Dialogue and visited cells persist;
  transient encounter pictures/sprites are cleared for the idle exploration view.
- The camp interruption step count, which carries over between rests, so a
  reload repeats the same [camp outcomes](RECOVERY-GUIDE.md#recovery-original-campaign-mappings).
  A count of 24 or more rejects the load.
- Separate visited and seen bitsets for each district. Looking ahead through the
  first-person view reveals visible cells permanently; changing maps or loading
  a save preserves that history. Invalid masks, unknown districts, or missing
  knowledge for visited cells reject the load.
- Deferred loot: each entry's reward ID and money, plus the creature records it
  came from. Encounter loot is rebuilt from those records and must match the
  saved money; script treasure has no records and saves its generated items.
  Doors forced open are not saved; a loaded district starts with its original
  locks.

The town's part of the save is written by `RolfTourSession::save` in
`campaign_save.cpp`, the codec's one entry into the session. A service with
saved state writes it through its own `save` at its place in the field order:
`CampService` the camp interruption step count, `VaultService` (`save_vault`) the
vault kept with the saved game (since version 59 Gateway's, Pools of Darkness',
Treasures', Death Knights' and The Dark Queen's, as their originals keep them),
`DoorHost` the hidden entrances and the Wand of Secrets' traps,
`TreasureService` the deferred loot. The order and bytes are those the
session wrote before its services and hosts were classes of their own
(#399). The encounter, 256-color and Buck
Rogers hosts save nothing of their own. Every expedition fixture save loads
as the game loads it and saves again byte for byte
(`opengold_expedition_saves_resave`).

The `--no-fog` launch flag only changes overhead rendering. It does not fill
either bitset, and saving while it is enabled does not reveal unexplored areas
when the save is later loaded during normal play.

Character sheets are reconstructed through the rules module by replaying validated
creation and advancement choices; see [advancement](ADVANCEMENT.md). Grant IDs,
sources, acquisition levels and choices are stored explicitly and must agree with
that history; missing, duplicate, forged or inconsistent records reject before
replacing live state. Equipment and roster state are also validated before
replacement. Loading never rolls dice, spends actions or refunds resources. See
[training support](TRAINING.md).

## File safety

Saves live in Godot's writable **user://saves** directory (normally
`%APPDATA%\OpenGold\saves` on Windows,
`~/Library/Application Support/OpenGold/saves` on macOS and
`~/.local/share/OpenGold/saves` on Linux). UTF-8 slot names are
encoded into safe filenames, with `.ogs` and previous-version `.ogs.bak` files.
Original installations may remain read-only.

The loader checks the save version, the rules module and an ordered
fingerprint manifest of installed DAX archives and ITEMS. A different asset
installation, unknown definition, malformed resource state, other save version
or other rules module rejects explicitly. Reinstalling identical assets at a
new path is valid. FNV-1a fingerprints/checksums detect accidental changes; they
are not signatures or protection against deliberate tampering.

Writes use a temporary file, flush it to disk and verify its bytes before replacing
the destination. Windows uses `ReplaceFileW` with a retained backup, or
`MoveFileExW` for a new slot. Failed replacement leaves the existing save intact.
Truncated/corrupt loads and validation failures preserve the current campaign.
Each write uses a separate temporary filename and removes that file on failure;
files left by interrupted writes do not block later saves. The game's training
combat saves use the same storage service with their own size limit and codec.
Temporary files are ignored by the slot list. If the newest save is damaged,
explicitly choose its previous version in **Load game**.

Player save policy ([SAVE-1](SRD-DECISIONS.md#save-1-2026-10-25-save-wherever-exploration-is-idle)):
save from the roster or wherever exploration is idle. Do not expose saving
during combat. Combat checkpoint codecs remain internal tools for deterministic testing
and continuation; their existence does not authorize an in-combat save control.

## Verification

From PowerShell:

```powershell
.\build-opengoldbox.cmd
.\demos\review-character.cmd --save-restart
```

The launcher uses an isolated profile under `user-data/save-check-profile`, writes
fixtures to `checks/save-check` in that profile's user data folder, exits the writer process, then starts a
fresh Godot reader. The writer runs the existing original-data party route and
saves after advancement, interrupted rest, cancelled temple service, temple
payment, inn rest, a rejected full-health healing request, denied repeated rest,
and subsequent combat. The full-health rejection invokes the native campaign
service directly; the other original service paths use existing Godot callbacks.
The reader compares all serialized state, checks reward claims/rest eligibility,
verifies corrupt-load rollback and exercises named-slot save/load confirmations.
The process-restart suite covers nine states, including pending Short Rest
spending and the next committed die.

`opengold_save_tests` writes actual files and covers inventory IDs, reserve members,
HP/resources, levels, money, reward/rest continuity, ECL continuation, deterministic
subsequent combat and service RNG, incompatible identities, malformed/truncated
files, backup rotation and failed Windows replacement, unknown save versions and the committed layout (`docs/save-schema`). It runs alongside
the other native suites.

Tests keep campaign and vault fixtures from the version 59 writer in
`tests/fixtures/`. The migration checks verify their fields and a second
save/load cycle. Current-writer saves and checkpoints cover exact round-trips
and continuation. Unknown versions and incompatible rules modules are refused.
`opengold_godot_town_services` checks the refusal of an older and a newer
version on the Load screen, in English and in Spanish.

For visual checks, after the restart route:

```powershell
$env:APPDATA = Join-Path $PWD 'user-data/save-check-profile'
godot --path src/OpenGoldBox/godot --resolution 1280x900 res://scenes/character_creation.tscn -- --save-check-read --capture
```

Run the visual command from a temporary PowerShell session so its profile override
does not affect later interactive launches. Captures go to that profile's `checks`
folder; repeat at
1120x800. The tested Windows build uses Godot 4.7.2 and the repository's C++20
MSVC/GDExtension configuration.

Ohlo's quest is saved and reloaded at its Slums save points by
`opengold_expedition_tests` and through the game's own save controls by
`opengold_godot_ohlo_save_route`; see [saving during the quest](QUESTS.md#saving-during-the-quest).

Class features, advancement choices and grants, training-hall sessions and
lessons, and the expedition's reward and quest state are saved too, each with
its round trip in the native tests (`save_tests`, `training_hall_tests`,
`expedition_tests`).

# Plan: sound effects in asset packs

[Documentation index](../README.md#documentation)

This is a plan, not a description of the game. Nothing in it is built yet.
It proposes how an asset pack ([how packs work today](ASSET-PACKS.md)) can
also replace sound effects, and what to leave ready for a later kind of
content: character class definitions. Written 2026-12-21; revised the same
day with the owner's decisions, which are marked **Decided**.

## Contents

- [Goal](#sound-plan-goal)
- [Decisions](#sound-plan-decisions)
- [What exists today](#sound-plan-today)
- [The sounds and when they play](#sound-plan-events)
- [Design](#sound-plan-design)
- [Compatibility](#sound-plan-compatibility)
- [Work, in order](#sound-plan-phases)
- [What this leaves ready for class definitions](#sound-plan-classes)
- [Open points](#sound-plan-questions)
- [Out of scope](#sound-plan-out)

<a id="sound-plan-goal"></a>
## Goal

A player opens **Options → Interface → Manage asset packs**, downloads a
pack that has sounds for a game, and from then on that game plays the pack's
sound effects in place of the original's. A sound the pack lacks, or one that
cannot be loaded, plays what the game plays today. An Options choice puts the
original sounds back without uninstalling anything. This is the same promise
the game makes for art.

<a id="sound-plan-decisions"></a>
## Decisions

| | Decision |
| --- | --- |
| **Format** | WAV only. |
| **Sounds where the game has none** | A pack may give a sound to a game or a moment that has none today. This document defines every sound and when it plays ([the table](#sound-plan-events)). |
| **Two moments, one sound** | Each moment the game makes a sound is its own event with its own file name, even when two events play the same original sound today. Thunder and Fireball are two events; both play the original's Fireball sound until a pack replaces one of them. |
| **What a pack holds** | A pack may hold anything: art, sounds, both. Its author organizes it around a goal ("Pool of Radiance, complete art"; "Krynn combat sounds"). The format does not enforce a kind. |
| **Name** | Packs are **asset packs** in the game, the code, the documentation and the file names. |

<a id="sound-plan-today"></a>
## What exists today

### Sound

Every sound the game plays is decoded or synthesized at run time from the
player's own game files. The repository holds no audio files and the game
never reads one.

- **One path to the speakers.** `SoundBank` holds a game's clips, each with
  the original game's sound number as its ID and 48 kHz, 16-bit, mono samples
  ([`sound_bank.h`](../src/OpenGold.Core/include/opengold/sound_bank.h)).
  `SoundPlayer` plays a clip by ID through `GodotSoundOutput`, which turns
  each clip into an `AudioStreamWAV`
  ([`sound_player.h`](../src/OpenGold.Core/include/opengold/sound_player.h),
  [`godot_sound_output.cpp`](../src/OpenGoldBox/godot_sound_output.cpp)).
  A player has one voice: a new sound stops the one it was playing.
- **Three places build a bank of effects:** a fight
  ([`combat_view.cpp`](../src/OpenGoldBox/combat_view.cpp)), exploration
  ([`rolf_tour_view.cpp`](../src/OpenGoldBox/rolf_tour_view.cpp)) and the
  title screens ([`startup_view.cpp`](../src/OpenGoldBox/startup_view.cpp)).
- **A sound is a number, and the number means different things in different
  games.** Sound 2 is "Cast spell" in Pool of Radiance, "Spell bolt" in Curse
  of the Azure Bonds and "Damage" in Buck Rogers
  ([`por_sound.cpp`](../src/OpenGold.Formats/src/por_sound.cpp)). Pools of
  Darkness and Treasures have sounds 2 to 12 with no names in the code.
- **Seven games fight to Pool of Radiance's sounds.** A fight uses the chosen
  game's own bank only in Pool of Radiance, Curse, Secret, Pools of Darkness
  and Treasures. Champions, Death Knights, both Buck Rogers games, Gateway,
  Unlimited Adventures and Dark Queen borrow Pool of Radiance's bank from the
  Pool of Radiance folder, and are silent if it is not there.
- **Three games have no decoded effects at all:** Gateway, Unlimited
  Adventures and Dark Queen.
- **Settings.** `[sound]` holds two volumes, `effects` and `music`, shown as
  sliders on the Options screen's Interface page. Nothing chooses between new
  and original sounds.

### Packs

The pack code is already close to general. What ties it to art:

| Part | Tied to art? |
| --- | --- |
| Catalog, signature, download, resume, the installer's ZIP checks, the worker thread, uninstall, load order (`asset_jobs.gd`, `asset_download.gd`, `asset_install.gd`, `asset_library.gd`) | No. They handle files and hashes. |
| `settings::art_directories(game, category)` | No, apart from its name. It returns each enabled pack's `<category>` folder, for any category. |
| Allowed paths, replacement groups and file checks (`asset_pack.gd`: `group`, `groups`, `image`; repeated in `tools/asset_packs.py`) | Yes. Only `.png` files and one JSON file under five folders are allowed, and any other path fails the pack. |
| Manifest check (`Pack.valid`) | Yes. `content` must be `"art"` and `engine_api` must be `1`. |
| The screen's details: pictures, the artwork pager, coverage labels | Yes. |
| The **Original** switches | Yes. Three art categories. |

<a id="sound-plan-events"></a>
## The sounds and when they play

This table is the contract between the game and a pack. An **event** is a
moment at which the game makes a sound. Each has a name, which is also its
file name in a pack (`sounds/<event>.wav`), and a default: what plays when no
enabled pack has that file. The defaults are what the game does today, read
from the code on 2026-12-21, so adding the table changes nothing a player
hears.

Numbers in the default column are the original game's sound numbers.
"Fight bank" is the chosen game's own bank in Pool of Radiance, Curse,
Secret, Pools of Darkness and Treasures, and Pool of Radiance's bank in the
other seven games.

### In a fight

All of these are played by `CombatView::act`, for the player's actions and
the computer's alike.

| Event | When it plays | Default |
| --- | --- | --- |
| `melee-hit` | A melee attack or an attack of opportunity lowers its target's hit points. | Fight bank 7 |
| `melee-miss` | A melee attack or an attack of opportunity does not lower its target's hit points. | Fight bank 9 |
| `missile-launch` | A combatant shoots or throws a weapon; plays as the missile leaves. | Fight bank 6 |
| `spell-cast` | A combatant casts a spell that is neither Fireball nor Lightning Bolt. | Fight bank 2 |
| `fireball` | A combatant casts Fireball. | Fight bank 11 |
| `lightning-bolt` | A combatant casts Lightning Bolt. | Fight bank 8 |
| `death` | A combatant dies. Falling unconscious is not a death. | Fight bank 5 |
| `combat-step` | A combatant moves to another square. | Fight bank 10 |

An action plays at most one of the first six, then `death`, then
`combat-step`, each on its own player, so the three can sound together.

### While exploring

Played by `RolfTourView`, from counts the session keeps.

| Event | When it plays | Default |
| --- | --- | --- |
| `footstep` | The party steps forward one square; turning is silent. Also when a script asks for the footstep. | Pools of Darkness and Treasures: their own sound 10. Every other game: a short noise burst the game generates. |
| `thunder` | A script plays the storm: in Pool of Radiance, Valhingen Graveyard's. The original plays its Fireball sound for it. | Pool of Radiance's sound 11, from the Pool of Radiance folder, in every game. Silent without that folder. |
| `script-<n>` | A script runs PLAY SOUND *n*, for the game's sounds other than the footstep. *n* is that game's sound number, so these events belong to one game. | Pools of Darkness and Treasures: their own sound *n* (2 to 12). Every other game: nothing; the game counts the sound and does not play it. |

### On the title screens

| Event | When it plays | Default |
| --- | --- | --- |
| `title` | A title picture that has a sound is shown. Today only Curse of the Azure Bonds has one, on its third picture. | Curse's sound 13 |

### Rules for events

- **An event never borrows another event's replacement.** A pack that has
  `fireball.wav` and no `thunder.wav` changes Fireball only; thunder keeps
  its default. This is what "two events, one sound unless replaced" means.
- **A replacement plays in every game the pack names**, including a game
  whose default for that event is silence.
- **The first enabled pack that has the file wins**, as for art. A file that
  cannot be read is logged and skipped, and the next pack or the default
  plays.
- **Adding an event** means adding a row here, a name in the code's list and
  one play call. A pack that already exists is unaffected.

### Moments that are silent today

These have a sound in an original game's table, or a place in the code that
says a sound belongs there, and play nothing. Each could become an event.
They are listed so a pack author knows they do not exist yet; they are not
part of the first version.

| Moment | What the code shows |
| --- | --- |
| A missile lands | Pool of Radiance has "Ranged attack impact" (12). Nothing plays it. |
| Magic damage and magic effect | Pool of Radiance has sounds 3 and 4. Nothing plays them. |
| Buck Rogers weapons: needle gun, laser, rocket, heat gun and others | Their tables name them (12 to 20). A fight uses Pool of Radiance's sounds and plays none of them. |
| A script's sound in Death Knights, Dark Queen and Buck Rogers | Counted, not played. With `script-<n>` a pack can already fill these. |
| Unlimited Adventures' Sounds event | `ua_events.cpp`: "the event plays nothing." |
| Dark Queen's closing film sound | Named in the title data; the film's player does not read it. |

<a id="sound-plan-design"></a>
## Design

### A sound in a pack

A replacement sound is one file, `sounds/<event>.wav`. Its path is also its
group key, used for credits and for the load order's "in use" count, as a
portrait's is.

- **Format (decided: WAV only): uncompressed PCM, 16-bit, mono, 11,025 to
  48,000 Hz, at most 10 seconds.** This is what the bank already holds, so a
  replacement becomes a `SoundClip` and nothing after the bank changes: the
  player, the output, the volume and the one-voice rule stay as they are. The
  longest effect is a few seconds, so a full set is a few megabytes.
- **The game decodes it in C++**, in `OpenGold.Formats`, with a reader that
  accepts exactly that format and rejects everything else, and a fuzz case
  beside the existing sound ones (`tests/fuzz/fuzz_cases.cpp`). It resamples
  to 48 kHz as `sound_bank.cpp` already does for the digitized effects.
- **The event names live in one place:** an enumeration in `OpenGold.Core`
  with each event's file name. `data/sounds/events.json`, generated from it
  and checked by a native test, gives the names to the pack tool, the
  screen's labels and this document's table. `script-<n>` is valid for the
  numbers a game's table has.

### Loading

One function builds the sounds for a game, as `game_wall_art()` does for
walls:

```cpp
// src/OpenGoldBox/game_sounds.h
[[nodiscard]] opengold::por::SoundBank game_sound_bank(settings::Settings &settings,
                                                       opengold::GoldBoxGame game);
```

The bank it returns is keyed by event, not by the original's number. For
each event it takes the first readable `sounds/<event>.wav` among the enabled
packs, in priority order, unless the player chose **Original** sounds;
failing that, the event's default from [the table](#sound-plan-events), which
is a clip of an original bank, the generated footstep, or nothing.

The fight, exploration and the title screens call this function in place of
`SoundBank::load`, and play events in place of numbers: `play(melee_hit)`,
not `play(7)`. Three consequences:

- The fall-back to Pool of Radiance's sounds, now written in the fight's
  setup, and the generated footstep, now in the exploration view, become
  rows of one table of defaults.
- A game with no decoded sounds works the same way as any other: every
  default is "nothing" and a pack fills what it has.
- `thunder` and `fireball` are separate keys from the start, as decided.

Changing packs or the Original choice already reaches the running game
through `new_art_changed`; the views rebuild their sound players there, as
they rebuild walls.

### The Original choice

Add `[sound] effects_source`, `new` or `original`, default `new`, and a
**Sound effects** choice beside the three art choices on the Interface page.
The manager's load order hides the `sounds` category when it is `original`,
as it hides art categories now (`library.hidden`).

### What a pack may hold

**Decided: a pack may hold anything.** Art and sounds can share a pack; the
author decides what belongs together.

- The manifest's `content` field loses its purpose and is dropped. What a
  pack holds is what its `files` list holds, and the catalog entry's
  `coverage` already counts it by category for the Browse list.
- `engine_api` says which game the pack needs: the lowest version that
  understands every path in it. A pack with only art stays at 1; one with a
  sound is 2. A game installs any pack up to its own number.
- Art and sounds share one load order per game. Their group keys never
  collide, so priority among packs with sounds is independent of priority
  among packs with art, without a second list.

### Pack rules by category

Today `asset_pack.gd` is one set of path rules. Turn it into a small table,
one entry per category, each giving its path pattern, how files form a group,
when a group is complete, and how one file is checked. `walls`, `monsters`,
`closeups`, `portraits` and `missiles` keep their present rules and check
files with `Pack.image`; `sounds` checks with a WAV header check that mirrors
the C++ reader's rules (format, channels, bits, rate, length).
`tools/asset_packs.py` gets the same table; Python's standard `wave` module
is enough to check a file.

This is the step that makes the next category cheap, so it comes before
sound is added, with the art tests proving nothing changed.

### The screen

- Coverage in Browse gains **Sounds** with a count.
- Where the load order shows pictures for an artwork group, a sound shows its
  event's name and a **Play** button for each pack that provides it, so the
  player can compare the pack in use with the one it overrides.
- A pack with only sounds has no preview pictures. Its row shows no icon;
  the screen already handles a pack without previews.

This is new layout and control behaviour. It needs a design for review, with
the [UI style guide](UI-STYLE-GUIDE.md) applied, before it is built.

<a id="sound-plan-compatibility"></a>
## Compatibility

No version of the game has been released: the version was set to 0.0.1 on
2026-12-21 and nothing is published. Until the first release the pack format
can change freely, as it did when art packs became asset packs. Two things
should be settled before that release, because afterwards they cost a second
catalog file:

1. **The catalog reader must skip what it does not know.** Today
   `Library.verify` rejects the whole catalog if one entry fails `Pack.valid`,
   so one pack that needs a newer game would hide every pack from an older
   one. Keep the signature and schema checks strict, and leave out an entry
   whose `engine_api` is higher than the game's, without treating it as a
   forgery.
2. **`engine_api` must mean "at least".** A game accepts every number up to
   its own.

After a release, a change old games cannot read goes in a new catalog file
(`catalog-v2.json`) beside the old one.

<a id="sound-plan-phases"></a>
## Work, in order

Each step is pushed on its own and leaves the game working.

1. **A tolerant catalog and `engine_api` as a minimum** (`asset_library.gd`,
   `asset_pack.gd`, the pack tool). → verify: the pack test signs a catalog
   holding a usable entry and one that needs a newer game, and the game lists
   the first; a pack with `engine_api` above the game's is refused with a
   message that says so.
2. **Pack rules by category, and no `content` field** (`asset_pack.gd`,
   `tools/asset_packs.py`). No behaviour change for art. → verify:
   `opengold_godot_asset_packs` passes, and the real pack builds with the
   same files and hashes as before.
3. **Events in the game, with today's defaults** (`OpenGold.Core`: the event
   list; `game_sounds.h`; the three views play events). No pack involved
   yet. → verify: native tests that each event's default is the clip the
   table names, for all twelve games; the fight, death, unconscious, title
   and volume scene checks pass unchanged; the full suite with playthroughs,
   because this touches Core.
4. **WAV reader and replacements** (`OpenGold.Formats`, `game_sound_bank`,
   `[sound] effects_source`, the Options choice). → verify: native tests for
   accepted and refused files (wrong bits, stereo, compressed, truncated, too
   long, wrong rate), first-pack-wins and fall-through; the fuzz smoke test;
   a Godot check that installs a fixture pack and finds its samples in the
   fight's stream for `melee-hit`, the original's with **Original** chosen,
   and that `fireball.wav` alone leaves `thunder` on its default.
5. **Sounds install** (`sounds` in the rules table, `engine_api` 2, the pack
   tool, ZIP fixtures). → verify: the pack test installs a pack with art and
   sounds, and refuses an unknown event name, a non-WAV file named `.wav` and
   a stereo file.
6. **The screen** (after the design is approved). → verify: the screen audit
   sizes and languages, the keyboard path to **Play**, and the style guide's
   review.
7. **Documentation and a first pack**: update `ASSET-PACKS.md`, the pack
   guide and the campaign guide; build and publish one small pack with sounds
   for Pool of Radiance; install it from the real catalog.

Steps 3 and 4 can be tried without steps 5 and 6 by pointing
`OPENGOLD_NEW_ART_DIR` at a folder with a `sounds` subfolder.

<a id="sound-plan-classes"></a>
## What this leaves ready for class definitions

Moving character classes into data files that can be downloaded is a later
project. The sound work should leave these parts reusable as they are:

- **Transport.** Catalog, signature, resumable download, verified
  installation on a worker thread, uninstall and the background installer
  know nothing about what a pack contains.
- **Rules by category.** Class data is a new entry in the rules table: JSON
  files under a folder, checked against a schema by a validator.
- **A catalog that tolerates what a game cannot use** (step 1).

Class definitions also differ from art and sound in ways the pack code must
not hide. They belong to that project's own plan:

- **They change how the game plays.** A save must record which pack, version
  and hash its classes came from, and refuse or migrate when they differ.
  That raises the save version, a number only one change at a time can take.
- **They cannot change during a game.** Art and sound may change at any quiet
  moment. Rules data must be fixed when a campaign starts.
- **Falling through is wrong for them.** If a sound is missing, the default
  plays and nothing is lost. If a class file is invalid, the game must refuse
  it and say so, not quietly use another definition.
- **Priority between packs needs a rule.** "The first pack wins per file" is
  safe for pictures and sounds. Two packs that define the same class need an
  explicit decision.
- **"A pack may hold anything" needs a limit here.** A pack that mixes art
  with rules data would tie a cosmetic choice to a save. That project should
  decide whether rules data may share a pack.

<a id="sound-plan-questions"></a>
## Open points

The five questions this plan first asked (5 to 9) are answered and folded
into the text above. What remains open is smaller and can be settled when its
step is built:

- **The event names.** The table's names are a proposal. They become
  permanent once a pack is published with them.
- **`script-<n>` across games.** The numbers belong to one game. A pack that
  names several games and has script sounds would play the same file for
  different sounds; the pack tool should refuse it unless the games share a
  table.
- **Which silent moments become events first.** The table of silent moments
  is a list of candidates, not a commitment.

<a id="sound-plan-out"></a>
## Out of scope

- **Music.** Pieces are rendered from the original's music data. Replacing
  them needs long compressed files, looping and a different bank, and is
  better planned after sound effects work.
- **Interface sounds.** The game has none. Adding sounds for buttons is a
  design decision, not a pack feature.
- **More than one voice per player.** Unchanged.
- **A tool for making sounds.** The pack tool validates and packages files;
  it does not create them. The demo sound board could later play a pack's
  sound beside the original's.
- **Shipping any original sound.** As with art, a pack must not contain
  original game data, and the game still never writes decoded audio to disk.

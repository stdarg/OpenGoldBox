# OpenGoldBox Technical Design Document

Date: 2026-08-29
Status: Draft v0.1
Project: OpenGoldBox

## 1. Purpose

This document captures the current technical design for OpenGoldBox based on the technology decisions discussed in the "Pool of Radiance Re-Master" project chat. It complements the current PRD in `docs/PRD.md` by translating product direction into an implementable architecture.

OpenGoldBox is intended to be a modern, open-source reimplementation of the SSI Gold Box engine that:

- uses user-supplied original game files at runtime
- preserves original progression and content behavior while using the selected combat rules module
- replaces the original interface with a modern desktop UI
- starts with Pool of Radiance, but is architected to support additional Gold Box titles later

## 2. Source Decisions From The Chat

This design is based on these decisions and strong preferences from the referenced chat:

- use `OpenGoldBox` as the project identity rather than a Pool of Radiance-branded product
- build the presentation layer with `Godot 4.x`
- use `C/C++` for both engine logic and Godot-facing code
- keep the core engine independent from the renderer and UI
- do not emulate the original executable; read original data files directly
- require players to supply their own legally obtained game files
- decode and render original assets at runtime rather than distributing them
- treat original scripts and data as inputs to a new engine, not code to be copied
- support enhanced graphics through shader/filter services, with `xBR` as the leading option
- prefer permissive or file-level-copyleft dependencies and avoid incorporating GPL code into the codebase without an explicit licensing decision

One earlier exploratory answer suggested `C# + MonoGame`. Later discussion and the existing repository direction clearly settled on `Godot` as the chosen presentation stack, so this document treats `Godot + C/C++` as the active design.

## 3. Technical Goals

- deterministic, testable gameplay behavior
- strong separation between parsing, rules, campaign logic, and presentation
- minimal legal exposure from asset handling and reverse-engineering workflow
- high confidence in behavioral compatibility through automated tests
- reusable engine boundaries so Pool of Radiance is the first supported game, not a one-off implementation

## 4. Chosen Stack

### Runtime and Language

- `Godot 4.x` for desktop presentation, input, scenes, UI, shaders, and packaging
- `C/C++` as the primary implementation language across the project
- a native C/C++ toolchain for the engine, tools, and tests

### C++ Engineering Guidelines

- use `C++20` as the project language standard; do not depend on
  compiler-specific `C++ latest` behavior
- employ RAII for all owned resources so cleanup is deterministic and tied to
  object lifetime
- bias toward smart pointers when pointer ownership is required: prefer
  `std::unique_ptr` for exclusive ownership and use `std::shared_ptr` only when
  ownership is genuinely shared
- prefer value types and standard RAII containers, such as `std::vector` and
  `std::string`, over heap allocation when pointer semantics are unnecessary
- do not express ownership with raw pointers; raw pointers and references may
  be used only as non-owning views with lifetimes made clear by the API
- maintain separation of concerns between file-format decoding, engine and game
  rules, campaign-specific behavior, and Godot presentation code

Shared implementation boundaries:

- `OpenGold.Core/save_file` owns bounded file reads and verified, durable save
  replacement. Campaign serialization and the game's combat view use this service;
  neither duplicates platform file handling. Temporary files and native handles
  have scoped owners, including failed writes.
- `CombatDemo` holds a scoped campaign edit lock. A failed initial snapshot
  validation releases the lock before returning an error; completing or destroying
  combat releases it as well.
- The game's `godot_nodes.h` owns detached nodes until Godot accepts them as
  children. Returned node pointers borrow from the parent. `godot_images.h`
  centralizes conversion from engine RGBA images to Godot resources.
- The rules interface (`opengold/rules.h`) is one abstract class per concern:
  `CombatRules` (identity, fights and their options), `EquipmentRules` (items
  and coins), `CheckRules` (ability checks outside a fight),
  `AdvancementRules` (profile, spells, experience, levels and training),
  `RestRules` (the vital state outside a fight: rests, time, Hit Points,
  hazards) and `CampMagicRules` (camp actions, potions, scrolls, exploration
  spells, the temple). `RulesModule` inherits them all; a Core function that
  uses one concern takes that concern, not the module. The rest resources only
  the SRD offers (Hit Dice, temporary Hit Points, Short Rest choices, training
  a rest replaces, reading scrolls) are `RestResourceRules`, which a module
  hands out through `RulesModule::rest_resources()`: the SRD module returns
  itself, the original rules null, and Core tests the pointer instead of
  catching an exception.
- The SRD module shares one deterministic dice implementation across character
  creation, combat, and temple healing, preserving saved random sequences.
- The SRD module's private `MovementGrid` centralizes movement-step legality and
  cost for planning, execution, and checkpoint validation. A single Dijkstra
  search supplies all legal destinations. Pure grid helpers and staged checkpoint
  validation are documented in the [complexity review](COMPLEXITY-REVIEW.md),
  including correctness arguments and exhaustive small-grid checks.

### Status Effects and Game Time

The SRD module owns one value-based effect model for PCs, recruited NPCs and
monsters. Base statistics remain authoritative; current effects contribute
contextual modifiers through shared sight, attack and saving-throw queries.
Each application records its own ID, scoped source, original save DC, duration
and recovery schedule. Source references are identifiers, never actor pointers.

`status_effects.h/.cpp` contains the testable lifecycle, save resolver and codec.
Combat owns participating actors' mutable effects. The campaign receives their
opaque rules continuation and updates reserve members separately. A snapshot's
elapsed-time delta is applied once, preventing duplicate recovery rolls.
Six-second rounds are partitioned across fixed initiative slots; exploration
steps advance the game's step time (a minute, ten searching, as the
originals; [CONFIGURATION.md](CONFIGURATION.md)). Rendering, menus and wall-clock waiting do not
advance effects. Campaign time retains milliseconds within each minute, including
rest-completion precision. Effect processing orders simultaneous events by entity
and application ID so different time-update sizes preserve RNG continuation.

Rules 0.5.0 adds Blinded through the blindness option of Blindness/Deafness.
The combat checkpoint (`OGCOMBAT 77`) stores all effect applications, timers, presentation
facing, pending movement reactions, involuntary allied overlap, remaining Hit Dice, mortality recovery clocks and sourced Temporary HP.
Movement queues retain their saved progress; future weapon attacks use
the corrected [Heavy requirements](HEAVY-WEAPONS.md). The
[weapon catalog](WEAPON-CATALOG.md) contains all 38 SRD weapons while retaining
original campaign conversions and prices. The [armor catalog](ARMOR.md)
uses shared category definitions for equipment, AC and starting-class training;
equipped ability checks combine these penalties with character skill/tool grants.
Core only collects equipped IDs and delegates the query to the rules module. The campaign
save (`OPENGOLD-CAMPAIGN 56`, one save version for every game) stores the clock, encounter scopes, rules-owned effect state and
acquired feature/feat grants with source IDs, acquisition levels and choices.
It also stores training selections and source grants, completed Short Rest
spending tickets and individual eligibility records.
Other save versions are rejected, not migrated; see the
[save version](SAVES.md#save-versions-and-migration). Core owns campaign clock advancement
and transactional commits; the rules module owns rest qualification, timing,
completion benefits and resource arithmetic. A rest completes in one step or is
interrupted and grants nothing
([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
See [training](TRAINING.md),
[rest resources](RECOVERY-GUIDE.md#rest-resources), [recovery clocks](RECOVERY-CLOCKS.md) and [status effects](RECOVERY-GUIDE.md#status-effects) for
mechanics, scope, persistence and tests.

Campaign saves store Wizard choice history. Core replays spell
edits at their attained level between advancement records; SRD validates learning,
preparation and cantrip replacement. A completed Long Rest creates a once-only
choice window for eligible members before campaign actions resume. Profiles
record replacement provenance. See
[Wizard spell choices](SPELLCASTING-GUIDE.md#wizard-spell-choices) for the bounded catalog.

Rules 0.6.19 derives [Wizard spell access](SPELLCASTING-GUIDE.md#spell-access) from sourced grants,
separating known cantrips and retained book entries from current preparation.
Profile recipes validate casting access against those grants. Full selection controls and source-specific free
casts came later.
[The Savage Attacker decision](SAVAGE-ATTACKER.md) retains a value-based pending
hit until a legal player choice resolves damage and any interrupted movement.
Snapshots expose display values; rules validate choices and Godot owns the dialog.

Rules 0.6.21 adds [Somatic hand eligibility](SPELL-COMPONENTS.md) to the existing
spell command query. Spell components were later removed
([CLASS-11](SRD-DECISIONS.md#class-11-2026-10-06-no-spell-components)); speech-blocking sources are not pursued.

Rules 0.6.23 adds [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame) through the shared spell-access,
saving-throw and typed-damage services. The class-driven Godot cantrip control
now supports Clerics and hides stale choices when the class changes. PC12
validates the grant/casting mask; Core remains independent of spell mechanics.

Rules 0.6.24 keeps the ordinary and Action Surge allowances in a rules-owned
`ActionBudget` value. Magic eligibility consumes only the ordinary action;
other actions spend the restricted allowance first. Existing legal-command
and recovery-pool queries expose the feature without SRD parsing in Core/UI.
See [Action Surge](RECOVERY-GUIDE.md#action-surge) for persistence boundaries.

### Why This Stack

`C/C++` fits the project because it supports a portable native engine with direct integration into Godot:

- binary format parsing
- rules processing
- combat state
- scripting/event execution
- save/load behavior
- compatibility quirks
- automated testing

`Godot` is used as the shell around that engine because it gives the project:

- fast UI iteration
- scene composition
- built-in 2D rendering
- shader support
- input abstraction
- desktop export targets

## 5. High-Level Architecture

OpenGoldBox is a small set of clearly separated modules:

```text
src/
  OpenGold.Core/                  engine behavior; Pool of Radiance code in opengold::por
  OpenGold.Rules/
  OpenGold.Rules.Srd5/
  OpenGold.Rules.Original/        the original games' systems and their rules module
  OpenGold.Formats/
  OpenGoldBox/                    the game: GDExtension and Godot project
demos/src/OpenGold.Godot/         the reference demos' GDExtension
tools/                            native command-line tools
dev_tools/                        standalone Godot tools
tests/                            native and Godot checks
```

The Pool of Radiance adapter described below as `OpenGold.Game.PoolOfRadiance`
has no module of its own yet: its code lives in `OpenGold.Core` under the
`opengold::por` namespace. The presentation layer described as
`OpenGold.Godot` is the game's `src/OpenGoldBox`.

### `OpenGold.Formats`

Responsible for reading and decoding original game data:

- DAX containers
- maps
- portraits
- combat sprites
- wall and scene art
- items
- monsters
- characters
- save structures used for analysis or import
- ECL script data

This layer converts raw files into typed structures. It should not contain gameplay rules or UI logic.

### `OpenGold.Core`

Responsible for engine behavior implemented by OpenGoldBox:

- world state
- party state
- campaign-to-combat adaptation through `OpenGold.Rules`
- exploration movement and encounter setup
- inventory/equipment logic
- event dispatch
- compatibility behaviors

This layer must have no dependency on Godot. It should be runnable directly under the native test suite.

The town session, `RolfTourSession` (`rolf_tour.h`), hosts every Gold Box
game's scripts: the events, encounters, doors, travel and clock. Each town
service is a class of its own, with its own header, that owns its state and
the visit in progress: `HallService` (training halls), `TempleService`,
`ShopService` (the shops' stock and the open shop), `TreasureService` (loot
waiting for room, the script's staged treasure and the treasure pile),
`VaultService` (Dark Queen's vault), `CampService` (a camp's rest, its
interruption rolls and the wait for spells), `ShipService` (Buck Rogers'
ship fight) and `BuckRogersMenuService` (Buck Rogers' booty, shop, team and
rest menus). The session holds one of each and forwards to it. A service
reaches the session only through `TownServiceHost`
(`town_service_host.h`), which the session implements and lends it for one
call, so a service keeps no pointer into a session that is copied or moved,
and a test can serve a service from a host of its own. The session's own
types live beside it: what the view shows in `tour_snapshot.h`, the areas it
loads in `phlan_resources.h`, and the records it keeps of its events (the
event checkpoint, Word of Recall's sanctuary, a Teleport's arrival, the
hidden entrances) in `tour_records.h`.

The session's script hosts are classes of their own too, each owning its
state: `EncounterHost` (`encounter_host.h`: the monsters a script stages,
SETUP MONSTER, LOAD MONSTER, the encounter menu, COMBAT's fight and its
end, the Buck Rogers games' fights among them), `VgaHost` (`vga_host.h`: the
256-color engine's commands, Treasures' overland, Fix, crown and romance,
Pools of Darkness's area map), `BuckRogersHost` (`buck_rogers_host.h`: the
Buck Rogers games' commands, the character record their scripts read and
write, and the solar map) and `DoorHost` (`door_host.h`: locked doors,
OpenGoldBox's hidden shop entrances and the Wand of Secrets). They reach the
session only through `TourHost` (`tour_host.h`), which extends
`TownServiceHost` with what a script host needs (the loaded map, the
picture shown, the clock, the other services) and which the session also
implements and lends for one call. The session dispatches each script
command to its host and forwards its public calls.

### `OpenGold.Rules` and `OpenGold.Rules.Srd5`

The C++20 rules interface provides encounter creation, immutable display
snapshots, legal commands, validated submission, outcomes and versioned
checkpoints. The SRD 5.2.1 implementation owns combat turns, movement/targeting,
attacks, spell resources, HP, dice and serialization. It depends on the interface
and standard library, not Godot, ECL or original creature file formats. The
application injects a module into the campaign adapter. See [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules).

### `OpenGold.Rules.Original`

Two libraries share this folder:

- `opengold_original_systems`: the original games' systems, what their
  records, tables and subsystems are. A game's identity under its original
  rules (`original_game.h`), characters' numbers, races and classes
  (`original_rules.h`), spells (`original_spells.h`), combatants made from
  records (`original_combat.h`), the Krynn games' tables, and Buck Rogers'
  skills, upkeep, ship combat and solar map. It depends on `OpenGold.Formats`
  and the rules interface only.
- `opengold_rules_original`: the original rules as a rules module, character
  creation and advancement, rest and camp magic, and the combat session. Its
  entry points are in `original.h` (`rules_module`, `character_rules`,
  `design_character_rules`). It depends on the systems library.

`OpenGold.Core` builds on the systems library and reaches either rules module
only through the rules interface: it links neither module and includes neither
module's header (`original.h`, `srd5.h`); `CMakeLists.txt` refuses a build
that does. The game, the tools and the tests that make a module link it
themselves.

### `OpenGold.Game.PoolOfRadiance`

Responsible for Pool of Radiance-specific configuration and adapters:

- campaign bootstrap
- title-specific content wiring
- title-specific compatibility workarounds
- mappings between decoded data and engine concepts

This allows future support for additional Gold Box games without contaminating the generic engine.

### `OpenGold.Godot`

Responsible for presentation and interaction:

- scene composition
- rendering
- input mapping
- UI layout
- audio hooks
- animation hooks
- filter selection
- user-facing installation/import flow

This project should consume the engine rather than define it.

## 6. Data Flow

The intended runtime flow is:

```text
User selects Pool of Radiance installation
        ↓
OpenGoldBox validates required files
        ↓
OpenGold.Formats decodes DAX/ECL/maps/items/graphics
        ↓
OpenGold.Game.PoolOfRadiance maps title data into engine inputs
        ↓
OpenGold.Core simulates gameplay
        ↓
OpenGold.Godot renders state and collects player input
```

The original SSI executable never runs. OpenGoldBox interprets game data through its own code.

## 7. Reverse Engineering Approach

The project should follow a clean-room-compatible discipline even if one developer performs multiple roles:

- prefer published format documentation and black-box observation first
- inspect binary behavior only when needed to answer a specific compatibility question
- document findings as specifications, not code translations
- implement from specification, not from copied routines

Recommended documentation outputs:

- `docs/dax-format.md`
- `docs/graphics-format.md`
- `docs/map-format.md`
- `docs/item-format.md`
- `docs/monster-format.md`
- `docs/character-format.md`
- `docs/ecl-format.md`
- `docs/combat-behavior.md`

The key rule is that repository artifacts should describe file formats and observed behavior, not reproduce original source or decompiled logic.

## 8. Content and Asset Strategy

OpenGoldBox must not ship copyrighted Pool of Radiance assets or data. The application should:

- prompt the user to locate a valid game installation
- verify required files are present
- decode assets locally at runtime
- optionally cache derived textures on the user's machine

It must not:

- include extracted original sprites in the repository
- ship original maps, text, portraits, or music
- convert copyrighted assets into distributable project content

This keeps the distribution limited to OpenGoldBox-authored code, UI, shaders, and documentation.

## 9. Graphics and Rendering Design

The rendering strategy should separate original artwork from modern UI.

### Original Art Layer

This layer renders decoded game assets such as:

- combat sprites
- portraits
- map tiles
- wall textures
- scene illustrations

#### VGA colour levels

The games store a colour as three 6-bit levels, 0 to 63, and the game widens
each to 8 bits by exact scaling, `level * 255 / 63`: the full-scale analog
output of the VGA's digital-to-analog converter, so 0 is black and 63 is full
white. Every decoder (Gateway, the 256-color games, the UA kit's pictures and
its exploration view) goes through `format::widen_vga_level`, so one level is
one colour whichever game drew it. Decided 2026-11-25 (issue #418) over bit
replication (`level << 2 | level >> 4`, at most 1 apart in 30 of the 64 levels)
and DOSBox's `level << 2` (63 shows as 252). The UA kit's palette files hold
8-bit values of its own making, `level * 4 + 3` (0 for 0); `narrow_vga_level`
takes the top six bits, which gives back both those and every widened level,
where rounding `value * 63 / 255` would misread the kit's level 1 (7) as 2.

### Exploration Map Knowledge

Normal overhead maps show only cells the party has occupied or seen in the
first-person exploration view. Unknown cells are solid black, with no grid,
walls, or doors. Known cells stay revealed after moving or turning away. The
full/visited map toggle is removed. `--no-fog` reveals the whole overhead map
for inspection; it changes presentation only and is never saved as exploration.

`TourSnapshot` keeps distinct 256-bit `visited` and `seen` sets. An occupied
cell is always in both; merely seeing a cell does not mark it visited. The
session retains each district's history when switching maps. Restarting the
campaign clears both histories, and failed event rollback restores both.

`render_exploration_view` produces the 88×88 image and visible-cell mask together.
Each pixel records its source cell as walls are painted from far to near.
Opaque foreground pixels replace the previous owner; transparent openings
preserve the surface behind them. The featureless floor is assigned cells in
the same far/middle/near projection bands, bounded to the renderer's two cells
ahead. Sky and the horizon reveal no distant map cells; map edges do not wrap.
This uses the artwork actually shown, including directional wall differences,
rather than treating a traversable door as automatically transparent.

`RolfTourSession::observe_view` merges that mask into persistent knowledge when
the game composes its exploration image. Encounter pictures do not discover a
new sightline. An opening script must publish its starting pose before discovery
can occur. The core owns all history without depending on Godot. Campaign saves
store per-district seen masks. See
[campaign saves](SAVES.md).

### Goliath Combat Sprites and Draw Order

Approved rendering decision, 2026-09-18: use the **stretched** Goliath treatment
selected in the [combat sprite demo](SPRITE-DEMO.md).

- A Goliath occupies **one square**, the lower square under its feet. Its
  position, movement, pathfinding, collision, targeting, and selection refer to
  that square. Sprite dimensions never create additional occupied cells.
- Its visible artwork is exactly **one square wide and 1.25 squares tall**.
  Scale the axes independently using the nontransparent bounds, center it
  horizontally, and align its visible feet to the bottom of the occupied square.
  This makes it extend into the bottom 25% of the square above. Ignore transparent
  source padding when fitting and anchoring each rendered pose.
- **Monsters may occupy the square above the Goliath.** The overhanging pixels
  do not reserve that square or redirect a click there to the Goliath.
- Render combat sprites **from the bottom of the screen toward the top**:
  descending battlefield Y, because Godot Y increases downward. This always
  applies to monsters. Players share the same pass so a monster in the upper
  square is drawn after the Goliath below and covers its overlapping pixels.
  Break same-row ties by ascending X and then entity ID for deterministic output.
  Sort a separate draw list; retain the rules snapshot's initiative order.
- Terrain and cell markers render before sprites; health bars render afterward.
  Panning and zooming preserve this ordering. Dead/unconscious figures retain the
  same rendering order and existing tint treatment.

The game draws a character this way when its combat icon size is **Large**, the
size character creation gives Goliaths.

A creature that fills more than one square
([FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)),
such as a troll filling two one above the other, is drawn over all of them:
an original icon fitted to those squares, exported art at the catalog's scale
standing on their bottom edge. It is drawn in the row of its lowest square,
and a click on any of its squares picks it.
The game battlefield fits sprites in `combat_battlefield.gd`; the demo preview uses
`combat_sprite_canvas.gd`. Godot checks verify size, padding, anchoring, and zoom;
the native draw-order check verifies row order. Party
tests verify a monster can move into the square above a Goliath and retain that
position through save/restore. Combat input continues using logical cells.

### Modern UI Layer

This layer replaces the original interface with native presentation:

- modern fonts
- tooltips
- combat log
- party panel
- action bars
- character sheets
- inventory screens
- journal and map views

The UI should be drawn natively in Godot rather than by scaling the original text interface.

### Filter Pipeline

The chat strongly favored `xBR`-style enhancement as the first upscale path. The preferred architecture is:

```text
Decoded original image
        ↓
Graphics filter service
        ├── Original
        ├── Nearest
        ├── Scale2x
        ├── xBR
        └── optional CRT/post effects
        ↓
Godot texture output
```

Important constraints:

- do not embed GPL `xBRZ` source directly unless the repository license strategy explicitly changes to allow that
- prefer permissively licensed shader implementations or an original implementation
- treat AI-assisted upscaling as optional and post-1.0
- never ship AI-derived versions of original assets as bundled content

### Texture Cache

Derived textures may be cached locally to avoid repeated processing:

```text
user-data/
  cache/
    por/
      xbr4/
      nearest/
```

This cache is a local optimization, not a distributed asset pack.

## 10. Scripting and Event Execution

The ECL system is a critical part of the design.

OpenGoldBox should:

- decode ECL resources into typed instruction data
- execute those instructions in an OpenGoldBox-owned runtime
- let original scripts drive progression and event behavior where practical

Target flow:

```text
ECL*.DAX
   ↓
EclDecoder
   ↓
Instruction stream / IR
   ↓
OpenGoldBox ECL runtime
   ↓
Core state changes, encounters, dialogs, flags, transitions
```

This is preferable to rewriting campaign progression as hand-authored C/C++ scene logic because it keeps the engine reusable and preserves original behavior more faithfully.

## 11. Rules and Compatibility

The approved baseline (2026-09-06) is **SRD 5.2.1**, using standard turns and
spell slots. Open5E is a content source, not a rules engine. A versioned offline
snapshot and curated profiles avoid a runtime API dependency. The SRD module
replaces the earlier plan to reconstruct original AD&D attack calculations,
initiative, spell memorization and class restrictions.

Campaign adapters preserve original encounter identities/counts and script-visible
results. They explicitly select converted combat definitions without rewriting
raw `CreatureCatalog` data. Original maps, dialogue, quest flags and progression
remain reverse-engineering targets. Campaign combat uses the original tactical
geometry ([Exploration and encounter conversion](CAMPAIGN-GUIDE.md#expedition)); the first combat milestone used an
approved authored arena and fixed party.

The UI and demonstration AI submit commands offered by the selected rules
module. They do not calculate hit chances, damage or resource costs. Saves bind
to module and content identities; unknown definitions and incompatible saves
fail explicitly. Replacement currently occurs at C++ composition/build time,
not through a dynamic plugin ABI. The demo UI knows its presented action verbs.

Document unimplemented SRD mechanics and conversion choices in [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules).
The first playable subset is not a claim of full SRD or campaign compatibility.

## 12. Testing Strategy

Testing is a first-class architectural concern.

### Automated Tests

The project should maintain a compatibility-heavy test suite covering:

- parser correctness
- rule calculations
- combat edge cases
- spell behavior
- event/runtime execution
- state serialization

Parameter-heavy rule verification is one reason a strongly typed C/C++ implementation was preferred. The project should select one consistent native testing framework early.

Native checks must remain active when `NDEBUG` is defined; use explicit failures
instead of C `assert` for test expectations. Synthetic fixtures exercise malformed
sprite dimensions, in-memory SRD content parsing, campaign encounter placement,
and checkpoint failure recovery without an installed original game.
`srd5::parse_content` owns the parsed definitions and shares validation and content
identity calculation with the filesystem loader.

The [native coverage and fuzzing guide](TESTING.md) documents synthetic art and
effect contracts, deterministic mutation checks in CTest, and optional isolated
Clang libFuzzer builds with ASan/UBSan. Accepted combat checkpoints must remain
saveable after legal commands; mutation tests verify round trips, deterministic
continuation, and rejected-command atomicity.

Game builds also register headless Godot checks with CTest. Their fixture builds
the extension, copies the pinned rules, and imports the game project without an
export or original game data. Each script must exit successfully and print its
completion marker within a timeout. See the [game test commands](../src/OpenGoldBox/README.md#tests).

Runtime screenshots belong to the Godot presentation boundary. The native
`ScreenshotService` autoload captures completed renderer frames and owns no
campaign state. Global input routes Ctrl+S to that service, including input from
dialog windows; a local request file exposes the same capture operation to tools.
Godot references and scene ownership manage images, file handles, and notification
nodes. The service continues processing while paused and bounds waits for frames.

### Behavioral Oracle Testing

The original game should be used as an observation oracle:

- construct repeatable scenarios
- record outcomes from the original game
- encode expectations as tests

High-value cases include:

- spells
- surprise and initiative
- ranged combat
- condition timing
- resting
- fleeing
- event triggers

### Differential Format Testing

For uncertain binary structures:

- create small controlled differences in original saves or game state
- diff the resulting data
- map offsets to meaning
- encode findings in parser tests

## 13. UI Design Constraints

The technical design assumes a modern mouse-first desktop UI with keyboard support.

### Display baseline

The game application in `src/OpenGoldBox/godot` uses **1920 x 1080 pixels
(Full HD, 16:9)** as its reference viewport and default requested window client
size. These dimensions exclude the operating system's title bar and borders.
The existing resizable game screens retain their 1120 x 800 minimum client size;
window managers may constrain the initial window to the available desktop area.
Fullscreen is available through Godot's `--fullscreen` launch option and uses
the display's fullscreen dimensions. The 1920 x 1080 baseline is a design target,
not a requirement to change the monitor's display mode.

Godot scales the UI canvas from the reference viewport. Noncombat screens
preserve the proportions of the artwork and controls. The tactical map uses
1490/1920 of the combat window width and 765/1080 of its height. At the same
map zoom and display density, a larger viewport shows more map cells. Text
size, active commands and the number of party members do not set the camera
zoom. Command rows and the party list scroll when they need more space.

Players choose **Text size** at first launch or in **Options → Interface**.
The setting ranges from 100% through 200% in steps of 25, takes effect at
once, and is stored under `interface/text_size` in application settings.
The display theme measures text at the selected size. Menus, action rows and
long forms wrap or scroll to fit it.

The two startup screens share one static texture,
`art/OpenGoldBoxSplashBackground.png`. It is loaded once; advancing the sequence
changes only a transparent lettering texture containing the title and supporting text. The background's
pixels, placement, and sampling remain identical across both screens.
The lettering textures reproduce the reference's textured metallic gold faces,
beveled rims, shadows, and slender ivory serif supporting text. Godot displays
them with aspect-preserving `TextureRect` fitting over the shared backdrop;
no installed font is required. Both overlays have genuine alpha transparency.

The generator returned a 1672 x 941 background despite the requested Full HD
canvas. It remains unmodified. Godot applies a uniform aspect-preserving fit;
at 1920 x 1080 this leaves about one pixel of total horizontal margin. Other
aspect ratios use black letterboxing. The generated lettering layers also remain at their original 1672 x 941 size. The two 1920 x 1080 PNG screen previews in `art/` are captured from
Godot's final rendering; the runtime uses the shared backdrop and transparent lettering layers.

Startup shows the engine's lettering (OpenGoldBox's title) for 2 seconds after
the language, then the main menu; picking *Pool of Radiance* shows its
lettering (its title) for 5 seconds before its menu. The background appears
immediately. Each lettering layer fades linearly from transparent to opaque
over 0.6 seconds, using C++ `_process` delta time. Any key or click passes a
title; key releases and held-key repeats do not, and Escape goes back.
Only the lettering opacity animates; the shared background remains unchanged
([GAMES](GAMES.md), phase 2, step 7).
The build copies the local shared backdrop from `art/` into the game package.
See `art/OpenGoldBoxScreens.provenance.md` for artwork sources and prompts.
The rendered startup check compares both backgrounds byte for byte with the
text hidden, in addition to verifying the selected overlay, its alpha transparency, and navigation behavior.

### Localization

The game uses Godot TranslationServer with English and Spanish gettext catalogs.
Native presentation translates complete messages with named arguments; the
C++20 rules modules emit engine-independent message templates and literal values.
Stable identifiers, saved names and campaign state do not depend on language.
Scene-authored text is translated once before native refresh methods take over.

`--reset-lang` opens a centered modal before the titles, with English and
Español rows, mouse/arrow-key selection and Enter or the translated Continue button
to confirm. Highlighting a row previews the dialog text in that language while
language names retain their native spelling. Only confirmation changes the
active language and saves it in `settings.cfg` in the user data folder. Later launches
use the saved value or environment override; a missing value prompts again.
Initial setup follows the system language, with English fallback.
Closing the selector follows the global graceful exit path.
Spanish splash lettering uses `.es.png` variants over the same shared background
and the title Estanque de Resplandor. Original campaign dialogue supports separate
context-keyed overrides and retains source text when untranslated.
See [LOCALIZATION.md](LOCALIZATION.md) for catalog maintenance, artwork and coverage.

`application_settings` resolves the original-game path for all game views and
save identity checks. `settings.cfg` in the user data folder, beside the saves, stores the
path and language; missing/invalid values prompt before splashes, language first.
The development editor uses an ignored project-local config. `--reset-game-path`
and `--reset-lang` force selection without deleting prior values. `OPENGOLD_LANG`
overrides the language; explicit selections and reset flags take precedence for
the current run. A game's folder, when none is saved, is found by its files
(below). MD5 checks against a bundled
PC 1.3 manifest produce a Quit/Continue warning on mismatches. Missing files
must be corrected. See [CONFIGURATION.md](CONFIGURATION.md) for full semantics.

### Finding the games' folders

A game is known by its files, never by its folder's name or place:
`opengold::identify_game` (`src/OpenGold.Core/src/game_census.cpp`) tells each
game by a file only it has. `opengold::find_game_folder`
(`src/OpenGold.Core/include/opengold/game_finder.h`) looks for a game's folder in
this order; the game, the tools and the tests all use it (user's decision,
2026-11-19):

1. The folder the player chose in the game, saved in `settings.cfg` (`[game]
   path` for Pool of Radiance, `[games] <NAME>` for the others, NAME as
   `game_folder` gives it), while `identify_game` still says it holds that
   game. A saved folder that has gone, or now holds other files, is passed
   over as if none were saved (user's decision, 2026-11-20).
2. The folders `OPENGOLD_GAME_DIR` and `OPENGOLD_GOLDBOX_DIR` name, in that
   order: each folder itself, then its children and grandchildren, whichever
   holds the game's files.
3. An upward search from the game's own folder: its parent, then the parent's
   parent and so on, up to and including the home folder (`HOME`;
   `USERPROFILE` on Windows). At each it looks at the children and
   grandchildren, so `~/POOLRAD` and `~/GoldBox/CURSE` are both found. A nearer
   folder wins; among folders as near, the first in sorted path order. When the
   game's own folder is not under home (`/Applications`), only home is
   searched.

The game's own folder is the source checkout (the nearest folder holding
`.git`) in a developer's or a check's run, else the folder holding the program
(on macOS, the folder holding `OpenGoldBox.app`). The search never lists a
hidden folder or home's `Desktop`, `Documents`, `Downloads`, `Library`,
`Music`, `Pictures` or `Movies` (iCloud's folders are under `Library`; the
Music, Photos and TV libraries under the last three): macOS asks the player
before a program reads them. It passes over folders it cannot read and links back up the tree.
It only lists folders, three levels at each place (so
`~/GoldBox/game_files/<GAME>` is found; user's decision, 2026-11-29), and the game looks once per
run.

`opengold::locate_game_folder` also says where the folder came from, chosen
or found, and startup acts on that the same way for every game (user's
decision, 2026-11-20): a chosen folder is played from; a found one is shown in
a question naming the game and the folder, **Use this folder** saving it, so
the player is asked once, and **Choose another folder** opening the folder
dialog, empty, whose choice is saved; with neither, the folder dialog opens.
Escape or the window's X goes back, as in the folder dialog. Until the player
confirms it, a found folder is not saved, though the game's screens and its
checks play from it. Loading another game's save in play asks the same
questions, from the same windows (`GameFolderQuestions`,
`src/OpenGoldBox/game_folder_questions.h`, which startup and the game scene
both hold), before that game plays from a folder the player has not chosen;
going back returns to the load screen. Bringing characters in from an
earlier game's save (`EarlierGameDialog`) asks them too, once a save is
chosen and before it is read, for the earlier game's folder and then the
campaign's own, whose item lists the characters' items are matched against;
going back returns to the import with no characters listed. `--reset-game-path` opens Pool of Radiance's folder
dialog straight away, filled in with the folder it has.

Native checks get a game's folder from `tests/installed_games.h`. A Godot
check's CMake script includes `tests/find_games.cmake` before it gives its game
a home folder of its own: it runs `opengold_census --find`, passes Pool of
Radiance's folder on as `OPENGOLD_GAME_DIR` and writes the other games' into
the check's `settings.cfg`. GDScript checks ask the game,
`StartupView.game_folder("CURSE")`. `opengold_census --find` prints what the game
would find, one `NAME<TAB>FOLDER` line per game; `tools/playtest.py` and
`tools/ui_snapshots.py` ask it. The demos and the dev tools whose Godot
extensions do not hold the game (the Combat Sprite Catalog, Tile Art Viewer,
Replacement Art Creator, Shop Manager, Creature Stats Editor) look the same
way from their project's checkout, `presentation::tool_game_folder` in C++ and
`GameFinder.game_folder("POOLRAD")` in GDScript
(`src/OpenGoldBox/tool_game_finder.h`); the Party and Combat testers, which run
the game's code, ask `settings::Settings::game_path`. Their launchers' optional folder
argument is passed on as `OPENGOLD_GAME_DIR`.

### Screen structure

Primary Godot-driven screens include:

- exploration
- combat
- character sheet
- inventory
- spellbook
- journal
- onboarding/import

The UI should support both a faithful and enhanced presentation model:

- `Classic`: original mechanics and conservative visual treatment
- `Enhanced`: optional quality-of-life overlays such as movement range, spell radius, combat detail, and quick-save affordances

## 14. Platform Targets

The chosen stack is optimized for desktop releases:

- Windows first
- Linux next
- macOS where practical

Web export is not part of the primary design. That aligns with the game’s desktop-oriented workflow and keeps the initial platform scope focused.

### 14.1 Windows and macOS are both first-class for development

**The project must configure, build and test on both Windows and macOS.** This
is a requirement on the repository, not a preference: work that only builds on
the machine it was written on cannot be verified by anyone else, and a check
that cannot run is not a passed check.

Concretely:

- **Do not hard-code a developer's paths, build directory or host tools.** A
  build directory name that encodes a platform (`build/mac-check`) belongs in a
  personal note, not in a document that tells the next contributor how to
  verify. Refer to the CMake presets instead; add a preset when a platform
  genuinely needs different cache variables.
- **Do not put host-specific commands in shared instructions.** `afplay`,
  `/usr/bin/…` and `/Users/<name>/…` are macOS-only and break the Windows
  workflow silently — the command simply fails and the step gets skipped.
- **Assume nothing about auxiliary tooling, and state the install step.** On
  Windows the `python` on `PATH` may be a Microsoft Store stub that cannot run or
  install anything, so `tools/localization.py --check` silently has no host;
  `winget install --id Python.Python.3.12 -e` provides a real one, and
  `winget install LLVM.LLVM` provides the pinned clang-format and clang-tidy (see
  [CODING_STYLE.md](CODING_STYLE.md)). A procedure that depends on a tool must
  name how to get it, and a check that cannot run is recorded as unverified,
  never as passed.
- **A check that does not register is not a check that passed.** The game's
  Godot runtime tests are only added when `OPENGOLD_BUILD_GAME` is on; the
  demos' need `OPENGOLD_BUILD_GODOT` *and* `find_program` locating Godot. These
  failures are silent: `ctest` reports a clean
  run over the tests that exist. Confirm with `ctest -N` before claiming Godot
  coverage. Search paths must cover every supported platform — listing only
  macOS bundles is what hid these checks on Windows.
- **Keep the entry points symmetrical.** `build.cmd` is the Windows path
  (vcvars, configure, build, `ctest`, with `errorlevel` checked between steps).
  `build.sh` is the macOS and Linux equivalent, with the same contract, so
  that "run the suite" is one documented command on every platform.
- **Say which platform a check belongs to.** The Godot runtime tests and the
  rendered English/Spanish layout reviews require a Godot install; the native
  CTest suite does not. A coverage claim should record where it ran, so a
  missing toolchain shows up as a gap instead of an assumed pass.

### 14.2 Portability rules for code

- Prefer the C++20 standard library over platform APIs; use
  `std::filesystem::path` rather than string concatenation with separators.
- Never assume a path separator, a case-sensitive filesystem, or a line ending.
  Original DOS game data is upper-case and case-insensitive; the repository is
  developed on both a case-insensitive (Windows, default macOS) and a
  case-sensitive filesystem, so file lookups must not depend on the difference.
- Keep MSVC and Clang both warning-clean. They disagree on enough of C++20 that
  code compiled against only one regularly fails on the other; designated
  initialisers, aggregate initialisation and `constexpr` evaluation limits are
  the usual culprits.
- Text written for later parsing is UTF-8 without a BOM and with `\n`, on every
  platform. On Windows, PowerShell's `Set-Content` and `Out-File` do not default
  to that; pass the encoding explicitly.
- CI should build both platforms. Until it does, a change that touches the build
  system, file IO or tooling is unverified on the platform it was not written on,
  and should say so.

## 15. Dependency Policy

Dependency selection should follow the licensing posture described in the source chat:

- preferred: `MIT`, `BSD-2`, `BSD-3`, `Apache-2.0`, `MPL-2.0`
- review carefully: `LGPL`
- avoid incorporation by default: `GPL`, `AGPL`

Reference implementations may still be studied, but source incorporation must respect license boundaries.

Examples from the source chat:

- `Gold Box Explorer` is a good implementation reference because it is MIT licensed and focused on data extraction
- `Dungeon Craft` is useful as a behavioral reference, but its GPL license makes direct code reuse undesirable under the current project direction

## 16. Prototype Plan

> **Historical plan.** This was the first technical milestone and has been
> delivered; see the [player overview](PLAYER-OVERVIEW.md#current-status).

The recommended first technical milestone is a rendering-first proof of concept:

1. validate a user-supplied Pool of Radiance installation
2. decode one portrait, one combat sprite, one wall asset, and one map asset
3. display them in Godot
4. apply filter switching between original and enhanced modes
5. mock a modern combat screen around real assets

This proves:

- file ingestion
- legal asset boundary discipline
- presentation viability
- graphics enhancement pipeline

before deeper investment in rules fidelity and full campaign support.

## 17. Risks

- exact event and rules compatibility will be harder than asset decoding
- ECL semantics may contain title-specific behavior that resists generic modeling
- license mistakes in scaler or reference-code selection could create avoidable problems
- too much early abstraction for future Gold Box titles could delay a playable Pool of Radiance milestone

## 18. Current Recommendation

The current technical recommendation is:

- `Godot 4.x` for presentation
- `C/C++` across engine and UI code
- a native C/C++ toolchain for the project baseline
- a layered architecture centered on `Formats`, `Core`, `Game.PoolOfRadiance`, and `Godot`
- user-supplied original assets loaded at runtime
- ECL-driven campaign execution
- shader-based graphics enhancement with `xBR`-style filtering
- test-driven compatibility work from the start

This gives OpenGoldBox the best balance of faithfulness, maintainability, legal caution, and room to grow into a reusable Gold Box engine.

### Equipment sprite composition and shared equipment operations

The equipment demo uses a temporary `CampaignParty` with the same `equip`,
`unequip`, rules metadata, profile validation and atomic replacement as the
main game. SRD 0.6.0 supports every ordinary reviewer weapon through explicit
original-to-SRD conversions (see `docs/CAMPAIGN-GUIDE.md`).

The equipment resolver retains the character's saved anatomy. Its shared
`icon` method composes stable torso/clothing/legs with wielding arms and gear
from the reviewed equipment pose; head composition and palette selection follow.
Runtime masks and restoration use locally decoded original records. The catalog
continues to describe complete reference poses and is never rewritten by the
demo or compositor. Missing/deleted mappings visibly fall back to unarmed.

The release notes below record the format numbers each release introduced. Only
the current formats load; see the [format policy](SAVES.md#save-versions-and-migration).

Rules 0.6.15 also persists Orc Adrenaline Rush uses and pending Temporary HP
replacement in combat format 12 and SRD7; see [Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

Rules 0.6.22 adds [Poison Spray and explicit Wizard cantrip choices](SPELLCASTING-GUIDE.md#poison-spray),
with the approved creation and main combat controls. Campaign 11 stores choices;
PC11 validates their grants. Combat 13 and existing resource formats remain.
Full spell selection and other granting sources came later; speech blocking is not pursued.

Rules 0.6.25 adds [Ray of Frost](SPELLCASTING-GUIDE.md#ray-of-frost) through sourced Wizard access,
typed attacks and the shared effect/recovery timeline. Nonstacking Speed penalties
are applied to base movement remaining and recorded Dash allowances, preserving
movement already spent. FX2 represents effects with no repeat saving throw;
PC14 and combat 15 validate the new access and movement continuation.

The concentration transition helper owns only optional value state and returns
source identities for cleanup. Combat and campaign integration remain separate;
see [concentration](CONCENTRATION.md). No new runtime or save format is introduced
by the foundation.

Rules 0.6.26 adds the Sage fixed training package. PC15 validates those grants.
The shared Training display
and modifier queries expose them; see [Sage training](SAGE-TRAINING.md).

Rules 0.6.27 adds Acolyte and Soldier fixed proficiencies through the shared
training service. Existing translated Training and character-sheet controls
consume the same rules data. See [background training](BACKGROUND-TRAINING.md).

Rules 0.6.28 derives Archery's attack bonus from the validated feat grant and
Ranged weapon category. PC17 carries its feature bit. The existing advancement selector reads
the available option from the rules module. Core and Godot do not implement the
bonus. See [Archery](ARCHERY.md) for available routes and remaining class work.

Rules 0.6.29 adds Fighter starting styles as a single-selection training group.
Core replaces that group's selection atomically; Godot renders the approved
standard dropdown using group metadata. Style feats remain subject to feature
validation as well as training validation. PC18 accepts their distinct level-one
source. Existing campaign choice maps need no schema change. See
[Fighter starting styles](FIGHTER-STYLES.md) for evidence and remaining work.

The internal damage roller owns no resources and accepts value-only dice and
an explicit die-value rule. Combat selects normal or Great
Weapon Fighting die treatment from the validated entitlement and current weapon/grip.
It never rerolls or doubles flat modifiers on critical hits. See
[Great Weapon Fighting](GREAT-WEAPON-FIGHTING.md).

Rules 0.6.30 adds the eleven missing starting class skill catalogs to the shared
training service, preserving Rogue's catalog. PC19 selects that policy. The
campaign choice map is unchanged. Reused checkbox callbacks are rebound to
the current class entitlement without replacing the focused control. Presets
use the existing rules-driven generator. See [class skills](CLASS-SKILLS.md).

Class skill groups share a continuity key while retaining distinct source IDs.
Core uses that metadata to carry selections across class changes, then prunes
options and counts against the new group. Rules remain responsible for lists,
counts and provenance; Core contains no SRD class-specific transfer logic.

Rules 0.6.31–0.6.34 (PC20–PC23) added Bard instrument, Monk tool, Druid
Herbalism Kit and Soldier Gaming Set proficiencies. All tool proficiencies and
languages were later removed by [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells); the training service now grants
skills, Expertise, Fighting Styles and Weapon Mastery only.

Rules 0.6.35 / PC24 adds bounded Rogue level-two advancement and Cunning Action
Dash/Disengage. Rules-derived Bonus Action entitlements feed the approved combat
row; Godot does not calculate eligibility or movement. The combat checkpoint
stores Dash counts and existing action budgets. See [Cunning Action](CUNNING-ACTION.md).

Rules 0.6.36 corrects movement through Unconscious enemies. The shared value-owned
occupancy grid distinguishes blocked enemies from passable incapacitated enemies,
with a single Difficult Terrain surcharge. Existing movement controls reuse rules
queries; formats and character grants are unchanged. Enemy-overlap continuation
is validated against module version. See [Unconscious transit](RECOVERY-GUIDE.md#unconscious-transit).

Rules 0.6.37 adds [level-one Warlock Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast) through
explicit Pact Magic cantrip grants and the approved shared selection/casting
controls. PC25 validates access and uses Charisma; campaign/combat formats stay
unchanged. Higher Warlock levels, slots and invocations came later; object
targets and general speech blockers are not pursued.

Rules 0.6.38 adds [Wizard Shocking Grasp](SPELLCASTING-GUIDE.md#shocking-grasp) at levels 1–4.
The shared value-owned effect model records sourced Opportunity Attack
suppression; combat uses it when forming and validating movement interruptions.
Reaction budgets are unchanged. PC26 validates access, FX3 encodes the new effect,
and campaign/combat schemas stay unchanged.

Rules 0.6.39 adds [level-one Warlock Poison Spray access](SPELLCASTING-GUIDE.md#warlock-poison-spray).
PC27 validates the distinct Pact Magic source and casting mask; existing Charisma
casting, spell effects and shared Godot controls are reused. New presets fill
both available starting cantrips.

Rules 0.6.40 adds [level-one Sorcerer cantrips](SPELLCASTING-GUIDE.md#sorcerer-cantrips): explicit
source-owned Fire Bolt, Poison Spray, Ray of Frost and Shocking Grasp choices.
PC28 validates access and Charisma attacks. Existing Spell Choices/Spell/Cast
controls are reused under Q27; save schemas stay unchanged.
Full Sorcerer spellcasting and Innate Sorcery came later (#132).


## Static SRD library boundary

`opengold_rules_srd5` is a C++20 static library. Its only project-library dependency
is `opengold_rules`, the engine-independent interface/value types. It does not
link Core, original game formats, or Godot. `opengold_core` links the interface,
not the SRD implementation. The application selects/loads SRD at composition time
and injects a `RulesModule`; presentation calls Core or the rules interfaces.

SRD rest rules live in `OpenGold.Rules.Srd5/src/module.cpp` behind the
`RulesModule` rest policies and recovery calls. Core applies the returned
benefits transactionally. Core retains member IDs, tickets, campaign clocks and
save serialization. Save fields and existing SRD behavior remain unchanged. Character
preset ability priorities are queried from `CharacterRules`, not inferred from
class names in Core.

`alternate_rules_boundary` in `campaign_rest_tests.cpp` supplies intentionally
non-SRD rest policies and completion benefits. It
checks that Core follows the injected implementation. Existing SRD activity and
save fixtures verify that this separation preserves game behavior. Original game
content IDs, art mappings and authored demo parties remain campaign content;
they are not rules calculations.


Wizard Scholar uses generic advancement training groups with acquired-level
metadata. Core stores those choices in advancement history and replays isolated
candidates, preserving live vitals. The static SRD module owns eligibility, level-two source validation and
Expertise arithmetic; PC33 validates combat provenance. Godot presents the
approved dropdown/checkbox controls without SRD decisions. See [Scholar](FEATS-GUIDE.md#scholar).

Rules 0.6.53 adds [Fighting Style routes](FEATS-GUIDE.md#fighting-style-routes). The static
SRD library owns class entitlements, Fighter replacement, feat nonrepeatability
and damage eligibility. Core stores the optional class choice separately in
the campaign save and replays ordinary advancement; it contains no style
rules. Main/demo controls present rules-provided options. PC36 validates its
provenance.

## Diagnostic log

The game keeps a record of its key decisions, every die rolled and the errors it
meets, for working out afterwards why something happened. Each session writes
`logs/opengold-<date>.log` in the user data folder, beside the engine's logs, and the
newest five are kept (`game_log.cpp`). `OPENGOLD_LOG=<file>` names another file
instead, and turns the log on for the tests and tools, where it is off otherwise and
costs nothing. Add to it through `log_diagnostic` (`opengold/diagnostic_log.h`)
rather than adding prints to debug and taking them out again.

Every die goes through `roll_die` (`opengold/dice.h`), which tells the log of each one
as a `debug dice` line. A `RollPurpose` names what the dice rolled while it lives are
for: a fight's command names its actor, verb and target, and the town's rolls say
what they are, such as a member's search for a secret door. The original scripts'
random numbers are logged as `script random`. Every line of a fight's log follows
its dice as an `info fight` line, with the dice behind each damage total:

    2026-11-03T20:09:12.401Z opengold[41301] debug dice: d6 2 for TROLL 2: melee at Cora
    2026-11-03T20:09:12.402Z opengold[41301] info fight: TROLL 2 -> Cora: d20 19 + 7 vs AC 18 hits for 9 damage (2d6: 2 + 3, + 4 = 9).

Errors go in at `err`: the engine's and GDScript's errors and warnings (an engine
`Logger`, `game_log.h`), which include a handler a screen could not finish and an
uncaught exception; a save that could not be written or loaded; and an event stopped
or rolled back. A message of several lines is folded onto one, with " / ".

So that a report can be reproduced, the log also holds:

- **The session**, at its head (`notice session`): the game's version and the commit
  it was built from, with "with local changes" when the tree had any, the engine,
  the system, the game files' folder, the language and every gameplay setting. A
  setting changed later is a `notice settings` line, and each save written or
  loaded a `notice save` line with its file.
- **The player's actions**: each button pressed, list item chosen and answer typed
  (`info ui`, with the control's place in the scene and its text), and each step,
  turn, choice, answer, purchase, camp and spell outside fights (`info player`,
  with the party's area, square and facing before it).
- **Each fight**: the rules' version and everyone's square, Hit Points and AC as
  it begins, then every command the player or the computer gives (`info command`,
  such as "TROLL 2: move from 25,11 to 27,11"), each before its dice and lines.

A crash report holds the last 400 lines of both the engine's log and this one.

    2026-11-01T18:10:03.123Z opengold[4242] info event: script 26 begins in area 26 at 15,1

Each line has a UTC timestamp, the process and a syslog priority (`err`, `warning`,
`notice`, `info`, `debug`). Where the system has `syslog(3)` the lines also go there,
as facility `LOG_USER`, ident `opengold`. It also records events beginning and rolling
back with their reason, what each script asks of the host and the hit points in the
record it holds, script changes to a member's hit points, fights' seeds and
outcomes, and new dice after a load.

`OPENGOLD_FIGHT_SEED_OFFSET=N` moves every fight's seed in
`opengold_expedition_tests`, to measure how often the route holds on other dice.

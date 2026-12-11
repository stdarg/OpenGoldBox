# Playing OpenGoldBox

[Documentation index](OpenGoldBox-Guide.md)

This page preserves the detailed feature overview and dated status records previously in the README. For current campaign status, see [the games overview](GAMES.md).

## Contents

- [Current status](#current-status)
- [Rolf's tour](#rolfs-tour)
- [Turn-based combat](#turn-based-combat)
- [Character creation and shared party](#character-creation-and-shared-party)
- [Recovery and advancement](#recovery-and-advancement)

## Current status

As of 2026-11-05. Each linked document holds the detail and its own evidence;
this section only summarizes.

### Play the game

The game starts at
its startup menu and needs your installation of each game you play (the game
asks for the language on first run and for a game's folder when that game is
first picked, or set `OPENGOLD_GAME_DIR`).
Settings and saves go to your user-data folder; see
[configuration](CONFIGURATION.md).

The new art (walls, close-ups, monster figures and portraits) is a separate,
optional download, kept in the repository as [`new-art-pack`](../new-art-pack/README.md).
Without it the game shows the original game's art. To see the new art, choose its
folder on the Options screen (Interface, **New art folder**); running from a
checkout, choose this repository's `new-art-pack`. The choice is remembered and
takes effect at once, even in the middle of a game (though not during a fight
or an event).

- Windows (PowerShell): `.\build-opengoldbox.cmd`, then `.\win-package\opengoldbox.exe`.
  The build also makes the package for players,
  `build\game\OpenGoldBox-<version>-windows-x86_64.zip`, which runs from any folder,
  including a read-only one ([the package](BUILD.md#the-package-for-players)).
  To build without the tests and start the game, from a desktop shortcut or
  PowerShell, run `.\play-opengoldbox.cmd`.
- macOS (bash): `./build.sh`, then `open mac-package/OpenGoldBox.app`. `./build.sh`
  builds the game and re-exports the app without running tests. To build and
  start the game in one step, from a desktop shortcut or Finder, open
  `play-opengoldbox.command`.
- Linux (bash): `./build.sh`, then `./linux-package/opengoldbox.x86_64`. The game
  needs a GCC with the static libstdc++, such as Homebrew's (see
  [INSTALL.md](INSTALL.md#linux-bazzite-and-ubuntu)). The package for players,
  `OpenGoldBox-<version>-linux-x86_64.tar.gz`, is built by
  `tools/linux_release_build.sh` in an AlmaLinux 8 container, so it runs on any
  x86_64 distribution with glibc 2.28 or newer (Ubuntu 20.04, Debian 10, RHEL 8,
  SteamOS 3 and later; [which systems](BUILD.md#which-linux-systems-it-runs-on)).

The Linux game suite was verified on 2026-11-17 with all installed games:
all 337 checks passed, with no skips. Both DOS-probe checks and 21 Python
tooling tests passed; see
[the earned Original Rules campaign](TESTING.md#earned-original-rules-campaign-2026-11-17).

The last full macOS test run of the game build was on 2026-12-07 (commit
19805a286): all 461 checks passed. The native build's last full run was on
2026-11-28 (commit 3ab7ac552, with every installed game): all 233 checks passed. The last full Windows run was on 2026-11-27 (at 425fe7e6 with
the MSVC build fixes): 435 of the game build's 446 checks passed, and the
other 11 passed run alone; see
[Windows verification](TESTING.md#windows-verification-2026-11-23).

See [building the game and each demo](BUILD.md). The scenes under
[`demos/`](../demos/README.md) are frozen references, described under
[Reference demos](DEVELOPER-REFERENCE.md#reference-demos) below; they are not the game.

### What you can do

- **Party:** create level-one characters (nine species with their lineage and
  ancestry choices, twelve classes, four backgrounds) with 972 portraits to
  choose from in the new art, or the original game's head-and-body portraits
  without it, or pick from a 48-character pool; up to six PCs and two NPCs.
  A character's portrait can be changed at any time from its sheet.
  Every new character brings 3d6 × 10 gp, and the party shares one purse; any
  coin pays a price, with change. What a character can carry is limited by
  weight and Strength. Better weapons, armor and shields go on when bought or
  taken, unless Options turns that off. See
  [character creation](CHARACTER-CREATION.md) and [party](PARTY.md).
- **New Phlan:** Rolf's tour, then the civilized town with its original
  dialogue, shops, inn rest, temple healing, street camping and four training
  halls. Every armor the shops sell converts to SRD equipment. Shops draw in
  dark red what the chosen character cannot fully use (it can still be
  bought), in yellow what the party cannot afford, and in gray armor that
  would not raise the character's Armor Class. Each shopkeeper has a name,
  shown with the shop's type over the portrait; the stock stands in three
  columns, a double click buys, and hovering over an item tells a weapon's
  roll to hit and damage, or armor's Armor Class, for the buyer.
  Any shop buys any item but a cursed
  one for half its price, and any item but a cursed one can be dropped, gone
  for good. See [New Phlan](PHLAN.md),
  [recovery](RECOVERY.md) and [training halls](TRAINING-HALL.md).
- **The campaign:** every area the original's map leads to, from the Slums,
  Kuto's Well and Podol Plaza to Sokal Keep by boat, the Temple of Bane, the
  nomad camp, Kovel Mansion, the Pyramid, the kobold caves, the lizard men's
  keep, Valhingen Graveyard, the wilderness's sites, Stojanow Gate and Valjevo
  Castle, travelled on the overland map. One party plays it all from area to
  area in a single test run ([the whole map](audits/whole-map.md)).
  Monsters are SRD stat blocks, and the original's groups are trimmed to an XP
  budget set by `encounter_challenge` and the difficulty level. Fights use the
  original battlefield geometry. Monsters give their SRD XP, and scripted
  rewards keep the original amounts. The original's loot is left in a pile
  after a fight, and the selected character takes items from it as from a
  shop. Locked doors can be bashed, picked or opened with Knock, Search mode
  finds what the original hides, and camping can be interrupted. See
  [the expedition](EXPEDITION.md) and [outdoor areas](OUTDOOR-AREAS.md).
- **Combat:** the original's placement, monster morale, parley through a party
  leader, Quick combat, and fleeing off the battlefield's edge (or with the
  **Flee** button). Trolls get back up unless fire or acid finishes them;
  Torches, Acid, Alchemist's Fire and Oil can be used in a fight. Five
  difficulty levels; on Hard and above monsters use their potions, wands and
  scrolls. See [rules](RULES.md) and [configuration](CONFIGURATION.md).
- **Quests:** Ohlo's potion delivery and City Hall's commissions, from
  acceptance to reward. See [quests](QUESTS.md).
- **Advancement:** every class levels up to 15 from the roster's Advance
  button, with its SRD subclass. A character may take a level in another class
  as SRD 5.2.1 multiclassing allows, from the level-up dialog's Class row.
  Training halls sell experience sessions and skill lessons. See
  [advancement](ADVANCEMENT.md#multiclassing),
  [levels 5–10](LEVELS-5-10.md) and [training halls](TRAINING-HALL.md).
- **Magic items:** enchanted weapons, armor and shields keep their bonus;
  potions, wands, rings, bracers, necklaces and scrolls work; items are
  identified at a shop or with Identify. No item needs attunement. The Flame
  Tongue lights for 2d6 Fire; the cursed Broad Sword binds its wielder until
  Remove Curse. See [magic items](MAGIC_ITEMS.md#in-opengoldbox).
- **Saves:** named campaign slots from the party roster and idle exploration;
  not during combat or an unfinished event. Saves in an older format are
  refused. See [saves](SAVES.md).
- Fog of war on the overhead map, timed status effects and saving throws, and
  English or Spanish text.

| Class | Subclass | Detail |
| --- | --- | --- |
| Barbarian | Path of the Berserker | [Barbarian](BARBARIAN.md) |
| Bard | College of Lore | [Bard](BARD.md) |
| Cleric | Life Domain | [Cleric](CLERIC.md) |
| Druid | Circle of the Land | [Druid](DRUID.md) |
| Fighter | Champion | [Fighter](FIGHTER.md) |
| Monk | Warrior of the Open Hand | [Monk](MONK.md) |
| Paladin | Oath of Devotion | [Paladin](PALADIN.md) |
| Ranger | Hunter | [Ranger](RANGER.md) |
| Rogue | Thief | [Rogue](ROGUE.md) |
| Sorcerer | Draconic Sorcery | [Sorcerer](SORCERER.md) |
| Warlock | Fiend Patron | [Warlock](WARLOCK.md) |
| Wizard | Evoker | [Wizard](WIZARD.md) |

All twelve classes reach level 15, the game's cap. Spells and features a CRPG
cannot resolve are cut, as [SRD-DECISIONS](SRD-DECISIONS.md) records.
Per-feature status is in the
[SRD coverage ledger](SRD-COVERAGE.md), and every deliberate departure from
the original is in [DEVIATIONS](DEVIATIONS.md).

### Limits

- One engine command is not implemented (opcode 0x1F, which the original
  leaves undefined); an event that reaches it stops with an error and is
  undone. The whole-map run does not reach it. See
  [ECL coverage](ECL-COVERAGE.md#gaps).
- No saving during combat, no importing original saves.

### Tracked work

Most tracked issues are closed, among them the campaign's script coverage
([#4](https://github.com/stdarg/OpenGoldBox/issues/4)), advanced combat
interactions ([#5](https://github.com/stdarg/OpenGoldBox/issues/5)), the Windows
package on a clean machine ([#7](https://github.com/stdarg/OpenGoldBox/issues/7)),
reward mappings ([#9](https://github.com/stdarg/OpenGoldBox/issues/9)), the SRD
plan ([#186](https://github.com/stdarg/OpenGoldBox/issues/186)), magic items
([#234](https://github.com/stdarg/OpenGoldBox/issues/234)) and the Combat Sprite
Catalog's export into the game
([#274](https://github.com/stdarg/OpenGoldBox/issues/274)).

## Rolf's tour

Run the original welcome through Rolf's farewell on the game's town screen,
with his encounter sprite, the original Phlan wall and door artwork, and a
synchronized party map. Launched on its own, without a party, the tour gives a
single fighter carrying 9,999 gold to explore New Phlan with: enter shops,
answer the original dialogue, and buy items.
See [New Phlan exploration](PHLAN.md) for controls and current script limits,
and [keyboard shortcuts](KEYBOARD.md) for every key.
From PowerShell:

```powershell
.\build-opengoldbox.cmd
.\demos\review-rolf.cmd
```

See [build prerequisites, controls and current limits](ROLF.md).

## Turn-based combat

The first replaceable C++ rules module uses **SRD 5.2.1** with a native Godot
combat scene and an offline curated rules pack. The standalone modes use fixed
fixtures; fights in the game use your party. From PowerShell:

```powershell
.\build-opengoldbox.cmd
.\demos\review-combat.cmd
```

Training works without original files. **Slums event** runs the original four-orc
encounter through actual combat and returns its result to ECL. The arena is
authored; original orc icons and dialogue load from your installed game.
See [controls, library boundaries, supported rules, and remaining work](RULES.md).

## Character creation and shared party

Create level-one characters with nine species, twelve classes, four SRD
backgrounds, 4d6-drop-lowest rolls, drag-and-drop ability assignment and score
swapping. Background bonuses update the scores and class eligibility immediately.
Starting-class prerequisite checks are an OpenGoldBox house rule. A scrollable
**Desired Class(es)** checklist records future goals and shows unmet ability
requirements; another class is taken at level-up
([multiclassing](ADVANCEMENT.md#multiclassing)).

With the new art, choose from 972 complete portraits with optional gender,
class, and in-game race filters; without it, or with the Options screen's
**Portraits** set to Original, build the original game's portrait from its heads
and bodies. Portrait controls stay available throughout creation and sheet review;
selected artwork carries into the party and campaign saves, and **Change
portrait…** on a member's sheet changes it at any time. Customize ready/action combat sprites with separate head/body parts
and twelve region colors. The shared character sheet includes inventory, live
stats, a **Modifiers** dialog and a **Saving Throws** calculator.

From PowerShell:

```powershell
.\build-opengoldbox.cmd
.\demos\review-character.cmd
```

See [controls, rules and scope](CHARACTER-CREATION.md).

Finish a character and **Add to party**, or open **Character Pool** to choose
from 48 level-one characters (four per class), each with a unique first name
and surname, selected portraits and matching sprite palettes. The roster holds
six PCs and two NPCs; members can go to reserve and rejoin. New PCs bring
3d6 × 10 gp to the party's purse.

**Begin Adventuring** shares the party with Rolf's tour and town scripts. Inspect
members from the town roster, buy equipment for the selected member, and equip
or unequip supported items with visible training penalties. HP, equipment,
spent resources and town position persist between scenes. Class support is
summarized under [Current status](PLAYER-OVERVIEW.md#current-status); see
[party scope and controls](PARTY.md).

## Recovery and advancement

A won fight gives each living party member a share of the defeated creatures'
experience. Characters advance manually as listed under
[Current status](PLAYER-OVERVIEW.md#current-status), updating maximum HP and caster slots while
retaining spent resources. Training halls also sell experience. See
[advancement](ADVANCEMENT.md).

The original inn can provide an eligible paid long rest, restoring HP and
supported resources. Street camping runs the original city-watch interruption
and grants no recovery. The temples of Sune, Tempus and Tyr in New Phlan, and
Ilmater's in Podol Plaza, heal, cure and raise the dead for a price: from
100 gp for Cure Light Wounds to 11,000 gp for Resurrection. Rest eligibility,
payment and unsupported-event rollback are enforced. See
[recovery, service limits and verification](RECOVERY.md).

**Save game** and **Load game** support named campaign slots on the roster and idle exploration screens, with overwrite/load confirmation and previous-version recovery. See [save boundaries and restart verification](SAVES.md). The whole campaign plays from exploration; see [the expedition](EXPEDITION.md). The standalone combat Training mode has its own combat save/load.


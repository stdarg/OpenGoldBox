# Original quests

Each quest below is taken from the user's original files, as listed by
`opengold_scripts --inspect GAME_DIR ECL2.DAX 20` (sort its lines by address).
Addresses are instruction addresses in that record; flags are ECL cells.

## Ohlo's potion delivery

Issue [#14](https://github.com/stdarg/OpenGoldBox/issues/14), recommended by the
[first-adventure audit](audits/issue13-first-adventure.md). Slums script
`ECL2.DAX:20`, map `GEO2.DAX:20`. Coordinates are zero-based (east +X, south +Y).

| Step | Original evidence | Outcome here |
| --- | --- | --- |
| Ohlo's door | West edge of `(14,10)` has door code 2 (locked). | [Locked door](#locked-doors): Bash or Exit. |
| Meet Ohlo | Search event 3, entry `0x9f13`, cells `(11..13,9..10)`; SETUP MONSTER record 24. | His picture and dialogue. |
| Accept | TALK, then PARLAY NICE or MEEK reaches the offer `0xa1bc`; ACCEPT THE COMMISSION writes `0x4A04=250` (`0xa251`) and puts the party outside at `(14,10)` facing east. | Supported. |
| Fetch the potion | Booth at `(15,12)`, search event 19, entry `0xae1e`, entered east from `(14,12)`. SPEAK, INPUT STRING `0xaf9f`, compared with `"OHLO"` (`0xafa5`); a match writes `0x4A81=250` (`0xb048`). The booth does not check the commission flag. | Supported. Typed text is upper case, as the original input routine returns it. |
| Hand in | Event 3 with `0x4A81=250` offers GIVE (`0xa29d`). GIVE: CLEAR MONSTERS `0xa38f`, TREASURE `0xa390` `[0,0,0,0,150,0,1,129]`, COMBAT `0xa3a1` with no monsters, then `0x4A04=255` and `0x4A81=255`. | [Reward](#reward) |
| Revisit | Event 3 exits when `0x4A04` or `0x4A81` is 255; the booth exits when `0x4A81 >= 250`. | Nothing repeats. |

`0x4A04` (commission), `0x4A19` and `0x4A1D` (booth state) are area-local:
entering the Slums clears `0x4A00..0x4A1F`. `0x4A81` is the persistent
quest state, so a completed quest stays complete after leaving and returning.

Alternative branches stay explicit. HAUGHTY or ABUSIVE parley, ATTACK, ASK FOR
MORE MONEY and REFUSE TO GIVE start fights with MON2CHA records 6, 5, 94 and 4;
attacking the booth uses records 6 and 7. Records 6, 7 and 94 have no creature
conversion, so those events report a diagnostic and roll back. SLY or
REJECT IT ends the conversation; a wrong word at the booth gets "I CANNOT HELP YOU".

### Route

From New Phlan `(0,4)` step west into the Slums at `(15,4)`. Walk to `(14,10)`,
face west and step; Bash until the door opens, stepping again after each failure.
Choose TALK, NICE, ACCEPT THE COMMISSION and continue; the party is back outside.
The booth cannot be reached without forcing more locks: the fewest are the west
doors of `(9,2)` and `(7,3)`, then through the Old Rope Guild to `(14,12)`. Step
east into the booth, SPEAK and type OHLO. Return to `(14,10)`, step west (the
door stays open during this visit) and choose GIVE. Leave by `(15,4)` east.

## Locked doors

GEO door codes are 1 (door), 2 (locked) and 3 (wizard locked); see
[MAPS.md](MAPS.md#door-codes). In the Gold Box engine, as reconstructed for
Curse of the Azure Bonds ([coab](https://github.com/simeonpilgrim/coab)
`engine/ovr015.cs`, `locked_door`), a step into a locked edge happens after the
pre-step script: the prompt "Locked." offers Bash, Pick (when a member has thief
skills), Knock (when a member has Knock memorized) and Exit. Bash may be retried
on every step; Pick is allowed once until the party moves (`can_pick_door`).
Success unlocks both faces in the loaded map and moves the party. The
destination search then runs whether or not the party moved.

The conversion here:

- **Bash**: each conscious, living active member in party order makes a
  Strength (Athletics) check (SRD 5.2.1, advantage and disadvantage included)
  against DC 15 (Medium) until one succeeds.
- **Pick**: offered while a conscious Rogue is in the party and no pick was
  tried since the party last moved. Each conscious Rogue in party order makes a
  Dexterity (Sleight of Hand) check against the same DC 15 until one succeeds.
  The original rolled thief open-lock percentages; no evidence suggests a
  different difficulty from Bash. A Rogue carrying Thieves' Tools has twice the
  chance: the DC drops until twice as many d20 rolls succeed
  ([LOCK-1](SRD-DECISIONS.md#lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock)).
- **Exit**: the party stays; nothing is rolled.
- Every check (member, d20, total, DC) and whether the door opened are shown
  under "Locked." with localized messages. Rolls use the campaign service
  random state.
- **Magic Lock Picks** from the Rogue's Shop give a Rogue's Pick Advantage,
  and each Pick uses up one set.
- **The Rogue's Shop's secret door** offers Pick and Knock but no Bash
  ([SECRET-1](SRD-DECISIONS.md#secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)),
  and stays open once opened.
- **Knock** is offered when a member can cast it, and opens the door. Code 3
  reads "Wizard locked."; Bash and Pick need DC 35 there
  ([PODOL-1](SRD-DECISIONS.md#podol-1-2026-10-22-podol-plaza)).
- A lock on either face of the edge offers the menu (the existing two-sided
  collision policy is kept). An opened door stays open until the party leaves
  the district or loads a save. If the destination's event fails, the move, the
  opened door and the rolls are rolled back with the rest of the event.

## Reward

TREASURE operands are copper, silver, electrum, gold, platinum, gems, jewelry
and an item code: below 128 an `ITEMn` list, 128 + n for n random items, 255 for
none ([Gold Box Explorer `CMD_Treasure`](https://github.com/bsimser/Gold-Box-Explorer/blob/eac30abaa6ee66aea6f5d65ebe6d676b10015a8f/src/Common/Plugins/DaxEcl/Commands.cs);
coab `CMD_Treasure`). Without loaded monsters, the original COMBAT only hands out
that treasure. Ohlo pays 150 pp, 1 jewelry and 1 random item.

- **Money and items** are awarded by that COMBAT through the same atomic loot
  service as encounter loot. Its stable identity is the script and instruction:
  `por:ECL2:20:treasure:a390:v1`. Money goes to the party purse; the items lie in a
  treasure pile for the members to take ([Exploration and encounter conversion](CAMPAIGN-GUIDE.md#expedition)). Items keep
  their original record as provenance.
- **XP**: none under the SRD rules. Under the original rules the treasure's
  worth earns experience, as the original's COMBAT gives it
  (`postcbt.pas` `DetermineLootExp`).
- **A full party purse** (over 4 billion of a coin) defers the whole award, items included, as pending loot saved
  with the campaign and collected when a later event starts and there is room.
  It is never split or paid twice.
- Claim, purses, items, pending loot and the ECL flags commit with the event. A
  later failure in the same event rolls all of them back. A script reaching an
  already-claimed TREASURE again pays again, as the original did, under the
  identity with `:award:2`, `:award:3`... appended: the script's flags guard
  its rewards, and City Hall pays every reward through one instruction.
- Fixed item lists and treasure added to a fight are awarded the same way;
  treasure added to a fight is won with it ([magic items](MAGIC_ITEMS.md#sources)).

### Random items

`por::random_treasure_items` (`src/OpenGold.Core/src/random_treasure.cpp`)
follows coab's reconstruction of the Gold Box generator (`engine/ovr003.cs`
`CMD_Treasure` for the type tables, `engine/ovr022.cs` `create_item` and
`randomBonus` for the records). Coab reconstructs Curse of the Azure Bonds; its
item type numbers match Pool of Radiance's (chain mail 55, shield 59, leather
50) but the tables were not traced in the PoR executable itself.

- d100 1-60: a second d100 picks a weapon or armor type (1-47 and 50-59 by
  number, 45 becoming a shield; 60-90 a sword by d10; 91-94 arrows, rolled again as the game has no
  ammunition (AMMO-UNLIMITED), as is a quarrels roll; 95-97 a
  ring of protection; 98-100 bracers; 48-49 a shield), enchanted +1 (d20 1-14)
  or +2, with the original name components, weight and value. Bracers are AC
  4 or 6; a javelin is a preset item on d5 = 5.
- 61-85: a magic-user scroll and 86-92 a cleric scroll of d3 spells, each from a
  d5 spell level table. 93-98: d15 1-9 a potion (d8 picks one of two preset
  potions), 10 item type 84, 11-15 a wand. 99-100: a shield.

Secret of the Silver Blades rolls its own tables and builds its items by its
own type numbers and words (its `eclvm.pas` EclTreasure and `money.pas`
GenerateRandomItem; [secret.md](games/secret.md#random-treasure)). The other
games roll the tables above.

Dice come from the script's own saved random stream at the TREASURE
instruction, so a reload or a rolled-back event generates the same items. The
items are original records with empty names, converted like any found item
([magic items](MAGIC_ITEMS.md#in-opengoldbox)); no magic effect is invented.

## Validation and limits

The normal gate runs synthetic native tests in `tests/expedition_tests.cpp`:
the random item tables for scripted dice; Ohlo's reward shape with failure,
rollback and retry, item provenance and determinism; the refused repeat;
deferred collection of money and item across a save and reload; and Bash, Pick
(once per lock, Rogue only), Exit and rollback at a locked door.
`tests/party_tests.cpp` checks exact party strength values and
`tests/ecl_tests.cpp` upper-case string input.

With `OPENGOLD_GAME_DIR`, `opengold_expedition_tests` also plays the route
with the six created fighters after the inn rest, spending the orcs' XP on
level two, and revisits Ohlo and the booth after a fresh-process reload. On the
walk to the booth the party [camps](RECOVERY-GUIDE.md#recovery-original-campaign-mappings)
whenever a step leaves it wounded: a Long Rest when anyone is eligible,
otherwise a Short Rest spending Hit Dice. The route passes with the Slums
monsters as SRD stat blocks and their encounters scaled back to the default
[encounter challenge](CONFIGURATION.md)
([MON-1](SRD-DECISIONS.md#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)).
Before that change, the converted goblins defeated the party in the Old Rope
Guild; the [balance audit](audits/slums-encounter-balance.md) records why.

### Saving during the quest

Issue [#15](https://github.com/stdarg/OpenGoldBox/issues/15). The route saves at
three idle points in the Slums: after accepting the commission (outside Ohlo's
door), after fetching the potion (in the booth) and back at Ohlo's door with the
potion. Each save loads in a fresh process and re-encodes to the same bytes.
From the first, fetching the potion gives exactly the second save, fights and
dice included; from the second, walking back gives exactly the third. Saving
while the booth's dialogue waits for an answer is refused.

Loading relocks doors forced open ([locked doors](#locked-doors)), so after a
reload the party bashes Ohlo's door again before the hand-in. That costs
another "Locked." prompt, so the hand-in itself is checked by outcome rather
than byte for byte: flags 255, Ohlo's reward claimed once, 150 pp and jewelry
to the party's purse, one original item, no XP.

`opengold_godot_ohlo_save_route` (CTest, label `godot`, skipped without
`OPENGOLD_GAME_DIR`) does the same through the game's controls. The expedition
route writes the save at Ohlo's door (`OPENGOLD_OHLO_FIXTURE`); a fresh Godot
process loads it with **Load game**, enters the Slums at `(14,10)`, bashes the
door, chooses GIVE and saves with **Save game**; it then loads that save, finds
Ohlo no longer asks for the potion and saves again.
`opengold_expedition_tests --verify-hand-in` checks both saves the game wrote.
Godot's user data is redirected to the build tree, so a player's saves and
settings are untouched. Verified on macOS with Godot 4.7.2 and the Steam PC 1.3
files ([MD5 manifest](../src/OpenGoldBox/godot/config/por-pc13-md5.json)):

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD ctest --preset macos-universal -R 'expedition|ohlo'
```

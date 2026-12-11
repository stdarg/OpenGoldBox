# Campaign and party integration

[Documentation index](OpenGoldBox-Guide.md)

Party flow, New Phlan, the tour and encounter integration. Standalone fixtures and their limits describe the reference demos; the full campaign uses the player’s party. Current game-specific behavior is in [campaign guides](CAMPAIGNS.md), [original rules](ORIGINAL-RULES.md) and [the player overview](PLAYER-OVERVIEW.md). Build commands are maintained in [BUILD.md](BUILD.md).

## Contents

- [Party flow and carrying capacity](#party)
- [New Phlan](#phlan)
- [Rolf’s tour](#rolf)
- [Exploration and encounter conversion](#expedition)
- [Combat module and encounter fixtures](#rules)
- [Tour presentation](#rolf-welcome)


<a id="party"></a>
## Party flow and carrying capacity

<a id="party-preview-flow"></a>
### Preview flow

The party's **leader** speaks for it in a parley and is the first buyer in a
shop. The first member leads until **Make leader** on another member's sheet
(click its row while exploring) or under the party roster is pressed; the
leader's name shows with a gold star in both lists. See
[LEADER-1](SRD-DECISIONS.md#leader-1-2026-10-08-a-party-leader-speaks-for-the-party).
The original leader delivery used save format 24; format 25 added Quick and Quick magic.
These are historical codec revisions; see [current save versions](SAVES.md#save-versions-and-migration).
The Quick behavior is recorded in
([QUICK-1](SRD-DECISIONS.md#quick-1-2026-10-09-quick-combat-as-the-original-game-had-it)).

A member's sheet opened from the exploration party list starts with the
member's portrait, 300 × 300 pixels, at the top right. The name, hit points and
attributes sit to its left, and the rest of the sheet runs full width below
it. The portrait is part of the text, so it scrolls away with it. The size and
the gap beside it are `sheet_portrait_size` and `sheet_portrait_gap` in the
theme's `OpenGoldMetrics`. **Change portrait…** on the sheet changes the
member's portrait at any time: another new portrait of its race and gender
(Previous, Next or the list) while it shows a new one, else its original head
and body ([character creation](CHARACTER-CREATION.md)). Each change shows at
once on the sheet and the party's cards.

Losing shared-party combat opens a defeat window with **Reload a Saved Game**
and **Exit to OS**. Return to party is blocked; defeat does not revive anyone.
Reload uses the existing named-save dialog. Cancelling or rejecting a damaged
save retains the defeated campaign; a confirmed valid load replaces it and
removes the old combat scene. Standalone combat demos retain their restart controls.

Run `.\demos\review-character.cmd --defeat-check` for the automated loss/reload/exit
check and a capture at `checks/party-defeat.png` in the user data folder. It uses an isolated save
profile. The [first Slums expedition](CAMPAIGN-GUIDE.md#expedition) connects original district
travel, automatic combat, original tactical geometry and persistent rewards.

1. Finish a character, then select **Add to party** on the character sheet.
   A new PC brings the 3d6 × 10 gp rolled with its abilities and no equipment;
   it buys its gear in Phlan's shops ([START-1](SRD-DECISIONS.md#start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
   **View party** opens the roster.
   Alternatively, **Character Pool** opens 48 level-one characters, four for each
   SRD class, with varied alignments, genders, strong ability scores, and selected
   portrait heads/bodies. The ready/action sprite palettes use colors sampled
   from their portraits and matched to the original 16-color sprite palette.
   Select a candidate to preview the sheet and art, then **Add to party**.
   Like a created character, an added candidate brings 3d6 x 10 gp and no
   equipment, and buys its gear in Phlan's shops ([START-1](SRD-DECISIONS.md#start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
   Equip a bow in town to switch to ranged; equipment is locked during combat.
   The same candidate cannot be added twice; use Rejoin for a reserved member.
2. Select **Create character** to make additional PCs. Six PC positions and two
   separate NPC positions are available. Adding retains the finished character
   by value; subsequently editing the creator's draft does not edit that member.
3. Select a roster member by name to see the same character sheet as the creator,
   including gender between race and class, portrait, scores, saving throws,
   live HP, gold, combat AC, resources and inventory. **Modifiers** opens the
   detailed modifier modal for that member. Selecting an active member also selects
   that character for exploration/shop interactions.
4. **Remove member** places a member in reserve. **Rejoin party** restores the
   same member without resetting their possessions or live state.
   The roster lists the party in its order, then the reserve. Drag a player
   character up or down to change the order; a gold line shows where it will
   stand. A fight stands the party in this order, the first half (rounded up)
   in the front rank ([PLACE-1](SRD-DECISIONS.md#place-1-2026-10-10-starting-positions-as-the-original-game-had-them)):
   with six, the first three in front and the last three behind. NPCs keep
   their positions at the end. With no leader chosen, the first character
   leads.
5. **Begin Adventuring** runs Rolf's tour and the existing original town host.
   Visit the arms shop at (13,8), accept its offer, buy equipment and leave.
   In a shop, click a member row, press Tab, or press a number key (1 for the
   first row) to choose the buyer; the shop header shows their gold and item
   count. The shop script receives the final buyer.
   **Return to party** becomes available when the event finishes. The street or
   encounter view occupies only its required width at the left. Immediately to
   its right, the members' cards stand two to a row when they fit, the same
   while exploring and in a shop: the roster's portrait, the name, race and
   class, then AC and current/maximum HP. Their tooltip adds gender, the weapons
   in hand and the armor and shield worn. The list sizes its cards so four
   rows fit, room for six characters and two NPCs, and scrolls only when the
   window is too short for that (the user's request, 2026-11-08). The selected member's row has
   the roster's gold border: that member receives services (the buyer in a shop,
   who takes at a treasure), and the list scrolls to them. Clicking a row selects
   that member outside events; double-clicking it also opens the character sheet
   without leaving town, on any of these screens. During an active dialogue the
   sheet is read-only.
   Down turns 180 degrees in place; Up steps forward and Left/Right turn 90 degrees.
6. In town, **Inventory** offers **Equip** and **Unequip** for the selected item,
   with the training penalty visible when selecting and equipping it. The party
   screen also offers **Equip selected**. Equipping a second one-handed weapon asks
   which hand holds it ([Light attacks](FEATS-GUIDE.md#light-attacks)); otherwise equipping a weapon replaces the previous weapon atomically. Unequip existing
   armor before equipping its replacement. Invalid combinations leave equipment
   unchanged. Ready/Action previews immediately reflect the equipped weapon and
   shield for PCs and recruited NPCs, using the same [artwork mappings](COMBAT-BODY-ASSIGNMENTS.md)
   as combat.
7. Finish a fight and return. HP, death state and spent resources persist.
   Reopening exploration resumes the town session at its previous position.

Use [Save game](SAVES.md) before closing the application to retain the campaign.
The small arrow beside an eligible name opens [manual advancement](ADVANCEMENT.md).
The [Slums expedition](CAMPAIGN-GUIDE.md#expedition) opens its mapped encounters automatically.


<a id="party-carrying-capacity"></a>
### Carrying capacity

A character carries up to its Strength times 15 pounds, a Goliath (Powerful
Build) up to Strength times 30 ([CARRY-1](SRD-DECISIONS.md#carry-1-2026-11-05-carrying-capacity-by-weight)).
There is no limit on the number of items. Each item weighs the SRD's weight
for its weapon, armor, shield or gear; an item the SRD gives no weight weighs
its original record's, ten coins to the pound. Coins weigh nothing. Buying or
taking an item that would go past the capacity is refused ("Too heavy to
carry" in a shop, "Arden cannot carry that much weight." at a treasure), and
nothing is paid. The shop and treasure headings show the chosen member's load
("carrying 63/150 lb"). Loot held back until the purse had room is still
handed out without the check when it is collected.


<a id="party-reusable-native-boundaries"></a>
### Reusable native boundaries

`CampaignParty` owns an injected rules module and a value-owned `PartyState`:
roster, stable member IDs, active slots, selected slot and the party purse,
which holds all the party's money. `PartyMember` owns a
`Character`, its one authoritative `Inventory`, equipment IDs, original item
provenance, NPC source/morale and live `VitalState`.
All public member views are const; reacquire them after mutations.

The creator, `RolfTourSession` and `CombatDemo` share the same `CampaignParty`
owner. The native core has no Godot dependency. Godot owns presentation nodes;
temporary instantiated scenes have RAII owners until attached to the scene tree.

`RulesModule::character_profile` is an optional capability. It validates a
character sheet and equipped content keys and returns a module-owned profile
recipe and display statistics. `Participant` carries that recipe and optional
live vitals into combat. The SRD session owns turn state and exposes an opaque,
versioned resource continuation for each actor in its snapshot.

`CombatDemo` synchronizes accepted combat changes into the party. Campaign
victories award each fight's experience once under a stable encounter key; a character with
enough XP advances when the player chooses Advance
([ADVANCEMENT](ADVANCEMENT.md)), up to level 15. Original rewards require explicit mappings. Roster, shop,
equipment and script writes are locked during combat. When combat finishes,
editing resumes; no fresh HP or spell resources are granted on the next fight.
The module identity is in `srd5.cpp` (0.6.276 as of 2026-11-29), and the
combat checkpoint format (77) includes character recipes. Old module saves fail the identity check explicitly.
[Campaign file saves](SAVES.md) now retain the complete supported party and idle New Phlan state. Native `PartyState` checkpoints remain the in-session rollback mechanism. Pending dialogue/services and combat are not campaign save boundaries.


<a id="party-ecl-adapter"></a>
### ECL adapter

The town adapter now connects LOAD CHARACTER/store, WHO, FIND ITEM,
PARTYSTRENGTH, movement CHECKPARTY and explicitly profiled ADD NPC requests to
the shared party. WHO presents actual members. Empty slots read as empty.
Purchases charge the selected member and synchronize the VM on shop exit.
LOAD CHARACTER's temporary script cursor can scan every slot without changing
the player's selection; WHO and the roster explicitly change that selection.
Event rollback restores the whole party as well as VM state.

The PC 1.3 command contracts are described in sections 7.14 and 12.3 of
[Lee's technical research](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869).
Movement CHECKPARTY returns minimum, maximum, mean and zero; aliased output
addresses receive the last write. ADD NPC uses a monster ID and morale; the ID
names a record of the area's own MONnCHA archive (MON3CHA in New Phlan). The
original's NPCs who join are built by `original_companion` (`companions.cpp`)
with the creation rules the host gives the session: Skullcrusher (MON4CHA 27,
CADORNA-1), the mad fighter of Mendor's Library, Dirten, Princess Fatima, the
mystic of Valhingen Graveyard and Genheeris.
These contracts are reference-derived and synthetic-tested, not new DOS traces.

The SRD compatibility mapping is explicit: script movement is speed in five-foot
squares; incapacitated members contribute zero movement.

Party strength (PARTY STRENGTH) uses the original per-member formula (coab
`CMD_PartyStrength`): `(4 x Cleric level + current HP + 5 x max(0, -AC) +
5 x max(0, 21 - THAC0) + 8 x magic-user level) / 10`, summed with byte wrap.
It is fed what an equivalent AD&D character would have, not converted SRD bonuses:

- **THAC0** from the Gold Box class table by level (coab `engine/ovr018.cs`
  `thac0_table`), by nearest original class group: Fighter, Barbarian, Paladin
  and Ranger use the fighter row (20 at levels 1-2, then 21 - level); Cleric,
  Druid and Monk the cleric row (20, 18, 16, 14 by three levels); Wizard,
  Sorcerer and Warlock the magic-user row (21 to level 5, 19 to 10, then 17);
  Rogue and Bard the thief row (20 to level 4, 19 to 8, then 16). The table ends
  at level 12; levels 13-15 keep the level-12 value. The best magic to-hit bonus
  of an equipped original item lowers THAC0.
- **AC**: 10, less the AD&D value of the armor worn (padded and leather 8,
  studded leather and ring mail 7, scale mail 6, chain mail 5, splint 4, plate 3;
  the SRD-only suits use the nearest: hide and chain shirt 6, breastplate 5,
  half plate 4), 1 for a shield, and original magic bonuses on armor and shield.
  Dexterity and Strength adjustments are not included.
- **Cleric levels** count SRD Cleric levels only (the original counts its
  Cleric class alone); **magic-user levels** count Wizard, Sorcerer and Warlock.

Dead members contribute zero. Example: six level-two fighters in chain mail and
shield at 20 HP give `6 x (20 + 5) / 10 = 12`; the conversion this replaced
(`20 - SRD AC`, `20 - attack bonus`) gave 30 for the same party at +5 to hit.

Under Pool of Radiance's original rules a member is rated as the original rates it
(`eclvm.pas`, `EclPartyStrength`): its own cleric and magic-user levels, and its
Armor Class and THAC0 as it stands with its gear (Dexterity, Strength and magic
included). The dead count too, with their Hit Points at 0, as the original's
party list keeps them.

LOAD CHARACTER writes each member's Gold Box race at character byte `0x72`
(coab `Race`): dwarf 1, elf 2, gnome 3, halfling 5, human 7. SRD species the
original lacks read as half-orc 6, so the Orc, Dragonborn, Goliath and Tiefling
count as non-human people, never as monsters (0). Podol Plaza's disguise check
counts the members who are not human.

CHECKPARTY reads the thief skills the scripts ask about (picking locks, finding
and removing traps, climbing walls) and the Find Traps effect; other variants fault. `PhlanResources::npc_profiles`
accepts explicit native character conversions for this bank; unregistered NPCs
and the special hostile NPC 24 fault. General bank resolution, morale behavior
and original NPC conversion coverage remain campaign work. An eligible,
uninterrupted long rest advances campaign time by eight hours. The original
city-watch interruption grants no recovery. A temple heals, cures and raises
active members for its prices ([TEMPLE-1](SRD-DECISIONS.md#temple-1-2026-10-22-temple-services)). See
[service limits and checks](RECOVERY-GUIDE.md#recovery). A synthetic ADD NPC test establishes
ownership/recruitment without inventing conversions for original content.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#party).

<a id="phlan"></a>
## New Phlan

<a id="phlan-playing"></a>
### Playing

From CMD in the repository root, build once with `build-opengoldbox.cmd`, then run
`demos\review-rolf.cmd`. Existing game-directory configuration is unchanged.

- Complete Rolf's eight dialogue pauses with Continue/Enter.
- Arrow keys or the turn/step buttons move the party; stepping crosses ordinary
  doors. Solid walls, locks, and script-imposed restrictions still apply.
- Look (L) runs the search entry at the current position and facing.
- Camp (C) runs the original pre-camp check. The city watch interrupts street
  camping; the original inn offers safe paid rest. See [recovery limits](RECOVERY-GUIDE.md#recovery).
- Select an original dialogue choice, then Choose/Enter. Numeric/string prompts
  accept a typed answer followed by Submit/Enter.
- Accept a shopkeeper's offer, select merchandise, and Buy/Enter. The list
  scrolls. Leave shop resumes the original script and restores movement.
- Inventory shows purchased items and gold. Replay tour resets the whole demo,
  including purchases, flags and money. Closing the application does not save.


<a id="phlan-script-and-state-boundary"></a>
### Script and state boundary

The shared, immutable resource profile contains `GEO3.DAX:0`, the verified Phlan
wall bank, and `ECL3.DAX` records 0 (town), 8 (City Hall) and 11 (training hall).
Scripts themselves request the building transitions; coordinates are not used
to replace original dialogue or choose a handcrafted event.

The host schedules slot 0 before resolving a forward step, then slot 1 after
resolution. Turning and Look invoke slot 1. `NEW ECL` preserves campaign state,
clears area-local flags through the VM and schedules slot 4 followed by slot 1.
Camp exposes the pre-camp entry and the supported interruption/recovery paths.
This is a bounded adapter policy, not a verified reproduction of every DOS
main-loop detail. Recovery advances the campaign clock and ECL time fields. In
the game, a forward step also advances the game's step time (a minute, ten
in search mode, as the original, unless the Options screen sets another;
[CONFIGURATION.md](CONFIGURATION.md)) and combat advances the
clock by its elapsed time ([status effects](RECOVERY-GUIDE.md#status-effects)); this standalone
tour advances time only for recovery.

Logical campaign/local/register/scratch ranges are initialized explicitly.
LOAD CHARACTER and WHO expose the single fighter and empty remaining party
slots. Known name, status, HP, Constitution and purse fields are mapped; this
is not a complete character-record or SRD character-sheet adapter. Inventory
and purse use native value ownership. The script character view is synchronized
at character switches, event completion and shop exit. While shopping, the VM
is suspended and the native purse owns transactions.

Each location invocation keeps a native checkpoint. Unsupported engine services
produce a visible notice and a retained diagnostic, restore script/party state,
and allow Continue back to exploration. They are not reported as successful
combat, training, healing or quest completion. Original scripts can still deny
entry or move the party out of restricted rooms.


<a id="phlan-original-merchandise-and-artwork"></a>
### Original merchandise and artwork

The [original cluebook's New Phlan map](https://www.mocagh.org/ssi/pool-hintbook.pdf)
(printed page 3) marks twelve physical shops. Each has its own record in
[`data/shops`](../data/shops/README.md), which the Shop & Temple Manager edits:
its shopkeeper portrait, its stock and its prices. The records start from the
original merchandise lists, so shops of the same type sell the same items.
The arms shop at (9,13) has a second door at (8,13), into the same room, and
both doors open its record. The cluebook supplies shop types and locations,
not the shopkeepers' identities or appearances, so these portraits are original
character designs.

| Shop | Map position | `ITEM3.DAX` record | Stock entries | Portrait basename |
| --- | --- | ---: | ---: | --- |
| Arms and armor | (13,8) | 53 | 55 | `phlan-arms-13-08.png` |
| Arms and armor | (8,11) | 53 | 55 | `phlan-arms-08-11.png` |
| Arms and armor | (11,12) | 53 | 55 | `phlan-arms-11-12.png` |
| Arms and armor | (9,13), (8,13) | 53 | 55 | `phlan-arms-09-13.png` |
| General items | (15,8) | 54 | 18 | `phlan-general-15-08.png` |
| General items | (9,10) | 54 | 18 | `phlan-general-09-10.png` |
| General items | (12,10) | 54 | 18 | `phlan-general-12-10.png` |
| General items | (9,11) | 54 | 18 | `phlan-general-09-11.png` |
| General items | (11,11) | 54 | 18 | `phlan-general-11-11.png` |
| Silver items | (11,10) | 55 | 11 | `phlan-silver-11-10.png` |
| Silver items | (10,13) | 55 | 11 | `phlan-silver-10-13.png` |
| Jewelry | (8,10) | 52 | 11 | `phlan-jeweler-08-10.png` |

A general store's 18 entries are the original list's 7 and the 11 the game
adds (below). The arms and silver shops leave out the original's arrows and
quarrels, as the game has no ammunition
([AMMO-UNLIMITED](SRD-DECISIONS.md#unlimited-ranged-ammunition--approved-exception)). The portrait files are under `new-art-pack/portraits/NPCs/`; a record may
also name `shops/<file>`, a portrait made for the manager that it exports to
`new-art-pack/portraits/shops/`, part of the new art download. The shopkeeper fills the
existing view window for the shop's greeting and throughout the shopping phase,
including stock selection and purchases; leaving the shop restores the
exploration view. Ordinary shop keys remain available while the portrait is
shown.

Original TREASURE instructions select these lists. The COMBAT command opens a
shop when script register `6E6C` is set; the game then sells what the record
for the shop's square lists instead, at the record's prices, leaving out items
whose stock is 0. A shop with no record sells the original list at the original
values. Closing resets that flag and resumes the pending instruction. Each
purchase charges the item's price and adds its stored item/bundle to inventory.
Stock may be purchased repeatedly: the game keeps no stock limits yet.
The demo has a 16-entry inventory limit and rejects invalid/stale requests,
unaffordable purchases and purchases when full without charging gold.
The inventory's Sell, shown in a shop, sells any item but a cursed one for half
what the shops sell it for, bargained by Charisma
([the sale price](SRD-DECISIONS.md#the-sale-price)), and Drop, anywhere outside a fight, throws it away
([SELL-1](SRD-DECISIONS.md#sell-1-2026-11-05-selling-and-dropping-items)); see
[party](CAMPAIGN-GUIDE.md#party) for equipping and using items.
What the chosen buyer cannot use fully is listed in dark red, with a note
that it can still be bought; what the purse cannot pay for in yellow; and
armor or a shield that would not raise the buyer's Armor Class in gray
([party](CAMPAIGN-GUIDE.md#party)). The stock stands in three columns, in alphabetical order down each column in turn; a double click on an
item buys it, as choosing it and Buy do, and hovering over it tells a weapon's
roll to hit Armor Class 13 and its damage, or armor's Armor Class on the
buyer ([party](CAMPAIGN-GUIDE.md#party)). Over the shopkeeper's portrait stand the
shopkeeper's name and the shop's type, "Bettrin Ashforge - Arms & Armor",
from the shop's record in `data/shops`. The **Filter** beside Leave shop lists
the shop's armor and shields, weapons, other goods, or All, the default; the
next shop opens on All again. **Leave shop** puts the party back outside, on
the square it came in from, facing away from the shop's door. Scripts that ask
for particular coins make change; see [coin payments](CAMPAIGN-GUIDE.md#phlan-coin-payments).

<a id="phlan-equipment-conversion-in-the-game"></a>
#### Equipment conversion in the game

In the game, a bought item converts to SRD equipment by its original type
(`equipment_conversion`, `campaign_party.cpp`). Since [#18](https://github.com/stdarg/OpenGoldBox/issues/18)
([SHOP-1](SRD-DECISIONS.md#shop-1-2026-10-02-shop-armor-and-unusable-stock))
every armor the arms shop sells converts by name: Padded, Studded Leather, Ring
Mail, Scale Mail, Splint Mail and Plate Mail (Silver Plate Mail too). SRD 5.2.1
has no Banded Mail, so it becomes Splint, the SRD heavy armor with the same
AD&D AC 4. Magic and cursed items convert with their enchantment or curse
([magic items](MAGIC_ITEMS.md#in-opengoldbox)).

Each general store sells the original's Flask of Oil, which converts to SRD
Oil, and items its record adds from the SRD's adventuring gear: Torches (ten
for 1 gp, as prices are whole gold), a Vial of Acid (25 gp), a Flask of
Alchemist's Fire (50 gp) and Magic Ink of levels 1 to 8 (1,000 gp a level); see
[GEAR-1](SRD-DECISIONS.md#gear-1-2026-10-08-fire-and-acid-for-every-party).
Every starting kit also carries a Torch.

Stock with no conversion (jewelry, holy symbols, mirrors, holy water) is
still for sale, and its entry reads "{item} / {price} gp / cannot be equipped"
before anything is spent. It keeps its original record, as treasure does.
`opengold_expedition_tests` checks the conversions, a Cleric buying and wearing
Scale Mail, and, with original files, that the whole arms shop converts.
`opengold_godot_shop_disclosure` opens the jeweler in the game in English and
Spanish and reads the marked list.

HEAD3/BODY3 records provide 88 x 40 heads and 88 x 48 bodies, combined according
to the script's portrait selection. PIC3 and SPRIT3 supply supported pictures
and encounter sprites. All images and items load from the user's installation;
none of the original bytes, pictures or text are bundled in this repository.

Mapped registers and shop/treasure dispatch were cross-checked with the
[PC 1.3 technical analysis](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869),
then exercised against the installed ECL and item records. Dialogue, stock
counts and item prices are taken from those records, not copied from the guide.


<a id="phlan-coin-payments"></a>
### Coin payments

Original New Phlan scripts test and take one denomination from the selected
character. `ECL3.DAX` record 0, as listed by
`opengold_scripts --inspect GAME_DIR ECL3.DAX 0`:

- Inn: `'IT WILL COST YOU 1 PLATINUM PIECE TO REST HERE.'`, then
  `COMPARE 1, [6BC3]` / `IF >` to `"YOU DON'T HAVE ENOUGH PLATINUM."`, otherwise
  `SUBTRACT 1 FROM [6BC3]`, `LOAD CHARACTER 128 + [6DB4]` (store) and PROGRAM 9.
- Harbor: `'ROUND TRIP PASSAGE IS 1 PLATINUM PIECE.'`
- Gambling: the wager is asked in platinum; the script copies `[6BC3]` to a
  scratch cell and writes the result back to `[6BC3]`.

The party owns all its money in one purse ([#232](https://github.com/stdarg/OpenGoldBox/issues/232),
a [deviation](DEVIATIONS.md#money) from the original's purse per character).
Every member a script reads shows the party purse, and every payment comes from
it.

A new party carries gold and silver, so taken literally these scripts could
never be paid. Approved policy (issue #17), **make change automatically**:

- The script sees, in each coin cell (`6BBB` cp, `6BBD` sp, `6BBF` ep, `6BC1` gp,
  `6BC3` pp), what the party's whole coin purse can afford at SRD rates
  (1 / 10 / 50 / 100 / 1,000 cp), up to 65,535 of each, the most a cell holds.
  145 gp and 96 sp show as 15 pp, 154 gp, and so on.
- When the script stores the character, the change from that view is applied to
  the real purse exactly once. Coins the script adds are added as given. Coins it
  takes come from that denomination first; the rest is paid from the largest
  coins that do not overpay, then by breaking one larger coin, with change back
  in gold, silver and copper. Afterwards the script is shown the settled purse.
- Gems and jewelry (cells `6BC5`, `6BC7`) are not coins and are never converted.
  The script's change to them is applied to the purse.
- Prices are unchanged and no money is granted. A script that takes more than
  the purse is worth fails and the event rolls back.
- The exchange is logged under the script's text, for example
  "Arden pays 10 gp for 1 pp." (localized), naming the member the script read.

Reads that change nothing leave the purse alone.

Every price is in gold and takes any coin (the user's decision, 2026-11-04):
shops, temples, the training halls, identifying and offerings pay with gold
when the party's gold covers the price, otherwise with the largest coins that
do not overpay and then one larger coin, with change in gold, silver and
copper (`pay_gold`, `coin_purse.h`). The town shows the party's money as what
all its coins are worth in gold, so a party holding Ohlo's 150 pp shows
1,500 gp more and can spend it. The item goes to the chosen buyer. Robbery other than a share of the coins remains unsupported and rolls back
([ECL-COVERAGE.md](ECL-COVERAGE.md)).
Native coverage: `tests/expedition_tests.cpp` (exchange rules, one charge across
repeated reads, and the installed inn route: decline, refusal, payment, rest).


<a id="phlan-fights-in-new-phlan"></a>
### Fights in New Phlan

New Phlan's own fights use its `MON3CHA` records, converted in
[`conversions.json`](../data/encounters/README.md) (user's decision, 2026-11-04,
each record as it fights elsewhere in the game):

| Fight | Record | Original | Fights as |
| --- | ---: | --- | --- |
| The city watch, when a camp in the street stays | 94 | Level 3 MU | `slums-magic-user` |
| | 84 | 6th level fighter | `trapped-fighter` |
| | 53 | Aides | `outpost-guard` |
| | 40 | Nomad | `wilderness-bandit` |
| Tempus's priests, against a party that fought the watch | 83 | 7th level cleric | `bane-priest` |
| | 41 | 4th level fighter | `nomad-guard` |
| | 85 | 8th level fighter | `castle-knight` |

As every scripted fight, each is sized to the party. After the watch's fight
the city's temples and shops refuse the party all service, and the watch hunts
it in the streets (`opengold_expedition_tests` `city_watch_fight`).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#phlan).

<a id="rolf"></a>
## Rolf’s tour

This native scene runs the original Rolf sequence through his farewell: eight
dialogue pauses and 35 scripted redraws with the currently configured game files.
It extends the welcome with the temple, docks, training hall, city hall, park and
gate stops. Dialogue and route tables come from the original ECL at runtime.
The first-person view now assembles Phlan's original wall, door, shop, temple,
and waterfront pieces directly from your installed game files.


<a id="rolf-evidence-and-deliberate-limits"></a>
### Evidence and deliberate limits

This is a bounded New Phlan host, not a complete campaign scheduler. It starts
`ECL3.DAX:0` explicitly at `0xB071`, with minimal mapped state and midday as its
time fixture. After the farewell it schedules the original town, City Hall and
training-hall programs. It does not establish full campaign startup behavior.
See [New Phlan](CAMPAIGN-GUIDE.md#phlan) for scheduling, purchasing and unsupported services.
The loader checks the expected entry instructions before running.

| Source/service | Implemented behavior |
| --- | --- |
| `GEO3.DAX:0` | Original 16 x 16 New Phlan geometry for both views. |
| `WALLDEF3.DAX:0` and `8X8D` resources | All fifteen Phlan appearances, ten stored perspectives each; see [wall-art mapping](phlan-wall-art.md). |
| `ECL3:0`, `0xB0AD` | SETUP MONSTER operands 12, 2, 9 select the provisional `SPRIT3.DAX:12` resource profile. |
| APPROACH / SPRITE OFF / PICTURE 255 | Select stored far, medium and near images; clear the encounter image. |
| `0xB0B9`, helper `0xAF1F` | Original introduction and a single Continue choice. Later text executes from the original program. |
| `0xC04B` / `0xC04C` / `0xC04D` | Authoritative VM party X / Y / facing, with 0=N, 1=E, 2=S, 3=W. |
| CALL `0x2C90` | Validate pose, derive current wall/event cells and publish a shared view snapshot. |
| CALL `0xBA03`, selector 8 | Emit a footstep cue; Godot plays newly generated OpenGoldBox audio. |
| DELAY | Nonblocking 0.22-second presentation pause; original timing is not verified. |
| `0x4AC5` | Original script writes 1; replay explicitly resets the research session. |

The view selects artwork from directional GEO appearance IDs. Door interaction
bits do not select a generic door overlay: wooden doors and their knobs are
already in the original images. Opposite sides of an edge retain their own art.
Native code assembles tiles, composites far-to-near on an 88 x 88 canvas, and
updates a cached Godot texture when the party moves or turns. Godot fits the
complete frame using nearest-neighbor sampling and 6:5 pixel-height correction;
wide windows have side margins so nearby door tops and thresholds stay visible.

The resource profile is explicit for Phlan, with a guard on the decoded
`LOAD PIECES 127,127,127` instruction at `0x9B11`. It does not establish general
127 semantics or select art for other maps. City Hall, training hall, and gateway
captures were checked against the original-game screenshots and tour positions.
The flat daytime sky/ground colors, indoor ceiling color and sprite anchoring
remain presentation approximations; exact dynamic backgrounds, every distant
occlusion case, and original audio are not yet verified. See
[map findings](MAPS.md), [NPC art evidence](npc-art-identification.md), and the
[published PC 1.3 ECL reference](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869).

After the tour, ordinary doors permit movement and original location events
run. Solid walls, locked doors and the town boundary remain blocking. State
persists through movement and building visits. In the game this view also saves
and loads, travels beyond New Phlan and runs combat; the whole campaign plays
through it ([whole-map audit](audits/whole-map.md)).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#rolf).

<a id="expedition"></a>
## Exploration and encounter conversion

The shared campaign can leave New Phlan through the western gate, enter the
original Slums map, resolve supported roaming encounters and the four-orc paper
encounter, and return through the same gate. Script-requested combat opens
automatically. Victory resumes the waiting script and exploration; defeat opens
the saved-game reload / Exit to OS screen.

The arena uses the verified 50 by 25 dungeon geometry and original DUNGCOM tiles
described in [combat-geometry.md](combat-geometry.md). The party and the enemies
start where the original engine put them ([PLACE-1](SRD-DECISIONS.md#place-1-2026-10-10-starting-positions-as-the-original-game-had-them)):
two groups facing each other, the enemies as many exploration squares ahead as
the script's encounter distance, which never reaches past a wall ahead.
Placement never removes obstacles. As in the original, a monster with no room is
left out of the fight and is worth nothing; if no monster has room, the first
takes the nearest free square the party can reach.


<a id="expedition-encounter-conversion"></a>
### Encounter conversion

MON2CHA identities, counts and requested CPIC2 art come from the original script.
The following bounded SRD-compatible profiles are authored conversions, not
complete official monster stat blocks or translations of AD&D statistics:

| Original record | Profile | XP per creature |
| --- | --- | --- |
| 0 | Kobold | 25 |
| 1, 11 | Kobold leader | 50 |
| 2 | Goblin guard | 50 |
| 3, 12 | Goblin leader | 100 |
| 4, 13 | Orc | 75 |
| 5, 14, 15 | Orc leader | 150 |
| 63 | Bugbear | 200 |

The four-orc event retains its approved 300 XP reward and stable completion
identity. Existing campaign semantics award that amount to each living active
member. Roaming encounters use a distinct persisted reward identity each time.
Original groups can be large and dangerous to a new party; they are scaled back
to the party's XP budget as the [encounter size](SRD-DECISIONS.md) decision
describes, the four-orc search included.

**Decision (2026-09-30, issue #14): AD&D-equivalent encounter sizing.** Roaming
group sizes come from the original PARTY STRENGTH, which is fed what an
equivalent AD&D character would have (class THAC0 by level, worn armor AC,
current HP, spellcaster levels) instead of converted SRD bonuses; see
[party strength](CAMPAIGN-GUIDE.md#party). Six level-two fighters in chain and shield now meet
eight goblins and four leaders where the SRD-bonus conversion produced sixteen
and four. Group counts start from the original script and are then scaled back to the XP
budget.

Once the approached monster is beside the party, its animated close-up fills the 3D
view while the menu waits. When the script starts combat, a close-up not yet played
through finishes one loop, then combat opens by itself; a key hurries it. See
[close-up animations](graphics-format.md#close-up-animations).

The pre-combat menu offers Fight, Wait, Flee and Advance with the script's
response table; once the monsters are adjacent, Parley replaces Advance. The
party's leader parleys ([LEADER-1](SRD-DECISIONS.md#leader-1-2026-10-08-a-party-leader-speaks-for-the-party)),
and a meeting that ends without a fight says so. A successful Flee lets the
script move the party, as the original's wild flight does. A parley that goes well
enough reaches the Slums script's other outcomes, each tested: a toll (Pay
enough and the monsters take half the party's coins, too little and they
attack; Surrender costs every coin and moves the party; Run escapes when the
party is as fast as the monsters) or an order to leave (Leave ends the meeting,
Stay or Fight starts one). The best outcome, the leader's advice, needs a
reaction total over 95: Charisma 19 or more with an Abusive parley. Pre-combat escape is separate from fleeing during combat, which follows the
original: move a member off the field's edge
([FLEE-1](SRD-DECISIONS.md#flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did)). As in the original, a Ranger in the party lowers
the party's chance of being surprised. Surprise rolls share the checkpointed ECL random stream; the resulting
surprise uses initiative disadvantage in the selected SRD module. Original
movement thresholds use the explicit conversion 30 modern feet = 12 original
movement units for the menu's escape check.

Coin denominations and carried items are taken from the defeated original
records. The four-orc group carries 96 silver and one magic item from record 13.
The item's original bytes and provenance are retained; no unsupported magic
effect is invented. Script suppression of monster item drops is honored. A
full party purse defers collection without losing loot; deferred rewards survive saving.
After a won fight, and after a script's treasure (the original's COMBAT with
no monsters), the coins go straight to the party's purse and the town screen
names them ("The party takes 96 sp."). The items lie in a treasure pile,
listed the way a shop lists its stock, and the script waits. Highlight an item
and click it or press Enter, and the selected member takes it for nothing;
Tab, the number keys or a click on a member's row choose who takes; what that
member cannot use fully is drawn in dark red ([party](CAMPAIGN-GUIDE.md#party)). A member
who could not carry the item is refused ([carrying capacity](CAMPAIGN-GUIDE.md#party-carrying-capacity)). Leave goes on with the script; with items still
in the pile it first asks, and the button reads "Leave it behind", as the
original warned that treasure was left. Items left behind are gone. The game
cannot be saved while the pile is open, since a script is waiting, so the save
format is unchanged. Loot held back until the purse has room is still handed
out to the members by itself when it is collected.

The whole campaign is now playable; see the [whole-map audit](audits/whole-map.md).
Unsupported paths retain explicit diagnostics and event rollback.
Combat is prepared before switching screens. If the rules, encounter, or art
cannot initialize, exploration keeps its view and rolls the event back with a
diagnostic. Acknowledge the message to continue or return to the party. The current
combat rules accept all twelve classes with their class features through level
15; see [advancement](ADVANCEMENT.md) and each class's page.
A rejected training fight keeps the party screen
open so the party can be edited and retried.

Leaving the Slums through a west doorway enters Kuto's Well (`ECL8:29`, maps
`GEO8:29` and `GEO8:32`). Its fights, camping, the catacombs' arrow volleys,
Norris the Gray's band (fought or surrendered to), his treasure and the hideout
are supported, and so are the finds that need the original Search mode (the
Search toggle or Look); see the [Kuto's Well audit](audits/kutos-well.md).

`tests/playtest_kutos_well.gd` play-tests the area in the game window. The
expedition test writes its two campaign fixtures when asked: beside the well
(`OPENGOLD_KUTO_WELL_FIXTURE`) and beside Norris's hall
(`OPENGOLD_KUTO_NORRIS_FIXTURE`). The script loads each through Load game,
climbs down into the arrow volley, meets Norris and starts his fight, and
saves a screenshot at each step with a dialogue report. It is not a CTest
check; run it with a window and a scratch `HOME`:

```sh
OPENGOLD_KUTO_WELL_FIXTURE=/tmp/kuto/well.ogs OPENGOLD_KUTO_NORRIS_FIXTURE=/tmp/kuto/norris.ogs \
OPENGOLD_GAME_DIR=/path/to/POOLRAD build/opengold_expedition_tests
HOME=/tmp/kuto/home OPENGOLD_GAME_DIR=/path/to/POOLRAD godot --path src/OpenGoldBox/godot \
    --script ../../../tests/playtest_kutos_well.gd -- --kuto-well=/tmp/kuto/well.ogs \
    --kuto-norris=/tmp/kuto/norris.ogs --playtest-out=/tmp/kuto/out
```

`tests/playtest_slums.gd` play-tests the Slums' set encounters the same way.
The expedition test writes its saves when `OPENGOLD_SLUMS_FIXTURES` names a
folder: beside the arguing hobgoblins (met coming south from (0, 1)), beside
the monster leaders and south of the trolls' room. The script walks into each
fight and plays every party turn like a person: it cycles actions with A,
clicks the enemies, otherwise clicks the Move square nearest one, and ends the
turn. (It first stepped with the arrow keys, which stall on the Slums'
diagonal walls: its fighters lost fights without reaching the enemy.) Its
report lists each distinct prompt and error with a screenshot of its first
sight. `tools/playtest.py` writes fresh saves from the
game build, runs it with a scratch home folder and prints the report; a save
that does not load (one older than the rules) stops the play-test with a
FAILED line:

```sh
python3 tools/playtest.py slums
python3 tools/playtest.py slums -- --strong
```

In CTest, `opengold_expedition_fixtures` plays the route once with the shop,
hall, west gate, Ohlo and Slums fixture variables all set, into
`expedition-fixtures` in the build tree. The Godot checks that load those saves
(shop disclosure, training hall, area crossing, Ohlo's save route, the Slums
encounter, weapon sets and the UI audit) require it and read them from there.
Each once played the route itself, about 80 seconds on a debug build, while
holding the Godot project that every Godot check waits on.

The expedition test also writes each save with the party at level four
(`NAME-strong.ogs`); `--strong` plays those, to reach morale breaking in the
real fights (the monster leaders' gnolls broke in the first such run) and
what follows a won fight.

The play-test is not a difficulty measure. Its party is the expedition test's
six created Fighters at level two, each with only
the Long Sword, Chain Mail and Shield it bought: no Torch, Oil, Acid or
Alchemist's Fire. Each fight starts from its own save at full Hit Points, and
the session fits it as in the game (two hobgoblins at level two, five at four;
an ogre, a gnoll and a hobgoblin leader; an ogre and a troll). On 2026-10-10
the game's own combat AI (what Quick plays) won the hobgoblins and the leaders
from these saves 30 times in 30 at both levels, and the trolls none in 30 at
level two and 2 in 30 at level four: without Fire or Acid
([GEAR-1](SRD-DECISIONS.md#gear-1-2026-10-08-fire-and-acid-for-every-party))
the troll regenerates faster than the fighters can hurt it. With 2 Oil and 2
Alchemist's Fire each, as the [campaign simulator](CAMPAIGN-SIM.md) carries
(their packs emptied of loot to make room), the same party won it 17 times in
30 at level two and 30 in 30 at four.

Locked doors offer the original Bash, Pick (with a Rogue) and Exit, and Ohlo's potion delivery is
supported from commission to reward; see [QUESTS.md](QUESTS.md). The installed
test plays it end to end.

Camping in the Slums follows the original script's interruption profile:
plain streets are checked for wandering monsters, and special-event cells are
safe; see [camp interruptions](RECOVERY-GUIDE.md#recovery-original-campaign-mappings). The
installed test camps on a Slums street until monsters attack, wins the fight
and rests again, in both the original process and a fresh process after a
reload. Other district transitions are outside this first expedition. The
first-room victory and required route encounters are the acceptance target.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#expedition).

<a id="rules"></a>
## Combat module and encounter fixtures

<a id="rules-library-boundary"></a>
### Library boundary

| Component | Responsibility |
| --- | --- |
| `OpenGold.Rules` / `opengold_rules` | Edition-independent encounter, snapshot, legal-command, outcome, and checkpoint interfaces. |
| `OpenGold.Rules.Srd5` / `opengold_rules_srd5` | SRD combat calculations, turn/resource state, dice, validation, and serialization. Links only the rules interface and the C++ standard library. |
| `OpenGold.Core::CombatDemo` | Supplies authored geometry and explicit creature conversions; pauses/resumes the original ECL host request around real combat. Depends on the interface, not SRD code. |
| `OpenGoldBox::CombatView` | Draws state and submits offered commands. The application composes the selected module. It never rolls dice or computes damage. |

`RulesModule::create(encounter, seed)` returns an owned `CombatSession`.
`snapshot()` provides display state; `legal_commands()` provides the actions the
module currently permits. `submit()` validates actor, revision, verb, target and
destination again. Invalid or stale input changes neither state nor randomness.
`save()` returns module-owned checkpoint bytes; `restore()` validates their
identity and structure before replacing a session.

Modules are replaceable at C++ composition/build time. There is no dynamic plugin
ABI; a new game's first question picks the original rules or SRD 5.2.1. A new
implementation supplies the same interface, its content and conversion profiles.
Verbs are strings owned by the module. The current demo presents the listed actions explicitly; a replacement
introducing new verbs also needs presentation controls for them. The common
interface does not expose SRD spell slots or class internals as mutable state.

Sessions exclusively own mutable state and share immutable definitions through
`shared_ptr<const Content>`. They can outlive the module that created them.
A campaign fight mixes the party's saved count of fights and dice into its seed, so
each fight rolls its own. On Easy a reload replays every roll: a player knows what
happens up to where they played. Above Easy a load gives the party and the scripts
new dice from the clock, so no one can know what comes next (the user, 2026-11-01).

Deterministic SplitMix64 dice and stable initiative tie ordering make a seed plus
the same accepted command sequence reproducible. Checkpoints include the RNG,
turn budgets, HP, slots, death saves and unfinished opportunity reactions.

The retained rules **0.6.276** implementation record used **OGCOMBAT 77**, including an
involuntary shared-space marker, remaining Hit Dice, recovery clocks and sourced Temporary HP.
A saved leave-reach queue retains its order, partially resolved position and
deterministic continuation. Older formats and other module or content identities
are handled according to [current save migration](SAVES.md#save-versions-and-migration). Campaign saves do not contain paused combat queues.
The Versatile grip is not stored: it follows the other hand at attack time
([AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging)).
See [equipment](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/PARTY.md#versatile-grip) for the seven supported Versatile weapons.

Profiles (PC44) store the background ID and acquired feature/feat grants after the gear list. Each
records a stable rules ID, source ID, acquisition level and named choices.
The rules validate entitlements, prerequisites, duplicates and ability choices
before deriving combat effects. See [advancement](ADVANCEMENT.md).

The ledger also records skill, tool, Expertise and language sources. Its
training choices and entitlements are validated before combat. Campaign saves persist
the selected choice groups.
See [training support](TRAINING.md) for the Rogue/Criminal package and limits.

SRD13 vital continuations preserve spent Hit Dice and the existing resource/effect
state; [rest resources](RECOVERY-GUIDE.md#rest-resources) describes the rules APIs and campaign
rest transactions. Campaign saves persist completed Short Rest spending
sessions. The game provides the player-facing rest controls (#192).
Vital state also preserves death-save and Stable-recovery clocks at zero HP. See
[recovery clocks](RECOVERY-CLOCKS.md) for combat support
and the campaign scheduler.

A reaction may pause an accepted route while the mover shares an allied space.
The remaining path must still lead to a free cell within the movement budget.
An incapacitated mover stays at the interruption point; an involuntary overlap
marker keeps save/reload valid through healing or natural-20 recovery. The
marker clears when the actors separate or die; it permits no voluntary move
onto an occupied endpoint. Prone and size-dependent effects of involuntary
co-occupancy remain in the condition/creature-state increments (#35/#44).


<a id="rules-implemented-scope"></a>
### Implemented scope

- Individual initiative; ties resolve by entity ID. Action, Bonus Action,
  Reaction, movement, and round/turn reset.
- Grid pathfinding, difficult terrain, allied transit and blocked hostile cells,
  opaque obstacles and blocked diagonal wall corners. Movement can pause for an
  opportunity attack before leaving reach; Disengage prevents it.
- Left/right facing persists across turns and combat checkpoints as presentation
  state. Turning toward an attack or spell target provokes no reaction. A visible
  creature leaving an enemy's reach triggers an opportunity attack immediately
  before that step, provided the enemy has its Reaction. Disengage prevents it;
  a Blinded enemy cannot see the departure. If a reaction incapacitates the mover,
  the movement and remaining reaction queue stop.
- One melee or ranged attack per Attack action, more with Extra Attack; a
  Loading weapon fires once per action, Bonus Action or Reaction. Ascending AC, natural 1/20,
  doubled damage dice on critical hits, Dodge and ranged disadvantage from long
  range or an adjacent visible enemy. No hidden dice in the UI or AI.
- Versatile one-/two-handed melee damage chosen automatically from the other
  hand (two-handed when it is empty), named in the damage line.
  Thrown attacks retain their base damage die.
- Dash; Second Wind; Fire Bolt; touch-range Cure Wounds; single-target Magic
  Missile. Two level-1 spell slots in the caster fixtures. Cure Wounds uses
  2d8 plus the casting ability modifier from this baseline.
- Ordinary ability saving throws and Blinded through the blindness option of
  Blindness/Deafness, including recovery saves, timed effects and persistence.
  See [status effects](RECOVERY-GUIDE.md#status-effects).
- HP, unconscious party members, automatic death saves, stabilization, healing,
  instant death from excess damage, enemy defeat, and party incapacitation.
- Complete training checkpoints and a basic AI that uses the same public
  commands as the player.
- [Manual advancement](ADVANCEMENT.md) supports every class to level 15
  after explicit confirmation. XP alone does not change the level. Supported
  feats, spells, HP and slots persist together. [Recovery](RECOVERY-GUIDE.md#recovery) restores
  supported resources after eligible eight-hour rests; repeated rests require
  a 16-hour wait. Stable reward IDs survive scene recreation and saves.
- A temple's services are atomic: each casts its SRD spell on an active member
  it would help and charges the party's coins, or changes nothing
  ([TEMPLE-1](SRD-DECISIONS.md#temple-1-2026-10-22-temple-services)).

The fixed profiles are intentionally limited to levels 1–4 and ordinary Medium-sized
ground combatants. Created campaign profiles support levels 1–15.
Standalone party profiles are authored combat fixtures, not finished
character sheets. The orc conversion is authored for this demo; its AC/HP are
not an automatic conversion of original AD&D values.

Partial cover is cut
([COVER-1](SRD-DECISIONS.md#cover-1-2026-10-14-no-half-or-three-quarters-cover)). Creatures fill the
squares their original art fills
([FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)):
a troll two, one above the other. Concentration spells
([CONCENTRATION.md](CONCENTRATION.md)), split-target Magic Missile and Scorching
Ray, and the spells and conditions in the [SRD coverage ledger](SRD-COVERAGE.md)
are implemented; that ledger, not this list, is the full account. Weapon mastery, typed damage and resistance, and
Prone are implemented; grappling was dropped
([SCOPE-2](SRD-DECISIONS.md#scope-2-2026-09-30-exploration-halves-and-marginal-features)). The shared campaign now includes named saves,
surprise initiative disadvantage, original dungeon geometry and bounded original
loot; see [the expedition adapter](CAMPAIGN-GUIDE.md#expedition) and [campaign saves](SAVES.md).
A monster dies at 0 Hit Points unless it regenerates. Attacks and healing may
target any creature, a party member or one at 0 Hit Points included
([CLOSE-1](SRD-DECISIONS.md#close-1-2026-10-29-the-last-srd-choices)). Allied transit and diagonal geometry
use the documented grid adjudication; this is not an implementation of every
SRD movement exception. Unsupported creature definitions fail explicitly.

<a id="rules-representative-encounter"></a>
#### Representative encounter

`representative_encounter_checks` in
[wizard_spell_tests.cpp](../tests/wizard_spell_tests.cpp) plays saving throws,
conditions, Concentration, area effects and resistance together in one fight
(issue #5), using the game's own creatures from `combat.rules`:

1. A level-3 Wizard's Burning Hands catches a Specter and a Vanguard. Both fail
   the Dexterity save; one damage roll serves the cone, and the Specter's Fire
   resistance halves it.
2. Web covers the Specter and two Vanguards, but not the Wizard, who
   concentrates. Both Vanguards are Restrained; the Specter, immune to the
   Restrained condition, is not.
3. A Bandit beside the Wizard hits. A failed Constitution save ends
   Concentration, which removes the webs and frees both Vanguards at once.
4. A checkpoint taken before the hit is restored and given the same commands:
   both sessions stay byte-identical through the hit and six more turns.

The test searches seeds for this sequence, so it pins the interactions, not one
roll. It also writes the Wizard's Web turn as a fixture; `opengold_godot_encounter`
([encounter_view_tests.gd](../tests/encounter_view_tests.gd)) loads it in the
combat view, casts Web with the player's controls in English and Spanish, and
checks that the webs catch both Vanguards. Enemy turns in the view belong to the
AI, so the forced hit and Concentration loss are proven natively.


<a id="rules-original-slums-adapter"></a>
### Original Slums adapter

This is the isolated, tested `ECL2.DAX:20` search-entry-1 profile, with `C04F=1`.
It preserves original text, the one-choice menu flow, monster/count/icon operands,
and result-dependent bytecode continuation. It acknowledges the three setup and
presentation services used here; full encounter presentation is still pending.

| Original input | Current conversion |
| --- | --- |
| `LOAD MONSTER 13, 1, 4` | `MON2CHA.DAX:13`, one original ORC, `slums-orc` rules definition, `CPIC2.DAX:4` pose 0 |
| `LOAD MONSTER 4, 3, 4` | `MON2CHA.DAX:4`, three original ORCs, same explicit rules/art mapping |
| `COMBAT`, `6DC6=99`, `6DCB=0` | Fixed four-person party, four original enemies, authored 12×9 arena |
| Victory / defeat | `6DC7=0` / `128`; `6DC8` is the actual defeated-monster count |

Bank 2 is explicit in this event profile; general script-to-resource bank
resolution is not inferred. Raw original creature records remain unchanged in
`CreatureCatalog`. Combat icons are decoded locally through the native CPIC
decoder; absent CPIC art falls back to a numbered token. Original dialogue or
art is never included in the repository.

The actual fight result resumes the waiting COMBAT request and clears its
documented scratch fields. With the current fixture and seed, victory leaves
`4ACA=255`, `4ABB=1`, and `6DC8=4`. A second visit does not start another fight.
This verifies the original event state in memory, not campaign persistence or
post-combat treasure. Unknown service contexts fail rather than being simulated.

See [manual advancement](ADVANCEMENT.md) for confirmed level-up choices, supported
feats, Healing Word, Scorching Ray and level-two upcasting.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#rules).

<a id="rolf-welcome"></a>
## Tour presentation

The native tour uses original ECL dialogue, sprite requests and a shared session snapshot for the first-person and map views. Movement is locked during the tour. Current launch instructions are in [the developer reference](DEVELOPER-REFERENCE.md#reference-demos); [Godot themes](UI_GODOT_THEMES.md) describes current layout conventions. The earlier 960×720 design and removed HTML mockup are historical.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#rolf-welcome).

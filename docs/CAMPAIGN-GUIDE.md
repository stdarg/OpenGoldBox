# Campaign and party integration

[Documentation index](../README.md#documentation)

Party flow, New Phlan, the tour and encounter integration. Standalone fixtures and their limits describe the reference demos; the full campaign uses the player’s party. Current game-specific behavior is in [campaign guides](PROJECT-REFERENCE.md#docs-campaigns), [original rules](CAMPAIGN-GUIDE.md#docs-original-rules) and [the player overview](PROJECT-REFERENCE.md#docs-player-overview). Build commands are maintained in [Building OpenGoldBox and the demos](PROJECT-REFERENCE.md#docs-build).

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
### Party flow

The creation, carrying-capacity and advancement details in this section describe
Pool of Radiance with SRD rules. [Original rules](#docs-original-rules) use the
selected game’s character tables, wealth, equipment and encumbrance.

The party's **leader** speaks for it in a parley and is the first buyer in a
shop. The first member leads until **Make leader** is pressed for another:
under the exploration party list or under the party roster, for the selected
member, or on an SRD or Buck Rogers member's sheet (double-click its row while
exploring). The leader's name shows with a gold star in both lists. See
[LEADER-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-leader-1-2026-10-08-a-party-leader-speaks-for-the-party).
The original leader delivery used save format 24; format 25 added Quick and Quick magic.
These are historical codec revisions; see [current save versions](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
The Quick behavior is recorded in
([QUICK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-quick-1-2026-10-09-quick-combat-as-the-original-game-had-it)).

Under the Original rules a D&D member's sheet opened from the exploration
party list fills the view, with **Close** alone under it: a click, Enter or
Space on an item of its **Inventory** readies the item or puts it away, an
item the rules refuse says why on its row, and the portrait itself opens the
portraits. An SRD or Buck Rogers member's sheet stays a dialog with **Make
leader** and **Change portrait…**. That sheet starts with the
member's portrait, 300 × 300 pixels, at the top right. The name, hit points and
attributes sit to its left, and the rest of the sheet runs full width below
it. The portrait is part of the text, so it scrolls away with it. The size and
the gap beside it are `sheet_portrait_size` and `sheet_portrait_gap` in the
theme's `OpenGoldMetrics`. **Change portrait…** on the sheet changes the
member's portrait at any time: another new portrait of its race and gender
(Previous, Next or the list) while it shows a new one, else its original head
and body ([character creation](#docs-original-creation)). Each change shows at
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
   Under SRD rules a new PC brings 3d6 × 10 gp and no equipment.
   In Pool of Radiance it buys gear in Phlan's shops ([START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it)).
   **View party** opens the roster.
   Under SRD rules, **Character Pool** offers 48 level-one characters, four for each
   SRD class, with varied alignments, genders, strong ability scores, and selected
   portrait heads/bodies. The ready/action sprite palettes use colors sampled
   from their portraits and matched to the original 16-color sprite palette.
   Select a candidate to preview the sheet and art, then **Add to party**.
   A pooled recruit receives the same starting funds and gear as a newly
   created character. Under Original rules the pool offers four recruits per
   eligible class or career. Krynn clerics have a deity compatible with their
   race and alignment. Buck Rogers crew bring personal credits and two free
   items. An Unlimited Adventures design supplies its own starting stock.
   Equip a bow in town to switch to ranged; equipment is locked during combat.
   The same candidate cannot be added twice; use Rejoin for a reserved member.
2. Select **Create character** to make additional PCs. The party has eight
   positions, shared as in every original game: a PC joins while fewer than
   six PCs are in the party, an NPC while fewer than eight members are. An NPC
   joins after every member, as the originals append it to their party list,
   in one of the last two positions, the NPC positions, when it can; with
   none free after the last member, the members after the last free position
   move up one. A script's NPC becomes the selected character. A script that
   adds an NPC to a party of eight adds no one and goes on (#898, #909, #910,
   #914). Adding retains the finished character
   by value; subsequently editing the creator's draft does not edit that member.
3. Select a roster member by name to see the same character sheet as the creator,
   including gender between race and class, portrait, scores, saving throws,
   live HP, gold, combat AC, resources and inventory. **Modifiers** opens the
   detailed modifier modal for that member. Selecting an active member also selects
   that character for exploration/shop interactions.
4. Use **Member → Export character** to copy the selected character to the
   Character Pool for use in a compatible campaign on this machine. The
   character keeps their current party position. For older saves, the roster
   lists reserve members after the active party. **Rejoin party** restores a
   reserve member with their possessions and live state. Drag a player
   character up or down to change the order; a gold line shows where it will
   stand. A fight stands the party in this order, the first half (rounded up)
   in the front rank ([PLACE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-place-1-2026-10-10-starting-positions-as-the-original-game-had-them)):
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
   while exploring and in a shop: the roster's portrait, a hit point bar beside
   it, the name with the Armor Class in the corner (`AC 3`), then race and
   class, weapon and armor. A fight's sidebar shows the same cards. Mousing over
   the portrait or the bar tells current and maximum HP and any conditions;
   over the rest of the card, the weapons in hand and the armor and shield worn
   in full. The list sizes its cards so four
   rows fit, room for six characters and two NPCs, and scrolls only when the
   window is too short for that (the user's request, 2026-11-08). The selected member's row has
   the roster's gold border: that member receives services (the buyer in a shop,
   who takes at a treasure), and the list scrolls to them. Clicking a row selects
   that member outside events; double-clicking it also opens the character sheet
   without leaving town, on any of these screens. During an active dialogue the
   sheet is read-only.
   The red bar reaches the top at full hit points and is empty at 0 or below.
   The status under the area map shows the selected member's name, hit points
   and item count on one line (#922). The line below it shows the party's gold
   (steel on Krynn); the Buck Rogers games show the member's **Personal
   credits** and the **Pooled credits** instead (#929).
   Down turns 180 degrees in place; Up steps forward and Left/Right turn 90 degrees.
6. In town, **Inventory** offers **Equip** and **Unequip** for the selected item,
   with the training penalty visible when selecting and equipping it. The party
   screen also offers **Equip selected**; for a D&D member under the Original
   rules the items are on the member's sheet there, to click. Equipping a second one-handed weapon asks
   which hand holds it ([Light attacks](FEATS-GUIDE.md#light-attacks)); otherwise equipping a weapon replaces the previous weapon atomically. Unequip existing
   armor before equipping its replacement. Invalid combinations leave equipment
   unchanged. Ready/Action previews immediately reflect the equipped weapon and
   shield for PCs and recruited NPCs, using the same [artwork mappings](../dev_tools/combat_sprite_catalog/README.md#docs-combat-body-assignments)
   as combat.
7. Finish a fight and return. HP, death state and spent resources persist.
   Reopening exploration resumes the town session at its previous position.

Use [Save game](CAMPAIGN-GUIDE.md#docs-saves) before closing the application to retain the campaign.
**Level up** beside an eligible name, under the roster or on the character's sheet opens [manual advancement](FEATS-GUIDE.md#docs-advancement).
The [Slums expedition](CAMPAIGN-GUIDE.md#expedition) opens its mapped encounters automatically.


<a id="party-carrying-capacity"></a>
### Carrying capacity

A character carries up to its Strength times 15 pounds, a Goliath (Powerful
Build) up to Strength times 30 ([CARRY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-carry-1-2026-11-05-carrying-capacity-by-weight)).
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
([ADVANCEMENT](FEATS-GUIDE.md#docs-advancement)), up to level 15. Original rewards require explicit mappings. Roster, shop,
equipment and script writes are locked during combat. When combat finishes,
editing resumes; no fresh HP or spell resources are granted on the next fight.
The module identity is in `srd5.cpp` (0.6.276 as of 2026-11-29), and the
internal combat checkpoint format (77) includes character recipes. Campaign
loading uses the supported outer save versions and rules module; changing a rules
version alone does not reject a campaign.
[Campaign file saves](CAMPAIGN-GUIDE.md#docs-saves) now retain the complete supported party and idle New Phlan state. Native `PartyState` checkpoints remain the in-session rollback mechanism. Pending dialogue/services and combat are not campaign save boundaries.


<a id="party-ecl-adapter"></a>
### ECL adapter

The town adapter now connects LOAD CHARACTER/store, WHO, FIND ITEM,
PARTYSTRENGTH, movement CHECKPARTY and explicitly profiled ADD NPC requests to
the shared party. WHO presents actual members. Empty slots read as empty.
Purchases charge the selected member and synchronize the VM on shop exit.
LOAD CHARACTER's temporary script cursor can scan every member without changing
the player's selection; WHO and the roster explicitly change that selection.
A script's member number counts the members in order, skipping empty
positions, as every original walks its party list (#930); in Pool of Radiance
the numbers past the last member go on to the staged monsters. A number past
them all names no one: the current character stays current (#932). Curse,
Gateway, Secret and Champions note the failed search, which the record's
status then reads as 0: once in Curse and Gateway, whose read clears the
note, and in Secret and Champions until a member is loaded or WHO is asked.
The note outlives the event, as in the originals, but not a save (#933).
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

Under the original rules an NPC who joins keeps the effects its record holds
(*Curse*'s Alias and Dragonbait, *Secret*'s Vala and Sir Deric, *Dark Queen*'s
elven knights), as every game's `LoadCreatureData` and the kit's `mon_load`
give them; an effect its race, class or worn gear gives already is not given
twice. An NPC who joined before 2026-12-22 is without them in its save.

DAMAGE under the original rules follows each game's `EclDamage` and
`EclInflictDamage`:

- A call on the whole party makes one roll before the saves, which everyone
  takes; *Secret* rolls for each member.
- A random target is any of the party, so a blow that finds a dead member is
  spent.
- In the games up to *Gateway* harm reaches a member who is down, and 10 more
  kill; *Secret* spares statues. *Treasures*, *Pools of Darkness* and *Dark
  Queen* pass over anyone out of play.
- *Gateway*'s dice operand with 80h strikes the current member in place of a
  random one (the fall at ECL2:2 0x88B4).

Under either rules a DAMAGE that leaves no one standing defeats the party, as
a lost fight does (every game's `partyDefeated`).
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
and the special hostile NPC 24 do not receive a synthetic profile. The current
host resolves the active monster bank and reads Original-rule NPCs from their
records; SRD NPCs use the supported conversion in `data/companions`. Missing
conversions fault rather than inventing a character. An eligible,
uninterrupted long rest advances campaign time by eight hours. The original
city-watch interruption grants no recovery. A temple heals, cures and raises
active members for its prices ([TEMPLE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services)). See
[service limits and checks](RECOVERY-GUIDE.md#recovery). A synthetic ADD NPC test establishes
ownership/recruitment without inventing conversions for original content.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#party).

<a id="phlan"></a>
## New Phlan

<a id="phlan-playing"></a>
### Playing

The commands and single-fighter fixture below describe the standalone Rolf/town
review scene. To play a persistent campaign with the player’s party, use the
[normal game launch](../README.md#play-the-game) and [campaign saves](#docs-saves).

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
- Accept a shopkeeper's offer, select merchandise, and press B or click Buy. The list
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
[First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)) and combat advances the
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
[`data/shops`](../dev_tools/shop_manager/README.md#data-shops-readme), which the Shop & Temple Manager edits:
its shopkeeper portrait, its stock and its prices. The records start from the
original merchandise lists, so shops of the same type sell the same items.
The arms shop at (9,13) has a second door at (8,13), into the same room, and
both doors open its record. The cluebook supplies shop types and locations,
not the shopkeepers' identities or appearances, so these portraits are original
character designs.

| Shop | Map position | `ITEM3.DAX` record | Stock entries | Portrait basename |
| --- | --- | ---: | ---: | --- |
| Arms and armor | (13,8) | 53 | 57 | `phlan-arms-13-08.png` |
| Arms and armor | (8,11) | 53 | 57 | `phlan-arms-08-11.png` |
| Arms and armor | (11,12) | 53 | 57 | `phlan-arms-11-12.png` |
| Arms and armor | (9,13), (8,13) | 53 | 57 | `phlan-arms-09-13.png` |
| General items | (15,8) | 54 | 18 | `phlan-general-15-08.png` |
| General items | (9,10) | 54 | 18 | `phlan-general-09-10.png` |
| General items | (12,10) | 54 | 18 | `phlan-general-12-10.png` |
| General items | (9,11) | 54 | 18 | `phlan-general-09-11.png` |
| General items | (11,11) | 54 | 18 | `phlan-general-11-11.png` |
| Silver items | (11,10) | 55 | 11 | `phlan-silver-11-10.png` |
| Silver items | (10,13) | 55 | 11 | `phlan-silver-10-13.png` |
| Jewelry | (8,10) | 52 | 11 | `phlan-jeweler-08-10.png` |

A general store's 18 entries are the original list's 7 and the 11 the game
adds (below). The arms shop records include ordinary arrows and quarrels.
The game filters those entries and the silver shops' ordinary ammunition.
The portrait files are under `asset-pack/portraits/NPCs/`; a record may
also name `shops/<file>`, a portrait made for the manager that it exports to
`asset-pack/portraits/shops/`, part of the new art download. The shopkeeper fills the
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
([the sale price](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-the-sale-price)), and Drop, anywhere outside a fight, throws it away
([SELL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-sell-1-2026-11-05-selling-and-dropping-items)). Under
the original rules a cursed item in the pack may be sold or dropped too, and only a readied one
is refused (`viewchar.pas`, `CheckItemAvail`); see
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

In the game, a bought item converts to SRD equipment by its original type, by
the numbers of the game it is sold in (`equipment_conversion`,
`item_conversion.cpp`). Since [#18](https://github.com/stdarg/OpenGoldBox/issues/18)
([SHOP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-shop-1-2026-10-02-shop-armor-and-unusable-stock))
every armor the arms shop sells converts by name: Padded, Studded Leather, Ring
Mail, Scale Mail, Splint Mail and Plate Mail (Silver Plate Mail too). SRD 5.2.1
has no Banded Mail, so it becomes Splint, the SRD heavy armor with the same
AD&D AC 4. Magic and cursed items convert with their enchantment or curse
([magic items](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)).

Each general store sells the original's Flask of Oil, which converts to SRD
Oil, and items its record adds from the SRD's adventuring gear: Torches (ten
for 1 gp, as prices are whole gold), a Vial of Acid (25 gp), a Flask of
Alchemist's Fire (50 gp) and Magic Ink of levels 1 to 8 (1,000 gp a level); see
[GEAR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-gear-1-2026-10-08-fire-and-acid-for-every-party).
Every starting kit also carries a Torch.

Stock with no conversion (jewelry, holy symbols, mirrors, holy water) is
still for sale, and its entry reads "{item} / {price} gp / cannot be equipped"
before anything is spent. It keeps its original record, as treasure does.
`opengold_expedition_tests` checks the conversions, a Cleric buying and wearing
Scale Mail, and, with original files, that the whole arms shop converts.
`opengold_godot_shop_disclosure` opens the jeweler in the game in English and
Spanish and reads the marked list. `opengold_srd_item_catalog_tests` checks
every item of every installed game the SRD rules play.

<a id="phlan-equipment-conversion-older-saves"></a>
**Older saves.** Until 2026-12-23 every game's items converted by Pool of
Radiance's numbers, so a save of Secret of the Silver Blades kept its Long Sword
as a halberd. When a save under the SRD rules loads, an item whose definition is
what that reading gave its record (`earlier_conversion`) becomes what its own
game makes of it. It keeps what is left of its charges, gains the charges the
old reading did not count, and stays identified or not. A readied item goes to
the pack when it now belongs in another place, such as a Shield that was held as
a sword, or can no longer be held beside the rest. An item with any other
definition than its record's is refused, as before. The save's layout and
version did not change.

HEAD3/BODY3 records provide 88 x 40 heads and 88 x 48 bodies, combined according
to the script's portrait selection. PIC3 and SPRIT3 supply supported pictures
and encounter sprites. All images and items load from the user's installation;
none of the original bytes, pictures or text are bundled in this repository.

Mapped registers and shop/treasure dispatch were cross-checked with the
[PC 1.3 technical analysis](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869),
then exercised against the installed ECL and item records. Dialogue, stock
counts and item prices are taken from those records, not copied from the guide.


### Ammunition in Original Rules

OpenGoldBox deliberately departs from the original ammunition rules across
its fantasy campaigns. Bows, crossbows, and slings fire ordinary shots without
requiring ammunition in inventory. Ordinary ammunition is absent from shops
and rewards and is removed when loading or importing old saves. Enchanted
ammunition still appears where the campaign provides it. A launcher uses its
compatible equipped stack until those shots run out, then fires ordinary
shots. In *Pools of Darkness*, the blessed bolts found in Myth Drannor can
slay rakshasas.
Thrown weapons such as darts and javelins still come from inventory. Buck
Rogers uses its own firearm and ship ammunition rules.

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
a [deviation](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md#money) from the original's purse per character).
Every member a script reads shows the party purse, and every payment comes from
it.

Prices, loot, and shared purse totals appear in gold pieces. Krynn uses steel,
and Buck Rogers uses credits. Each campaign keeps its own exchange rates.
For example, in Pool of Radiance one platinum piece is worth 5 GP under
Original Rules and 10 GP under SRD rules.

- The script sees the value of the party's purse in each coin cell at the
  current exchange rates, up to 65,535 of each denomination. This keeps the
  original payment checks working, including with coins held in older saves.
- When the script stores the character, the engine combines the changes to
  its coin fields into one transaction. Receipts round up and charges round
  down to the nearest whole gold piece. The script then sees the settled
  purse. Shops use the quoted amount when they charge or credit the purse.
- Gems and jewelry (cells `6BC5`, `6BC7`) are not coins and are never converted.
  The script's change to them is applied to the purse.
- A charge exceeding the purse's value rolls back the event. Successful
  charges appear under the script text, for example “The party pays 10 gp.”
- A script that only reads the purse leaves its contents intact.

Shops, temples, training halls and other services charge the shared purse.
Older saves can hold other coins. The game spends them at the campaign's
exchange rates when there is insufficient gold. Transfers into and out of a
vault preserve the full value of the deposited coins. The selected buyer
receives the purchased item.
Native coverage: `tests/expedition_tests.cpp` (exchange rules, one charge across
repeated reads, and the installed inn route: decline, refusal, payment, rest).


<a id="phlan-fights-in-new-phlan"></a>
### Fights in New Phlan

New Phlan's own fights use its `MON3CHA` records, converted in
[`conversions.json`](../dev_tools/combat_sprite_catalog/README.md#data-encounters-readme) (user's decision, 2026-11-04,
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
| Tavern gambling brawl | 45 | 1st level thief | `kovel-thief` |
| | 51 | 6th level thief | `kovel-master-thief` |
| Tavern gambling brawl and City Hall | 54 | Corporal | `zhent-corporal` |

The tavern's brawl draws from records 40, 45, 54, 53, 41 and 51 in the table at
`0xB622` in `ECL3.DAX` script 0. The thieves reuse Kovel Mansion's conversions,
and the corporal reuses the Zhentil outpost's conversion. City Hall's script 8
shares the New Phlan map and can also load the corporal.

As every scripted fight, each is sized to the party. After the watch's fight
the city's temples and shops refuse the party all service, and the watch hunts
it in the streets (`opengold_expedition_tests` `city_watch_fight`).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#phlan).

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
| `WALLDEF3.DAX:0` and `8X8D` resources | All fifteen Phlan appearances, ten stored perspectives each; see [wall-art mapping](PROJECT-REFERENCE.md#docs-phlan-wall-art). |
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
[map findings](PROJECT-REFERENCE.md#docs-maps), [NPC art evidence](PROJECT-REFERENCE.md#docs-npc-art-identification), and the
[published PC 1.3 ECL reference](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869).

After the tour, ordinary doors permit movement and original location events
run. Solid walls, locked doors and the town boundary remain blocking. State
persists through movement and building visits. In the game this view also saves
and loads, travels beyond New Phlan and runs combat; the whole campaign plays
through it ([whole-map audit](PROJECT-REFERENCE.md#docs-audits-whole-map)).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#rolf).

<a id="expedition"></a>
## Exploration and encounter conversion

The shared campaign can leave New Phlan through the western gate, enter the
original Slums map, resolve supported roaming encounters and the four-orc paper
encounter, and return through the same gate. Script-requested combat opens
automatically. Victory resumes the waiting script and exploration; defeat opens
the saved-game reload / Exit to OS screen.

The arena uses the verified 50 by 25 dungeon geometry and original DUNGCOM tiles
described in [Original dungeon combat geometry](PROJECT-REFERENCE.md#docs-combat-geometry). The later titles draw
their indoor fields with their own DUNGCOM tiles, as each one's
`LoadCombatTileSet` loads them (#913): record 1's first 25 (*Secret*'s 30),
with RANDCOM's first frames drawing *Curse*'s, *Gateway*'s and *Champions*'
rough floor; *Pools of Darkness* the 256-color record numbered as the area's
first wall set; *Treasures* the record its script names in cell 52h when the
fight begins (the original's `combatWallSet`), which every area script sets
on entry and a few change as the party moves, or the first wall set's when
the cell is 0.
*Death Knights* never loads the tiles of its rough floor (38 and 39), which
are drawn as plain colored squares. The party and the enemies
start where the original engine put them ([PLACE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-place-1-2026-10-10-starting-positions-as-the-original-game-had-them)):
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
to the party's XP budget as the [encounter size](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) decision
describes, the four-orc search included.

**Decision (2026-09-30, issue #14): AD&D-equivalent encounter sizing.** Roaming
group sizes come from the original PARTY STRENGTH, which is fed what an
equivalent AD&D character would have (class THAC0 by level, worn armor AC,
current HP, spellcaster levels) instead of converted SRD bonuses; see
[party strength](CAMPAIGN-GUIDE.md#party). Six level-two fighters in chain and shield now meet
eight goblins and four leaders where the SRD-bonus conversion produced sixteen
and four. Group counts start from the original script and are then scaled back to the XP
budget.

When an encounter has distance art, its far and middle sprites each appear for
500 ms, then the near sprite holds for one second. A roaming surprise in the
Slums shows its message during that approach and opens the animated close-up
automatically. The close-up loops until a fresh keypress starts combat. Some
encounters, such as those in Gateway that ship without distance art, proceed to
their available close-up or choices. See
[close-up animations](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/graphics-format.md#close-up-animations).

The pre-combat menu offers Fight, Wait, Flee and Advance with the script's
response table; once the monsters are adjacent, Parley replaces Advance. The
party's leader parleys ([LEADER-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-leader-1-2026-10-08-a-party-leader-speaks-for-the-party)),
and a meeting that ends without a fight says so. A successful Flee lets the
script move the party, as the original's wild flight does. A parley that goes well
enough reaches the Slums script's other outcomes, each tested: a toll (Pay
enough and the monsters take half the party's coins, too little and they
attack; Surrender costs every coin and moves the party; Run escapes when the
party is as fast as the monsters) or an order to leave (Leave ends the meeting,
Stay or Fight starts one). The best outcome, the leader's advice, needs a
reaction total over 95: Charisma 19 or more with an Abusive parley. Pre-combat escape is separate from fleeing during combat, which follows the
original: move a member off the field's edge
([FLEE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did)). As in the original, a Ranger in the party lowers
the party's chance of being surprised. Surprise rolls share the checkpointed ECL random stream; the resulting
surprise uses initiative disadvantage in the selected SRD module. Original
movement thresholds use the explicit conversion 30 modern feet = 12 original
movement units for the menu's escape check.

Coin denominations and carried items are taken from the defeated original
records. The four-orc group carries 96 silver and one magic item from record 13.
The item's original bytes and provenance are retained; no unsupported magic
effect is invented. Script suppression of monster item drops is honored.

Loot from won battles and exploration caches shows coins, gems, jewelry, and
equipment. **Take** or Enter collects the selected entry. **Take All** divides
what fits among the party. Coins always go to the shared party purse, even when
the selected character's pack is full. Gems go into the party's unappraised
gem funds and can still pay scripted gem fees. Jewelry goes into the receiving
character's inventory. Appraisal also accepts jewelry held in the shared
purse by older saves. The appraised value
stays with the piece if kept and is the price paid at sale.

Leave asks for confirmation while any entries remain. Anything left behind is
lost. Saving at the post-battle Loot screen preserves its uncollected entries.
A full purse leaves a coin entry available until it is collected or left behind.

The whole campaign is now playable; see the [whole-map audit](PROJECT-REFERENCE.md#docs-audits-whole-map).
Unsupported paths retain explicit diagnostics and event rollback.
Combat is prepared before switching screens. If the rules, encounter, or art
cannot initialize, exploration keeps its view and rolls the event back with a
diagnostic. Acknowledge the message to continue or return to the party. The current
combat rules accept all twelve classes with their class features through level
15; see [advancement](FEATS-GUIDE.md#docs-advancement) and each class's page.
A rejected training fight keeps the party screen
open so the party can be edited and retried.

Leaving the Slums through a west doorway enters Kuto's Well (`ECL8:29`, maps
`GEO8:29` and `GEO8:32`). Its fights, camping, the catacombs' arrow volleys,
Norris the Gray's band (fought or surrendered to), his treasure and the hideout
are supported, and so are the finds that need the original Search mode (the
Search toggle or Look); see the [Kuto's Well audit](PROJECT-REFERENCE.md#docs-audits-kutos-well).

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

In CTest, `opengold_expedition_fixtures` plays the route's first steps once
with the shop, hall, west gate, Ohlo, Slums and town service fixture variables
all set, into `expedition-fixtures` in the build tree, and stops when the last
of them is written. The Godot checks that load those saves (shop disclosure,
town services, training hall, area crossing, Ohlo's save route, the Slums
encounter, weapon sets and the UI audit) require it and read them from there.
Each once played the route itself, about 80 seconds on a debug build, while
holding the Godot project that every Godot check waits on.

The saves of the other maps' events need the whole route. In the game's build
`opengold_expedition_tests` writes them as it plays, into `area-fixtures`
(`tests/expedition_route.cmake`), so the suite plays the whole route once; the
`opengold_godot_area_events_*` checks require it.

The three Krynn earned endings share a party through their winner
saves. Their files in `tests/fight-records` store the starting seed,
chosen try and score for each fight. Each test still plays every
chosen fight and checks the result. A fight that no longer replays as
recorded fails its test until the record is renewed (the project
reference, Fight records). Dark Queen uses the registered
Easy setting. Other difficulty overrides bypass replay.

The Slums event saves have their own setup, `opengold_slums_event_fixtures`,
in `slums-fixtures/slums-events`. The four `opengold_godot_slums_events_`
checks each take one residue of the sorted file index modulo four. Each
has its own user directory. `opengold_slums_event_resave` checks every one
of those saves byte for byte while the expedition visits the other maps.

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
([GEAR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-gear-1-2026-10-08-fire-and-acid-for-every-party))
the troll regenerates faster than the fighters can hurt it. With 2 Oil and 2
Alchemist's Fire each, as the [campaign simulator](../dev_tools/ai_lab/README.md#docs-campaign-sim) carries
(their packs emptied of loot to make room), the same party won it 17 times in
30 at level two and 30 in 30 at four.

Locked doors offer the original Bash, Pick (with a Rogue) and Exit, and Ohlo's potion delivery is
supported from commission to reward; see [Original quests](CAMPAIGN-GUIDE.md#docs-quests). The installed
test plays it end to end.

Camping in the Slums follows the original script's interruption profile:
plain streets are checked for wandering monsters, and special-event cells are
safe; see [camp interruptions](RECOVERY-GUIDE.md#recovery-original-campaign-mappings). The
installed test camps on a Slums street until monsters attack, wins the fight
and rests again, in both the original process and a fresh process after a
reload. Other district transitions are outside this first expedition. The
first-room victory and required route encounters are the acceptance target.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#expedition).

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
ABI; a new game's first question picks the original rules or SRD 5.2.1
([The new game's rules](#docs-configuration-new-game-rules)). A new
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
are handled according to [current save migration](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration). Campaign saves do not contain paused combat queues.
The Versatile grip is not stored: it follows the other hand at attack time
([AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging)).
See [equipment](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/PARTY.md#versatile-grip) for the seven supported Versatile weapons.

Profiles (PC44) store the background ID and acquired feature/feat grants after the gear list. Each
records a stable rules ID, source ID, acquisition level and named choices.
The rules validate entitlements, prerequisites, duplicates and ability choices
before deriving combat effects. See [advancement](FEATS-GUIDE.md#docs-advancement).

The ledger also records skill, tool, Expertise and language sources. Its
training choices and entitlements are validated before combat. Campaign saves persist
the selected choice groups.
See [training support](FEATS-GUIDE.md#docs-training) for the Rogue/Criminal package and limits.

SRD13 vital continuations preserve spent Hit Dice and the existing resource/effect
state; [rest resources](RECOVERY-GUIDE.md#rest-resources) describes the rules APIs and campaign
rest transactions. Campaign saves persist completed Short Rest spending
sessions. The game provides the player-facing rest controls (#192).
Vital state also preserves death-save and Stable-recovery clocks at zero HP. See
[recovery clocks](RECOVERY-GUIDE.md#docs-recovery-clocks) for combat support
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
- [Manual advancement](FEATS-GUIDE.md#docs-advancement) supports every class to level 15
  after explicit confirmation. XP alone does not change the level. Supported
  feats, spells, HP and slots persist together. [Recovery](RECOVERY-GUIDE.md#recovery) restores
  supported resources after eligible eight-hour rests; repeated rests require
  a 16-hour wait. Stable reward IDs survive scene recreation and saves.
- A temple's services are atomic: each casts its SRD spell on an active member
  it would help and charges the party's coins, or changes nothing
  ([TEMPLE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services)).

The fixed profiles are intentionally limited to levels 1–4 and ordinary Medium-sized
ground combatants. Created campaign profiles support levels 1–15.
Standalone party profiles are authored combat fixtures, not finished
character sheets. The orc conversion is authored for this demo; its AC/HP are
not an automatic conversion of original AD&D values.

Partial cover is cut
([COVER-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cover-1-2026-10-14-no-half-or-three-quarters-cover)). Creatures fill the
squares their original art fills
([FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)):
a troll two, one above the other. Concentration spells
([Concentration implementation](SPELLCASTING-GUIDE.md#docs-concentration)), split-target Magic Missile and Scorching
Ray, and the spells and conditions in the [SRD coverage ledger](RECOVERY-GUIDE.md#docs-srd-coverage)
are implemented; that ledger, not this list, is the full account. Weapon mastery, typed damage and resistance, and
Prone are implemented; grappling was dropped
([SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features)). The shared campaign now includes named saves,
surprise initiative disadvantage, original dungeon geometry and bounded original
loot; see [the expedition adapter](CAMPAIGN-GUIDE.md#expedition) and [campaign saves](CAMPAIGN-GUIDE.md#docs-saves).
A monster dies at 0 Hit Points unless it regenerates. Attacks and healing may
target any creature, a party member or one at 0 Hit Points included
([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)). Allied transit and diagonal geometry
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

Pool of Radiance draws its Goblin Leader with a long bow as the swordsman its
other leader is. `bow_pose_art.cpp` draws the bow poses the original lacks over
that icon: ready with an arrow nocked, and the shot with the arrow gone. They
need no asset pack, and a leader shows them while the bow is in its hand.

The actual fight result resumes the waiting COMBAT request and clears its
documented scratch fields. With the current fixture and seed, victory leaves
`4ACA=255`, `4ABB=1`, and `6DC8=4`. A second visit does not start another fight.
This verifies the original event state in memory, not campaign persistence or
post-combat treasure. Unknown service contexts fail rather than being simulated.

See [manual advancement](FEATS-GUIDE.md#docs-advancement) for confirmed level-up choices, supported
feats, Healing Word, Scorching Ray and level-two upcasting.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#rules).

<a id="rolf-welcome"></a>
## Tour presentation

The native tour uses original ECL dialogue, sprite requests and a shared session snapshot for the first-person and map views. Movement is locked during the tour. Current launch instructions are in [the developer reference](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVELOPER-REFERENCE.md#reference-demos); [Godot themes](PROJECT-REFERENCE.md#docs-ui_godot_themes) describes current layout conventions. The earlier 960×720 design and removed HTML mockup are historical.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#rolf-welcome).

## Consolidated topics

- [First-run setup and configuration](#docs-configuration)
- [Games, support and data locations](#docs-games)
- [Keyboard shortcuts](#docs-keyboard)
- [The original rules](#docs-original-rules)
- [Original quests](#docs-quests)
- [Campaign saves](#docs-saves)


<a id="docs-configuration"></a>
## First-run setup and configuration

The packaged game saves `settings.cfg` in the player's user data folder, beside
the campaign saves: `%APPDATA%\OpenGold\settings.cfg` on
Windows and `~/Library/Application Support/OpenGold/settings.cfg` on macOS and
`~/.local/share/OpenGold/settings.cfg` on Linux. The game's own folder can be read-only. A `settings.cfg` left beside
`opengoldbox.exe` by an earlier build is no longer read; the first launch asks for
the language and the game folder again.

Earlier builds used Godot's `app_userdata` folder: `%APPDATA%\Godot\app_userdata\OpenGold`,
`~/Library/Application Support/Godot/app_userdata/OpenGold` and
`~/.local/share/godot/app_userdata/OpenGold`. At startup the game moves that
folder's settings, saves and other files into the new one, keeping any file
the new folder already has, and removes the old folder once it is empty.

```ini
[game]
path="D:/Games/POOLRAD/GAME/POOLRAD"
difficulty="normal"

[games]
CURSE="D:/Games/CURSE"

[interface]
language="es"
text_size=100

[combat]
combat_zoom=100
combat_speed=1
encounter_challenge=33
keep_quick="off"

[exploration]
always_show_position="on"

[monsters]
legendary="hard"

[original_shops]
POOLRAD="on"

[gateway_money]
TREASURE="off"

[darkness_gazes]
DARKNESS="off"

[mines_stay_safe]
SECRET="off"

[ghouls_spare_elves]
GATEWAY="off"

[stone_golem_plus_two]
GATEWAY="off"

[command_every_round]
buck-rogers-countdown-to-doomsday="off"

[empty_helm_dodges]
buck-rogers-countdown-to-doomsday="off"

[boarding_fuel]
buck-rogers-countdown-to-doomsday="on"

[direct_flight]
buck-rogers-countdown-to-doomsday="on"

[course_flown]
buck-rogers-countdown-to-doomsday="off"

[original_movement]
CURSE="on"

[ring_spells]
CURSE="on"

[npc_gifts]
CURSE="off"

[win_training]
CURSE="on"

[step_time]
CURSE=60

[search_step_time]
CURSE=600

[party_spell_ai]
death_limit=5
hurt_share=50
hurt_chance=50
fight_end_chance=75
party_weight=2.0

[ship_picture_shrinks]
buck-rogers-countdown-to-doomsday="on"

[design_difficulty]
UA="both"

[art]
directory="/Users/you/OpenGoldBox-new-art"
walls="new"
combat="new"
portraits="new"

[gear]
auto_equip="on"
unidentified_magic="skip"

[sound]
effects=100
music=100
```

Use the actual folder containing `START.EXE`, `ITEMS`, and the original `.DAX`
archives, not the Steam launcher directory. Store an absolute folder path.
The supported language codes are `en`, `es` and `fr`.

After the language, the startup menu offers Continue, Pick game, Options and
Exit to desktop; Pick game shows a button for each game. Choosing a game asks
for its folder the first time:
`[game] path` holds *Pool of Radiance*'s, and `[games]` the others' by their
folder name (`CURSE` for *Curse of the Azure Bonds*, `SECRET` for *Secret of the
Silver Blades*, `GATEWAY` for *Gateway to the Savage Frontier*, `DARKNESS` for
*Pools of Darkness*, `TREASURE` for *Treasures of the Savage Frontier*, `COK`,
`DKK` and `DQK` for the Krynn games, `buck-rogers-countdown-to-doomsday` and
`buck-rogers-matrix-cubed` for the Buck Rogers games). A game
whose folder is not saved, or whose saved folder no longer holds its files, is
looked for by its files, whatever its folder's name: in the folders
`OPENGOLD_GAME_DIR` and `OPENGOLD_GOLDBOX_DIR` name and the three levels of
folders below them, then upward from the game's own folder to the home folder
([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)). When it is found, the game
shows the folder and asks whether to use it: **Use this folder** saves it, so
the question comes once; **Choose another folder** opens the folder dialog for
the player to pick one, which is saved. When it is not found, the folder
dialog opens. Loading another game's save in play asks the same way before
that game plays; going back returns to the load screen. Bringing characters
in from an earlier game's save asks the same way before the save is read;
going back returns to the import. A party still takes its portraits and combat
art from *Pool of Radiance*'s files, so choosing another game asks for that
folder too when it is not set ([Games, support and data locations](CAMPAIGN-GUIDE.md#docs-games)). `--game=` with a game's folder name (`--game=POOLRAD`, `--game=CURSE`, `--game=COK` and so on)
on the command line picks the game without the menu, as the packaged game's own checks
do ([Command-line options](#docs-configuration-command-line-options)).

<a id="docs-configuration-new-game-rules"></a>
A game's menu offers Continue, Load game, Options, Play with default party,
Create new party, Main menu and Exit to desktop. **Play with default party**
and **Create new party** first open the New game window, which asks two
things:

- **Rules.** *The original rules (Pool of Radiance)*, AD&D 1st edition as the
  original games had it, is selected first. *SRD 5.2.1*, the fifth edition's
  System Reference Document with the original's adventures, must be chosen.
  *Unlimited Adventures*, both Buck Rogers games and *The Dark Queen of Krynn*
  play only by the original rules, so SRD 5.2.1 cannot be chosen there: the
  SRD does not supply their own monsters and character records.
- **Aging,** shown only under the original rules:
  - **As the original**, the default: the starting age changes the scores
    once.
  - **Off**: age never changes the scores.
  - **AD&D**: the scores change again as the characters grow older.

**Begin** starts the game, which keeps the answer in its saves. Escape or
closing the window goes back to the game's menu. `--rules=` answers the
question without the window.

`--sting` turns on *Pool of Radiance*'s STING commands under the original
rules, as `START STING` did in DOS
([Easter eggs](EASTER_EGGS.md#hidden-commands-and-development-leftovers)):
**J** at a training hall's menu answers "I Understand, master..." and, for
the rest of that visit, trains each member for nothing, whatever its state,
experience or class; **Alt+X** on a member's turn in a fight says "The Gods
intervene!", and every enemy drops dead. Without `--sting`, `--game=POOLRAD`
included, neither key does anything. Nothing of it goes into a save: a game
launched again without it, or a save loaded there, plays as usual, though the
levels STING trained stay. The `opengold_godot_sting` check presses both keys
in games launched with `--sting --game=POOLRAD`, with nothing, and with
`--game=POOLRAD` alone, each loading its hall from a save.

*Unlimited Adventures*' folder (`[games] UA`) is the construction kit's, the
one holding `CKIT.EXE` and `DISK1` to `DISK3`. Choosing it then asks each time
for the design to play, a folder the kit names `NAME.DSN`, offering the last
one, which `[games] UA_DESIGN` keeps; `--game=UA` plays that one without
asking ([games/ua.md](PROJECT-REFERENCE.md#docs-games-ua), From the startup menu).

`difficulty` is one of `easy`, `normal`, `hard`, `nightmare` and `infernal`,
easiest first; the default, also used for an unknown value, is `normal`. The
Buck Rogers games add `novice`, below `easy`, and show the levels under
their own names: Novice, Cadet, Trooper, Veteran, Ace and Admiral
([The Buck Rogers games](PROJECT-REFERENCE.md#docs-buck-rogers), Difficulty). Any other game plays `novice`
as `easy`. On
`hard` and above monsters use the potions, wands and scrolls they carry. Each level
also sets how many monsters a fight has and how strong they are ([DIFF-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-diff-2-2026-11-02-each-level-changes-the-fights-not-only-the-tactics)). The
game reads it when exploration starts or a save is loaded, and new settings
files receive the default. See
[DIFF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-diff-1-2026-10-21-difficulty-and-monsters-that-use-their-items).

The in-game menu's **Options** screen (Escape) sets these settings and writes
them at once: under Gameplay `difficulty`, `encounter_challenge`, the
`[gear]` section, `keep_quick`, `combat_speed`, `always_show_position`, `[original_shops]`, `[gateway_money]`, `[darkness_gazes]`, `[original_movement]`, `[ring_spells]`, `[npc_gifts]`, `[win_training]`, `[step_time]`, `[search_step_time]`, `[mines_stay_safe]`, `[ghouls_spare_elves]`, `[stone_golem_plus_two]`, the ship-combat
and solar-map options, `[design_difficulty]` and the `[monsters]` section below; under Interface `language`, which takes effect the
next time the game starts, `text_size` and `units`, which take effect at once,
`combat_zoom`, read when a fight opens, the
`[art]` section below, which takes effect at once, and `[sound]`.

`[interface] text_size` is the Text size choice, on the Options screen
(Interface) and in the first-run language dialog: the size of the game's
text, in percent, 100 to 200 in steps of 25. `100`, the default, is also
used for any other value. A change applies at once.

**Options → Interface → Units** sets `[interface] units` for every game.
`automatic` (the default) uses your system region and shows the resulting
choice in the menu. Without a region, English defaults to imperial and
Spanish and French to metric. Pick `imperial` for feet and pounds or
`metric` for metres and kilograms. Converted values round to one decimal
place. A 30-foot speed reads 9.1 m and a +35 lb allowance reads +15.9 kg.
Rules, saved values, grid squares, coin counts and original campaign
dialogue stay the same.

`[sound]` holds the Options screen's two volume sliders (Interface), the same
for every game: `effects` for the games' sound effects (a fight's sounds, the
storm's thunder, footsteps, a title's sound) and `music` for a title's music.
Each is a percentage, 0 (silent) to 100, the default, which is the loudness
the games always played at. A change applies at once to the sounds of the
exploration screen and a fight; the startup menu's title sounds and music take
it the next time they start.

`[art]` chooses between the new art and the original game's (#274): `walls`
for the walls and animated close-ups of the 3D view, `combat` for the creatures in a fight (monsters
and Wild Shape's and summoned forms; party members keep theirs), `portraits`
for the characters' portraits (`original` shows their original head-and-body
portraits). Each is `new` or `original`; the default, also used for any other value, is `new`, and new
settings files receive it. The Options screen's 3D view art, Combat art and
Portraits switch them, redrawing the view or the fight on screen at once. With `new`,
any piece of new art the game cannot load (a wall look, a close-up, a
creature, or the party's combat looks) shows the original art it replaces,
and the game's log names the file it could not load.

Use **Options → Interface → Manage asset packs** to download optional
[asset packs](https://github.com/stdarg/OpenGoldBox-Packs/releases) or add a
local ZIP or folder. Priority 1 wins for each complete replacement. If a
file is missing or damaged, the next usable provider wins. Each game's
enabled and disabled lists live in `user://asset-packs/<game-folder>.json`.
Until a game has a profile, its list uses the legacy `directory` folder.
`OPENGOLD_NEW_ART_DIR` overrides both for tools and tests. Back applies
changes to the active game. Finish the current fight or event before
changing packs. A download or installation carries on when you leave the
screen, and starts again by itself the next time the game starts if the game
was closed first; **Cancel** on the screen ends it. **Uninstall** in
**Load order** deletes a pack the game installed. See the [pack guide](../dev_tools/replacement_art_creator/README.md#asset-pack-readme)
for offline use, credits and publishing, and [how asset packs work](ASSET-PACKS.md)
for the details.

`[gear]` is auto-equip ([EQUIP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-equip-1-2026-11-05-auto-equip-better-gear)):
`auto_equip` is `on` or `off`, and `unidentified_magic` is `skip`, which
leaves an unidentified magic item in the pack, or `equip`. The defaults, also
used for any other value, are `on` and `skip`. The Options screen shows
"Do not equip unidentified magic items" only while auto-equip is on; both take
effect when the menu closes, for the next item a character gains.

`keep_quick` is the Options screen's Keep Quick after a fight. `off`, the
default, also used for any other value, returns every character on Quick to
the player when a fight ends, win, lose or flee; `on` keeps them on Quick for
the next fight, as the original did. The combat screen reads it when a fight
starts.

`combat_speed` is the Options screen's Combat speed, the original's game
speed: 0 to 9, 0 fastest. A fight waits that many times 0.65 seconds after
each action of a monster, an ally or a character on Quick. At 0 there is no
extra delay between actions. `1`, the default and the original's, also used
for any value that is not a number; a number outside 0 to 9 is taken as the
nearest end. The combat screen reads it when a fight opens.

`ai_movement_pause_ms` is the Gameplay option **AI movement pause (ms)**.
Enemies and party members on Quick move along their resolved routes one
square at a time. The pause defaults to 150 ms and accepts 0 to 2000 ms.
Set it to 0 for instant movement.

`[exploration] always_show_position` controls **Always show the position** in
Gameplay options. The default, `on`, keeps the minimap and party coordinates
visible in places such as the Old Rope Guild. Choosing `off` applies the
current area's visibility restrictions. The choice takes effect when the menu
closes and is saved for the next launch.

### Paladins in Pool of Radiance

`[pool_of_radiance] enable_paladins` controls **Enable Paladins in Pool of
Radiance** under Original Rules. It defaults to `on`. This is an OpenGoldBox
departure from the 1988 game. Choosing `off` removes the class from new
character creation. Paladins already in a save can still play and train.

The [First Edition Player’s Handbook](https://drduick.com/D%26D/books/ADnD_Players_Handbook.pdf#page=25)
defines the class. A Paladin is a lawful-good human with minimum Strength 12,
Intelligence 9, Wisdom 13, Constitution 9, and Charisma 17. Strength and Wisdom
of at least 16 grant 10% extra XP. Paladins use fighter equipment and attack
tables with a +2 saving throw bonus. They use d10 Hit Dice through level 9, then
gain 3 HP per level. The regular melee rate rises from one attack per round to
three every two rounds at level 7 and two each round at level 13.

In combat, Detect Evil examines a visible creature within 60 feet without
spending an attack. The 10-foot Protection from Evil aura reduces evil
creatures’ attack rolls by 2 and improves saves against them by 2. A Paladin
is immune to disease and can turn undead as a cleric two levels lower starting
at level 3. Outside combat, **Cast** offers Lay on Hands once a day for 2 HP per
level and Cure Disease once a week at levels 1–5, twice at levels 6–10, with
one more weekly use every five levels. Daily and weekly limits use elapsed
campaign time and survive a save and reload.

New Phlan’s fighter hall uses Paladin XP thresholds. Pool caps the class at
level 8, reached at 175,001 XP. The shared class progression includes its
first cleric slot at level 9 and its last slot increase at level 20. Spell
slots beyond Pool’s cap therefore take effect in compatible campaigns where
the class may reach those levels.

Pool has no special warhorse, holy sword dispelling field, or automatic
followers for this class. The game uses its existing creature targeting and
Protection from Evil mechanics. Tabletop campaign obligations such as a
personal tithe, charitable donations, retained magic item and wealth limits,
company alignment restrictions, and penance are left to roleplay. The party
uses the same pooled funds and inventory system for all classes.

`[original_shops]` is the Options screen's Original shops, one key per game,
named by its folder (`POOLRAD`). `on`, the default, also used for any value
but `off`, keeps the game's shops as they were in the original: the original's
items at their records' values. `off` lets the game's modified shops sell:
Pool of Radiance's New Phlan adds the Rogue's Shop, behind its secret door,
and OpenGoldBox's gear (magic ink, the rogue's kits and poisons) at
OpenGoldBox's prices. Only Pool of Radiance has modified shops so far. It is
read when a game starts or loads.

`[gateway_money] TREASURE` is the Options screen's Gateway's money, shown for
every game but the Buck Rogers games. It decides what money a character
brought from *Gateway to the Savage Frontier* into *Treasures of the Savage
Frontier* has. `off`, the default, also used for any value but `on`, leaves
its money behind: it starts with *Treasures*' 200 platinum. `on` lets it keep
its share of the party's platinum, gems and jewelry, as the original does. It
is read as a character is brought across.

`[darkness_gazes] DARKNESS` is the Options screen's Darkness's gazes
(the user, 2026-11-15). *Pools of Darkness*'s paralyzing gaze (its effect
114, the gaze spider's) and charming gaze (its 124, the vampires') have
handlers its original registers but no fight runs. `on` plays them as those
handlers describe: the paralyzing gaze holds its target for 10 rounds unless
it saves against paralysis at +3, and the charming gaze casts Charm Person.
`off`, the default, also used for any value but `on`, leaves them doing
nothing, as in the original. The combat screen reads it when a fight
starts.

`[mines_stay_safe] SECRET` is the Options screen's Secret's mines (the user,
2026-12-01). *Secret of the Silver Blades*' mines, and the Temple of Tyr
below them, are safe once Eldamar's soul is freed, but the mayor's thanks
leave its cell at a value their scripts do not know, so they turn dangerous
again ([games/secret.md](PROJECT-REFERENCE.md#docs-games-secret), The ending). `off`, the default,
also used for any value but `on`, plays that, as the original. `on` keeps
them safe, as the cluebook says. It takes effect at the party's next step.

`[ghouls_spare_elves] GATEWAY` is the Options screen's Gateway's ghouls (the
user, 2026-12-02). *Gateway to the Savage Frontier*'s ghoul paralyzes with
the hit its giant snake has (its effect 67), elves too. `off`, the default,
also used for any value but `on`, plays that, as the original. `on` spares
elves the ghoul's touch, the AD&D 2nd edition rule; half-elves and the giant
snake's bite are as they were. Only *Gateway* has it: *Pool of Radiance*'s
ghouls spare elves already, as do the Krynn games' and the kit's, *Curse*
has no ghouls, and *Secret*'s and the 256-color games' paralyzing touches
are effects of their own. The combat screen reads it when a fight starts
(`rules::RulesModule::spare_elves_from_ghouls`).

`[stone_golem_plus_two] GATEWAY` is the Options screen's Gateway's stone golem
(the user, 2026-12-02). *Gateway*'s stone golem record takes harm from any
magic weapon (its effect 119, as its margoyle). `off`, the default, also used
for any value but `on`, plays that, as the original. `on` lets only a weapon
of +2 or better harm it, as the cluebook describes it; it gains no proof
against spells. The combat screen reads it when a fight starts
(`rules::RulesModule::harm_stone_golem_only_by_plus_two`).

The vaults have no setting (the user, 2026-12-02: vaults only as the
originals have them). Each is kept as its original keeps it
([games/secret.md](PROJECT-REFERENCE.md#docs-games-secret), The vault): *Secret of the Silver
Blades*' one vault for all its saved games in `vaults/SECRET.vault` in the
user's folder, written as the party leaves the vault, and read as a vault
opens; *Gateway*'s, *Pools of Darkness*', *Treasures*', *Death Knights*' and
*The Dark Queen*'s a vault with each saved game, in the save. A vault file is
written in the save version's format; one of another version, or damaged,
is not opened. An older `settings.cfg`'s `[vaults]` section is ignored.

The ship-combat options are the Buck Rogers games' (the user, 2026-11-20;
[games/countdown.md](PROJECT-REFERENCE.md#docs-games-countdown), "Ship combat"), one key per game
named by its folder (`buck-rogers-countdown-to-doomsday`,
`buck-rogers-matrix-cubed`). The Options screen shows them, in the place of
Original shops, Gateway's money, Darkness's gazes and Secret's mines, only while a Buck
Rogers game is the game, and sets that game's. Each default is the Rule
Book's or OpenGoldBox's, and the other value plays the original's way
([Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)):

- `[command_every_round]`, COMMAND every round: `off`, the default, also
  used for any value but `on`, offers a crew member COMMAND only while the
  pilot is dead or incapacitated, as the Rule Book says. `on` offers it once
  a round even with the pilot well, as the original does, so a second member
  may ram again in the same round.
- `[empty_helm_dodges]`, Empty helm dodges: `off`, the default, also used
  for any value but `on`, lets a ship with no one at the helm dodge a ram
  with 0, and the enemy weighs that. `on` dodges by the ship's own pilot
  value, 100 for the Maelstrom Rider, as the original does.
- `[boarding_fuel]`, Fuel from a boarded ship: `on`, the default, also used
  for any value but `off`, transfers the captured ship's fuel after a
  boarding, as the Rule Book says. `off` takes none, as the original does.
- `[ship_picture_shrinks]`, Ship picture by range (the user, 2026-11-20): `on`,
  the default, also used for any value but `off`, draws the enemy ship's
  picture smaller the farther away it is, an OpenGoldBox touch. `off` draws
  it at one size at every range, as the original does. The Options screen
  shows it in the place of *Unlimited Adventures*' Design difficulty.

The ship-combat screen reads them as a fight opens (`ShipCombatOptions`,
`buck_rogers_ship_combat.h`; [games/countdown.md](PROJECT-REFERENCE.md#docs-games-countdown), "The
ship combat screen").

The solar-map options are the Buck Rogers games' too (the user, 2026-11-20;
[games/countdown.md](PROJECT-REFERENCE.md#docs-games-countdown), "The solar map"), keyed and shown
the same way, below the ship-combat options; Unlimited Adventures' Design
difficulty steps aside for them while a Buck Rogers game is the game. The
solar map reads them as it draws and as the rocket flies:

- `[direct_flight]`, Fly at once: `on`, the default, also used for any value
  but `off`, flies the rocket a cell at each press of the pad or an arrow
  key. `off` plays the original's Move mode: Move first, then the pad and the
  keys fly, and Done stops.
- `[course_flown]`, Course flown: `off`, the default, also used for any
  value but `on`, draws no course, as the original. `on` marks the cells the
  rocket has flown since the solar map opened with dots.

`[original_movement]`, by game folder, is the Options screen's Original
movement, shown under the original rules (a Buck Rogers game always): `on`,
the default, also used for any value but `off`, moves the game's fights as
its original does ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules), Movement); `off`
plays OpenGoldBox's earlier movement ([Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)). A
fight takes it as it starts (`rules::RulesModule::move_as_the_original`).

`[ring_spells]`, by game folder, is the Options screen's Ring of Wizardry's
spells (the user, 2026-12-01), shown under the original rules but for a Buck
Rogers game: `on`, the default, also used for any value but `off`, forgets
the memorized magic-user spells past the slots a Ring of Wizardry leaves as
it comes off, as the original does ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules),
Readied items' powers); `off` keeps them memorized, uncast until the ring is
readied again ([Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)). The game takes it as a game
starts or loads and whenever the Options screen closes
(`rules::RulesModule::forget_spells_past_worn_slots`).

`[npc_gifts]`, by game folder, is the Options screen's Gifts to NPCs (the
owner, 2026-12-20). It appears under the original fantasy rules. Buck Rogers
crew trades use separate rules and have no gift setting. The default `off`,
also used for any value but `on`, leaves an NPC's morale as its record gives it,
as the originals do; `on` raises an NPC's morale a point for each 100 gold
pieces an item traded to it is worth, and lowers it as much for one traded
away ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules), *Gifts to
NPCs*). The game takes it as a game starts or loads and whenever the Options
screen closes (`CampaignParty::gifts_raise_npc_morale`).

`[win_training] CURSE` is the Options screen's Training after the win (the
user, 2026-12-02), shown under the original rules but for a Buck Rogers
game: `on`, the default, also used for any value but `off`, opens *Curse*'s
training hall for every class, a change of class included, at its usual fee
once Tyranthraxus falls and the closing story is read, as the original's
win does; the game is won and the winning party saved as the party leaves
it. `off` wins and saves at once ([Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)). The game
takes it as a game starts or loads and as the Options screen closes.

`[step_time]` and `[search_step_time]`, by game folder, are the Options
screen's Step time and Searching step time (the user, 2026-12-02), shown for
every game: how long a step forward in a dungeon or a town takes, and a step
in Search mode, in seconds. Step time is one of 6, 60 (the default), 120, 300
and 600; Searching step time one of 60, 600 (the default), 1200 and 1800. The
defaults are every original's, *Unlimited Adventures* included: a minute, ten
searching (each game's explore.pas, MovePartyForward3D, AdvanceTime(1, 1) or
(1, 2); the kit's move.c). Unset or any other value plays the default. A step
on a wilderness map keeps its game's own time. The game takes them as a game
starts or loads and whenever the Options screen closes
(`por::StepTimes`).

`[party_spell_ai]` is the Options screen's Party area spells (the user,
2026-11-21), shown under the original rules but for a Buck Rogers game, the
same for every game: how far a member of the party on Quick, or a companion
the computer plays, may risk its own side with a spell or item that strikes
an area ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules), Party area spells).

- `death_limit`, Death limit: it never casts while any member could go down
  with this chance or more, in percent; 5 unless set.
- `hurt_share`, Badly hurt: a member is badly hurt when it may lose at least
  this share of its most Hit Points, in percent, or be put out of the fight;
  50 unless set.
- `hurt_chance`, Badly hurt chance: how likely that loss must be to count,
  in percent; 50 unless set.
- `fight_end_chance`, Fight end chance: with a member badly hurt, it casts
  only if every enemy then goes down with this chance or more, in percent;
  75 unless set.
- `party_weight`, Party weight: for lighter harm, it casts only if the
  enemies' likely loss outweighs the party's, the party's counting this many
  times as much; 1.0 to 5.0, 2.0 unless set.

A percentage takes 0 to 100; a value outside its bounds is brought within
them, and one missing or not a number keeps its default. A fight takes them
as it starts (`rules::RulesModule::limit_party_area_spells`). The Gameplay
page of Options scrolls, its rows being more than a small window shows.

`[design_difficulty] UA` is the Options screen's Design difficulty: how
`difficulty` plays in an *Unlimited Adventures* design (the user, 2026-11-15;
[games/ua.md](PROJECT-REFERENCE.md#docs-games-ua), Fights). `design` plays the kit's own five
levels: the party's side +2, +1, 0, -1 or -2 to hit and the monsters' Hit
Points x (level + 1) / 4, Easy the kit's level 1, Normal its 3, Hard its 4,
Nightmare and Infernal its 5. `table` plays OpenGoldBox's difficulty table
for the monsters only: Easy -2 to hit, 75% Hit Points and Armor Class 2
worse; Normal as recorded; Hard +1, 125% and 1 better; Nightmare +2, 150%
and 2 better; Infernal +3, 200% and 3 better. `both`, the default, also used
for any other value, plays the kit's levels with the table's to-hit and
Armor Class for the monsters. It is read when a design starts or loads and
when the menu closes, for the next fight.

`[monsters]` switches monster abilities by difficulty. Each key names an
ability (`legendary`, `parry`, `breath`; the
[rules README](SRD-CONTENT-REFERENCE.md#data-rules-srd-521-readme) lists them all) and its value
the lowest difficulty it is on at, or `never`. An ability without a key is on
at every difficulty, and a value that is neither a difficulty nor `never` keeps
the default. By default Legendary Actions and Legendary Resistance
(Tyranthraxus's and the vampire's) are on from `hard`, and the abilities that
take a character out of the fight for long, leave a lasting harm or add foes
from `normal` ([MONSTER-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-4-2026-10-28-monster-abilities-by-difficulty));
new settings files receive those keys. The combat screen
reads the section when a fight starts. See
[MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)
and [MONSTER-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-3-2026-10-28-the-last-monster-abilities).

The combat screen reads `combat_zoom` from `[combat]` when it opens. The value
is a percentage, clamped to 10–1000. The default is 100, also recorded in the
Godot project config. New settings files receive this value automatically.
It controls the battlefield canvas, input coordinates, and centering; menus and
text retain their normal size.

`encounter_challenge` sizes original monster encounters, before the difficulty
scales it. It is a percentage of
the SRD 5.2.1 Moderate XP budget for the party, clamped to 0–200; the default is
33. An encounter whose monsters are worth more XP than that budget, or that has
more monsters than living characters, is scaled back proportionally, keeping at
least one of each kind. Encounters are never enlarged, and experience and loot
remain the original encounter's. The game reads the value when exploration
starts or a save is loaded, and new settings files receive the default. See
[MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks).

<a id="docs-configuration-startup-and-reset-controls"></a>
### Startup and reset controls

If the config is absent, the game asks for the language and the text size
first, then the game folder.
If only one value is missing or invalid, it asks only for that value. A saved
folder that disappears or no longer holds the game's files is looked for again
as if none were saved: a folder found is offered to confirm, else the folder
dialog opens. One that still holds the game but lacks a file *Pool of
Radiance* needs opens the folder dialog, naming the missing files.
Setup completes before the chosen game's title.

From **cmd.exe**:

```bat
win-package\opengoldbox.exe --reset-lang
win-package\opengoldbox.exe --reset-game-path
win-package\opengoldbox.exe --reset-game-path --reset-lang
```

`--lang` has been removed. `--reset-lang` forces language selection;
`--reset-game-path` forces folder selection, skipping the question about a
folder found. Neither deletes the previous value
on launch. In the language dialog Cancel, the dialog X and Ctrl+X exit through
normal shutdown; in a game's folder dialog Cancel, the X and Escape go back to
the games, as the X and Escape do from the question about a folder found.
Only a confirmed replacement is saved. If the language is confirmed and the user
then cancels folder selection, the confirmed language remains saved.

The folder dialog accepts a typed path or **Browse...**, followed by **Continue**.
The language dialog offers native names **English**, **Español** and **Français**. Highlighting
a language previews its dialog translation; Enter or the translated Continue
button confirms it. Below the languages, **Text size** sets the size of the
game's text, 100% to 200% in steps of 25 (`[interface] text_size`); it
applies at once and is saved as soon as it is chosen. Initial setup text uses the active language when available,
otherwise the system language with English fallback.

Writes preserve unrelated config entries and replace the destination through a
temporary file. An unreadable/malformed config or a write failure displays an
error and leaves the saved file unchanged. Correct its syntax or permissions
and retry. No config is silently written to a different folder.

<a id="docs-configuration-environment-overrides"></a>
### Environment overrides

```bat
set "OPENGOLD_GAME_DIR=D:\Games\POOLRAD\GAME\POOLRAD"
set "OPENGOLD_LANG=es"
win-package\opengoldbox.exe
```

`OPENGOLD_LANG` overrides the saved language for that launch; it accepts `en`, `es`
and `fr` (case-insensitive), and unsupported values are ignored.
`OPENGOLD_GAME_DIR` and `OPENGOLD_GOLDBOX_DIR` name folders where a game whose
folder is not saved is looked for first, by its files: each folder and the
three levels of folders below it ([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)).
A saved folder that still holds its game comes before them. Environment values
are not saved until the player confirms the folder found in them. Missing
config values still prompt.

A reset flag supersedes its corresponding environment override for that run.
An explicit confirmed dialog selection also takes precedence for the remainder
of the run. On the next ordinary launch, environment overrides apply again.

`OPENGOLD_SETTINGS_FILE` names the `settings.cfg` to read and write instead of
the usual one, for that launch. The Godot checks give each check its own, so
they run at the same time without sharing settings.
Every game view and campaign-save identity check uses the same resolved path.

<a id="docs-configuration-command-line-options"></a>
### Command-line options

Options go after a `--`, which separates them from Godot's own options:

```bash
./mac-package/OpenGoldBox.app/Contents/MacOS/OpenGoldBox -- --sting --game=POOLRAD
open mac-package/OpenGoldBox.app --args -- --sting --game=POOLRAD
```

```bat
win-package\opengoldbox.exe -- --reset-lang
```

Most options are read only after the `--`. `--reset-lang`, `--reset-game-path`,
`--game=`, `--rules=`, `--original-rules`, `--sting`, `--no-fog`,
`--combat-demo`, `--conditions`, `--adrenaline-check` and `--crash-check` are
also read before it. None of them is saved: each lasts for the launch it is
given to.

Options for players:

| Option | Effect |
| --- | --- |
| `--reset-lang` | Asks for the language again ([Startup and reset controls](#docs-configuration-startup-and-reset-controls)). |
| `--reset-game-path` | Asks for *Pool of Radiance*'s folder again, skipping the question about a folder found. |
| `--game=FOLDER` | Starts that game at once, without the titles and the menus: `POOLRAD`, `CURSE`, `COK`, `SECRET`, `buck-rogers-countdown-to-doomsday`, `DKK`, `GATEWAY`, `DARKNESS`, `buck-rogers-matrix-cubed`, `TREASURE`, `DQK` or `UA`. |
| `--rules=srd`, `--rules=original` | Answers the new game's rules question; `original` takes the original aging. |
| `--load-save=PATH` | When a new game begins, loads that save instead, as **Continue** does: at once with `--game=` and `--rules=`. `PATH` is a file path or a `user://` path. |
| `--default-party` | When a new game begins, plays it with the game's default party instead of character creation: at once with `--game=` and `--rules=`. |
| `--sting` | *Pool of Radiance*'s STING commands under the original rules: **J** at a training hall and **Alt+X** in a fight ([First-run setup and configuration](#docs-configuration)). |
| `--no-fog` | Draws the whole area map, the squares not yet seen included. |
| `--combat-demo` | Opens the combat demo ([Combat demo](PROJECT-REFERENCE.md#docs-combat-demo)). |
| `--combat-demo-party=CLASS,...` | The demo's party: up to six pool characters of these classes. |
| `--combat-demo-level=N` | Their level, 1 to 4. |
| `--combat-demo-enemies=NAME,...` | These combat definitions in place of the kobold ring. |
| `--combat-demo-gear=ITEM,...` | One of each item for every member (`oil`, `alchemists_fire`, `acid`). |

Options for the game's checks. CTest passes most of them
(`src/OpenGoldBox/CMakeLists.txt` and `tests/*.cmake`); the `demos/review-*.cmd`
commands pass others, for a person to look. A `-check` option plays its part of
the game, prints that it passed and quits:

| Option | Effect |
| --- | --- |
| `--original-rules` | Character creation starts under the original rules. |
| `--fixed-seed` | Character creation rolls the same dice every time, so screenshots compare. A loaded save keeps its dice, as on Easy. |
| `--character-check`, `--portrait-check` | Plays character creation, or its portraits. |
| `--party-check` | Makes a party and plays the start of the campaign. |
| `--adrenaline-check` | With `--party-check`: the party's Fighter is an Orc, and the check uses Adrenaline Rush. |
| `--advancement-check` | Plays the level-up screen. `--champion-creator` starts it with a ready-made Fighter; `--level-up-review` stops after its first step, for a person to look. |
| `--equipment-art-check`, `--defeat-check`, `--expedition-check`, `--reincarnate-check` | Plays equipment art, a lost fight, the expedition or Reincarnation. |
| `--save-check-write`, `--save-check-read` | Writes the check's saves, or loads them and goes on. |
| `--tour-check`, `--town-check` | Plays the town's tour; `--town-check` goes on through its doors, a shop purchase and the inventory. |
| `--rest-check`, `--mastery-rest-check` | Plays resting; `--rest-captures=FOLDER` and `--mastery-rest-captures=FOLDER` save its screenshots there. |
| `--combat-check` | Plays the practice fight, or with `--slums` the Slums fight. `--conditions` makes the practice fight show conditions. |
| `--capture` | The check also saves screenshots. |
| `--crash-check` | Crashes at startup on purpose, to check [crash reports](#docs-configuration-crash-reports). |

The Godot test scripts in `tests/` read options of their own, such as
`--opening=`, `--save-as=` and `--playtest-out=`; each script's first lines
say which.

<a id="docs-configuration-md5-compatibility-warning"></a>
### MD5 compatibility warning

Startup compares 115 file fingerprints against
`src/OpenGoldBox/godot/config/por-pc13-md5.json`. This manifest records the local
Steam PC 1.3 reference installation used for current development. It contains
only filenames and MD5 hashes, not original game content. The covered files are
`START.EXE` (sound data), `ITEMS`, and all 113 `.DAX` archives (including archives
read by the campaign asset-identity check). The installation has no `.DAT` files.
Other executables/overlays that OpenGoldBox does not read are excluded.

Missing or unreadable required files return to folder selection. Different MD5
values show a scrollable filename list with **Quit to OS** and **Continue**.
Quit preserves the previous settings; Continue accepts that compatibility risk
for this launch and saves the folder if it was being selected. The warning
appears again on later launches while the files differ. It does not certify
other revisions as compatible or change the existing native decoder checks.

These hashes identify a known local revision; they are not a security or
authenticity guarantee. The reference is bundled and never relearned from an
arbitrary folder selected by a player. Adding a supported revision requires a
reviewed manifest change and decoder validation.

<a id="docs-configuration-crash-reports"></a>
### Crash reports

When a session does not shut down normally, whether from a crash, a force quit or
a power loss, the next launch writes a report to `crash-reports/` in the user data
folder, beside `settings.cfg`. Each is a text file named
`crash-<date>-<process id>.txt`, holding the game version, engine, system, and the
last 400 lines of that session's engine log and game log, with the backtrace when the
game crashed.
The ten newest are kept. The log is also in `logs/` in the same folder, where the
engine keeps the last five. Beside them the game keeps its own log of each session,
`opengold-<date>.log`, the newest five: the game's version and settings, every
action the player takes, every die rolled and what it was for, every command and
line of each fight, and the errors met, the engine's included
([Technical architecture](PROJECT-REFERENCE.md#docs-tech-diagnostic-log)). A crash report holds the end of both logs.

Nothing is sent anywhere; a player attaches the file to a bug report. Logs can
hold folder names, such as the player's account name in the path to the game files.

To read a macOS backtrace down to source lines, unzip the release's
`-macos-symbols.zip` and pass the `opengoldbox_game.dylib+<offset>` offsets from the
report (`arm64`, or `x86_64` on an Intel Mac):

```bash
atos -arch arm64 -l 0 -o opengoldbox_game.dylib.dSYM/Contents/Resources/DWARF/opengoldbox_game.dylib 0x10aa1c
```

To read a Windows backtrace, unzip the release's `-windows-symbols.zip` and pass
the `opengoldbox_game.dll+<offset>` offsets from the report:

```powershell
python tools\decode_windows_crash.py opengoldbox_game.pdb 22996e 95826
```

A running session marks itself in `sessions/` and clears the mark on a clean exit.
A second copy of the game leaves the first one's mark alone while it is running.

<a id="docs-configuration-development-and-checks"></a>
### Development and checks

Godot editor runs use `src/OpenGoldBox/godot/settings.cfg` rather than placing
project preferences beside the shared Godot executable. This development file
and its temporary file are ignored by Git and explicitly excluded from exports.

`tests/setup_config_tests.gd` exercises first run, partial settings, complete
settings, resets, environment precedence, invalid folders, synthetic checksum
mismatches, warning Continue/Quit, cancellation, preservation of unrelated keys,
malformed-config save failure, and a folder found: confirmed and not asked
again in a second process, declined for the folder dialog, found after a
saved folder lost its files, and *Curse of the Azure Bonds*' confirmed the
same way (`opengold_godot_setup_found_*`). Its other cases clear
`OPENGOLD_GOLDBOX_DIR`, so the game finds nothing. (`tests/saves_by_game_tests.gd`
loads a *Curse* save in *Pool of Radiance* from a folder found, confirmed and
declined, `opengold_godot_saves_by_game_found_*`.) It creates synthetic files rather than
copying original game assets. It requires the local reference installation of
*Pool of Radiance*, found by its files (`tests/find_games.cmake`) or named by
`OPENGOLD_GAME_DIR` when run by hand. Run by hand, it writes the ignored development
config, so back up that file first; under CTest it writes its own copy
(`OPENGOLD_SETTINGS_FILE`). Tests should use a workspace-local APPDATA.
`tests/language_dialog_tests.gd` checks keyboard progression, saved-language
restoration and the shared splash background with the new reset flag.
CTest runs both, and `tests/startup_tests.gd`, through `tests/settings_check.cmake`
(`opengold_godot_setup_*`, `opengold_godot_language*`, `opengold_godot_startup*`;
skipped without *Pool of Radiance*'s files), which gives each check a `settings.cfg` of
its own in its work folder, so the development config is never touched.

See [Translation and language support](PROJECT-REFERENCE.md#docs-localization) for catalogs and translated splash assets.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CONFIGURATION.md).

<a id="docs-games"></a>
## Games, support and data locations

<a id="docs-games-decisions"></a>
### Decisions

The user decided these on 2026-11-12:

- **All Gold Box games are the goal.** This replaces the PRD's "avoid a
  premature multi-game engine". The PRD's method still holds: code becomes
  shared only when a second game proves the need.
- **The new games play by the original rules** ([The original rules](CAMPAIGN-GUIDE.md#docs-original-rules)).
  The SRD 5.2.1 rules come to them only after every game is playable, as
  content work (monster conversions, shops, art mappings) for each game.
- **The games come in release order.** Each one builds on the one before.
- **Unlimited Adventures:** OpenGoldBox plays adventures made with it and
  offers an updated construction kit.


<a id="docs-games-the-games"></a>
### The games

| Order | Game | Released | Folder | Status (2026-11-25) |
|---|---|---|---|---|
| 1 | *Pool of Radiance* | 1988 | `POOLRAD` | Won by an earned route under the original rules: a fresh party from zero experience to Tyranthraxus's defeat and the ending (`opengold_original_campaign_route`). The SRD expedition route also wins |
| 2 | *Curse of the Azure Bonds* | 1989 | `CURSE` | Won by an earned route: 85 fights, no defeats, Tyranthraxus at Myth Drannor (`opengold_curse_earned_ending`; [Curse of the Azure Bonds: how its files differ](PROJECT-REFERENCE.md#docs-games-curse)) |
| 3 | *Champions of Krynn* | 1990 | `COK` | Won by an earned route: 121 fights, no defeats (`opengold_champions_earned_ending`; [Champions of Krynn](PROJECT-REFERENCE.md#docs-games-champions)) |
| 4 | *Secret of the Silver Blades* | 1990 | `SECRET` | Won by an earned route: 170 battles to the soul-gem ending, Vala with the party (`opengold_secret_earned_ending`; [Secret of the Silver Blades: how its files differ](PROJECT-REFERENCE.md#docs-games-secret)) |
| 5 | *Buck Rogers: Countdown to Doomsday* | 1990 | `buck-rogers-countdown-to-doomsday` | Won by an earned route: a party made on the creation screen, 38 ground fights and a ship fight, all six alive (`opengold_countdown_earned_ending`; [Buck Rogers: Countdown to Doomsday](PROJECT-REFERENCE.md#docs-games-countdown)) |
| 6 | *Death Knights of Krynn* | 1991 | `DKK` | Won by an earned route from the *Champions* winners (`opengold_death_knights_earned_ending`; [Death Knights of Krynn](PROJECT-REFERENCE.md#docs-games-death-knights)) |
| 7 | *Gateway to the Savage Frontier* | 1991 | `GATEWAY` | Won by an earned route: 67 fights, no defeats, the Ascore ending (`opengold_gateway_earned_ending`; [Gateway to the Savage Frontier: how its files differ](PROJECT-REFERENCE.md#docs-games-gateway)) |
| 8 | *Pools of Darkness* | 1991 | `DARKNESS` | Won by an earned route from a party as the original makes it, Gothmenes defeated with [Haste carried through Xoham](PROJECT-REFERENCE.md#docs-games-darkness) (`opengold_darkness_route`; [Pools of Darkness: how its files differ](PROJECT-REFERENCE.md#docs-games-darkness)) |
| 9 | *Buck Rogers: Matrix Cubed* | 1992 | `buck-rogers-matrix-cubed` | Won by two earned routes to PROGRAM 2, six PCs alive: a fresh party, 152 ground fights (`opengold_matrix_cubed_earned_ending`), and the *Countdown* winners brought in, 143 ground fights (`opengold_matrix_cubed_earned_ending_imported`; [Buck Rogers: Matrix Cubed](PROJECT-REFERENCE.md#docs-games-matrix-cubed)) |
| 10 | *Treasures of the Savage Frontier* | 1992 | `TREASURE` | Won by an earned route from the *Gateway* winners: 146 fights, no defeats, Freezefire's ending (`opengold_treasure_earned_ending`; [Treasures of the Savage Frontier: how its files differ](PROJECT-REFERENCE.md#docs-games-treasure)) |
| 11 | *The Dark Queen of Krynn* | 1992 | `DQK` | Won by a fresh 375-beat earned route from the *Death Knights* winners: 93 retained fight wins, no retained defeats, all six PCs and Grunschka alive through the actual victory and epilogue (`opengold_dark_queen_earned_ending`; [The Dark Queen of Krynn](PROJECT-REFERENCE.md#docs-games-dark-queen)) |
| 12 | *Forgotten Realms: Unlimited Adventures* | 1993 | `UA` | A design made with the kit plays to its designer's ending and its winning save reloads ([Unlimited Adventures: its files](PROJECT-REFERENCE.md#docs-games-ua)). Other designs need their own checks |

"Won by an earned route" means a legal starting or imported party reaches the
game's actual ending through the player's commands under its original rules,
earning its experience, money and equipment. The route may reload a save and
fight again after a defeat, as a player may; it is never given a win, a
reward, a quest flag or a move. Each route covers one way through: optional
quests, other parties and other difficulties are not certified by it.
[Installed-game playability verification](PROJECT-REFERENCE.md#docs-playability) has the evidence for each.

Every development machine keeps the games, their manuals and their original
source in the same layout; see [Where the developer's copies
live](CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

The original let a party travel on: *Curse* imports a *Pool of Radiance*
party, *Secret* a *Curse* party and *Pools of Darkness* a *Secret* party.
*Treasures* imports a *Gateway* party, *Death Knights* a *Champions* party,
*Dark Queen* a *Death Knights* party and *Matrix Cubed* a *Countdown* party.
OpenGoldBox follows the original. Since 2026-11-24 each game also banks its
party at its win, its permanent NPCs among them, and the next game's party
screen offers that winning party first ([Campaign saves](CAMPAIGN-GUIDE.md#docs-saves-the-winning-party)).

Each game also shipped a pre-rolled party, for beginning to play at once.
OpenGoldBox's startup menu offers Play with Default Party instead with its own
parties, one per game under the original rules and under the SRD 5.2.1 rules
(`data/default_parties`, listed in [Default parties](PROJECT-REFERENCE.md#docs-default-parties)),
made by the game's own creation rules; it never reads the player's `SAVE`
folder, whose saved games may have been played on. Only *Pool of Radiance*,
*Curse* and *Secret* have SRD default parties so far. *Champions of Krynn*,
*Death Knights of Krynn*, *Gateway*, *Pools of Darkness* and *Treasures* can
be played under the SRD rules, but have original-rules default parties only:
under the SRD rules their Play with default party says the default party
could not be made. *The Dark Queen of Krynn*, the Buck Rogers games and
*Unlimited Adventures* play only by the original rules
([The new game's rules](#docs-configuration-new-game-rules)).

<a id="docs-games-where-the-developers-copies-live"></a>
#### Where the developer's copies live

Each development machine has a `GoldBox` folder in its home folder, laid out
the same way: `/Users/edmond/GoldBox` on macOS, `/home/edmond/GoldBox` on
Linux and `C:\Users\imper\GoldBox` on Windows (2026-11-24).

```text
GoldBox/
  game_files/<GAME>     each game's installed files
  docs/<GAME>           its manual, cluebook, journal, reference card and code wheel
  original_src/<game>   a git repository of its reconstructed original source
```

- `game_files` holds `POOLRAD`, `CURSE`, `SECRET`, `GATEWAY`, `DARKNESS`,
  `TREASURE`, `UA`, `UA-GER` (the German *Unlimited Adventures*), *Krynn*'s
  `COK`, `DKK` and `DQK`, and `buck-rogers-countdown-to-doomsday` and
  `buck-rogers-matrix-cubed`.
- `docs` has a folder of the same name for each game except `UA-GER`.
- `original_src` names each game in full: `pool-of-radiance`,
  `curse-of-the-azure-bonds`, `secret-of-the-silver-blades`,
  `gateway-to-the-savage-frontier`, `pools-of-darkness`,
  `treasures-of-the-savage-frontier`,
  `forgotten-realms-unlimited-adventures`, `champions-of-krynn`,
  `death-knights-of-krynn`, `dark-queen-of-krynn`, `GoldBox-Krynn`,
  `buck-rogers-countdown-to-doomsday` and `buck-rogers-matrix-cubed`. The
  sources carry no license: OpenGoldBox learns from them and writes its own
  code and text.

The game and its installed-data tests find each game's folder by its files,
whatever its name, in the three levels of folders below the home folder and
below each folder between the checkout and home
([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)), so `GoldBox/game_files/<GAME>`
is found. A machine may also name `GoldBox` in `OPENGOLD_GOLDBOX_DIR`, whose
folders are searched first:

- macOS: `export OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"` in `~/.zshrc`.
- Linux: the same line in `~/.bashrc`.
- Windows: the user environment variable `OPENGOLD_GOLDBOX_DIR`, set to
  `C:\Users\imper\GoldBox`. Programs started before it was set, such as an
  open editor and its terminals, see it only once restarted.

`OPENGOLD_GAME_DIR` names one game's folder to look in before those. The game
opened from Finder or a desktop launcher, without these variables, asks for
each game's folder once and remembers it.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/GAMES.md).

<a id="docs-keyboard"></a>
## Keyboard shortcuts

For a quick reference by screen, see [Key bindings](KEY-BINDINGS.md).

Every key OpenGoldBox answers to, by screen. Where a screen has no key of its
own, Godot's usual focus keys apply: Tab moves between controls, Enter or
Space presses the focused button, and the arrow keys move in a list.

On macOS, Ctrl is the Control key, not Command.

<a id="docs-keyboard-everywhere"></a>
### Everywhere

| Key | Does |
| --- | --- |
| Ctrl+X | Quit the game. |
| Ctrl+S | Save a screenshot. |

Both work in every window. Neither passes a title.

<a id="docs-keyboard-startup"></a>
### Startup

| Key | Does |
| --- | --- |
| Any key or click | Pass the title: OpenGoldBox's goes on to the main menu, a game's to that game's menu. |
| Esc | Go back: from a game's title or menu to Pick game, from Pick game to the main menu. On OpenGoldBox's title it passes the title, as any key does. |
| Enter | Pick the highlighted language, or submit the game data folder. |
| Left / Right, on Text size | Make the text one step (25%) smaller or larger. Also on the Options screen's Interface page. |
| Esc, in the New game window | Go back to the game's menu. |

<a id="docs-keyboard-character-creation"></a>
### Character creation

| Key | Does |
| --- | --- |
| Arrow keys | Move through the portrait grid when it has focus: Left and Right by one portrait, Up and Down by one row. |
| Esc | Close the full-size portrait (opened by double-clicking one). |

<a id="docs-keyboard-modify-character-the-original-rules"></a>
#### D&D Attributes

Focus the final score and use Up or Down, or click the arrows beside it.
Under Original rules, **Roll again** replaces the scores, Hit Points, age and
starting money and discards the adjustments. Under SRD rules, assign the rolls
first and then select **Adjust scores**. **Roll again** discards the
adjustments and returns to assignment.

#### Modify character

The party screen shows **Modify character** only for Buck Rogers members
under the Original rules ([Modify Character](#docs-original-rules-legacy-modify-character)).

| Key | Does |
| --- | --- |
| Up / Down | Choose the score or Hit Points row to change (in the Buck Rogers games seven scores, Tech after Charisma). |
| Left / Right | Lower or raise the chosen row a step (held, it repeats). While the name is being typed they move in it. |
| Enter | Keep the changes. |
| Esc | Exit, leaving the character as it was. |

<a id="docs-keyboard-exploration"></a>
### Exploration

| Key | Does |
| --- | --- |
| Up or Numpad 8 | Step forward. |
| Down or Numpad 2 | Turn around in place. |
| Left / Right or Numpad 4 / 6 | Turn left / right. |
| L | Look. |
| S | Search mode on or off: each step searches as Look does and takes ten minutes more, as the original's Search command did. "Searching" shows beside the party's coordinates. |
| Escape | First closes what is open on top: the inventory or the spell list while exploring, or, in a fight, the area or creatures being aimed at. With nothing open it brings up the in-game menu, on the party screen, while exploring and in a fight: Return to game, Save game, Load game, Quick save (F5), Quick load (F9), Options, Exit to main menu (the party screen) and Exit to desktop. The game waits while it is open. Escape again closes it; over Options, Escape goes back to the menu. The Menu button at the top of the exploring screen opens it too. |
| F5 | Quick save: save the game to its quick save at once, replacing the last one. Also on the party screen; only where Save game is allowed; elsewhere, in a fight too, the screen says the game cannot be saved now. |
| F9 | Quick load: load the game's quick save, after asking. Also on the party screen; only where Load game is allowed; elsewhere, in a fight too, the screen says the game cannot be loaded now. |
| C | Camp: rest, and use Cast / Use. |
| W | Wait: choose how many hours to spend in place. The dialog shows the current time and when the wait will end. |
| M | Cast menu: cast a spell or use a feature outside combat (the original's Magic menu). |
| I | *The Dark Queen of Krynn* only: show the party's quest items, as the **Quest items** button does. |
| V | View: open the selected member's character sheet. Escape or Close returns to exploring. |
| Enter or Space, on a party row the keyboard has reached | Select that member; on the selected member, open its character sheet. |
| J, at a training hall's menu, with `--sting` | Train each member for nothing for the rest of the visit ([`--sting`](#docs-configuration)). |
| Enter | The bottom-right button during dialogue: Continue, Choose, Submit or Leave temple. |
| Any key | Leave the monster close-up and start the fight. |

Wait is an OpenGoldBox convenience. The original DOS *Pool of Radiance*
advanced time through Encamp → Rest. Waiting uses the adventure clock, so
services see the new time. It leaves the party in place without healing or
refreshing spells.

<a id="docs-keyboard-on-the-wilderness-map"></a>
#### On the wilderness map

| Key | Does |
| --- | --- |
| Up / Right / Down / Left or Numpad 8 / 6 / 2 / 4 | Step north, east, south or west (half a day). |
| Home / Page Up / End / Page Down | Step northwest, northeast, southwest or southeast. |
| Keypad 7 / 9 / 1 / 3 | The same diagonal steps. |

The wilderness movement pad offers all eight directions. Its digits match the numpad.

These keys do nothing while the Inventory, the Cast menu or the Camp dialog is
open. While an answer is being typed, or while several choices are on screen,
only Enter works. M works only when the Cast button does.

<a id="docs-keyboard-on-the-solar-map"></a>
#### On the solar map (Buck Rogers)

| Key | Does |
| --- | --- |
| Up / Right / Down / Left or Numpad 8 / 6 / 2 / 4 | Fly the rocket a cell north, east, south or west. |
| Home / Page Up / End / Page Down or Keypad 7 / 9 / 1 / 3 | Fly northwest, northeast, southwest or southeast. |
| M | Move: turn the original's Move mode on or off. Only when the Fly at once option is off; then the keys fly only in Move mode. |
| R | Rocket: show the ship's systems (hull, sensors, controls, life support, fuel and engines), or hide them. |
| C | Change: open the Options screen. |

L and S do nothing on the solar map, and C does not camp there. The footer
lists these keys.

<a id="docs-keyboard-in-a-shop"></a>
#### In a shop or taking treasure

| Key | Does |
| --- | --- |
| Tab | Choose the next party member as the buyer, or as the one who takes the treasure. |
| 1 to 8 | Choose that party member (top-row number keys; 1 is the first card). |
| B | Buy the selected shop item for the current buyer. |
| Enter | Take the selected treasure. |

<a id="docs-keyboard-camp"></a>
### Camp

Camp and inn rest start with **Rest until spells are memorized** checked. The selected rest extends to cover outstanding spell preparation. Clear the checkbox to keep the selected duration when resting for a set time.

| Key | Does |
| --- | --- |
| Esc | Finish resting and close the Camp dialog. |
| Esc, in the spell choice | Keep the current spells. |
| Esc, in the training choice | Keep the current training. |

<a id="docs-keyboard-party"></a>
### Party

| Key | Does |
| --- | --- |
| Esc, in Choose weapon hand | Close it. |

<a id="docs-keyboard-combat"></a>
### Combat

None of these work with Ctrl held.

<a id="docs-keyboard-moving"></a>
#### Moving

| Key | Moves |
| --- | --- |
| Arrow keys | North, east, south, west. |
| Shift+Up / Shift+Right / Shift+Down / Shift+Left | North-east / south-east / south-west / north-west. |
| Keypad 1 to 9 (not 5) | In the eight directions. |
| Insert / Page Up / Delete / Page Down | North-west / north-east / south-west / south-east. |

<a id="docs-keyboard-acting"></a>
#### Acting

| Key | Does |
| --- | --- |
| A | Choose the next action. |
| Space | Use the chosen action: at once for one without a target (Rage, Wild Shape), otherwise on the selected creature. |
| Z | Switch between the first and second spell slot. |
| D | Show or hide the movement and attack dots. |
| - / =, or numpad - / + | Decrease or increase battlefield zoom by 10 percentage points. Hold Shift for 100 points. |
| F | Flee with the party. |
| T | Choose a target for the selected thrown weapon. |
| C | Open the acting character's spell list. During an Original Rules cast, open its spell options. |
| I | Open the selected character's inventory. |
| U | Open the acting character's inventory. |
| Shift+D / Shift+C | Dash or cast the selected cantrip. |
| Shift+S / Shift+W / Shift+J | Action Surge, Second Wind, or Adrenaline Rush when offered. |
| Shift+G / Shift+H / Shift+T | Use the selected Bonus Action, stand up, or stabilize an ally. |
| Shift+R / Shift+E / Shift+N | Take the offered opportunity attack, decline the reaction, or choose the offered Nick attack. |
| Enter | Continue past the encounter text; otherwise end the turn. |
| Q | Put the selected member on Quick. |
| Shift+Q | Put the whole party on Quick (the computer fights for it). |
| Left click on a reachable square | Preview the route and outline the selected destination in green. |
| M | Confirm the selected route on a manual turn. During a Quick turn, toggle whether characters on Quick cast spells. |
| V | View: open the selected member's character sheet, to read only, as the **View** button does. The fight waits; Escape or Close returns to it. |
| Space, while the computer fights for a member | Take back control of the party. |
| Alt+X, with `--sting`, on a member's turn | "The Gods intervene!": every enemy drops dead ([`--sting`](#docs-configuration)). |

<a id="docs-keyboard-choosing-targets"></a>
#### Choosing targets

| When | Key | Does |
| --- | --- | --- |
| Stabilize, Throw, Light or Nick | Left / Right | Change the target. |
| | Space | Use it. |
| | Esc | Go back to moving. |
| Aiming an area spell | Arrows, Shift+arrows, keypad | Move the aim point. |
| | Space or Enter | Cast. |
| | Esc | Cancel. |
| An area spell chosen, not yet aimed | Space or Enter | Start aiming. |
| Choosing a spell's creatures | Space | Cast. |
| | Esc | Cancel. |
| An optional effect's target | Any arrow | Choose the next target. |
| | Space or Enter | Use it. |
| | Esc | Skip it. |
| Free movement | Esc | Finish moving. |

<a id="docs-keyboard-combat-windows"></a>
#### Combat windows

| Window | Key | Does |
| --- | --- | --- |
| Initiative choice | Esc | Keep the current order. |
| Optional effect | Esc | Skip it. |
| Nick attack | Esc | Cancel. |

While one of these windows is open, or while the party flees, the combat keys
above do nothing. When an action button or a list has focus, Enter and Space
press that button or pick from that list instead.

The party's cards at the side are buttons (#918): Tab reaches them, and Enter
or Space on one selects that member and centers the battlefield on it, as a
click does.

<a id="docs-keyboard-ship-combat"></a>
### Ship combat (Buck Rogers)

Each order's key presses its button, while the button is shown and enabled.
The pilot and the crew have different orders, so C and B mean one thing for
each.

| Key | Does |
| --- | --- |
| F | Fire. |
| T | Target: choose the enemy ship's system to aim at. |
| L | Load a weapon (crew). |
| J | Jury rig (crew). |
| Q | Quit. |
| V | View a ship or a character. |
| C | Close (pilot) or Command (crew). |
| W | Withdraw (pilot). |
| R | Ram (pilot). |
| B | Board (pilot) or Boost engines (crew). |
| A | Aid (crew). |
| S | Sensors (crew). |
| Enter | Give the first answer to the question shown: Yes, Continue or Next round. |
| Esc | Give the last answer: No, or the only one. |

Enter and Esc answer only the fight's own questions (the dodge, the next
round, the end); a choice an order opens, such as Target's, is answered with
the mouse or the focus keys.

<a id="docs-keyboard-screens-without-keys-of-their-own"></a>
### Screens without keys of their own

Level-up, saving and loading, the Character Pool's list and the Defeat window
use the mouse and Godot's focus keys only.

The character sheets scroll with the keyboard:

| Key | Does |
| --- | --- |
| Up / Down | Scroll a line. |
| Page Up / Page Down | Scroll a page. |
| Home / End | Go to the top or the bottom. |

Where a sheet shares the screen with other controls, as on the party screen
and in character creation, Tab to the sheet or its scroll bar first. An item or the
portrait chosen with the keyboard keeps the arrow keys, which move among the
items.

<a id="docs-keyboard-known-gaps"></a>
### Known gaps

- In exploration, Ctrl+L and Ctrl+C look and camp too, since the keys ignore
  modifiers.
- The combat footer does not mention Q and M until the screen first refreshes.
- While choosing creatures for a spell that targets several, the hint mentions
  only Esc, though Space casts.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/KEYBOARD.md).

<a id="docs-original-rules"></a>
## The original rules

<a id="docs-original-rules-what-the-original-rules-cover"></a>
### What the original rules cover

These are the parts of the reconstructed source that hold rules, about 8,000
lines in all:

- **Characters** (`chargen.pas`, `charhlp.pas`, `classcal.pas`, the tables in
  `gdconsts.pas`):
  - six races to choose from; the tables also hold a seventh, the half-orc,
    which the race menu skips;
  - Cleric, Fighter, Magic-User and Thief, with the multi-classes each race
    allows;
  - each ability the best of six 3d6 rolls, adjusted for age, kept within the
    race's limits and raised to the class's minimums;
  - the *Modify character* screen before the first experience (built
    2026-11-16, [Modify Character](CAMPAIGN-GUIDE.md#docs-original-rules-modify-character));
  - Hit Points, starting gold and starting spells.
- **Advancement:** the experience tables, the level limits, and training (one
  level per visit, 1,000 gold pieces). Constitution adds to a level's Hit
  Points only while the class still rolls a Hit Die. *Pool of Radiance*,
  *Curse* and *Gateway* count the bonus of every class held, the later games
  that of the classes trained (`ConHpBonus`; `hp_adjust`). Levels saved while
  *Curse*, *Gateway* and *Unlimited Adventures* gave more keep their Hit
  Points.
- **Combat** (`combat.pas`, `cbtacts.pas`, `combatai.pas`, `fxengine.pas`):
  - d6 initiative, THAC0 and descending Armor Class;
  - half-attacks, fighters' sweeps against weak foes, backstab and attacks
    from behind;
  - range bands;
  - dying to −10 and bandaging, Guard and Delay;
  - fleeing, morale, and the monsters' tactics.
- **Saving throws:** five categories, by class and level.
- **Magic** (`magic.pas`, `effhndlr.pas`): about 45 cleric and magic-user
  spells of levels 1–3, memorized in camp and scribed from scrolls, and about a
  hundred effects.
- **Monsters:** taken whole from the game's files (`MON*CHA`, `MON*SPC` and
  `MON*ITM`), with no conversion.
- **Items:** taken from the `ITEMS` file.
- **Other:** thief skills, turning undead, the temple's services and prices,
  and resting.


<a id="docs-original-creation"></a>
### Creating a character under the original rules

In the D&D games under the Original rules, creation has these steps, in this
order. **Next** and **Back** move between them, and the step list shows where
you are. Every fact a page shows comes from the rules of the game being
played. The Buck Rogers games have pages of their own.

1. **Name, Race & Gender.** Type the name and choose the race and the gender.
   The page lists what the highlighted race brings: its ability modifiers,
   minimums and maximums, its classes and level limits, saving throw bonuses
   and resistances, combat benefits, movement, thief skill modifiers, and its
   starting ages by class with what aging does under the Aging setting chosen
   for the game.
2. **Class.** The list holds only the classes open to the race. Below it the
   page explains the highlighted class: Hit Dice, starting and highest
   levels, attacks, experience, training and money, and what the class does
   in a fight, with a table level by level (on Krynn by deity, robe and
   knightly order). It names the armor, weapons and shields the class may
   ready and how it reads magic-user and cleric scrolls, the starting
   equipment and spells, a paladin's protection, and a Krynn mage's moon.
3. **Alignment.** An alignment the class does not allow is grayed out. Beside
   the list the page describes the highlighted alignment and every way
   alignment matters in this game, or says it matters no further. An eligible
   Krynn cleric chooses its deity here.
4. **Attributes.** The scores are rolled in place; adjust them with the
   difficulty's point budget ([Adjusting D&D attributes](#docs-original-rules-modify-character)).
5. **Combat icon.** The character's figure in a fight: its head, body, size
   and colors.
6. **Portrait.** The picture on its sheet and cards.
7. **Character sheet.** Review the finished character on the same sheet the
   party's members have, then select **Add to party**.

<a id="docs-original-rules-modify-character"></a>
### Adjusting D&D attributes

Under Original rules, the game rolls each score in place, then adjusts the
roll with the point budget below. The Attributes screen shows each score's
effects in the current game beside it. With SRD rules, assign the rolled
totals and choose the background bonuses first, then select **Adjust scores**.
Buck Rogers creation is unchanged.

| Difficulty | Starting points | Adjustments |
|---|---|---|
| Easy | 6 | Spend or transfer |
| Normal | 3 | Spend or transfer |
| Hard | 0 | Lower one score to raise another |
| Nightmare | −3 | Deduct 3 across the six scores |
| Infernal | −6 | Deduct 6 across the six scores |

On Easy, Normal and Hard, lowering a score below its roll frees a point to
spend on another. Points left unspent are lost when you continue. On
Nightmare and Infernal, deduct the full amount before continuing, unless no
score can go lower. Raising a score there only restores a deduction, never
above the roll. Race and class limits apply throughout. Original exceptional
Strength changes by up to 20 percentile ranks per step, within the
character's limits: 18/76 becomes 18/96, then 18/00. A step costs 2 points
when the Strength it reaches is above 18/70 (18/60 to 18/80, or 18/80 to
18/00), and 1 point otherwise; lowering such a step gives 2 points back, and
on Nightmare and Infernal counts as 2 deducted. A 2-point step is unavailable
with 1 point left to spend or to deduct. The screen shows the cost under
**Strength**, in the arrows' tooltips and in the Exceptional Strength table.
The attribute total counts all of these as 18. Eligible Krynn clerics select
their deity on Alignment.

Under Original rules the row under the scores starts with **Roll** (**Roll
again** after the first roll), **Store** and **Restore**. **Store** keeps the
whole roll with the points spent on it: the six scores, exceptional Strength,
hit points, age and starting money. **Restore** brings the stored roll back in
place of the current one. One roll is kept at a time, while this character is
being created; changing the race, gender or class, or starting over, drops it.

Gender does not change a character's ability scores. The original games gave
a female character a lower Strength limit than a male one (a human woman
18/50, a man 18/00); OpenGoldBox gives every gender the limits the originals
gave a male, in every D&D game.

Creation under the Original rules, from *Pool of Radiance* through *The Dark
Queen of Krynn* and in *Unlimited Adventures*, offers Male, Female and
Nonbinary (since 2026-12-14); the Buck Rogers games keep Male and Female. A
non-binary character has the same limits as any other. The originals know
only male and female: the gender value their scripts read is 0 for male, 1
for female and 2 for non-binary. A character brought from an original's save
keeps its 0 or 1.

<a id="exceptional-strength-follows-add"></a>
Exceptional Strength follows AD&D, not the original games' limits by race.
The originals stopped a dwarf and a half-orc at 18/99, a half-elf at 18/90,
an elf at 18/75 and a gnome at 18/50 (on Krynn a mountain or hill dwarf at
18/99, a half-elf at 18/90 and a Silvanesti or Qualinesti elf at 18/75), and
only a human could reach 18/00. In OpenGoldBox every race reaches 18/00, in
every D&D game, except the halfling (Strength 17 at most) and, in the Krynn
games, the kender (16 at most), which keep the originals' limits (the user,
2026-12-15). Who has exceptional Strength is unchanged: a character with
fighter, paladin or ranger levels, or a Krynn knight, multi-class characters
included. A score a saved or imported character already has is not changed;
only the limit is. Buck Rogers is unchanged.

<a id="strength-spell-fighter-types"></a>
**Rule change: the Strength spell gives every fighter type the d8.** The
Strength spell adds a die of Strength points by the target's class: a d8 for
a fighter type, a d6 for a cleric or thief and a d4 for a magic-user; past 18,
a fighter type goes on into exceptional Strength (10 points a point) and anyone
else stops at 18. In OpenGoldBox every fighter type, a fighter, paladin, ranger
or Krynn knight, alone or in a multi-class, rolls the d8 and reaches
exceptional Strength, in every D&D game (the user, 2026-12-16). The originals
differ by game (`magic.pas` or `spellfx.c`, `SpellStrength`): *Pool of
Radiance* names only the fighter; *Curse*, *Secret* and *Champions* roll the d8
for a fighter alone; *Secret* stops a paladin at 18, and *Champions* a
paladin; *Death Knights* and *Dark Queen* treat the knight as a fighter type,
which OpenGoldBox did not before this change. Buck Rogers is unchanged.

<a id="docs-original-rules-legacy-modify-character"></a>
#### Legacy Modify Character

Today the party screen shows **Modify character** only for Buck Rogers
members under the Original rules. The D&D games have no Modify, on the party
screen or in creation: a D&D character adjusts its scores only while it is
created, on the Attributes step ([Adjusting D&D attributes](#docs-original-rules-modify-character)).

**Buck Rogers' Modify** works as the original's (each game's `chargen.pas`,
`ModifyCharacterMenu`):

- **Until.** The button is on for the member chosen in the roster while its
  experience is its career's starting experience, a level 2 character's in
  *Countdown to Doomsday* and a level 7 character's in *Matrix Cubed*; with
  any other the original says "*name* can't be modified", and the button is
  off. An NPC is never modified.
- **What changes.** The seven scores (Strength, Dexterity, Constitution,
  Intelligence, Wisdom, Charisma and Tech), the name (up to 15 letters, at
  least one) and the maximum Hit Points. Modify starts from the character as
  it is now, with what it has bought, and leaves its credits, gear, skills
  and specializations alone.
- **Scores,** a point a step, between the race's adjustment + 3 and + 18,
  and never below the career's minimum.
- **Hit Points,** a point a step, between HpMinimum and HpMaximum for the
  character's level, career and Constitution (`chargen.pas`, `HpMinimum`,
  `HpMaximum`). A change of Constitution brings them within its new limits,
  either way. A change of either sets the current Hit Points to the new
  maximum.
- **Keep and Exit.** Keep keeps the changes, the current scores with them,
  in the character's record; Exit leaves the character as it was (the
  original's Exit also restored its Hit Points to full, which OpenGoldBox's
  does not). The changes survive a save and a load.
- **The screen** is the former D&D editor's window described below, with
  the name and a row for Tech after Charisma; its rows scroll when large
  text needs more room than the window has.

The rules are `OpenGold.Rules.Original`'s `buck_rogers_modifiable`,
`buck_rogers_modify_range`, `modify_buck_rogers_ability`,
`modify_buck_rogers_hit_points` and `keep_buck_rogers_modify`
(`buck_rogers_rules.cpp`), behind the same `rules::CharacterRules` calls and
`modify_rows`; `CampaignParty::modify_draft` gives the dialog the record as
it is now. Tests: `tests/countdown_tests.cpp` and
`tests/matrix_cubed_tests.cpp` (`the_party_menu_modifies_a_new_character`)
and, on the real screen, `tests/buck_rogers_creation_view_tests.gd`.

The rest of this section is history: it records the former D&D editor.

Every Forgotten Realms game lets the player change a new character's rolled
ability scores and Hit Points, to play a favourite character as it was
written up, until the character begins adventuring (each game's
`chargen.pas`, `ModifyCharacterMenu`; the kit's `modify.c`, `modify_hero`;
the manuals say the same). The following notes describe the former editor
and its rules. Unrestricted editing remains unavailable in D&D creation.

- **Where.** The party screen's **Modify character** button, for the member
  chosen in the roster: the original's party menu, the M of Create, Drop,
  Modify, Train and the rest, which in every game follows creation at once
  and stays on hand before the adventure. The kit also offers it on the
  creation's roll, beside Roll again (its Done, Reroll Stats, Modify, Exit;
  `create.c`), before the character is named. The Pascal games offer it on
  the party menu only. It is never offered for an NPC.
- **Until.** A character can be modified while its experience is still one
  its game's creation gives, for one, two or three classes; with any other
  the original says "*name* can't be modified", and OpenGoldBox turns the
  button off:

  | Game | Experience it may have |
  |---|---|
  | *Pool of Radiance* | none |
  | *Curse of the Azure Bonds* | 25,000, 12,500 or 8,333, or none |
  | *Secret of the Silver Blades* | 200,000, 100,000 or 66,667, or none |
  | *Gateway to the Savage Frontier* | 3,000, 1,500 or 1,000, or none |
  | *Pools of Darkness* | 1,500,001, 750,000 or 500,000 |
  | *Treasures of the Savage Frontier* | 22,600, 11,300 or 7,533 |
  | *Unlimited Adventures* | the design's starting experience, a half or a third of it |

  So the first experience a fight or a script gives ends it. A character
  brought from the game before (*Curse* from *Pool of Radiance*) can be
  modified if its experience is one of these. From *Curse* to *Gateway* a
  human who changed class cannot (their `levelAtChange`); OpenGoldBox has no
  change of class yet. *Pools of Darkness* and *Treasures* also allowed it
  from a testers' command-line switch, which OpenGoldBox does not offer.
- **What changes.** The six scores, exceptional Strength and the maximum
  Hit Points; from *Curse* on the name too, up to 15 letters (*Unlimited
  Adventures* refuses another member's name, and its roll's Modify shows no
  name, which creation asks next); and in *Treasures* a magic-user's spell
  book, its first- to third-level spells chosen again as at creation (its
  Keep runs the creation's choice again, and its manual names spell books
  among what Modify changes). The character keeps the levels its creation
  trained it to.
- **Scores,** a point a step. Raising stops at the race's highest (in the
  originals Strength's was by gender; OpenGoldBox uses the male limit for
  every gender). At Strength 18, the race's highest, a fighter (from *Curse*
  on a fighter, paladin or ranger) raises its exceptional Strength instead, a
  point at a time, to its race's limit (18/00 for every race that can have
  Strength 18; see [exceptional Strength](#exceptional-strength-follows-add));
  lowering takes the exceptional Strength first, to 18 even, then the score.
  Lowering stops at the race's lowest and the class's minimum (a
  multi-class's own row). No other limit applies: the Wisdom of 13 creation
  gives a cleric multi-class may be lowered to the class's 9, as in every
  original.
- **Hit Points,** a point a step, between a lowest and a highest worked out
  from the class levels and the Constitution, and divided among a
  multi-class character's classes:
  - *Pool of Radiance:* the lowest is a point a level (two at a ranger's or
    monk's first level), the highest each die's top (d8 cleric, d10 fighter,
    d4 magic-user, d6 thief); each with one level's Constitution bonus, the
    lowest at least 1.
  - *Curse* and *Gateway:* the lowest as *Pool of Radiance*'s, with *Curse*'s
    bonus for one level (its single fighter's, paladin's or ranger's extra
    from 17 up, doubled for a first-level ranger). The highest is each
    class's die's top plus its Constitution's points a level (a fighter's,
    paladin's or ranger's 3 to 5 at 17 to 19, anyone's 2 at 16 and up) at
    every level, and past a class's Hit Dice a fixed amount (a fighter's 90
    and 3 a level, a cleric's 72 and 2, a magic-user's 44 and 1, a thief's 60
    and 2, a ranger's 88 and 2).
  - *Secret:* *Curse*'s, each class with its own bonus, and past their Hit
    Dice a fighter or paladin 88 and 2 a level.
  - *Pools of Darkness*, *Treasures* and *Unlimited Adventures:* the lowest
    is a point a level and past a class's Hit Dice a fixed amount (as many as
    its dice's levels, then 2 a level, a fighter's or paladin's 3, a
    magic-user's 1), with every level's Constitution bonus when the total is
    above 0. The highest is each die's top with its Constitution's points at
    each level of the dice, and past them 2 a level (a fighter's or
    paladin's 3, a magic-user's 1).

  A lower Constitution brings the Hit Points down to its new highest, a
  higher one up to its new lowest; it moves them no further. A step on the
  Hit Points never moves them the other way: Hit Points left above the
  highest (the kit's knight) keep their value unless lowered (Bugs). The character's current Hit Points are
  its new maximum.
- **Keep and Exit.** Keep keeps the changes and Exit leaves the character as
  it was. From *Curse* on, Keep works out again the Hit Points the dice gave
  (the original's hpRolled, which Raise Dead's loss is reckoned from): the
  maximum less the Constitution's share of it; *Pool of Radiance* keeps its
  dice's.
- **The screen** is a window over the party screen with a row for each
  score and the Hit Points, each with a lower (−) and a raise (+) button
  that turn off at its limit, the name (from *Curse* on) and *Treasures*'
  spell choices, and Keep and Exit buttons. Up and Down choose a row (marked
  with ">"), Left and Right lower or raise it, Enter keeps and Escape exits
  ([Keyboard shortcuts](CAMPAIGN-GUIDE.md#docs-keyboard)). The originals' menus differ a little from
  game to game (Keep Exit; Add Subtract Keep Exit; the kit's Next Previous
  Add Sub Keep Exit); OpenGoldBox's is the same in all.
- **Left out, as they change nothing here:** the originals' reset of a
  cleric's first-level slots on a change of Wisdom (OpenGoldBox works the
  slots out from Wisdom), their "modified" mark (read only for an NPC's
  share of treasure) and the kit's taking off of every readied item
  (OpenGoldBox's scores are the character's own, without its items).
- **Saves** keep the changed numbers in the character's creation data, after
  its roll, so they need no new campaign format. A character never modified
  is saved as before.
- **The SRD rules' creation is unchanged:** it has no Modify, and the
  button is not shown under the SRD rules.

The rules are `OpenGold.Rules.Original`'s `modify_allowed`,
`modify_hit_point_minimum`, `modify_hit_point_maximum`, `modify_step` and
`modified_rolled_hit_points` (`modify.cpp`), keyed by game, behind
`rules::CharacterRules::modifiable`, `modified`, `modify_renames` and
`modify_while_made`; the party's `CampaignParty::modify` and the creator's
`CharacterCreator::modify` take the changed draft. Tests:
`tests/original_modify_tests.cpp` and, on the real screen,
`tests/original_modify_view_tests.gd`.


<a id="docs-original-rules-combat-plan-step-4"></a>
### Combat (plan step 4)

Started 2026-11-12, needed by every later game (docs/CAMPAIGN-GUIDE.md). What the
original does, from *Pool of Radiance*'s combat units (`combat.pas`,
`cbtacts.pas`, `combatai.pas`, `fxengine.pas`, `charhlp.pas`, `postcbt.pas`):

- **The round.** Each creature's initiative is d6 plus its Dexterity missile
  adjustment, at least 1; a side taken by surprise loses 6 in the first round.
  The highest initiative left acts next, ties settled by a fresh d100. A
  creature acts until its actions end. Delay lets it act again later in the
  round; Guard ends its turn ready to strike. At the round's end the clock
  moves a minute, each dying creature bleeds 1 and dies past −9, and a side
  with no one able to act loses.
- **Combat size.** Every player character in the six Forgotten Realms
  campaigns occupies one square, even when drawn with the tall icon.
  Weapons use their small or man-sized damage against those characters.
  Their height grants no immunity to Charm Person or Hold Person.
  Monsters keep the combat dimensions in their records.
- **Movement** counts half-moves, twice the creature's movement: a straight
  step costs 2, a diagonal 3, times the ground's cost. The movement is the
  creature's own, or what its readied body armor sets, then slowed by the load
  it carries ([Encumbrance](#docs-original-rules-encumbrance)).
  The ground's cost is the terrain table's for the square stepped onto
  (`rules::Battlefield::move_cost`; *Pool*'s squares all cost 1, and its
  steps spend 2 or 3 whatever they cost). A creature larger than one square
  needs what its dearest square costs but spends its top-left square's. A
  diagonal step may pass a wall's corner (`cbtmap.pas`, ProbeDirection looks
  only at the squares stepped onto). The computer steps only while the step
  leaves it some movement, except in *Pool* (`combatai.pas`, AiCanStep), and
  a single half-move left as the move menu closes is lost (`combat.pas`).
  This is the Options screen's **Original movement** (`[original_movement]`,
  per game, on by default; [Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)): off, a fight
  moves as OpenGoldBox did before, every walkable square one step, no corner
  passed, a large creature paying for its dearest square, the computer
  spending its last half-moves and a last half-move kept. The fight boards
  carry each square's cost (Buck Rogers' arenas, and Pool's, Curse's,
  Gateway's, Champions', Death Knights' and Treasures' fields out of doors; indoors,
  Curse's, Gateway's, Champions' and Death Knights' rough floor, the rest
  costing 1). Those titles and *Secret* roughen the floor of an enclosed
  square their map flags (`combatst.pas`, DecorateCell; #892, #912): a square
  with a wall, no doorway and no two opposite walls unless all four, whose
  event byte has bit 40h (*Curse*, *Champions*, *Death Knights*, *Secret*) or
  is 80h (*Gateway*, not underwater). Each of the square's middle spots still
  plain floor becomes terrain 26 on 1-5 of a d10, costing 2 with clearance 2,
  so one standing on it sees over a wall; each plain floor square beside it
  terrain 27 on 1-9, costing 1. *Curse*, *Gateway* and *Champions* draw them
  with tiles 34 and 35, *Death Knights* with 38 and 39; *Secret* draws them
  with tiles 25 and 26 and both cost a plain step there. In the shipped
  *Death Knights* and *Secret* maps every flagged square has a door in its
  walls, so it stays plain; a square past the map's edge, walled all round,
  can still roughen from the flagged square it reads across the map. The fixed-dice route tests play with it on:
  Pool's earned campaign (its fixed fight seed chosen for it), Curse's
  routes ([games/curse.md](PROJECT-REFERENCE.md#docs-games-curse), Original movement), Secret's
  story route and earned ending ([games/secret.md](PROJECT-REFERENCE.md#docs-games-secret)), Pools
  of Darkness and the Gateway and Treasures earned endings.
  Leaving an enemy's side gives it a free attack, against the mover's rear
  Armor Class; stepping next to a guarding enemy draws its strike.
- **Distances are in squares.** The Gold Box games, Buck Rogers' included,
  count every distance in squares, as their manuals do. The turn's heading
  shows the movement left as "Move 4 squares", as the original's "Move Left"
  does: half the half-moves, rounded down (`combat.pas`). The character
  sheet's weapon range is headed "Range (squares)", or "Range (sq.)" on two
  lines where the table is narrow. The SRD rules show feet, 5 to a square.
- **To hit:** d20 against THAC0 minus the target's Armor Class; a natural 1
  misses and a natural 20 hits. A creature struck from several sides is hit
  from behind with its rear Armor Class (no Dexterity or shield). A thief in
  light armor with a light weapon backstabs such a target for multiplied
  damage: x2 at thief levels 1-4, x3 at 5-8, x4 from 9 ((level - 1) div 4 +
  2, as *Curse* and the later games reckon it; *Pool*'s own level div 4 + 2
  is a bug, fixed: Bugs). Missiles lose accuracy with distance in bands.
- **A script's to-hit cells.** In *Pool*, *Curse* and the Buck Rogers games a
  script may set
  PARTY_THAC0_MODIFIER (*Pool*'s 6E71h) and MONSTER_THAC0_MODIFIER (6E70h)
  before a fight, signed bytes added to the attack rolls of the party's side
  and of the monsters' (`fxengine.pas`, AttackRoll); the fight's end clears
  them (`postcbt.pas`). *Pool* sets them in the kobold caves' narrow
  passages (monsters 2 better, the party 2 worse), the nomads' camp, the
  Lizard Keep's catacombs and ambush, Valjevo Castle and the three
  wilderness windows. Played since 2026-11-30 (`add_script_to_hit`); before,
  the game only cleared them. *Matrix Cubed* sets the monsters' (7F70h) for
  the prison's guard dog, 2 worse for each volunteer it has dropped back down
  the hole (ECL1:80, 9093h); played since 2026-12-22.
- **Attacks** are rates per two rounds; a monster has two attacks with their
  own dice; a readied weapon replaces the first, with Strength and its magic.
  A fighter sweeps through level-0 enemies around it, one attack each up to
  its level. Damage stops a spell being cast. Attacking a helpless creature
  kills it.
- **Down:** 0 Hit Points is unconscious, below 0 dying, more than 9 below 0
  dead. Bandage saves the first dying member. After a won fight the dying
  wake unconscious.
- **Continue Battle.** When a round ends with the party standing and no enemy
  able to fight, every game but the Buck Rogers ones asks whether to continue
  the battle (`combat.pas`, EndOfRound; not after a quiet fight's round limit,
  nor in Gateway's maze fights). Yes plays another round, to bandage the
  dying, pick up what lies on the field or move; the dying the win would have
  woken bleed on. The question comes back as each such round ends, and No
  ends the fight won. The game asks it in a dialog (Continue battle or End
  battle; Escape ends it); a check with no player, and any host that does not
  ask (`CombatDemo::ask_to_continue`), takes the win at once. Played since
  2026-11-30 (`rules::Snapshot::battle_may_continue`, the command
  `continue_battle`).
- **Attack Ally.** A member of the party's side may strike its own side
  (`cbtacts.pas`, CheckAttackAlly). The game first asks "Attack Ally"; yes
  sets ATTACKED_ALLIES (*Pool*'s cell 6E33h, which the nomads' camp reads
  after each wave, ECL7:17), and every NPC still on its feet, a companion or
  a creature fighting beside the party, turns hostile and drops its target.
  The computer never attacks its own side, and the monsters are never offered
  one another. Played since 2026-11-30; before, the original rules offered no
  attack on the party's own side, so only the SRD fight could set the cell.
- **Morale:** monsters only, from the record's morale and the share of Hit
  Points lost, and the group's; a broken monster flees or, when it cannot
  outrun its enemies and is not stupid, surrenders.
- **Spells** with a casting time take effect at the caster's next action and
  are lost to damage before then. Saving throws: d20 with its bonuses against
  the category's number; 1 fails and 20 saves.
- **The original's AI** takes a stance, checks morale, then tries an item, a
  spell it began, turning undead, a spell, its best weapon, a target and its
  moves and attacks, and guards when nothing else is possible.

*Curse of the Azure Bonds* keeps this loop and turn order and adds monster
attacks (engulfing, eye rays, hugs, claws and rakes), dual-class levels and
many spells.

**Where it lives:** `src/OpenGold.Rules.Original` gains the combat session and
the rules module behind the interfaces the SRD rules implement (`RulesModule`,
`CombatSession`), so the game's fights, party and screens drive either. Monsters
fight with their records' own values (THAC0, Armor Class, Hit Points, attacks,
movement, saving throws, special abilities) and award their records'
experience; party members' numbers come from their original-rules sheets and
gear.

**Steps,** each with its tests:

0. Groundwork: Strength's to-hit and damage, armor movement, attack rates and
   the to-hit rule in the tables; the original's item types; the movement grid
   shared, with the original's step costs. *Done 2026-11-12:* the tables in
   `original_rules.h`, the item types' property bits
   (`ItemTemplate::properties`), and `opengold/movement_grid.h` with its step
   costs (`StepCosts`).
1. A melee fight between original-rules characters and a monster record
   resolves: initiative, turns, movement, to-hit, damage, unconscious, dying
   and death, the result, saving and restoring mid-fight. *Done
   2026-11-12:* `original::rules_module()` (`original_combat.h`) runs a fight
   behind the game's rules interface; a character fights unarmed as the
   original's characters start (1d2 with Strength), a monster with its
   record's numbers (`combatant_from_record`). `opengold_original_combat_tests`
   plays two fighters against three kobolds, checks every Hit Point against
   the log, and replays a fight from its seed and from a mid-fight save. A
   creature down is out of the fight and no target; the original's
   "helpless" (sleep, paralysis) comes with the effects in step 6. A fight
   ends only as a round ends (`EndOfRound`): the creatures with turns left
   still take them after a side is down, and the dying bleed first. On a full
   tie of initiative and d100 the later creature acts first (`NextCreature`).
2. The real monster records, their readied weapons and their statistics. *Done
   2026-11-12:* `combatant_from_record(record, readied)` works out a
   creature's numbers as the original does at the start of every fight and
   turn (`RecalcStats`): Strength unarmed or with a weapon that takes it, the
   weapon's dice and magic, an elf's +1 with swords and bows, ammunition's
   magic, the best armor, shield, ring and protective magic, Armor Class from
   behind, and armor's weight on movement. Beside magic body armor the ring
   adds nothing, nor a cloak from *Pools of Darkness* on (*Dark Queen*'s and
   *Unlimited Adventures*' cloak of type 3Ah does), nor what hangs from the
   neck in *Treasures*, though a cursed one still harms
   (`AddItemArmorAdjust`; `hero.c`, `item_ac`). Every one of *Pool of Radiance*'s
   172 records fights with sensible numbers, and the Slums' kobolds fight a
   party to the end.
3. The rest of melee: free attacks, guarding, delaying, attacks from behind,
   backstabs, sweeps, bandaging. *Done 2026-11-12:* creatures face one of
   eight directions and turn toward an attacker until a third attacks them in
   a turn; the attacks on a creature and their angles count toward an attack
   from behind (its Armor Class from behind) and a thief's backstab (that
   Armor Class less 2, level div 4 + 2 times the damage). Stepping away from
   an enemy draws its free attack; a guard strikes an enemy coming next to it;
   Delay acts again at initiative 1; a fighter among more level-0 enemies than
   its attacks sweeps through up to its level of them; bandaging needs the
   dying member next to the one bandaging (the user, 2026-11-12). Guard is
   offered to every creature until step 4 tells ranged weapons apart: the
   original offers it only without one, or with a throwable one.
4. Missiles: rates of fire, ammunition, distance, thrown weapons. *Done
   2026-11-12:* a readied weapon whose type's range is above 1 is a missile
   weapon (`original::Missile`). It reaches its range less 1, counted as the
   original counts a line (2 a straight step, 3 a diagonal one, halved), at
   a target it sees, with no penalty for distance (the user, 2026-11-12). It
   attacks at its rate of fire (at least once a round), no more often than it
   has shots. A bow shoots the readied arrows, a crossbow the quarrels, a
   sling needs nothing, and a thrown weapon is its own ammunition: each shot
   spends one, and the last thrown weapon leaves its thrower empty-handed.
   With an enemy next to it a creature cannot shoot, unless its weapon is one
   it throws with Strength (a dagger, hand axe, spear or javelin), which then
   strikes as in melee; only such a weapon, or none, can guard. Sight weighs
   the original's heights (step 7). One thing waits for step 7: the shots
   spent leave the party's inventory, as the original drops a thrown weapon
   in the loot.
5. Morale, fleeing and surrender. *Done 2026-11-12:* a creature whose
   record's NPC byte is 0x80 or more checks its morale as its turn starts
   (the player's characters never do). It holds while its morale (twice the
   byte's low 7 bits, 0 past 102) is at least the share of Hit Points it has
   lost, and an enemy of the party also holds while the opposition's Hit
   Points left (in steps of 5, as of the round's start) are at least 100 less
   the encounter's morale. Broken, it flees in panic when no enemy is faster
   (the reconstruction's comment says "twice as fast", but its arithmetic
   compares the movements themselves, and this follows the arithmetic),
   surrenders with Intelligence 6 or more, and fights on otherwise; it may
   rally at its next turn. A creature fighting beside the party but not in
   it, without a morale of its own (0, or past 102), takes the encounter's;
   the party's own NPCs keep theirs, so one a script added with morale 0
   breaks at its first turn, as in the originals (combatst.pas,
   `InitCreatureCombatData`, which sets only `notPcNpc` creatures). Only the
   computer's turns check morale: a led NPC's do not (combatai.pas,
   `CombatAiControl`). A creature on the field's edge with a step left can
   flee: it
   gets away with no enemy in sight or more movement than the fastest enemy,
   or on 1 in 2 when they tie. With none of the party left fighting, the
   party has fled when one of its own characters got away, and is defeated
   otherwise. Its NPCs cannot keep it from defeat: with no player character
   standing or got away, a party whose NPCs beat the enemy is defeated all
   the same, and in *Gateway* the fight ends as soon as no player character
   stands (postcbt.pas, `DetermineCombatResults`; *Gateway*'s combat.pas,
   `CountTeams`). Where a panicked creature runs is the AI's (step 9), along the
   party's facing (step 7). Left for later: what the game does after a
   flight: the members left behind are lost, as in the original.
6. Saving throws, then the monsters' special abilities (MONnSPC). In parts:
   - 6a. *Done 2026-11-12:* a creature's effects (a monster's from its
     record) with their minutes, which a round ages by one; those that end at
     0 Hit Points end as a creature goes down or leaves the field. Saving
     throws: a natural 1 fails, a 20 saves, otherwise the roll with the
     readied items' save bonus and the modifier against the creature's
     number. A helpless creature (asleep, paralysed, nauseous or charmed by a
     snake) loses its turns and makes no free attack or guard strike; an
     attack on it is one blow of its Hit Points and 5 more, which leaves it
     dying, and one made helpless partway through an attack is hit by the
     rest.
   - 6b-1. *Done 2026-11-12:* what a hit that leaves its target standing
     carries, by the attack that hit (a secondary attack resolves before the
     primary): poison, which kills unless saved against; paralysis (a ghoul's
     sparing elves); mummy rot, which stops healing until it is cured (but
     for 1 Hit Point each 10 days), takes 2 Charisma each month and kills for
     good after 1d6 months (*Unlimited Adventures*' and *Dark Queen*'s too);
     a stirge's drinking until it has had 12 to 15
     and flies off; a holding bite on a victim of Strength below 19, which
     bites from behind with 3d4 each turn; and a rear-claw rake after both
     claws hit. Immunity to paralysis and poison saves but on a natural 1.
   - 6b-2. *Done 2026-11-12:* level drain, with no save. Each level takes
     the Hit Points of one of the creature's levels from its maximum and its
     current; below level 2 it is dead forever. Otherwise the class whose
     level took the most experience loses a level, with its THAC0 and saves,
     and a victim left with no Hit Points is killed. A creature's numbers as
     the fight leaves them (levels, effects still running) go back to the
     game with its Hit Points (`VitalState::resources`).
   - 6c. *Done 2026-11-12:* defenses. A creature's blows land with its
     striking item (a thrown weapon, a launcher's arrows or quarrels, else
     its readied weapon; none for natural attacks), whose magic, silver and
     weapon class the defenses weigh: magic needed against characters and
     creatures below level 4, silver or magic, a wraith's (half from
     silver), halving by slashing, piercing, bludgeoning or magic, missile
     and boulder evasion from afar, holy water and oil. A troll regenerates 3
     a round from the third round after its first wound and rises again,
     whole, 3d6 rounds after anything but fire or acid downs it (a flame
     tongue's blow is fire); plain regeneration heals 3 a
     round. One that fights while down stands again with 6 less its wounds
     and falls dead 1d4+1 rounds later. Displacement turns aside the first
     attack each round, blinking every attack until the blinker has acted (in
     every game after Pool of Radiance, once it has: `EffBlinking`).
     An invisible (camouflaged) creature cannot be singled out but by one
     that sees the invisible, and is 4 harder to hit; attacking makes it
     visible, and so does casting a spell or using an item's, in a fight or a
     camp (`RemoveInvisibility`). A gazing monster cannot single out one holding up a mirror or
     the wooden holy symbol. A mummy's fear paralyses its enemies for 1d4
     rounds as the fight starts, unless saved against (+1 for a side of 6, +2
     for a human) or immune to paralysis.
   - The gazes, the lightning breath and the ankheg's acid fire only when
     the original's AI acts for a monster with a target (MONSTER_SPECIAL), so
     they come with step 9.
7. Into the game: fights in the campaign under the original rules, on screen.
   *In part, 2026-11-13:*
   - **Items stay the original's:** under the original rules an item's key is
     its record (`por::original_item_key`, without its readied byte and
     count, which the inventory keeps). The module reads the item types and
     the monster records from the game's folder (`original::Content`).
     Readying follows `ToggleReadyItem`: the class's items only, two hands at
     most, one item in each place but two rings, one stack each of arrows and
     quarrels, and a cursed item stays readied until Remove Curse frees it
     (Remove Curse and cursed items, below). A character's numbers are its
     sheet made into an original record, run with its readied items through
     `RecalcStats` as a monster's are. Its coins are the party's, so they
     weigh nothing (docs/PROJECT-REFERENCE.md).
   - **Town fights:** an area's monsters fight as their own records. Each is
     worth its record's experience (its award, and so much a Hit Point) shared
     among the party's members (`DetermineLootExp`), and then among each
     member's classes. A monster below 0 Hit Points, or one that
     surrendered, is beaten.
   - **Checks outside fights** take the original's chances: picking a lock by
     Open Locks, climbing by Climb Walls and forcing a door by Strength's
     open-doors table (`BashDoor`). Pool, Curse, Secret, Gateway and Champions use the
     barred column for a wizard lock. Strength 18/91–99 opens it on 1 in 6,
     18/00 on 2 in 6, 24 on 7 in 8, and 25 automatically. A member too weak
     to roll suppresses another Bash until the party moves. The members after
     that character still try. In Curse, Secret, Gateway and Champions, Pick
     at a wizard lock spends the choice, and Knock spends a memorized spell
     to pass the barrier for one step (`explore.pas`, `BashDoor`,
     `ResolveMovement` and `PartyCastsKnock`).
   - **Rest:** the camp's long rest is a day, which heals each member 1 Hit
     Point (`CheckRestingHeal`); the short rest heals nothing. The original's
     rest of any length, and memorizing, come with magic (plan step 5).
   - The Character Pool offers original-rules characters: four of each class
     a race may be, rolled the same each time.
   - `opengold_original_campaign_tests` and the game's
     `opengold_godot_creation_expedition_original` play the Slums under the
     original rules, the second on screen.
   - **Counts:** a fight takes a member's readied stacks and charges from
     its inventory (a charged item of the original's counts its charges) and
     reports what is left, which the inventory keeps: the arrows, quarrels or
     thrown weapons a missile spends, a potion drunk, a wand's charge. Arrows
     and quarrels are found by their item type (73, 28), as `RecalcStats`
     files them; step 4 had looked for them by their type's place, so no bow
     found its arrows.
   - **Treasure's experience:** a won fight's monsters' coins, gems and
     jewelry, and 400 for each plus of a magic item, add to its experience
     (`DetermineLootExp`).
     The six Forgotten Realms and three Krynn campaigns add scripted treasure
     to the monsters' treasure before rounding denominations, dividing the award
     and applying class or prime-score adjustments. Their zero-monster treasure
     commands use the same award. The six Realms games, Champions and Death Knights
     count and pay the standing, non-animated members still in play. Fleeing
     leaves the enemy experience and the treasure behind. Champions values its
     five coin denominations at 1 XP per 100, 20, 10 or 1 coin, then 2 XP per
     steel. Death Knights and Dark Queen value steel at 2 XP. Pools of Darkness
     and Treasures award 2 XP per platinum. Each gem adds 250 and jewelry 2,200.
     Each script-authorized payout has its own experience claim, and an event
     rollback restores experience, money and
     claims together. SRD rewards are unchanged. Behavioral reference:
     [`EclCombat` and `PostCombat` at the retail 1.3 reconstruction](https://github.com/talonius/bc-pool-of-radiance/tree/0f8e89d2c73f0539606724c976ab0b75bda13ca5/src).
     No reconstructed implementation was copied. Existing saves retain their
     recorded experience; past rewards are not recalculated.
   - **Armor Class** counts down as the original's does on every screen, the
     shop's preview and auto-equip's comparison included.
   - **Backstab** in *Pool of Radiance* Original Rules uses the DOS
     multiplier of the thief's level divided by four, rounded down, plus
     two. This gives ×3 at thief level 4 and ×4 at level 8, including for
     multiclass thieves. A thief can backstab in leather armor or with no
     armor. Clubs, daggers, broadswords, longswords, shortswords, and unarmed
     attacks qualify. The defender must have been attacked and face directly
     away from the thief (`cbtacts.pas`, `IsBackstab` and `CalcWeaponDamage`).
   - **Readying mid-fight** (2026-11-14; `ToggleReadyItem`, `RecalcStats`,
     `RecalcAttacksLeft`): a fight gets each member's record and carried
     items through the rules seam (`CharacterProfile::record`,
     `Participant::character_record`, the inventory's names), and each
     monster's from its record and MONnITM items (`Content::gear`). On its
     turn a member may equip or unequip an item in the combat Inventory
     dialog, as the original allows readying
     (the class's items, two hands, one in each place but two rings, one
     stack each of arrows and quarrels, a cursed item kept); it takes no
     action. The creature's numbers are worked out again from its record and
     items, what the fight has done to it (drained levels, effects, Strength)
     kept, and one that has not attacked yet this round gets the new
     weapon's attacks, one that has no more than those. The original's AI
     readies its best weapon and shield at its turn (`EquipWeaponAndArmor`,
     `CalcWeaponPriority`) and readies another weapon when an enemy is next
     to its bow. The fight reports the items readied and what is left of
     each, which the inventory keeps; a save mid-fight keeps them (combat
     checkpoint 21). Secret's and the later records' item limits (their class
     bits) are read from them.
   - **Readied items' own effects** (2026-11-14; `ToggleReadyItem`,
     `ToggleItemEffect`, `EffGrantItemEffect`): an item readied lays the
     effect its byte 61 names on its bearer for as long as it stays readied,
     in a fight and from its start, and one put away mid-fight takes it with
     it. In *Pool of Radiance* the special byte (62) names a handler, and
     those that grant are 128 to 130, 133, 134, 136, 138 and 139 (the Ring
     of Fire Resistance's 61, which takes 2 off each die of magical fire, the
     Cloak of Displacement's 89), and 131, the
     Gauntlets of Ogre Power's, gives a power instead (below); from *Curse*
     on the byte's 0x80 alone does (in *Champions* and *Death Knights* 0x82
     as well: *Champions*' cursed berserking swords), the effect read by the
     fight's numbers
     (rings of invisibility, cloaks of displacement, *Secret*'s luckstone and
     giant-bane sword). A record that holds the effect already, as a
     monster's saved with its items does, keeps one. A flame tongue (6, in
     *Pool of Radiance*, *Curse* and *Gateway*) strikes 1 better and harder
     at a regenerating creature (creature type 10), 2 at a cold-using or
     avian one (9, 12) and 3 at the undead (4), and its blow is magical
     fire, so a troll it fells stays down (`EffFlameTongue`, `EffTrollBurn`,
     as fire and acid spells keep one down). *Curse*'s dragon slayer (75)
     strikes a dragon (type 3) 2 better for three times a d12, 4 and the
     Strength bonus, as *Champions*' does (`EffDragonSlayer`); its bane
     weapon (76, the Frost Brand) strikes creature type 8 3 better and
     harder (`EffBaneWeapon`); and its berserking sword (77) turns its bearer
     at each of its turns on the creature nearest it, of either side, joining
     the side against it, fighting under the computer's control and casting
     nothing (`EffBerserk`). *Pool of Radiance*'s undead slayer (3) strikes
     the undead (type 4) 2 better and harder (`EffUndeadSlayer`).
     *Curse*'s ring of spell failure (74) spoils half its bearer's spells in
     a fight: a memorized one is kept, an item's charge is spent and the
     caster's actions end (`magic.pas`, `CastSpell`). In camp it spoils half
     too: a memorized spell is kept, and an item's charge in *Curse* but not
     in *Gateway*. Its bearer, and that of
     *Curse*'s dragon slayer (75), strikes no enemy leaving its side, there
     and in *Gateway* (`cbtacts.pas`, `AttacksOfOpportunity`). *Champions*' mace of
     disruption (117) destroys the undead its records flag and strikes the
     others they flag twice as hard; *Death Knights*' strikes twice as hard
     at all it flags and destroys every other undead (`EffDisruption`).
     *Gateway*, *Pools of Darkness* and *Unlimited
     Adventures* grant by the byte's 0x80 alone, as *Curse* does (the kit's
     `item_effect`); *Treasures* by 0x0F and 0x8F too, but never Spiritual
     Hammer's own effect (23); each read by its game's numbers (Effects of the
     later games, below). *Pool of
     Radiance*'s aligned weapons (special byte 132) leave the hand of another
     alignment and burn it for their effect byte's high half
     (`EffAlignedWeapon`), and its boulder (135) needs a Strength of 19
     (`EffBoulder`); *Dark Queen*'s item of effect 140 turns whoever readies
     it to stone (`power_stone_self`), though not as a saved game that has it
     readied loads.
   - **Remove Curse and cursed items** (`magic.pas`, `SpellRemoveCurse`;
     `temple.pas`, `RemoveCurse`): the spell lifts a Bestow Curse, or with
     none to lift frees its target of one cursed item, which stays its
     owner's. *Pool of Radiance*'s lifts the curse off the first cursed item
     carried, which stays in hand and may then be put away. The later games'
     puts the first one carried away, worn or not, still cursed, so a cursed
     item packed before a worn one takes the spell; *Dark Queen*'s and
     *Unlimited Adventures*' (`spellfx.c`) pass over one in the pack. It does
     the same cast in a fight or in camp, read from a scroll and bought at a
     temple, which offers it to anyone who carries a cursed item. The Fix
     casts it only on one under a Bestow Curse (`camp.pas`, `CampFixMenu`).
     Under the SRD rules the freed item is lost instead (MAGIC-1).
   - **Readied items' powers** (2026-11-30; `ToggleItemEffect`,
     `RecalcAbility`, `RecalcSpellSlots`, `RecalcThiefSkills`): a special
     byte from 81h gives, while its item is readied, a power by its low
     bits, worked out from the character's own scores
     (`abilities_with_items`): a girdle of giant strength (85h) the Strength
     its effect byte gives (0 for 18/00, 18 more than the byte above, up to
     24 in *Curse*'s table) and gauntlets of ogre power (83h, from *Secret*
     on) 18/00, where better than its own. *Pool of Radiance*'s gauntlets,
     handler 131 (`EffGauntlets`), give 18/00 where that beats the current
     Strength, and putting them away gives the old Strength back (2026-12-18);
     *Curse* and *Gateway* have no such power, and their treasure never makes
     the gauntlets. In *Curse* and *Gateway* (and
     *Treasures* for Dexterity) Gauntlets of Dexterity (82h) 4 Dexterity up
     to 6, 2 up to 13 and 1 above, an ioun stone (88h) 1 to the score its
     effect byte names below 18, Gauntlets of Fumbling (8Ah) 2 less
     Dexterity, a Girdle of the Dwarves (86h) 1 Constitution for 1
     Charisma, a Hat of Stupidity (8Ch) Intelligence 7 and a Robe of
     Powerlessness (8Dh) Strength and Intelligence 3. A Ring of Wizardry
     (81h) doubles the magic-user slots of spell levels 1 to 3 in *Curse*,
     *Gateway* and *Champions*, of level 5 in *Secret*, *Treasures*, *Pools
     of Darkness*, *Dark Queen* and *Unlimited Adventures* (the last two
     count the first ring alone); as it comes off,
     the memorized magic-user spells of each level past the slots it leaves,
     in memorized order, are forgotten (`ToggleItemEffect`; the
     `[ring_spells]` option keeps them, DEVIATIONS.md); Gloves of
     Thievery (8Bh) pick pockets at level 5 and open locks at level 7 at
     least, 5 better past them, and from level 7 every skill 5 better (the
     original's left-over sum), and Gauntlets of Dexterity make a thief
     below level 4 one of level 4 and give a higher one 10 more at every
     skill (*Curse*, *Gateway*, *Champions*). The sheet, the rest's
     memorizing, the checks and the fights all take them. A ring put away
     leaves the spells memorized past its slots uncast until it is readied
     again (docs/PROJECT-REFERENCE.md). The Girdle of the Dwarves changes maximum Hit Points
     from the stored rolls and capped Constitution bonuses divided by class
     count. Current Hit Points follow the difference down to a floor of zero.
   - **Effects of the later games** (2026-11-15; `canonical_effect`, their
     `effhndlr.pas`, judged by what each handler does): *Gateway*'s are
     *Curse*'s, code for code, but for 160, which ends Spiritual Hammer as
     *Pool of Radiance*'s 137 does, 99, 111 and 117 (fighting on while
     down, proof against paralysis and poison, holy water), which keep *Pool
     of Radiance*'s numbers as their handlers are its own, and its own 126, 148 to
     159 and 161 (`gateway_effect_offset` higher; 2026-12-02 for 99 to
     117, which before did nothing). *Treasures*' are *Pools of
     Darkness*'s to 127 (its engine's, `darkness_canonical_effect`); past
     them its own (128 to 160, `vga_effect_offset` higher), but for 156,
     which holds its bearer still as *Curse*'s 136 does. Before, these games'
     records were read by *Pool of Radiance*'s numbers: *Treasures*' carrion
     crawler, whose 88 is a paralyzing touch, breathed lightning.
     *Gateway*'s route raises at Sundabar's temple the member its shambling
     mounds smother.
   - **Lightning Bolt by game** (2026-11-15; each game's `magic.pas`,
     `SpellLightningBolt`, and spell table row 51; the kit's `spellfx.c`
     and `spelltab.c`): its bolt runs 8 squares in *Pool of Radiance*, 9 in
     *Treasures* and 7 in *Curse*, *Secret*, *Gateway*, *Pools of
     Darkness* and the kit; it reaches 4 squares and 1 a caster level to
     *Gateway*, 4 a level in *Secret*, the 256-color games and the kit.
     OpenGoldBox ran *Pool of Radiance*'s in every game (its own bug,
     fixed; `original::spell(51, game)`). *Treasures*' path is its own
     since 2026-11-16 (its `LightningPath`, for every bolt: the spell, the
     javelin and the breath): each leg costs the distance it walked, at
     least 2, so creatures on the way do not shorten the bolt as *Pool of
     Radiance*'s cumulative count does; indoors a wall or rough square turns
     it back, a first turn within 8 of the caster costing the distance
     walked so far again; out of doors (the overland) it runs on through
     them; the field's edge ends it (Bugs). *Curse*'s, *Secret*'s,
     *Gateway*'s and *Champions*' legs likewise each cost only the distance
     they walk (no least 2), since 2026-12-16 (#892): a leg also ends on
     ground costing more than a plain step, such as their rough dungeon
     floor, and the bolt runs on from there no shorter (Bugs). The other
     games keep *Pool of Radiance*'s path.
   - ***Gateway*'s alike-numbered effects** (2026-11-15; its `effhndlr.pas`,
     `cbtacts.pas`, against *Curse*'s, handler by handler and condition by
     condition): its shambling mound engulfs on 1 to 4 of a d10 at each hit
     of its first attack, not on two hits (57); its owlbear squeezes with two
     blows of 2d8 (144) and hugs none held already (96); one held, engulfed
     or hugged cannot cast (58, at its turn's start); its petrifying gaze
     reaches only one it sees within 20 squares, not one invisible (83); its
     giant slug spits 1d12 (86); its poison rides the first attack (64) and
     its paralysis both (67); holy water harms its mummy in full (60); and
     its fight's start neither hides a ring's wearer nor stands up one that
     fights on while down (56, 99).
   - ***Gateway*'s own effects** (2026-11-15): its stirge takes hold on 1 to
     4 of a d10 and drinks with two blows of 1d4 (149, 150); its squid
     constricts so and squeezes with two of 1d2 (155, 156; Bugs); its harpy's
     touch charms unless saved against as a spell (154); its mummy's touch
     diseases at once (159); Vaalgamon regenerates 1 a round (161); its
     black dragon surrenders below 20 Hit Points when the last of its side
     (158); a weapon of Icewind Dale (name word 144) or of stonecutting (250)
     does double to the creatures marked for it (151, 153), and glacier
     armor (137) halves a fire creature's blow (152); fire harms one
     vulnerable 1d6 more, and 1d6 again unsaved (148); and its paralyzing
     gaze holds its lock unless saved against as petrification (126).
     Not played: the flame tongue's bonus against dragons (157), which no
     record of the game carries.
   - **Powers and conditions corrected to the originals** (2026-12-22): a
     beholder of any game fires up to four rays a turn, each within its
     distance, and at every turn; one entangled or stunned in *Death Knights*
     or *Dark Queen* loses its turns and its free attacks, not its movement
     alone; fear hands a party member to the computer, which runs with it,
     until the fright ends, in every game that has it; a paralyzing touch asks
     its victim's immunities (Mind Blank among them) and magic resistance in
     *Secret*, *Pools of Darkness*, *Treasures*, *Unlimited Adventures* and
     *Dark Queen*, and not in the others; fire and magic do *Pool of
     Radiance*'s mummy 1 more a die; and a holder that falls lets its victim
     go in *Gateway* and *Treasures* too.
   - ***Treasures*' own effects** (2026-11-15): its harpy (132), glacier
     armor (135, word 128) and weapons of Icewind Dale (136, word 127) and of
     stonecutting (139, word 129) are *Gateway*'s; its kampfult crushes
     what it hits for 5 a turn (144); its yetis grab at an attack roll of
     20, squeezing 2d8, 4d5 or 6d4 a turn (149 to 151), and its remorhaz
     swallows whole so (155); its giant rat diseases one bite in 20 (145);
     its slug spits 1d13+3 (137); its hell hound breathes 7 of fire and its
     ice hound 7 of cold at one beside it (138, 154); its manticore fires six
     spines of 1d6 at one it sees within 10 squares, then moves and attacks
     (143); its gorgimera
     breathes stone twice a fight within 2 squares (148); its stone guardian
     takes half from the elements (133), a quarter from an edge or point
     (141), no effect at all (142) and dies by Stone to Flesh (134); its
     vilstrak moves twice as far in the first round (146); and fire harms its
     yetis half again (153). Since 2026-11-15 (rules5): the stone guardian
     takes nothing from a weapon whose type may be thrown (property 10h, a
     dagger, dart, hand axe, spear or javelin), even one swung in melee
     (141, EffResistItemTypes); its stone golem, while stone, slows an enemy
     it picks at each of its turns for 6 rounds, takes nothing from a weapon
     below +2, and no spell's effect or harm but Stone to Flesh's, which
     makes it flesh for two of its turns, a plain weapon harming it, before
     it returns to stone (147, EffSlowAura); and a yeti frightens the
     party as the fight begins where the script has set cell 54h (its
     surprise), each member that fails a save against petrification fleeing
     (152, EffFrightenAura, `rules::Encounter::frightening_surprise`).
     Since 2026-11-16 (treasure9) the romance (131), below. The greenhag's
     shape change (140) only changes its icon.
   - ***Treasures*' romance** (2026-11-16; its `romance.pas` and
     `effhndlr.pas`, EffInLove; `rules::Encounter::romance`): its scripts
     pair the party's leader and the NPC who joins it in Geildarr's Keep
     (ECL 17: Siulajia with a male leader, Jarbarkas with a female one, the
     NPC's number in cell 105h, the leader's name in E5h and the NPC's in
     F5h), and the scripts move the loves themselves too (cells 106h, the
     member's, and 107h, the NPC's; ECL 18's slap and apology). As each fight
     starts the two of those names, the last of each, take effect 131 and no
     one else keeps it (TagRelationshipPair). In the fight a foe felled by a
     lover (its weapon's, or the one acting) moves the other's love: 2 up
     for an evil foe, to 255, 20 down for a good one, to 0. A lover strikes
     1 better while both loves are 100 or more, and 1 worse while its
     beloved is not fighting, or while it loves 100 or more and is loved
     below 50. When a lover falls, the other, fighting still and loving it
     100 or more, goes into a frenzy (2 better to strike, 2 easier to be
     struck), the computer playing it (`CombatantView::computer_plays`) to
     the fight's end. At each camp, after the area's camp script, when both
     stand and a love has passed into another band of 25, the camp tells the
     LUCK file's scene for the two bands (101 to 113, its names and pronouns
     put in), and keeps the bands (cells 4Ch and 4Dh). At bands 0 and 4 the
     NPC leaves the party (104). At 4 and 4 the two propose over PIC 131, the
     party to accept (115) or refuse them: refused, the NPC leaves (116,
     117) and the member loses 6 Charisma for good, to 0, and its love is a
     refused one from now on, 2 worse to strike and 2 easier to be struck
     (`original::romance_refused`). Dispel Magic takes no love, nor a
     kampfult's crushing, a stone golem's stone or a yeti's grab (its
     `magic.pas`, SpellDispelMagic). The scene is told as the camp menu
     opens, after the map's camp entry and before the player chooses Rest,
     Fix, Crown or anything else (its `eclvm.pas`, EnterCamp, and
     `camp.pas`, CampMainMenu; `RolfTourSession::open_camp`, since
     2026-11-16). Until then OpenGoldBox told it only as the party rested
     or Fixed, so the Crown alone heard none.
   - **The party's facing** (2026-11-14; `combatst.pas`,
     `InitCreatureCombatData`; `combatai.pas`, `AiMoveStep`): the fight
     knows the way the party faced as it met its foes
     (`rules::Encounter::party_facing`, kept by combat checkpoint 22). Each
     creature starts turned along it, the party's enemies back toward it,
     and a fleeing one of the party's enemies runs along it, one of the
     party's side the other way.
     The original turns a party facing north to north-west and one facing
     south to south-east on the field (its `quadDir`), and so does this;
     *Pools of Darkness*'s and *Treasures*' fleeing turns one step further
     clockwise (north stays north, east gives south-east), as their
     `AiMoveStep` adds 1 (2026-11-15).
   - **Heights for sight** (2026-11-14; `pathing.pas`, `WalkLine`): the
     original's terrain tables give each battlefield tile a clearance (how
     high one standing on it sees from) and a blocking height, read with
     their costs and frames from the games' programs (*Pool of Radiance*'s
     START.EXE, *Curse*'s START.EXE, *Gateway*'s GAME.EXE, *Champions*' and
     *Death Knights*' START.EXE, *Treasures*' GAME.EXE) onto the wilderness
     fields
     (`rules::Battlefield::clearance` and `blocking`). *Dark Queen*'s and
     Unlimited Adventures' fields out of doors carry their `combtab.c`
     heights too (2026-12-16, #897), so their river's water, which no one
     may enter, does not stop an arrow; a tree on the same line does.
     Sight walks the original's line square by square (its `PathFind` and
     `NextPathStep`), both ends too, and a square stops it whose blocking is
     above the clearance of the looker's square: in *Pool of Radiance* some
     ground no one can cross does not stop an arrow, and in *Curse* one on
     its hills (clearance 2) sees over trees and rocks. A dungeon's field has
     no heights: its walls block, as the original's do. The original weighs
     only the looker's square, though its line walk carries a height from
     the looker's square to the same square's again; this follows it.
     Spells' aims and areas use the same line.
   - **The Krynn games' fields out of doors** (2026-12-16;
     `combatst.pas`, `BuildWildernessArena`): each grows its own field.
     *Champions*' two-square trees roll a d6 for their blocking top
     (terrains 32 to 37) and a d4 for their walkable trunk (38 to 41), where
     *Gateway*'s roll a d5 for each (#895). *Death Knights*' field lies on
     its terrain 69 (WILDCOM frame 37), read with its terrains 1 to 69 from
     its START.EXE, with its own chances of trees and its own scattered
     terrains; a wide river with fords crosses it, with no chance rolled,
     whenever the script's combat decoration byte (4BF3h) is set, as its
     wilderness controller (ECL1 record 17) sets it on the coast and clears
     it inland (#896).
   - **Treasures' fields out of doors** (2026-12-16, #893; `combatst.pas`,
     `LoadCombatTileSet` and `BuildWildernessArena`): while its overland is
     shown (cell 40h, set by the overland's script, ECL1 record 51) a fight
     is out of doors on *Death Knights*' field, grown from *Treasures*' own
     terrains 1 to 69 in its GAME.EXE with terrain 15's class, as the
     original always takes, and drawn with the 39 tiles of WILDCOM record 0
     in that picture's colors. The river comes only when cell 33h
     (`arenaRiver`) is set, which no script of the game does. The original
     also fights out of doors when its location cell (22h) is clear, but its
     GameInit sets that cell and no script changes it. Fights in its 3D
     towns and dungeons keep the dungeon field.
   - **PARTY_MOVE_MODIFIER** (2026-11-14; `cbtacts.pas`,
     `CalcCreatureMovement`): what a script puts in the cell (0x6E72 in
     *Pool of Radiance*, its place in the later games' memory) is added to
     the movement of every creature on the party's side for the fight, a
     byte that wraps, so 253 takes 3 away; a movement outside 1 to 96 is 1,
     as the original's is, before Haste and Slow. The fight's end clears it,
     as before. Boots of speed double a creature's movement in *Secret*,
     *Pools of Darkness*, *Treasures* and *Death Knights* (`RecalcMovement`),
     *Dark Queen* and *Unlimited Adventures* (`hero.c`, `calc_move`). These
     games count whole squares, Haste's double, then Slow's half, then the
     boots' double (a slowed 9 is 4, and 8 in the boots), and add the
     script's modifier last, where a sum below 1 is 1. *Dark Queen*'s free
     action spares its bearer's attacks from Slow (`fx_slowed`), not its
     movement.
   - ***Treasures*' weather** (`RecalcMovement`, `CombatStart`): its scripts
     keep it in cell 53h as the party enters an area, 0 snow, 1 rain and 2
     clear. A fight in snow leaves every creature three fifths of its
     half-moves and one in rain two fifths, but for one its effect 158 spares,
     and the log opens with it (`rules::Encounter::weather`).
   - Out of doors a fireball catches only those within 2 squares of its aim
     (`SpellFireball`).
8. Spells in combat. In parts:
   - 8a. *Done 2026-11-12:* the casting framework, with the first-level
     spells (`original_spells.h` holds the original's spell table). Cast
     offers each memorized spell; one with a casting time takes casting
     time / 3 off the caster's initiative and goes off at its next turn in
     the same round, and damage before then loses it with its memorized copy.
     The original aims it then. Since 2026-12-28 the player chooses its target
     as it begins (`cast_at`) and it goes off by itself; the player aims as it
     goes off for Fire Shield's flames, for a target no longer in reach, or by
     choice (`cast_later`). Targets: the caster, separate creatures in range and
     sight, or everyone within a radius of a square, allies too, found by
     lines from that square. Each target saves if the spell allows, a touch
     spell needs an attack roll, one damage roll is shared, and the effect
     goes through the immunities and magic resistance; an effect a creature
     has already is replaced by a longer one. Bless, Curse, Cure Light
     Wounds, Cause Light Wounds, Protection from Evil and Good, Resist Cold,
     Burning Hands, Charm Person, Magic Missile, Shield, Shocking Grasp and
     Sleep work; Detect Magic changes nothing in a fight; Enlarge and Reduce
     came with the Strength spells (plan step 5). A character has its race's innate effects:
     the Constitution saves of dwarves, gnomes and halflings and the elf's
     and half-elf's resistance to sleep and charm. A dwarf strikes orcs,
     goblins and hobgoblins (and GAGOOL and MACE) 1 better and a gnome
     kobolds and goblins; giants (ogres, trolls, fire and hill giants) strike
     both 4 worse, and bugbears and gnolls a gnome, by the monster's record
     name (`kin_of`). Cast in camp, Detect Magic marks magic items in every
     game while it lasts (`charhlp.pas`, the item label).
   - 8b-1. *Done 2026-11-12:* the second- and third-level spells that work
     through the resolver and effects: Hold Person (the fewer held, the
     harder to save; not a creature of type above 1 or a large one), Resist
     Fire, Silence 15' Radius (no casting within a square of the silenced;
     its save is rolled but, as the original compiled it, changes nothing),
     Detect Invisibility, Invisibility and Invisibility 10' Radius, Mirror
     Image, Ray of Enfeeblement (a quarter less weapon damage), Cure and
     Cause Blindness (4 worse to hit, to be hit and to save), Cause Disease
     (nothing in the fight), Prayer (+1 to its side's attacks and saves
     within 6 squares, -1 to the other side's), Remove and Bestow Curse (4
     worse attacks and saves), Blink, Fireball (one roll for all within 3 of
     the aim, the caster's own too), Haste and Slow (double or half the
     rates of movement and attacks, up to the caster's level of creatures,
     one under the other spell only freed of it), Protection from Evil and
     Good 10' Radius (an aura of a square) and Protection from Normal
     Missiles. Haste ages its creature a year the first time it works on it
     (`EffHasted`, as the round starts), camp Haste too (an age that changes,
     Plan step 3); a fireball out of doors reaches 2 and not 3 (step 7).
   - 8b-2. *Done 2026-11-13:* Lightning Bolt (one roll at the aim and along
     8 squares beyond it, away from the caster, turned back by a wall, its
     length counted as the original counts it), Stinking Cloud (a cloud of up
     to four squares for the caster's level in rounds; those in it save
     against paralysis or are helpless with nausea, and cough, unable to
     cast and easier to hit, when they save), Dispel Magic (each effect below
     strength 255 on a d100 by the caster's level against the effect's),
     Animate Dead (the human dead rise whole for the caster, and collapse at
     0), Slow Poison (one killed by poison stands with 1 Hit Point, and dies
     if the poison outlasts the spell) and Snake Charm. Enlarge, Reduce and
     Strength came with magic (plan step 5). Cast in camp or in a fight they
     join what the member has, and the greatest Strength counts; after *Pool of Radiance*
     one that would not strengthen the member lays nothing, a globe of
     invulnerability stops the 256-color games' Enlarge, and *Secret*'s only
     lengthens an earlier one (`AdjustForNewStrength`). Restoration, in the fights of
     *Pool of Radiance*, *Curse* and *Gateway* as in camp, gives a drained
     level and its share of the Hit Points back at once (`SpellRestoration`;
     `drained_level` marks what it would give).
   - 8b-3. *Done 2026-11-14:* Spiritual Hammer (`SpellSpiritualHammer`,
     `EffSpiritualHammer`) gives its caster the spell's effect (23) for a
     round a level and a hammer +1 named "Spiritual Hammer" while it lasts,
     unless it has one or carries 16 items ("{name} gains an item."). Each
     game makes it its own way: *Pool of Radiance*'s (item type 20) comes
     unreadied, and put away it ends the spell (its special byte's handler
     137, `EffHammerGone`); *Curse*'s and *Gateway*'s (type 20) come readied
     as `ToggleReadyItem` allows, and stay put away; *Secret*'s and the later
     games' (type 6) come readied to a hand with no weapon, and put away end
     the spell. When the spell ends, by its time, Dispel Magic or the hammer
     put away, the hammer is gone. A spell still running as the fight ends
     outlasts it by its minutes (2026-11-15), as the original's effect does:
     the hammer joins its caster's items, readied as the fight left it
     (`CombatantView::items_gained`), and goes as the spell runs out with the
     campaign's clock (`RulesModule::item_lasts`) or in a later fight. The
     original knows the hammer by its type and name word (`is_spiritual_hammer`).
     All ten DOS games also allow the prepared spell in camp. The kit creates
     type 6, name word 121, with special byte 0x89. Its caster readies it
     when the weapon hand is free. Treasures removes the existing hammer
     before granting a new one on recast.
     *Secret* and the later games mean to ready it to an empty weapon hand but
     never do (Bugs).
   - 8c. *Done 2026-11-12:* turning undead, once a fight for one with cleric
     levels: one d20 for the whole attempt against up to 1d12 undead enemies
     in sight, the lowest kinds first and the nearest of those, by the
     original's table; each it beats is turned (forced to flee for the rest
     of the fight) or destroyed, and the first it fails ends the attempt.
     Destruction on a roll goes on to at least six; destruction without one
     (a 0 in the table) does not, as in the original.
   - 8d. *Done 2026-11-13:* spells from items. A creature's usable items
     (`UsableItem`): a scroll (an item of equip slots 11 to 13) with up to
     three spells, or another item with a spell or one of the original's
     item powers (57 to 67) and its charges. A readied one is used at once,
     a real spell at level 6 and a power at 12, and its turn ends; a scroll's
     spells are offered once it is known (or by Read Magic, or a cleric's
     scroll to a cleric) and each is read once; a stack loses one of it,
     another item a charge, gone at 0, and an item of no charges never runs
     out. The powers: the Potion of Speed, Keoghtum's Ointment, the Javelin
     of Lightning, the Wands of Paralyzation and of Magic Missiles (which
     Shield does not stop), the Potion of Healing, Dust of Disappearance
     (never singled out, 4 harder to hit) and the Necklace of Missiles; the
     Potion of Giant Strength came with Strength (plan step 5) and lasts 1d4
     x 10 + 40 rounds in every game (`CalcSpellDuration`). A camp lets
     every item be used whose power has a camp target in its game's table
     (`CastSpell`): the potions and protections work on their user, Dust of
     Disappearance on the party, each member for (1d10 + 10) x 10 minutes, and
     an ordinary spell (Bless, Cure Light Wounds, Find Traps, Stone to Flesh)
     or Keoghtum's Ointment as from a scroll, on the member chosen in the Cast
     panel. A use takes a charge as in a fight. The protections last by the
     table: for good in *Curse* and *Gateway*. *Pool of Radiance*'s Manual of
     Bodily Health takes a day's study and 30 days' training, on the road or
     in a fight, and then adds a point of Constitution with its share of Hit
     Points, or from 20 on heals a Hit Point an hour (`EffTrainManual`). *Treasures*'
     special bytes 0Eh to 11h run routines of their own instead of casting
     (`UseItem`). Outside fights the inventory's Use reads a lucky paper
     (`ReadLuckyPaper`: its letters take the red, the green and the blue
     crystal in turn, and one whose crystal the party lacks shows as @) and
     shows a map whole (`ShowItemMap`); in a fight its bearer reads both from
     the Inventory dialog on its own turn, at no cost. In a fight the jumping boots carry
     their wearer to a free square within 4, out of any hold
     (`UseJumpItem`). The potion of spell enhancing makes its drinker cast 3
     levels higher for 1d4 x 10 + 40 minutes, in a fight or a camp
     (`UseEffectItem`, `EffEmpowered`). The boots and the potion take no
     action. *Death
     Knights*' charged items have the same powers (57, 59, 61, 62, 64, 65, 95,
     97 and 99), and its 96 makes its user 1d4 + 1 years younger
     (`SpellYouth`).
9. The original's AI. *Done 2026-11-13:* the command `quick` plays a
   creature's turn as the original's AI does (`CombatAiControl`): its
   approach pattern, then an item, a spell begun earlier, turning undead, a
   spell (for monsters and NPCs, and for a party member only with the
   party's Quick magic on: `quick_magic`, Curse's ALT M), and else the
   fight: a lock on an enemy kept while it may be singled out, else a random
   enemy in sight, else one through walls; up to 20 passes of a step or an
   attack on an enemy in its weapon's reach; steps by the original's six
   approach patterns, changing pattern, dropping the lock and stopping when
   stuck, where a monster or NPC that has not fought this turn takes the
   shortest way to an enemy instead (a departure,
   [Deviations from the original game](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md#the-original-rules)); a lone magic-user that is not fleeing never walks; with nothing
   to do it guards (or ends, with a missile weapon). A fleeing creature runs
   first and tries to get away at the edge. The monsters' specials fire as
   it starts to move and attack: the petrifying gaze (stoned; a mirror turns
   a reflectable gaze back), the charming gaze, the lightning breath (always
   in the first round, then half the time, for its maximum Hit Points, 3, 2
   or 1 breaths) and the ankheg's acid, once a fight; and the fire and acid
   touches (79, 80) burn on a hit. The AI readies its best weapon and shield
   at each turn (`EquipWeaponAndArmor`) and readies another weapon when an
   enemy is next to its bow, which ends its turn (step 7: many monsters carry
   their weapons unreadied, Pool of Radiance's goblin guards their short
   swords). A fleeing creature runs along the party's facing (step 7). Each
   step is a stop, so it never
   ends on another creature's square. The game's computer turns under these
   rules (monsters, allies and party members on Quick) are this AI's: the
   shared command chooser takes `quick` (or `quick_magic`) whenever the rules
   offer it. Since 2026-11-21 a creature on the party's side weighs its area
   spells and items by their likely outcome instead ([Party area
   spells](CAMPAIGN-GUIDE.md#docs-original-rules-party-area-spells)); monsters keep the original's way.
10. The fight's sides and its end, from each game's reconstruction (rules
    round 6, 2026-11-16):
    - **SETUP MONSTER's sides.** *Pools of Darkness*'s and *Treasures*'
      SETUP MONSTER takes a fourth operand, the sides of the party the
      monsters come from (bit 0 north, 1 east, 2 south, 3 west); *Curse*'s,
      *Secret*'s and *Gateway*'s take three and have no sides (their
      `EclSetupMonster`). The original keeps the sides until the next SETUP
      MONSTER, deals the monsters to them one each in turn, starting east
      and going round to north, and places each side's band facing the
      party: the encounter's distance off it that way, at least one square
      where the side is not the party's facing (`PlaceAllCreatures`,
      `PrepareCombatOccupancy`), each band's first rank as long as half an
      even share of all the monsters (its `teamRows`). With no side named the
      monsters stand ahead, as before. The kit's events name their quarters
      the same way (cmbsetup.c, `place_all`), which OpenGoldBox already
      played; both now share the dealing (`dealt_quarters`), the first rank's
      length, and the monsters' facing toward the party (OpenGoldBox had
      turned every monster back along the party's facing).
    - **Fifteen rounds without an attack end a fight.** Every game after
      *Pool of Radiance* has it: *Curse* (its `combatTargetSlots[0]`),
      *Secret* and *Gateway* (`roundLimit`), *Pools of Darkness*
      (`fightEndRound`), *Treasures* (`cbNewFlag`) and the kit
      (`combat_round_limit`). The limit starts at 15 (CombatStart) and every
      weapon attack sets it 15 rounds past the round it is made in, counting
      rounds from 0 (MakeAttack: blows, shots, guards' strikes, the free
      attack on one who steps away, sweeps, the slaying of the helpless);
      spells, breaths and gazes do not. As a round ends with the count at
      the limit the fight is over (EndOfRound; *Pools of Darkness*, *Treasures*
      and the kit check after each turn too, to the same effect). *Pool of
      Radiance* has no such limit: its fight goes on until a side is down.
    - **It is a win.** With a member of the party still on its feet the
      original counts the fight won (postcbt.pas, DetermineCombatResults: a
      member okay sets `combatWon` and clears the flight; the kit's
      postcmbt.c, `combat_results`, the same). So the party's dying wake
      unconscious as in any win, members who ran rejoin it, and the script
      hears a win (combat result 0, the win's condition flags); the
      monsters still standing leave with the fight (PostCombatCreatureCleanup
      takes every hostile off the list), and like those that fled are worth
      no experience and leave no treasure, since only the monsters put down
      pay (DetermineLootExp, `loot_exp`). The script's own TREASURE is won
      with the fight. The rules report it in `Snapshot::round_limit_reached`
      beside `Outcome::victory`; the campaign then lets the standing
      monsters go unpaid instead of refusing the result. The combat
      checkpoint keeps the limit (format 27).
    - **Ice Storm's and Cone of Cold's elements.** Each reconstruction's
      `SpellIceStorm` and `SpellConeOfCold` pass their damage's element:
      Cone of Cold cold and magic (10) in every game; Ice Storm cold and
      magic in *Curse*, *Secret*, *Gateway* and *Treasures*, and magic alone
      (8) in *Pools of Darkness* and the kit (spellfx.c, `spell_ice_storm`),
      whose cold resistance therefore does not lessen it. OpenGoldBox passed
      cold (2) everywhere, so magic resistance never turned them. Each game
      now plays its own; *Pool of Radiance* has neither spell. *Curse*'s
      reconstruction passes 10 for both, which its own effects read as cold
      (effhndlr.pas, EffResistCold's bit 2) and magic (MagicResistance's
      bit 8; fxengine.pas names bit 16 acid). The reconstruction outranks
      coab, whose ovr023 had them deal acid, so *Curse* plays 10 as the
      others and that Bugs entry is gone (2026-11-16).
    - **Leadership.** As a fight begins, *Pools of Darkness*, *Treasures*,
      *Death Knights*, *Dark Queen* and the kit put every NPC ally (a
      creature on the party's side whose record's NPC byte is 0x80 or more)
      under the computer's control. Then each player character of the
      leading class, in the party's order, rolls a d100 for each NPC ally not
      yet led, and hands it to the player when the roll is under its chance
      (cbtacts.pas `UseLeadership`, cbaction.c `combat_leadership_apply`).
      Leader and ally must be standing with status OKAY, and the ally needs
      Intelligence above 3. The chance is 5 for each point of the leader's
      current Charisma above 13, plus:
      - a paladin's 20, 40 or 80 at level 1, 2 or 3 and up in *Pools of
        Darkness*, *Treasures* and the kit. A human's paladin levels from
        before a change of class count once its new class passes them
        (`EffectiveClassLevel`).
      - a knight's 20, 40 or 80 in order 1, 2 or 3 in *Death Knights* and
        *Dark Queen*. A knight of another order leads no one, where the
        originals leave its odds unset.

      *Treasures* passes over a lover in a frenzy. *Death Knights* shows
      "X leads Y." for the first ally led only; the others show nothing,
      though OpenGoldBox's *Dark Queen* logs each ally led. The character
      sheet shows a paladin's or knight's chance under Charisma. *Pool of
      Radiance*, *Curse*, *Secret*, *Gateway* and *Champions* have no
      leadership. A led ally put on Quick stays the computer's to the
      fight's end, as Space gives back only those without the NPC flag.
    - **The computer commands NPCs.** "The computer commands NPCs in
      battle. They have morale. If things are going badly for the party,
      they may run, even if you don't want them to." (the *Pool*, *Curse*,
      *Champions* and *Pools of Darkness* manuals). In every game an NPC
      ally no leader took is offered nothing but Quick: the originals' Space
      gives every creature back to the player but one with the NPC flag
      (combat.pas, `ManualControl`, in every game; aiturn.c in *Dark Queen*
      and the kit). An NPC in the party fights with the NPC flag and half its
      morale in its record's NPC byte, as ADD NPC writes it (eclvm.pas,
      `EclAddNpc`; eclcmds.c `cmd_add_npc`); an NPC of the kit keeps its
      record's morale, as `mon_add` sets only the flag (saveload.c). The
      game keeps each NPC's morale with the party, so saves from before
      2026-12-19 need nothing new. On the computer's turn an NPC ally steps
      only while its morale and a d100 together reach the opposition's Hit
      Points left, even to flee (combatai.pas, `AiMoveStep`, in every game
      but *Pool of Radiance*; aiturn.c). Its morale there is the one its
      check held at, else the opposition's.
    - **NPCs take a share of the treasure.** After a won fight every NPC
      who is up takes its share of the coins, gems and jewelry before the
      party sees them, and the game says what each took ("Krevish takes 12
      gold."). Its weight is its record's share count (*Pool of Radiance*'s
      hirelings 1, 3, 4 or 7) or one share where the record gives none;
      every other member counts one share. The party leader's Charisma
      scales the NPC's part by AD&D's loyalty base taken from 100: 130% at
      Charisma 3, 105% at 8, 100% from 9 to 13, 95% at 14, 85% at 15, 80% at
      16, 70% at 17, 60% at 18 and 50% from 19. An NPC's sheet shows the
      part it takes. In the originals only *Pool of Radiance*'s and
      *Gateway*'s NPCs take a share, by their records alone (postcbt.pas,
      `NpcTreasureShare`), and what they take is gone
      ([Changes from the originals](#docs-original-rules-changes)).
    - **Gifts to NPCs** (an option, off by default). *Pool of Radiance*'s
      manual says "You can give NPCs treasure, which may help their morale",
      but no original's code does it: an NPC's morale is what its record or
      the script's ADD NPC gave it. With the Options screen's Gifts to NPCs
      on, each item traded to an NPC raises its morale a point for every
      100 gold pieces the item is worth, up to 100, and an item traded away
      from it lowers its morale by as much, so passing an item back and forth
      gains nothing. Higher morale makes an NPC less likely to flee or
      surrender. A gift can lift *Pool of Radiance*'s mad man above the
      morale of 0 that makes him flee or surrender in every fight
      ([Changes from the originals](#docs-original-rules-changes)).


<a id="docs-original-rules-party-area-spells"></a>
### Party area spells

*The user's decision, 2026-11-21.* A computer-run member of the party, a
member on Quick (its spells with Quick magic on, its magic items either way)
or a companion the computer plays on the party's side, weighs what an area
spell or item would likely do to its own side against what it would likely
do to the enemies, and aims it where that is best. Monsters and the creatures
against the party keep the original's AI (`combatai.pas`, DecideCastSpell;
`Session::ai_decides`): a monster's Lightning Bolt still runs on into its
own. This is a departure from the original ([Deviations from the original game](PROJECT-REFERENCE.md#docs-deviations)).

**The spells weighed** are those that take whoever stands in their area:
Sleep, Stinking Cloud, Dispel Magic, Fireball, Lightning Bolt, Slow, a
Javelin of Lightning, a Necklace of Missiles, Entangle, Confusion, Fear, Ice
Storm, Cloudkill, Cone of Cold, a blast, Blade Barrier, Death Spell, Delayed
Blast Fireball, Mass Charm, Power Word Blind, Meteor Swarm and Power Word
Kill. A spell aimed at creatures the caster picks (Hold Person, Charm
Monsters, Magic Missile) only ever takes enemies, and keeps the original's
AI.

**What the caster may know.** Its own side's Hit Points, saves, magic
resistance, immunities and spell effects, as they are. An enemy's Hit Points
it can only guess: at most 4.5 a Hit Die (2 for a creature of less than
one), and now that less the damage it has visibly taken this fight, at least
1. An enemy's saves, immunities and resistances count as the rules know
them (a fire creature and a Fireball). It never looks at a die rolled or
still to roll: it weighs every way the dice can fall.

**Each aim.** The caster tries every aim the rules let it give the spell:
each open square in range and sight for a spell that reaches around a
square, each creature it may single out for a Javelin of Lightning. At each
it asks the rules what the spell would reach there, by their own shapes
(`within`, `fireball_reach`, `path_area`, the bolt's walk, the clouds'
squares, the meteors' falls), and what it would likely do to each creature
it reaches (`rules::CombatSession::area_outlook`):

- Damage: every total of the dice, one roll for all for a Fireball, a
  Lightning Bolt or a Cone of Cold and each creature's own for a meteor or
  the blades, through each creature's save for half or none and its defenses
  as the rules play them (`defended_harm`), magic resistance included. A
  bolt that strikes a creature twice harms it twice.
- Sleep, Stinking Cloud, Slow, Confusion, Entangle, Fear and Mass Charm: the
  chance each creature is put out of the fight (asleep, sickened, slowed,
  confused, held, afraid, charmed), its save and immunities weighed, Sleep's
  4d4 levels and Confusion's 2d8 creatures each way they can fall. Slow takes
  only enemies, and a hasted one only loses its Haste.
- Cloudkill, Death Spell and Power Word Kill: the chance each is slain.
  Power Word Blind: the chance each is blinded.
- Dispel Magic: the chance each effect goes, by the caster's level against
  the effect's. An effect that helps a member (Haste, Bless, a Globe,
  Invisibility) lost is a cost; a member freed of what holds, charms or
  sleeps it is a gain; for an enemy, the other way round. Each creature in
  the area is tried once, as the rules play Dispel Magic in every game (the
  original, *Secret* included, tried its first target again and again:
  [Bugs](CAMPAIGN-GUIDE.md#docs-original-rules-bugs-in-the-original)).

The caster counts as a member of the party when it stands in its own area,
and a member already down lying in the area counts as slain.

**The decision**, in order (`rules::judge_area_spell`):

1. No member may go down with the death limit's chance or more (5%). A
   member put out of the fight beside an able enemy counts as down.
2. A member is badly hurt by a chance of at least the hurt chance (50%) of
   losing the hurt share (50%) of its most Hit Points, or of being put out
   of the fight. With a member badly hurt, the spell is cast only if every
   able enemy in the fight then goes down, or is put out of it, with the
   fight end chance or more (75%).
3. Lighter harm: the gain is, for each enemy, its weight times its chance of
   going down or out of the fight, plus, should it stand, the share of its
   Hit Points it likely loses; the cost is the party weight (2) times each
   member's likely share of its most Hit Points lost. A member put out of
   the fight counts as losing the hurt share, and a spell effect lost or
   gained as a quarter of it. The spell is cast if the gain is above nothing
   and at least the cost.
4. With no member in the area, any gain will do.

An enemy weighs its level (Hit Dice) plus one, over the average of that
among the fight's able enemies: a stronger enemy counts more, an average one
1. Among the aims that pass, the caster takes the one of most gain over
cost; one that passes only as a likely end of the fight ranks below any
that hurts no member badly, and among those by that chance. With no aim
passing the spell is not cast, and the AI goes on to its next choice, as the
original's does when DecideCastSpell refuses; a spell that comes due with no
aim left passing is given up. An item's spell is weighed as the item casts
it, at level 6 (12 for an item's own power), both as the caster decides on
it and as it aims it: a magic-user deciding on its Wand of Fireballs at its
own level, with its longer range, would take it up and then find no aim in
the wand's reach. Monsters decide on an item as the original's AI does
(`combatai.pas`, SelectItemToUse asks DecideCastSpell before the item is in
use), at their own level.

The five numbers are the player's, on the Options screen's Party area
spells (`[party_spell_ai]`, [First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)), the same
for every game. The SRD rules have no outlook (their module answers none),
and their test player keeps its own rule for areas (`area_risks_side`,
`safe_area_target` and the items' `area_risks_ally` in `combat_demo.cpp`).
Under the original rules the test player hands each turn to the rules' own
AI (`quick`, `quick_magic`), so its area spells are weighed the same way,
and its answer to a held or charmed member (`free_the_bound` in
`tests/gold_box_games_tests.cpp`) aims Dispel Magic by the same outlook and
decision, at the default limits.

**Left out.** The outlook takes a bolt's path as if no one it strikes fell
on the way; Blade Barrier and Cloudkill as the caster's own new cloud, though
the rules weigh an older one's caster; and the clouds' later rounds, and
what a Stinking Cloud's cough costs one that saves.


<a id="docs-original-rules-readying-items"></a>
### Readying items

Each class has a usability bit, and each item type a class byte (byte 13 of
its `ITEMS` record). A character may ready an item when the two share a bit,
so a multi-class character may ready anything one of its classes may: a
cleric/fighter/magic-user readies a dagger, which a cleric alone may not,
and wears chain mail. Shops check only money and weight, never class; an
item none of the buyer's classes may use is shown in red.

- **The bits** are each game's own table (Pool of Radiance's `usabilityBit`,
  Curse's `classItemMasks`, the kit's `class_mask_bits`). From *Curse* on,
  except in the *Krynn* games, a ranger holds the paladin's bit. The *Krynn*
  games give a knight bit 10h; *Dark Queen* keeps its knight in the druid's
  place, which OpenGoldBox's records translate.
- **A dual-class human** holds its earlier class's bit too once its new
  class's level passes the earlier one. It keeps its earlier levels, and the
  level it changed class at, when it is carried to the next game; an NPC's
  record brings its own.
- **In the *Krynn* games** only a kender readies a hoopak ("Usable Only By
  Kender"); in *Dark Queen* a kender readies it whatever its classes. In all
  three it stays in the hand it shoots from, needs no ammunition and strikes
  a neighbor too, for 1d6+2, the Strength bonus and its plus beside its
  target and 1d4+1 and its plus from afar (`HasThrowableWeapon`,
  `HasReadiedHoopak`, `EffSetAttackDamage`; `fxcombat.c`,
  `fx_fixed_dice_attack`). A magic one's attack roll starts from its bearer's
  own THAC0: Strength's bonus counts beside the target and Dexterity's from
  afar, but not its plus nor the 2 a kender has with a plain one. A robe
  of the other magical order is refused ("Wrong Magical Order"); from *Death
  Knights* on a thief of level 10 or more wears any, and one of a lower
  level is told "Thief Level Too Low".
- **When several refusals apply** the original shows the last it checked:
  the wrong class before all others, then the hoopak or robe, then the place
  already taken, then full hands. The original names the item already in the
  place ("already using …"); OpenGoldBox says "Already using another item
  there", since its messages are translated whole.
- **On the character sheet** a click on a carried item swaps it for the
  readied items in its way, where the original refuses: the one holding its
  place, or its stack of arrows or quarrels, and those holding the hands it
  needs. A two-handed weapon puts away the shield and the weapon in hand; a
  shield puts away a two-handed weapon. If any of them may not be put away,
  such as a cursed one, all stay and the click is refused as the original
  refuses it. A third ring, which either readied ring could make room for,
  is refused as before.


<a id="docs-original-rules-encumbrance"></a>
### Encumbrance

Readied body armor sets a creature's movement before its load is weighed
(`charhlp.pas`, `ArmorMoveAdjust`): armor of up to 150 coins leaves the
creature's own, armor of 151 to 399 coins sets 9 and heavier armor 6, whatever
the creature's own movement. Armor with any plus, a cursed armor's minus too,
adds 3 to a movement of 9 or less. So leather armor (150 coins) keeps a
character's 12, chain mail (300) gives 9 and plate mail (450) 6, as the
manuals' armor tables list them; chain mail +1 gives 12 and plate mail +1 9.
Every AD&D Gold Box game has the rule, *Dark Queen*'s and *Unlimited
Adventures*' `armor_move` (`hero.c`) too; the *Buck Rogers* games have none,
their readied armor weighing nothing. OpenGoldBox follows it (the owner,
2026-12-19), but armor never makes a creature faster than its own movement
(the owner, 2026-12-20). In the originals a monster slower than its armor's
9 moves faster in it: *Pool of Radiance*'s kobold, goblin and orc leaders, of
6, move 9 in their armor, and its captain of 9 moves 12 in chain mail +3.
Here they keep their 6 and 9. The rule is the same for characters, NPCs and
monsters: every creature's readied armor is weighed alike.

What a creature carries slows it: every item, by its weight times its
quantity, and every coin, one coins' weight each. A readied bag of holding
carries 5,000 coins' weight for nothing, though never less than what is
readied (`charhlp.pas`, `RecalcStats`). Strength allows a load before it
slows (`WeightAllowance`):

| Strength | 3 or less | 4–5 | 6–7 | 8–11 | 12–13 | 14–15 | 16 | 17 | 18 | 18/01–50 | 18/51–75 | 18/76–90 | 18/91–99 | 18/00 | 19 | 20 | 21 | 22 | 23 | 24 | 25 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Allowance | −350 | −250 | −150 | 0 | 100 | 200 | 350 | 500 | 750 | 1,000 | 1,250 | 1,500 | 2,000 | 3,000 | 4,000 | 5,000 | 6,000 | 7,500 | 9,000 | 12,000 | 15,000 |

Beyond it, the load sets a slowest movement (`EncumbranceAdjust`), after the
armor's; a load never speeds a creature up:

| Coins over the allowance | 0–512 | 513–768 | 769–1,024 | More |
|---|---|---|---|---|
| Movement at most | its own | 9 | 6 | 3 |


<a id="docs-original-rules-difficulty"></a>
### Difficulty

The game's difficulty setting (`settings.cfg`'s difficulty, the Options
screen) chooses a level; under the original rules it changes the monsters a
fight meets and nothing else (Decisions, 2026-11-15): their THAC0, Hit Points
and Armor Class. One function holds the table, `original_monster_strength`
(difficulty.h), which *Unlimited Adventures* also uses with each design's
own setting. The game applies it as a script's COMBAT starts
(`apply_original_difficulty`), to the monsters of the opposing side only, and
the fight gives each its Hit Points by the percent (at least 1), its THAC0
and both its Armor Classes (`rules::Participant::original_strength`; the
SRD's `hit_points_percent` and `attack_bonus` stay the SRD's).

- **Hit Points by the game's own levels:** *Secret*, *Gateway*, *Pools of
  Darkness* and *Treasures* scale a hostile monster's Hit Points as LOAD
  MONSTER loads it by their camp's level setting (Novice to Champion; cell
  4CF4h in *Secret*, *Gateway*'s DIFFICULTY, the game state's level in the
  256-color games): (level + 2) / 4 of them, at least 1
  (`original::scales_monster_hit_points`, `game_hit_points_percent`). Squire,
  Veteran (their default), Adept and Champion are Easy, Normal, Hard and
  Nightmare, which their quarters match; Infernal goes two levels past
  Champion, twice the Hit Points. Their Novice, half the Hit Points, has no
  level here.
- **What *Secret*'s scripts read** of the level, 4CF4h (the odds of a rest
  being interrupted and of fleeing), is Veteran at every level: the original's
  own play, as a new game starts in its GameInit. The levels change the
  monsters only.
- *Pool of Radiance* and *Curse* had no levels: the camp's Alter menu offers
  only Order, Drop, Speed, Icon and Pics. The table's Hit Points are theirs.
- **The Buck Rogers games** (the user, 2026-11-20) play their own five levels
  under their own names, Novice, Cadet, Trooper, Veteran and Ace, and a
  sixth past Ace, Admiral, at Infernal's place. Unlike the other
  games, they change the party's to-hit too, as the original's do: +2 at
  Novice down to -3 at Admiral. The monsters' Hit Points are the original's,
  and their to-hit and Armor Class come from the table
  ([The Buck Rogers games](PROJECT-REFERENCE.md#docs-buck-rogers), Difficulty).

The originals also have the levers their designers used to tune fights:

- **Party strength.** The scripts read the party's strength (the PARTY STRENGTH
  command: Hit Points, Armor Class, THAC0 and cleric and magic-user levels) and
  size encounters from it.
- **To-hit and movement.** A script can raise or lower the monsters' THAC0 and
  movement for a fight.
- **Morale.** Monsters flee or surrender when their morale breaks.

The levels leave these as the scripts set them.

**OpenGoldBox's difficulty table** (the user, 2026-11-15) changes the
monsters only: Easy -2 to hit, 75% Hit Points and Armor Class 2 worse;
Normal as recorded; Hard +1, 125% and 1 better; Nightmare +2, 150% and 2
better; Infernal +3, 200% and 3 better (`original_monster_strength`,
difficulty.h). A fight under the original rules lays a creature's
`rules::Participant::original_strength` on it as it begins (its Hit Points,
at least 1, its THAC0 and its Armor Class) and a `CampaignEncounter`'s
`party_to_hit` on the party's side. So far only *Unlimited Adventures*
plays it (Unlimited Adventures, above); a game whose original already
scales Hit Points takes only the table's to-hit and Armor Class.


<a id="docs-original-rules-bugs-in-the-original"></a>
### Bugs in the original

| Bug | Direction |
|---|---|
| When both sides roll surprise, the SURPRISE command sets 3, both, and then writes 2 over it, so only the monsters are surprised (`eclvm.pas`, `EclSurprise`), though a fight reads one bit a side | Both sides are surprised (the user, 2026-12-23) |
| *Curse:* a *Pool of Radiance* character brought across looks for its items in `NAME.SWG`, a file *Pool of Radiance* never writes (it keeps them in `NAME.ITM`), so it arrives with none (`saveload.pas`, `LoadChar`) | Its items come across, as they were readied (2026-11-30) |
| *Curse* and *Gateway:* a creature a Fire Shield kills while it attacks goes on striking with its other attack form (`RollAttacks` stops only the form it struck with) | It strikes no more (2026-11-30) |
| *Curse*, *Gateway* and *Champions:* Gloves of Thievery's 5 makes a skill a racial penalty lowers more likely to fall to none (`RecalcThiefSkills` tests the penalty against the chance less the 5) | A skill falls to none only where the penalty is more than the chance and the 5 (2026-11-30) |
| *Pools of Darkness:* the Palace of Gothmenes' wandering selector clears its random index instead of its used-group mask after all eight groups have appeared (ECL1:65, 8B72h), then loops forever rejecting every group | Clear the used-group mask (A9h), starting another cycle; guarded operand override, original files unchanged (2026-11-16) |
| Creation never applies racial ability adjustments: a leftover variable makes every character human (`chargen.pas`, the ability roll) | Fixed (the user, 2026-11-11) |
| *Curse* and *Unlimited Adventures:* a character with a ranger level above 8 learns a magic-user spell at every training, its ranger level risen or not (`chargen.pas`, `TrainingMenu`; `train.c`, `train_hero`) | Only when its ranger level rises (the user, 2026-11-14), as in *Death Knights* |
| *Unlimited Adventures:* Protection from Evil's -2 to an evil attacker (monster effects 8 and 45) is set before the attack roll, which overwrites it (`fxcombat.c`) | The fight's own effects 8 and 45 apply it |
| *Unlimited Adventures:* a displacing monster (effect 89) turns aside one attack a fight, its effect readied only as the fight starts | Once a round, as the fight's effect 89 |
| *Unlimited Adventures:* the shambling mound (effect 173) heals a flat 8 from electricity, past its maximum, its 1d8 thrown away; the owlbear's hug (220) never squeezes | 1d8, and the hug squeezes, as the fight's 284 and 296 |
| *Unlimited Adventures:* a troll (effect 216) tests a blow's element against 0, so acid never keeps it down | Fire and acid keep it down, as the fight's 100 |
| *Unlimited Adventures:* bashing a door judges the wizard lock's harder table by wall kinds 5 and 6 (a secret wizard lock and the first key's door), so a plain wizard lock (4) bashes as an ordinary lock (`move.c`, `door_bash`) | Kinds 4 and 5, the two wizard locks |
| *Unlimited Adventures:* dead and unconscious members bash doors and cast Knock (`move.c`, `door_bash`, `spell_caster`) | Only members who can act |
| *Unlimited Adventures:* the thief's row of the saving throw table is empty, the thief's numbers sitting in the unused knight's row, so a thief makes every saving throw (`chartab.c`, `save_table`; `herostat.c`) | A thief saves by the thief's numbers, Pools of Darkness's |
| *Unlimited Adventures:* its saving throws at level 19 repeat level 18's for clerics and thieves, as Pools of Darkness's do | Level 20's, as there (the user's answer for Pools of Darkness) |
| *Unlimited Adventures:* a rest encounter with a chance but no minutes between rolls divides by zero (`rest.c`, `encounter_roll`) | It never rolls |
| *Unlimited Adventures:* a price rate above 19 reads past the kit's rate tables (`temple.c`, `rate_price`) | Taken as rate 19, a hundred times the price |
| *Gateway:* the wish Krevish saved for Ascore (PROGRAM 12h) has the dead up at full Hit Points and in the next fight, but leaves their status dead, so the camp still refuses their spells (`eclvm.pas`, `HealPartyForProgram`) | They are alive again (2026-12-22) |
| *Unlimited Adventures:* a wrong password says "wrong, try agin." (`evcmds.c`, the password event) | Spelt "Wrong, try again." |
| *Unlimited Adventures:* an NPC refused by a full party still has its Hit Points set, on whichever member was current (`evcmds.c`, the NPC event) | A full party changes no one |
| Every Gold Box game but *Unlimited Adventures:* an ADD NPC refused by a party of eight still gives the NPC's morale and NPC flag to whichever member is current, and in *Pool of Radiance* its hostility too (`eclvm.pas` `EclAddNpc` in *Pool of Radiance*, *Curse*, *Secret*, *Pools*, *Champions*, *Death Knights*, *Gateway*, *Treasures*, *Countdown* and *Matrix Cubed*; `eclcmds.c` `cmd_add_npc` in *Dark Queen*) | A full party changes no one (#898, #909, #910) |
| *Unlimited Adventures:* a ghast's stench (effect 137) gives its -2 to attacks (148) to the ghast itself, though it names each enemy that fails its save as affected (`effects.c`, `fx_adjacent_save_aura`) | Each enemy that fails its save takes it |
| *Unlimited Adventures:* a gorgon spends one of its four breaths (203) at every turn of its AI, whether it breathes or not (`effects.c`, `fx_gorgon_breath`) | Only a breath spends one, as the kit's dragons' do |
| *Unlimited Adventures:* a mummy's and an efreeti's fire by the die (168, 219) count the dice of whatever was rolled last, so a breath, which rolls none, is weighed by an earlier roll's (`effects.c`, `damage_dice_count`) | A spell's own dice; damage with none is weighed by none |
| *Unlimited Adventures:* the black pudding "is Disolving" armor (`effects.c`, `fx_armor_acid`) | Spelt "is dissolving" |
| *Unlimited Adventures:* a jewel appraised and kept by a member who carries nothing is never given to it, and is lost (`money.c`, `appraise`) | The member keeps it |
| *Unlimited Adventures:* a giant-slaying sword (effect 75) adds its 1 to hit to the attack roll after the roll is judged, so it never helps (`fxcombat.c`, `fx_damage_vs_immunity1`) | Its quarry is struck 1 better |
| *Unlimited Adventures:* a mummy's rot (effect 170) spares one that holds the kit's effect 50, a hot Fire Shield, the number Pool of Radiance's rot has there (`effects.c`, `fx_disease_touch`) | Only one rotting already is spared |
| *Unlimited Adventures:* a monster readies its items one after another without counting what it has readied: its hands stay at the record's, and a second ring, arrows and quarrels never take their places, so it may ready two two-handed weapons and a shield, or any number of rings (`saveload.c`, `mon_load`) | Each readied item takes its hands and its place |
| Age gives no young adult the +1 Constitution of AD&D's table, which every older age group keeps (`chargen.pas`, the ability roll). The other changes match AD&D's table added up | The Aging setting: As the original keeps it, AD&D adds it (the user, 2026-11-12) |
| The thief skill table's Dexterity adjustments break their own order at Dexterity 10 (pick pockets −19, between −15 at 9 and −5 at 11) and 16 (open locks −5, between 0 at 15 and +10 at 17) (`gdconsts.pas`, `dexAdj`) | Corrected to −10 and +5 (the user, 2026-11-12) |
| A thief's chance is kept in a byte, so a Dexterity penalty above it wraps around: a level 1 thief of Dexterity 9 moves silently 251% of the time (`classcal.pas`, the thief skills) | Stops at 0 |
| A hit's damage is added up in a byte, so dice plus a negative modifier below zero wrap around to more than 250 damage (`cbtacts.pas`, `CalcWeaponDamage`) | Counts as 0 damage (the user, 2026-11-12) |
| A missile weapon of range 3 or less counts every target as beyond two range bands, so its target's Armor Class is 5 better even next to the shooter (`cbtacts.pas`, `ApplyRangePenalty`) | No distance penalty within a weapon's range (the user, 2026-11-12) |
| Bandage saves the first dying party member anywhere on the field (`combat.pas`, `BandageDying`) | The one who bandages must stand next to the dying member (the user, 2026-11-12) |
| A saving throw is added up in a byte, so a total below 0 (a low roll with penalties) wraps around and saves (`fxengine.pas`, `RollSavingThrow`) | A total below 0 fails |
| A drider's paralysing touch passes a save penalty of 2 that the paralysis ignores, so it is no harder to save against than a thri-kreen's (`effhndlr.pas`, `EffDriderPara`) | The penalty of 2 counts |
| Displacement is readied only as the fight starts, so it turns aside one attack a fight, where its notes say one a round (`effhndlr.pas`, `EffDisplaced`) | One a round |
| Evading a missile or boulder takes the hit from the primary attacks' count whatever attack it was, a byte that wraps below 0 (`effhndlr.pas`, the missile evasion) | From the count of the attack evaded |
| A free attack's check that an attacker sees the invisible reads the creature leaving instead (`cbtacts.pas`, `AttacksOfOpportunity`) | The attacker's own sight |
| Sleep in the later journals excludes 5-HD creatures and limits 4-HD targets to one. Death Knights lists at most nine 1-HD creatures. Pool's manual gives the weakest targets priority. | All ten AD&D games roll 4d4 points. Each 4-HD target costs 6 and each 5-HD monster costs 10. Other 5-HD targets cost 20. Dark Queen also charges 20 for 0 HD. The DOS target list orders visible icons by distance and direction. An affordable ally can consume points. An animated or sleeping target consumes none. See `SpellSleep`, `SortTargets`, and the C equivalents `spell_sleep` and `steps_sort`. |
| Original scrolls used from inventory | Each game's native slot or item type and spell table determine the available noncombat entries. Readying, identification, Read Magic, the reader's classes and thief failure use the DOS inventory path. Reading spends the last matching spell on the scroll. A scroll casts at level six, or nine under Treasures' Magically Empowered effect. Secret stops at the first ineligible spell on each scroll. Dark Queen and UA skip that spell and continue. |
| Scroll identification and Scribe | Pool, Curse and Gateway check the entire hidden-name byte. The other titles check its low three bits, preserving Krynn robe orders. Pools of Darkness, Treasures, Dark Queen and Unlimited Adventures exclude cleric scrolls from Scribe. Eligible readers may still cast from them. Dark Queen applies the cleric check to deity gifts. |
| Item names and slots | Pool and Curse print even plain items from their name parts, such as Leather Armor (`charhlp.pas`, `PrintItemString`). Pools of Darkness and Dark Queen put the Halberd in the gauntlets slot in their item data. The Class page and readying honor that slot. |
| Linked scrolls in Secret, Dark Queen and Unlimited Adventures | Inventory Use lists the linked scrolls in order, including duplicate spells. Reading a spell spends its last matching entry on the first scroll that contains it. When one child remains, its record takes over the bundle's row. Secret and UA can Join up to ten scrolls per bundle. UA also checks a 120-scroll party limit. Scribe marks the first matching spell in the carried scrolls for the next rest. Dark Queen checks the bundle’s robe-order flags. See Secret `viewchar.pas` and `magic.pas`, and the C games’ `charview.c`, `spellcst.c` and `spellfx.c`. |
| Magic Missile throws level div 2 missiles, none at level 1, where the manual promises one at levels 1 and 2 (`magic.pas`, the missile) | Follow Pool’s DOS result, including zero missiles at level 1. The nine later AD&D titles award the first missile at level 1. |
| Protection from Evil or Good takes 2 from an evil or good attacker's roll before that roll is made, which overwrites it (`effhndlr.pas`, `EffProtEvil`) | The 2 counts |
| A dwarf's or gnome's defense against giants judges the defender's own target instead of the attacker, and reads eight names from its list of five (`effhndlr.pas`, `EffDwarfGiantDefense`) | The attacker, among the five giants |
| Mirror Image takes only a spell aimed at its caster, never a blow, where the manual says the images take attacks (`effhndlr.pas`, `EffMirrorImage`) | The images take blows too |
| Dispel Magic works on the first creature in its area, once for each creature there (`magic.pas`, the dispel) | Each creature in the area once |
| Giving up an item's aim in a fight still spends its charge or scroll spell (`viewchar.pas`, `UseItem`) | The turn ends, nothing is spent |
| A monster's AI skips any locked target on the party's side when it looks for an enemy in reach, so monsters never strike their lock first (`combatai.pas`, `AiMoveAttack`) | The lock counts on either side |
| The AI strikes an enemy next to it that it may not single out, invisible, blinking or dusted (`combatai.pas`, `AiMoveAttack`) | Only one it may single out |
| When nothing is in reach and no enemy can be found, the AI ends its turn twice, the second time wiping its guard (`combatai.pas`, `AiMoveAttack`) | It guards |
| The AI's 20-pass limit lets the 21st pass run on (`combatai.pas`, `AiMoveAttack`) | 20 passes |
| A combat-only ally without a morale of its own gets the encounter's morale unhalved, so it fails every check from 52 up and flees or surrenders at once (`combatst.pas`, `InitCreatureCombatData`) | The encounter's morale |
| The charming gaze's reach is an unset value (`effhndlr.pas`, `EffCharmGaze`) | What the gazer sees |
| A dragon with no enemy in reach of its breath breathes on itself and spends the breath (`magic.pas`, `EffBreatheLightning`) | It holds its breath |
| The ankheg's acid is not marked as acid (`effhndlr.pas`, `EffSpitAcid`) | Acid |
| A level drain divides by the victim's class levels, so a creature without any (a monster) divides by zero (`effhndlr.pas`, the level drain) | It loses its highest level's share |
| A level drain keeps the drained class's level as the victim's highest level, so a fighter 5 / thief 6 drained in fighter counts as level 4 (`effhndlr.pas`, the level drain) | The highest of its classes |
| Each hit of a holding bite's own bite starts another hold, stacking holds on the biter and immobility on the victim, which can outlast the fight (`effhndlr.pas`, `EffBiteHold`) | One hold at a time |
| Strength 19 and above has no row in the open-doors table, so a member that strong never forces an ordinary door (`explore.pas`, `BashDoor`) | It forces one as 18/00 does, 5 in 6 |
| *Pool of Radiance:* Kovel Mansion's lock is picked against the member's pick-pockets chance (ECL3:14 9F91h reads record byte A5h) | Its open-locks chance (2026-11-30) |
| *Pool of Radiance:* Valjevo Castle's trap door stones the member who looks down when its d20 is at or above its petrification save, so the better the save, the likelier the stoning (ECL5:7 9C5Dh) | Stoned on a failed save, the d20 below it; the roll is read one higher and compared the other way round, the files unchanged (2026-11-30) |
| *Curse* to *Treasures:* past a class's Hit Dice, training's fixed Hit Points (3 a fighter or paladin, 2 a cleric, ranger or thief, 1 a magic-user) replace the other classes' rolls instead of adding to them (`ovr018`, `sub_509E0`; *Secret*'s `RollFirstLevelHp`, the later games' `AdjustLevelHitPoints`) | Added to them |
| *Curse*, *Secret*, *Pools of Darkness*, *Gateway*, *Treasures* and *Unlimited Adventures:* the paladin's saving throws, otherwise 2 better than a fighter's, are 1 better than that against petrification at levels 5 and 6 (9, not 10) and 1 worse against paralysis, poison and death at level 8 (9, not 8) (`ovr026`, `SaveThrowValues`) | 2 better throughout |
| *Champions:* after its class loop, the check for an earlier class reuses the loop's last class, the knight, and reads the knight's level 0, a row the table lacks; it gets the row before it, the thief's at level 12 (11, 10, 10, 14, 11), so a knight saves by the better of that and the fighter's row, which helps it to level 8 (`classcal.pas`, `RecalcSaves`) | A knight saves as a fighter, as in *Death Knights* and *Dark Queen* (the user, 2026-12-19) |
| *Curse* and *Secret:* their starting-age tables have no row for a half-elf ranger, which starts aged 0 (`Gbl.cs`, `halfelf_ages` in its reconstruction) | A half-elf fighter's age |
| *Secret:* poison rides only a creature's second attack, so the centipede, the giant snake and spider, the medusa and the Sargatha, which attack only with their first, never poison (`fxengine.pas`, its conditions 2 and 3) | A creature with no second attack poisons with its first |
| *Secret* and *Curse:* magic resistance's chance is kept in a byte, so a caster above level 11 plus a fifth of the resistance wraps it and is always resisted: the drider is proof against casters of level 15 and up (`fxengine.pas`, `CheckSpellResistance`) | The chance only lessens with the caster's level |
| *Secret:* cold vulnerability doubles cold damage by whether the game was saved, not whether the creature saved (`effhndlr.pas`, `EffColdVulnerable`) | Doubled unless the creature saved |
| *Secret:* the Constitution bonus to saves adds an unset value at Constitution 3 and from 21 up (`effhndlr.pas`, `EffConPsnSave`, `EffConSpellSave`) | No bonus there |
| *Secret:* a giant slug with no enemy in reach still spits and misses, at whichever creature was aimed at last (`effhndlr.pas`, `EffSpitAtTarget`) | It does not spit |
| *Secret:* its thief skill adjustments give humans the half-orc's (−5 Pick Pockets, −10 Read Languages and the rest), so a human thief starts worse than in the earlier games (`raceAdj` in its reconstruction) | No adjustment for humans, as before |
| *Secret:* a paladin with no cleric or magic-user levels casts its spells at level 6 whatever its own, as its check for a caster leaves the paladin out where *Curse*'s has it (`charhlp.pas`, `GetCasterLevel`) | At its paladin level, as *Secret* reckons a paladin's spells otherwise |
| *Secret:* the spells a magic-user learns while trained at creation include, at level 6, Cure Light Wounds, a cleric's spell (`chargen.pas`, TrainingMenu) | Left out |
| *Gateway:* Neutralize Poison at the temple stands up any member at 0 Hit Points or dead, poisoned or not, once the player pays for it anyway (`temple.pas`, `NeutralizePoison`) | Only one that is poisoned |
| Scribing marks the first byte equal to the spell's number on any item the character carries, readable or not: when a wand or potion comes first, its byte (charges or power) is changed and the scroll's spell is never scribed (`camp.pas`, `CampScribeMenu`) | Only a spell on a scroll the character can read |
| Haste marks the creature it has aged with bit 0x10 of its strength, which is the caster's level, so a caster of level 16 to 31 sets it already and its Haste never ages anyone (`effhndlr.pas`, `EffHasted`) | It ages them as any Haste does (the user, 2026-11-14) |
| Enlarge cast above level 6 in *Pool of Radiance*, or above 11 in *Curse*, gives whatever Strength the last Enlarge left, as no table row sets it (`magic.pas`, `SpellEnlarge`) | The most the table gives |
| *Pool of Radiance:* Strength cast on a creature of no class it names, and in *Curse*, *Secret* and *Champions* on a paladin, ranger or knight, adds a die never rolled (`magic.pas`, `SpellStrength`) | A d4, and a fighter type's d8 (see [the Strength spell](#strength-spell-fighter-types)) |
| *Pool of Radiance*, *Unlimited Adventures*, *Dark Queen:* Dispel Magic cannot take mummy rot away, only bring its next month on, and tries what it renewed again, so one casting could run it to its victim's end (`magic.pas`, `SpellDispelMagic`; `effhndlr.pas`, `EffMummyRot`) | One casting brings on one month at most |
| *Curse:* Entangle's hold lasts as long as the spell table's row past its end says, an unset value (`magic.pas`, `SpellEntangle`, its duration taken for spell 136) | Entangle's own 10 rounds |
| *Secret:* two trapped-chest rooms of mine level 2 test their chest's flag with an AND that writes back into the flag cell (ECL2:49 8869h on 4C72h, 88B1h on 4C73h), clearing the cell's other flags, so the level's loot and staff piece can be taken again | The test writes the scratch cell 7F79h, as the script's other tests do (the user, 2026-12-01) |
| *Secret:* the Delayed Blast Fireball asks for its delay at the keyboard whoever casts it, the computer's creatures too (`magic.pas`, `SpellDelayedBlastFireball`) | The computer bursts it at once |
| *Secret:* its +1 to hit with long and short swords and bows goes to every race (`charhlp.pas`, `WeaponAdjust`), where the earlier games give it to elves | Elves only (the user, 2026-11-14) |
| *Secret*, *Pools of Darkness* and *Treasures:* Spiritual Hammer readies its hammer when no weapon is readied, but its search for the new hammer steps past it, so it never readies it (`effhndlr.pas`, `EffSpiritualHammer`) | Readied to the empty hand |
| *Pools of Darkness* and *Treasures:* LOAD MONSTER keeps a monster's scaled Hit Points in a byte, so Adept or Champion wraps a monster of more than 204 or 170 around to a few (`eclvm.pas`, `EclLoadMonster`) | No wrap |
| *Curse* and *Gateway:* training picks the class whose next level needs the most experience, but reads every class at the level of the last one it looked at (TrainingMenu) | Each class at its own level |
| *Curse:* a shop's price scale (cell 7F6Dh) other than its seven named values, such as the 16 Tilverton's and Shadowdale's shops save, leaves the price unset, so the shop charges what the last price was while it lists the item's value (`shop.pas`, `ShopBuyMenu`) | The listed value is charged |
| *Curse:* Hold Monster holds only what Hold Person can, as the spell its resolver exempts from the creature-type rule is Dimension Door (0x53) and not Hold Monster (0x5E) (`ovr023`, `MultiTargetedSpell`) | Any creature |
| *Curse:* a shambling mound struck by electricity rolls 1d8, throws the roll away and gains 8 Hit Points (`ovr013`, its absorbing of lightning) | It gains the 1d8 |
| *Curse:* an owlbear's hug pins its victim, but the squeeze that should follow is in no list of the effects the fight calls, so it never hurts (`ovr014`, `AffectOwlbearHugRoundAttack`) | It squeezes for 2d8 each turn |
| *Curse:* a giant slug's acid sets no damage type, so it takes the last attack's (`ovr023`, `AffectSpitAcid`) | Acid |
| *Curse:* Faerie Fire improves its target's Armor Class by 2, and sets any of 2 or better to 0, instead of making it easier to hit (`ovr013`, `FaerieFire`) | 2 worse |
| *Curse:* Charm Monsters, like Hold Monster, takes only what Charm Person can (`ovr023`, `MultiTargetedSpell`) | Any creature |
| *Death Knights:* Feeblemind lays effect 68, the number it has in the other games but a two-level draining touch in this one, whose own Feeblemind is effect 61, so its victim keeps its wits and drains whomever it hits (`magic.pas`, `SpellFeeblemind`; `gdconsts.pas`, the spell table's row 93) | It enfeebles the mind |
| *Champions* and *Death Knights:* poison resistance is added to a save in a signed byte, so the 255 a Periapt of Proof against Poison gives wraps to -1 and its wearer saves 1 worse against plain poison; *Dark Queen* adds it the same way (`effhndlr.pas`, `PoisonTarget`; `fxcombat.c`, `fx_poison_attack`) | The 255 counts in full: only a natural 1 fails. A strong poison still only loses its penalty |
| *Secret:* Feeblemind makes a cleric's save 1 better, but never sets whether it then takes the cleric at all (`magic.pas`, `SpellFeeblemind`) | It takes a cleric who fails the save |
| *Curse:* the dracolich's shield against fear, enfeeblement and feeblemind is looked at only once those have landed, so it does almost nothing (`ovr013`, `AffectDracolichA`) | It is immune to them |
| *Pools of Darkness* and *Treasures:* a new character's count of items is set to three whatever its starting equipment gave, so a fighter's five items and a cleric's six count as three (`chargen.pas`, `CreateStartingItems`) | Counts what it carries |
| *Pools of Darkness:* the clerics in Manshoon's tower ask how many times the party has entered Zhentil Keep and add 2 to the answer's place (0 for "1") before comparing it with the count, so no true answer passes and the party fights their elementals (ECL1:49, 816Ah) | The script adds 1: "1", "2" and "MANY" mean 1, 2 and 3 |
| *Pools of Darkness:* Power Word Blind works out its blindness's time (1d4+1 rounds, ten times as long under 51 Hit Points) and then blinds for the spell's table time, 0, which never ends (`magic.pas`, `SpellPowerWordBlind`) | The DOS spell attaches lasting blindness in Pools, Treasures, Dark Queen and Unlimited Adventures. |
| *Pools of Darkness:* its saving-throw table gives a cleric and a thief at level 19 the row of levels 16 to 18 and 13 to 16, though the rows on either side follow the classes' steps of three and four levels (`saveTbl` in its reconstruction) | Level 20's row from 19 |
| *Dark Queen:* its saving-throw table is all zeros at levels 19 to 21, and later levels read level 21's row, so every class saves on any roll but a 1 (`chartab.c`, `saving_throws`; `herostat.c`, `recalc_saves`), though its characters may reach level 40 | *Pools of Darkness*'s rows from level 19, as corrected above; a knight, paladin or ranger saves as a fighter, as below level 19 |
| *Pools of Darkness:* a giant-slaying sword (effect 75) adds its 1 to hit to the attack roll after the roll is judged, so it never helps, as the kit's does (`effhndlr.pas`, EffGiantSlayingSword) | Its quarry is struck 1 better |
| *Pools of Darkness:* a giant-slaying sword's blow sets the damage after Ray of Enfeeblement, the ranger's bonus and dragon fear have changed it, so none of them touches it (`fxengine.pas`, the attacker's weapon damage) | They change its 6d6 too, as for the kit's sword |
| *Pools of Darkness:* bringing a *Secret* character across copies its attack level (record byte 230) into the known spells' place of Fire Touch (118), so every one arrives knowing it (`saveload.pas`, LoadChar) | It knows only the spells it knew |
| *Curse:* the wilderness script (ECL1 80) marks a camp with a cell Tilverton's sage and Kybor's library also set for themselves (0x4C13), so a party that paid the sage reaches the wilderness as if back from camp: it skips loading the roads from Tilverton, and the first journey goes where stale cells say | Arriving from another script, the party is not back from camp |
| *Curse* and *Gateway:* a dual-class human's saving throws never take its earlier class's, though its THAC0, slots and skills do once that class counts again: the check meant for each earlier class reads a loop variable after its loop, so it looks at the monk's slot alone (`classcal.pas`, RecalcSaves) | The earlier class's saving throws count once it counts again |
| *Champions* and *Death Knights:* camp Fix reads its healing-time score before assigning it (their `camp.pas`, `CampFixMenu.ComputeFixTime`) | Counted from zero for a repeatable rest duration. A member unable to cast still contributes the preceding caster's times as in DOS. |
| *Curse* and *Gateway:* the Fix's casting time adds up from a count it never sets to 0, so whether a party missing few Hit Points rests less depends on what that memory held, and it gives a member who cannot cast the casting times of the member before it (`camp.pas`, `CampFixMenu`, ComputeFixTime) | Counted from 0; one who cannot cast adds no time |
| *Secret:* the Fix's casting time adds up from a count it never sets to 0, so whether a party missing few Hit Points rests less depends on what that memory held (`camp.pas`, `CampFixMenu`, ComputeFixTime) | Counted from 0 |
| *Secret:* the Fix gives a member who cannot cast the casting times of the member before it, so a party rests longer for its unconscious (`camp.pas`, `CampFixMenu`, ComputeFixTime) | One who cannot cast adds no time |
| *Secret:* the Fix's Cure Disease and Cure Blindness are never spent, and its Cure Blindness lifts the blindness of whichever member is current, not of the member it cures (`camp.pas`, `CampFixMenu`, CureStatusEffects) | Each cures the member it is for, one a member, and is spent |
| *Secret*, *Pools of Darkness* and *Treasures:* the readied items' Strength takes 18/00 over a Strength of 19 or more, so Gauntlets of Ogre Power after a Girdle of Giant Strength in the pack bring its wearer down from 23 to 18/00 (`fxengine.pas`, RecalcAbility, StrClamp) | An item's Strength counts only where better than what the wearer has |
| *Treasures:* the Fix's second rest gives a raising its time only when no one has Resurrection, and then sets the raisings left to none, so the dead it was timed for are never raised (`camp.pas`, `CampFixMenu`, ComputeCureTime) | The raisings it was timed for are cast |
| *Treasures:* the Fix's Cure Blindness lifts the blindness of whichever member is current, not of the member it cures, and is never spent (`camp.pas`, `CampFixMenu`) | The blind member regains sight, one cure a member |
| *Death Knights*, *Pools of Darkness*, *Treasures*, *Dark Queen* and *Unlimited Adventures:* Remove Curse looks for effect 43, the spell's own number, not the Bestow Curse (36) that their temples and Fix look for, so it never lifts one (`magic.pas`, `SpellRemoveCurse`; `spellfx.c`, `spell_remove_curse`) | It lifts a Bestow Curse, as in the other games |
| *Treasures:* the Fix's first rest counts a magic-user's Remove Curse by its third-level slots, its second by its fourth-level ones, where the spell is (`camp.pas`, `CampFixMenu`) | Fourth-level slots in both |
| *Treasures:* the Fix says a resurrected member "has been ressurected" (`camp.pas`, `CampFixMenu`) | Spelt "resurrected" |
| *Treasures* and *Pools of Darkness:* the computer's choice of spell sorts the memorized spells from the second, so the first memorized is never cast (their `combatai.pas`, PickCastableSpell) | Every memorized spell is weighed |
| *Treasures:* the stone guardian's proofing against thrown weapons (effect 141) reads the weapon type's properties for a bare blow too, from no item (`effhndlr.pas`, EffResistItemTypes) | Only a weapon's type is read |
| *Treasures:* Lightning Bolt keeps the distance its legs walked before it turns at a wall and takes it, in a byte that wraps, from its first leg after, so a turned bolt most often ends at the first creature it meets (`magic.pas`, LightningPath; *Pools of Darkness*' the same) | Each walk counts its own legs: the turned bolt runs on for what is left |
| *Curse*, *Secret*, *Gateway*, *Champions:* Lightning Bolt keeps the distance its legs walked before it turns at a wall and takes it, in a byte that wraps, from its first leg after, so a turned bolt most often ends there (`magic.pas`, LightningPath) | Each walk counts its own legs, as *Treasures*' does |
| *Treasures:* Lightning Bolt at the field's edge strikes the square before the edge again, so the creature it has just struck there is struck twice (`magic.pas`, LightningPath) | The edge ends the bolt; no one is struck again |
| *Treasures:* the potion of spell enhancing writes its 1d4 x 10 + 40 minutes through an empty pointer, so its effect never ends (`viewchar.pas`, UseEffectItem; `effhndlr.pas`, EffGrantItemEffect and EffEmpowered) | It lasts those minutes |
| *Treasures:* the jumping boots take their wearer off the field when aimed at a square nothing can stand on (`viewchar.pas`, UseJumpItem; `cbtmap.pas`, IsValidCreatureLoc) | It cannot go there, and stays |
| *Treasures:* the camp tells the romance's lovers at bands 4 and 3 with the scene of 3 and 3 (LUCK 112, a kiss), where every other pair of bands is told alike either way round and 3 and 4 is 113 (`romance.pas`, UpdateRelationship) | 4 and 3 is told as 3 and 4 (113) |
| *Gateway:* a giant squid's constricting hold (effect 156) has its squeeze, two blows of 1d2, but the fight never calls it, so the squid only holds (`effhndlr.pas`, condition 14; `cbtacts.pas`, `AttackConstrict`) | It squeezes with them, as the owlbear's hug does |
| Modify lowers a score below its class's minimum to its race's minimum, which may be lower still: a fighter's Strength of 9 lowered becomes 3 (`chargen.pas`, `ModifyCharacterMenu`) | It stops at the higher of the two, as from *Curse* on |
| Modify's change of Wisdom awards a cleric's bonus slots of the second and third levels again at each step, with no ceiling (`chargen.pas`, `ModifyCharacterMenu`) | The slots are worked out from Wisdom, so a change of it changes them once |
| *Curse*, *Gateway* and *Secret:* past a class's Hit Dice, Modify's highest Hit Points take its fixed amount in place of the other classes' (`chargen.pas`, `HpMaximum`) | Added to them, as for training |
| *Curse* to *Treasures:* Keep adds up the Constitution's share of the Hit Points in a byte, so a Constitution below 7 wraps it round and the Hit Points rolled come out wrong (`chargen.pas`, `ModifyCharacterMenu`) | Counted with its sign |
| *Unlimited Adventures:* Modify takes off every item the character has readied and never readies them again (`modify.c`, `modify_hero`) | The items stay readied |
| Modify's Add on the Hit Points sets them to their highest, which lowers Hit Points creation left above it (the kit's knight), and Subtract likewise raises those below the lowest; a change of Constitution only pulls them back the one way (`chargen.pas`, `ModifyCharacterMenu`; `modify.c`) | A raise never lowers them and a lowering never raises them |
| *Pools of Darkness:* the finale's recovery loop starts at the count in cell C4h left by Xoham's beholders (3 or 4), skipping the first members (ECL1:75 0x95BF) | The final combat reply resets the counter for the recognized recovery loop, restoring every member without changing the original files (2026-11-17) |
| *Curse:* the Cave of the Beholder spends the Find Traps its SPELL found by clearing 7C00h plus the spell's place, in the record's name, where the Shrine of Bane clears 7C20h plus it, its spells (ECL4:34 0x87EF, ECL4:33 0x8E60): the spell stays memorized and the caster's name is cut short | The clearing spends the spell; the name is kept (2026-11-30) |
| *Curse* and *Secret:* ROB lowers its chance for good at the first item heavier than 24 coins (50 less, 90 above 255), so every item after it goes at the lowered chance too (`eclmenu.pas`, `RobItems`) | Each item's chance is lowered by its own weight (the user, 2026-11-30) |
| *Pool of Radiance* and *Gateway:* the NPCs' share of a won fight's coins is kept in a byte, so where a share of a coin would be over 255 they take only its remainder after 256 (`postcbt.pas`, NpcTreasureShare) | The whole share (2026-11-30) |
| *Pool of Radiance:* the spell ban (`antimagic`, which the lizard men's keep sets) takes Cast from the player's menus and Use from the items, but the computer's choice of spell never looks at it, so monsters and members on Quick still cast (`combatai.pas`, SelectSpellToCast) | No one casts while it holds, as *Pools of Darkness*' computer already obeys its own (2026-11-30) |
| *Pool of Radiance:* Sokal Keep's camp is safe only once more than four patrols are beaten (ECL4:21 0x9A29), though patrols stop coming on foot at four (0x9D99), so until a fifth meets the party in camp every rest may be broken | Safe at four (2026-11-30) |
| *Pool of Radiance:* Norris's loot is offered by a cell (0x4A0F, set as he falls at ECL8:29 0x9F09) that every new script clears, so a party that leaves Kuto's Well before stepping into his hideout's treasure room never finds it | Offered while he is beaten and it is untaken (2026-11-30) |
| *Pool of Radiance:* the western wilderness's roaming roll 15 (ECL6:25 0xAB70) goes to the buccaneers' base's arrival (0x9D87) instead of the buccaneer group (0xAD76), which nothing reaches, so no buccaneers roam there | Roll 15 meets the buccaneer group (2026-11-30) |
| *Pool of Radiance:* the lizard men's keep counts the giant lizards left from the pools' treasure flags (0x4A5E) instead of those killed (0x4A5F; ECL8:16 0x99AD), so the groups come at full size until ten have died | Counted from those killed (2026-11-30) |
| *Pool of Radiance:* Stojanow Gate's alarm sets its end hour from scratch memory (0x9800) instead of the hour (ECL2:9 0x9C0C), so it most often never ends by time, or ends at once | It ends an hour after it rang (2026-11-30) |

<a id="docs-original-rules-changes"></a>
### Changes from the originals

Where the owner chose a rule over what the originals do. The bugs above are
fixes of mistakes; these change what the originals meant.

| The originals | OpenGoldBox |
|---|---|
| Every manual promises dwarves and halflings (kender in Krynn) resistance to poison, but only *Pool of Radiance*'s code gives it on the roll. *Curse*, *Gateway* and the Krynn games add Constitution's 1 to 5 to the number to roll (`classcal.pas`, `RecalcSaves`; `herostat.c`, `recalc_saves`, once for each class in *Dark Queen*), which makes the save worse; the Krynn games' roll bonus cancels it. *Secret*, *Pools of Darkness*, *Treasures* and *Unlimited Adventures* give no bonus at all | In every AD&D game a dwarf or halfling adds Constitution's 1 to 5 to its roll against paralysis, poison and death (the owner, 2026-12-20) |
| Every original after *Pool of Radiance* adds 1 to 4 to anyone's number to roll against paralysis, poison and death for Constitution 19 to 25, and as much as a dwarf's for a readied Girdle of the Dwarves (item power 6) (`RecalcSaves`; `recalc_saves`); both make the save worse | Both add to the roll instead: 1 at Constitution 19 and 20, 2 at 21 and 22, 3 at 23 and 24 and 4 at 25, and the girdle gives its wearer a dwarf's bonus (the owner, 2026-12-20). *Pool of Radiance* has neither |
| Readied armor sets movement 9 or 6 even for a creature slower than that, and armor with a plus adds 3, so *Pool of Radiance*'s kobold leaders of 6 move 9 in their armor (`charhlp.pas`, `ArmorMoveAdjust`; `hero.c`, `armor_move`) | Armor never makes a creature faster than its own movement; characters, NPCs and monsters are slowed alike (the owner, 2026-12-20; [Encumbrance](#docs-original-rules-encumbrance)) |
| Only *Pool of Radiance*'s and *Gateway*'s NPCs take a share of a won fight's coins, by their records' share counts (`postcbt.pas`, `NpcTreasureShare`); the others take none | Every AD&D game's NPCs take a share, one where the record gives none, and the leader's Charisma scales it from 130% to 50% (the owner, 2026-12-20; *The computer commands NPCs*, above). The *Buck Rogers* games are unchanged |
| The computer's fighters single out an enemy nothing can hurt, such as *Dark Queen*'s five-headed dragon's body once its heads are dead; each blow puts off the 15 quiet rounds that end the fight, so a fight where an NPC no knight leads faces it never ends (`cbaction.c`, `combat_attack`; `combat.c`, `round_end`) | The computer passes over an enemy nothing can hurt, so the fight ends (the owner, 2026-12-20). A player may still strike it |
| An item given to an NPC never changes its morale, though *Pool of Radiance*'s manual says treasure "may help their morale" | An option, Gifts to NPCs, off by default: on, an item traded to an NPC raises its morale a point for each 100 gold pieces it is worth, up to 100, and one traded away lowers it as much (the owner, 2026-12-20; *Gifts to NPCs*, above) |

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ORIGINAL-RULES.md).

<a id="docs-quests"></a>
## Original quests

Each quest below is taken from the user's original files, as listed by
`opengold_scripts --inspect GAME_DIR ECL2.DAX 20` (sort its lines by address).
Addresses are instruction addresses in that record; flags are ECL cells.

<a id="docs-quests-ohlos-potion-delivery"></a>
### Ohlo's potion delivery

Issue [#14](https://github.com/stdarg/OpenGoldBox/issues/14), recommended by the
[first-adventure audit](PROJECT-REFERENCE.md#docs-audits-issue13-first-adventure). Slums script
`ECL2.DAX:20`, map `GEO2.DAX:20`. Coordinates are zero-based (east +X, south +Y).

| Step | Original evidence | Outcome here |
| --- | --- | --- |
| Ohlo's door | West edge of `(14,10)` has door code 2 (locked). | [Locked door](CAMPAIGN-GUIDE.md#docs-quests-locked-doors): Bash or Exit. |
| Meet Ohlo | Search event 3, entry `0x9f13`, cells `(11..13,9..10)`; SETUP MONSTER record 24. | His picture and dialogue. |
| Accept | TALK, then PARLAY NICE or MEEK reaches the offer `0xa1bc`; ACCEPT THE COMMISSION writes `0x4A04=250` (`0xa251`) and puts the party outside at `(14,10)` facing east. | Supported. |
| Fetch the potion | Booth at `(15,12)`, search event 19, entry `0xae1e`, entered east from `(14,12)`. SPEAK, INPUT STRING `0xaf9f`, compared with `"OHLO"` (`0xafa5`); a match writes `0x4A81=250` (`0xb048`). The booth does not check the commission flag. | Supported. Typed text is upper case, as the original input routine returns it. |
| Hand in | Event 3 with `0x4A81=250` offers GIVE (`0xa29d`). GIVE: CLEAR MONSTERS `0xa38f`, TREASURE `0xa390` `[0,0,0,0,150,0,1,129]`, COMBAT `0xa3a1` with no monsters, then `0x4A04=255` and `0x4A81=255`. | [Reward](CAMPAIGN-GUIDE.md#docs-quests-reward) |
| Revisit | Event 3 exits when `0x4A04` or `0x4A81` is 255; the booth exits when `0x4A81 >= 250`. | Nothing repeats. |

`0x4A04` (commission), `0x4A19` and `0x4A1D` (booth state) are area-local:
entering the Slums clears `0x4A00..0x4A1F`. `0x4A81` is the persistent
quest state, so a completed quest stays complete after leaving and returning.

Alternative branches stay explicit. HAUGHTY or ABUSIVE parley, ATTACK, ASK FOR
MORE MONEY and REFUSE TO GIVE start fights with MON2CHA records 6, 5, 94 and 4;
attacking the booth uses records 6 and 7. Records 6, 7 and 94 have no creature
conversion, so those events report a diagnostic and roll back. SLY or
REJECT IT ends the conversation; a wrong word at the booth gets "I CANNOT HELP YOU".

<a id="docs-quests-route"></a>
#### Route

From New Phlan `(0,4)` step west into the Slums at `(15,4)`. Walk to `(14,10)`,
face west and step; Bash until the door opens, stepping again after each failure.
Choose TALK, NICE, ACCEPT THE COMMISSION and continue; the party is back outside.
The booth cannot be reached without forcing more locks: the fewest are the west
doors of `(9,2)` and `(7,3)`, then through the Old Rope Guild to `(14,12)`. Step
east into the booth, SPEAK and type OHLO. Return to `(14,10)`, step west (the
door stays open during this visit) and choose GIVE. Leave by `(15,4)` east.

<a id="docs-quests-locked-doors"></a>
### Locked doors

GEO door codes are 1 (door), 2 (locked) and 3 (wizard locked); see
[Maps, wall artwork, and movement](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/MAPS.md#door-codes). In the Gold Box engine, as reconstructed for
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
  ([LOCK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock)).
- **Exit**: the party stays; nothing is rolled.
- Every check (member, d20, total, DC) and whether the door opened are shown
  under "Locked." with localized messages. Rolls use the campaign service
  random state.
- **Magic Lock Picks** from the Rogue's Shop give a Rogue's Pick Advantage,
  and each Pick uses up one set.
- **The Rogue's Shop's secret door** offers Pick and Knock but no Bash
  ([SECRET-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)),
  and stays open once opened.
- **Knock** is offered when a member can cast it, and opens the door. Code 3
  reads "Wizard locked."; Bash and Pick need DC 35 there
  ([PODOL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-podol-1-2026-10-22-podol-plaza)).
- A lock on either face of the edge offers the menu. A door opened by Bash or
  Pick remains passable on both faces across district changes and saving.
  Knock follows each game's existing passage rules. If the destination's
  event fails, it rolls back the move, the opened door, and the rolls.

<a id="docs-quests-reward"></a>
### Reward

TREASURE operands are copper, silver, electrum, gold, platinum, gems, jewelry
and an item code: below 128 an `ITEMn` list, 128 + n for n random items, 255 for
none ([Gold Box Explorer `CMD_Treasure`](https://github.com/bsimser/Gold-Box-Explorer/blob/eac30abaa6ee66aea6f5d65ebe6d676b10015a8f/src/Common/Plugins/DaxEcl/Commands.cs);
coab `CMD_Treasure`). Without loaded monsters, the original COMBAT only hands out
that treasure. Ohlo pays 150 pp, 1 jewelry and 1 random item.

- **Money and items** are awarded by that COMBAT through the same atomic loot
  service as encounter loot. Its stable identity is the script and instruction:
  `por:ECL2:20:treasure:a390:v1`. Coins and valuables are part of the Loot pile.
  Taking coins credits the party purse ([Exploration and encounter conversion](CAMPAIGN-GUIDE.md#expedition)). Items keep
  their original record as provenance.
- **XP**: none under the SRD rules. Under the original rules the treasure's
  worth earns experience, as the original's COMBAT gives it
  (`postcbt.pas` `DetermineLootExp`).
- **A full party purse** leaves the coin entry in Loot. Equipment and valuables
  can still be taken if a character has room.
  It is never split or paid twice.
- Claim, purses, items, pending loot and the ECL flags commit with the event. A
  later failure in the same event rolls all of them back. A script reaching an
  already-claimed TREASURE again pays again, as the original did, under the
  identity with `:award:2`, `:award:3`... appended: the script's flags guard
  its rewards, and City Hall pays every reward through one instruction.
- Fixed item lists and treasure added to a fight are awarded the same way;
  treasure added to a fight is won with it ([magic items](FEATS-GUIDE.md#docs-magic_items-sources)).

<a id="docs-quests-random-items"></a>
#### Random items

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

Under the SRD rules Pool of Radiance rolls its own table, from its own program
([Random treasure](FEATS-GUIDE.md#docs-magic_items-random-treasure)); under its
original rules it still rolls the one above.

Secret of the Silver Blades rolls its own tables and builds its items by its
own type numbers and words (its `eclvm.pas` EclTreasure and `money.pas`
GenerateRandomItem, [Secret of the Silver Blades](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/secret.md#random-treasure)).

Champions of Krynn uses its own `EclTreasure` and `GenerateRandomItem`.
On d100, 1–20 gives a weapon, 21–65 a mage scroll, 66–70 a cleric scroll,
71–80 a shield, 81–85 a ring, 86–95 armor and 96–100 a special item.
A normal bonus is +1, rising to +2 on a 10 on d10. Each scroll carries
d3 spells from levels 1–4. The robe order determines both the mage spell
list and the scroll's order flag. The Class page uses these same tables.

Dice come from the script's own saved random stream at the TREASURE
instruction, so a reload or a rolled-back event generates the same items. The
items are original records with empty names, converted like any found item
([magic items](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)); no magic effect is invented.

<a id="docs-quests-validation-and-limits"></a>
### Validation and limits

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
[encounter challenge](CAMPAIGN-GUIDE.md#docs-configuration)
([MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)).
Before that change, the converted goblins defeated the party in the Old Rope
Guild; the [balance audit](PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance) records why.

<a id="docs-quests-saving-during-the-quest"></a>
#### Saving during the quest

Issue [#15](https://github.com/stdarg/OpenGoldBox/issues/15). The route saves at
three idle points in the Slums: after accepting the commission (outside Ohlo's
door), after fetching the potion (in the booth) and back at Ohlo's door with the
potion. Each save loads in a fresh process and re-encodes to the same bytes.
From the first, fetching the potion gives exactly the second save, fights and
dice included; from the second, walking back gives exactly the third. Saving
while the booth's dialogue waits for an answer is refused.

Campaign saves now keep [doors opened by Bash or Pick](CAMPAIGN-GUIDE.md#docs-quests-locked-doors)
open. After reloading at Ohlo's door, the party can enter for the hand-in.
The route checks the quest flags, the single reward of 150 pp and jewelry,
one original item, and zero XP.

`opengold_godot_ohlo_save_route` (CTest, label `godot`, skipped without
`OPENGOLD_GAME_DIR`) does the same through the game's controls. The expedition
route writes the save at Ohlo's door (`OPENGOLD_OHLO_FIXTURE`); a fresh Godot
process loads it with **Load game**, enters from `(14,10)`, crosses the open
door, chooses GIVE and saves with **Save game**; it then loads that save, finds
Ohlo no longer asks for the potion and saves again.
`opengold_expedition_tests --verify-hand-in` checks both saves the game wrote.
Godot's user data is redirected to the build tree, so a player's saves and
settings are untouched. Verified on macOS with Godot 4.7.2 and the Steam PC 1.3
files ([MD5 manifest](../src/OpenGoldBox/godot/config/por-pc13-md5.json)):

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD ctest --preset macos-universal -R 'expedition|ohlo'
```

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/QUESTS.md).

<a id="docs-saves"></a>
## Campaign saves

Saves live in the player's user data folder, `OpenGold`
([First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)). The game moves the saves of an earlier
build's Godot `app_userdata` folder into it at startup.

The shared character/party/New Phlan flow supports manual named campaign saves.
Exploration beyond New Phlan also supports saving when idle, including
its district map, script continuation and deferred original loot.
Use **Save game** or **Load game** on the party roster or during idle town
exploration. Select an existing slot or enter a new name. Overwriting requires
confirmation and retains a previous version; loading always asks before replacing
the current campaign. The load list also offers previous versions for recovery.

During exploration, **Quick Load** and **Quick Save** sit between **Search** and
**Wait**. Hover over either button to see its shortcut. **Quick Save** (F5)
writes the game's quick save at once and keeps the previous version. **Quick
Load** (F9) asks before restoring that save. Both actions are also available from
the in-game menu. They follow the same restrictions as regular saving and
loading. The exploration button explains why it is disabled, including when the
game has no quick save to load. Each game has its own quick save slot, listed in
the load screen as "Quick save" in the player's language.

Loading returns to the party roster. **Begin Adventuring** resumes the saved town
position, facing, visited map and script state. A save made before first entering
town resumes before Rolf's tour. Unfinished character-creator drafts are not part
of a campaign save; add completed characters to the party first.

<a id="docs-saves-bringing-dos-characters-into-a-sequel"></a>
### Bringing DOS characters into a sequel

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
In Curse, **Add from Pool or Curse** reads Pool's `.CHA` and Curse's `.GUY`
characters and individual members of DOS saved parties. A wounded member
keeps the saved current Hit Points up to the character's maximum. A member
who was unconscious, dying, dead or turned to stone joins in that condition
at zero Hit Points. The DOS character file records dying status without
the combat-only damage deficit. Use the usual healing, raising or Stone to
Flesh services to restore the member.

<a id="docs-saves-the-winning-party"></a>
### The winning party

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
characters and its permanent NPCs, the living NPCs in the party, marked
"(NPC)"; another save offers its player
characters, as before. Each comes across as that game takes one in
(`opengold::bring_into_sequel`, [Games, support and data locations](CAMPAIGN-GUIDE.md#docs-games)); an NPC joins after every
member, in one of the two NPC positions when it can
([Deviations from the original game](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md#party-and-parley),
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

<a id="docs-saves-save-versions-and-migration"></a>
### Save versions and migration

A campaign save (`.ogs`) starts with its format version, followed by the
checksum of the body. The current writer uses version 68. Versions 59 through 68 load for every game.
All readable versions remove obsolete launcher ammunition on load. The
launcher keeps its inventory ID and equipped state, including in Original
Dark Queen saves written before the version 62 ammunition migration.
Version 63 preserves the individual native records inside linked scroll bundles in
campaigns and vaults. Earlier saves retain the equipment they recorded. When a
pre-63 Original save counted spells on an ordinary slot-10 scroll as wand charges,
loading restores the scroll's physical quantity from its native item record.
Version 64 keeps a camp that a script's PROGRAM 9 offered and goes on from
once the party leaves it, such as *Pools of Darkness*'s Challenge Ship
captain or a Moonsea town's free inn. Such a save loads back to the open
camp, and leaving it resumes the script where it stopped. The field is tagged
`C`, so a save made outside such a camp keeps the version 63 layout.

Version 68 keeps ordinary locks opened by Bash or Pick across map changes and
reloads. A save stores only opened edges, one map-scoped number per door. The
eight-door regression fixture adds 27 bytes to the save body. Earlier saves
start with an empty opened-door list.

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
original keeps one with each saved game, Matrix's victory, a camp a script
goes on from). The records the
rules modules keep as text include the SRD's `SRD13` with `FX9` effects,
Original AD&D's `combatant14` and `combatant15`, the `combatant16`,
`combatant17` and `rested2` forms retaining DOS effect IDs, and Buck Rogers'
`OGBUCKROGERS 3`. An Unlimited Adventures design uses `UA-STATE 5`, which
keeps all the vault's denominations. A version 65 save keeps its original
vault holdings and converts the saved donation total from platinum to gold.
The schema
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

<a id="docs-saves-supported-boundaries-and-state"></a>
### Supported boundaries and state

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
  ([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
  The camp/inn Rest dialog opens the Save dialog during pending Hit Die choices.
  Loading retains spent resources, clears stale displayed roll messages, and
  reopens choices on returning to the town. See
  [rest controls](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/REST-RESOURCES.md#player-rest-controls-192).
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
creation and advancement choices; see [advancement](FEATS-GUIDE.md#docs-advancement). Grant IDs,
sources, acquisition levels and choices are stored explicitly and must agree with
that history; missing, duplicate, forged or inconsistent records reject before
replacing live state. Equipment and roster state are also validated before
replacement. Loading never rolls dice, spends actions or refunds resources. See
[training support](FEATS-GUIDE.md#docs-training).

<a id="docs-saves-file-safety"></a>
### File safety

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

Player save policy ([SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle)):
save from the roster or wherever exploration is idle. Do not expose saving
during combat. Combat checkpoint codecs remain internal tools for deterministic testing
and continuation; their existence does not authorize an in-combat save control.

<a id="docs-saves-verification"></a>
### Verification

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
`opengold_godot_town_services_0` checks the refusal of an older and a newer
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
`opengold_godot_ohlo_save_route`; see [saving during the quest](CAMPAIGN-GUIDE.md#docs-quests-saving-during-the-quest).

Class features, advancement choices and grants, training-hall sessions and
lessons, and the expedition's reward and quest state are saved too, each with
its round trip in the native tests (`save_tests`, `training_hall_tests`,
`expedition_tests`).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SAVES.md).

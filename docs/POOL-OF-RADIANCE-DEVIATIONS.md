# Pool of Radiance Deviations

This register collects the documented ways OpenGoldBox differs from DOS
*Pool of Radiance*. Original Rules are the default. Changes for the optional
SRD campaign are listed separately. See the [Campaign Guide](CAMPAIGN-GUIDE.md)
for controls, mechanics and walkthroughs.

- [Characters and Original Rules](#characters-and-original-rules)
- [Combat and spells](#combat-and-spells)
- [Exploration, party and money](#exploration-party-and-money)
- [Interface, art and saves](#interface-art-and-saves)
- [Corrections to DOS behavior](#corrections-to-dos-behavior)
- [SRD campaign adaptation](#srd-campaign-adaptation)

## Characters and Original Rules

- **Paladins.** DOS Pool of Radiance offers no paladin class. OpenGoldBox
  enables it by default under Original Rules. Turning off **Enable Paladins in
  Pool of Radiance** removes it from new character creation. Existing paladins
  can still play and train. With the option on, the Clerics' hall trains them
  beside the Fighters', and both halls' greetings say so.
  [Campaign options](CAMPAIGN-GUIDE.md#paladins-in-pool-of-radiance).
- **The training list names only who can train** (the user, 2027-01-01;
  [#1462](https://github.com/stdarg/OpenGoldBox/issues/1462)). The original
  trained the selected character, or said why not. A hall here lists the
  members it can train now: conscious, of a class it teaches, with the
  experience for that class's next level and below its level limit, in a party
  that can pay. When there is no one, it says so.
- **Exceptional Strength.** An eligible paladin can get percentile Strength
  at 18 in OpenGoldBox, including when Modify raises the score to 18.

- **Racial ability adjustments** (the user, 2026-11-11). The original's
  creation never applied them: a leftover variable made every character roll
  as a human. OpenGoldBox adds them to each 3d6 roll as the original meant
  to: a dwarf +1 Constitution and −1 Charisma, an elf +1 Dexterity and −1
  Constitution, a halfling −1 Strength and +1 Dexterity, a half-orc +1
  Strength, +1 Constitution and −2 Charisma. An elf can now have a Dexterity
  of 19, and a dwarf a Constitution of 19.

- **Dexterity above 18** (the user, 2026-11-12). In the original, 19 and 20
  are worth no more in a fight than 18. OpenGoldBox starts each higher step two
  points sooner:

  | Dexterity | 18 | 19–21 | 22–25 |
  |---|---|---|---|
  | Armor Class | 4 better | 5 better | 6 better |
  | Missile to-hit and initiative | +3 | +4 | +5 |

  The original gave 5 better and +4 from 21, and 6 better and +5 from 24.

- **Aging** (the user, 2026-11-12). Choose Off, As the original or AD&D when starting a campaign ([New-game options](CAMPAIGN-GUIDE.md#docs-configuration-new-game-rules)). The
  original only changed the scores at creation, by the starting age, and left
  out AD&D's +1 Constitution for young adults. Off and AD&D depart from it:
  Off ignores age, and AD&D adds that Constitution and changes the scores again
  as a character grows older, also with the game's years.

## Combat and spells

- **Difficulty.** DOS Pool of Radiance has no difficulty tiers. OpenGoldBox
  offers selectable difficulty using the active ruleset's difficulty policy.
  [Difficulty settings](CAMPAIGN-GUIDE.md#docs-original-rules-difficulty).
- **Armor and movement.** DOS can set an armored creature's movement above
  its own. A kobold leader with movement 6, for example, moves 9 in armor.
  In OpenGoldBox armor can only slow a creature.
  [Encumbrance](CAMPAIGN-GUIDE.md#docs-original-rules-encumbrance).
- **Original movement option.** Original-style movement is the default. Turning
  it off gives walkable squares a cost of one step, blocks diagonal corner
  cutting, charges large creatures for their most costly square, and keeps a
  leftover half-move. The AI can spend its final half-move.
- **AI blocked by walls.** DOS can give up after its approach directions fail.
  An OpenGoldBox monster or NPC that cannot fight from where it is can follow
  a shortest available route around walls and creatures. On Quick, player
  characters can also ready a ranged weapon or choose a useful spell when
  melee is unreachable. [Combat AI](PROJECT-REFERENCE.md#docs-ai).
- **Ordinary ammunition.** Bows, crossbows and slings can fire ordinary shots
  without carrying ammunition. Ordinary ammunition is omitted from shops and
  rewards and removed on import or load of an older save. A compatible
  enchanted stack supplies shots until it runs out. Thrown weapons still
  come from inventory.
- **Lightning Bolt.** DOS animates from caster to aim and starts applying
  damage at the aim square. In OpenGoldBox the bolt can strike along its
  entire visible path, starting in the first square beyond the caster. Each
  creature can be struck once per pass, including again on a reflected pass,
  with normal damage and saving throws. The chosen square sets the direction,
  and the original travel budget beyond it still applies.
  [Lightning Bolt decision](https://github.com/stdarg/OpenGoldBox/issues/1395).
- **Computer-controlled party spells.** DOS gives party allies the same area
  targeting as its monsters, so a Quick character's bolt or cone can run
  through the party. OpenGoldBox weighs each legal aim's likely benefit and
  harm to both sides for allied casters. Enemies keep the original AI.
  [Party area spells](CAMPAIGN-GUIDE.md#docs-original-rules-party-area-spells).

- **Flee button** (2026-10-08). The original had no flee command; a member
  fled by moving off the battlefield's edge, which OpenGoldBox keeps. A
  **Flee** button beside End turn hands the party to the AI to run for the
  edges. [FLEE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did).

- **Quick ends with the fight** (2026-11-07). The original kept a member on
  Quick in later fights until the player took control. OpenGoldBox returns
  every member to the player when a fight ends; the Options screen's Keep
  Quick after a fight (off by default) keeps the original's way
  ([QUICK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-quick-1-2026-10-09-quick-combat-as-the-original-game-had-it),
  [CONFIGURATION](CAMPAIGN-GUIDE.md#docs-configuration)).

- **Auto-equip** (2026-11-05). In the original a character put on gear only
  when the player readied it. OpenGoldBox, unless the Options screen turns it
  off, puts a better weapon, armor, shield, ring, necklace, bracers, cloak,
  gauntlets or boots on the character who gains it, by
  each character's Maximize defense or Maximize damage.
  [EQUIP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-equip-1-2026-11-05-auto-equip-better-gear).

- **Magic items are seen to be magic** (2026-11-05). In the original an
  unidentified magic sword was only a "Long Sword". OpenGoldBox names it "Long
  Sword (unidentified magic)" until it is identified; its bonus and powers stay
  hidden.
  [EQUIP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-equip-1-2026-11-05-auto-equip-better-gear).

- **Selling and dropping** (2026-11-05). The original's Sell and Drop work
  on any item but a cursed one, which stays even when it is only in the pack
  and not yet known to be cursed. A shop pays half what the shops sell the
  item for, not half the item's own stored value: a monster's Short Sword
  fetches the same as a bought one (2026-11-07). The higher Charisma of the
  seller and the leader adds or takes 10% a point, a shop that sells nothing
  of the item's type pays 25% less, and an unidentified item fetches half its
  unenchanted version's price. A partly used stack sells for its share, and a
  stack goes whole.
  [SELL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-the-sale-price).

## Exploration, party and money

- **NPCs and treasure.** DOS uses each NPC's recorded share. OpenGoldBox
  scales it by the leader's Charisma, from 130% at 3 to 50% at 19 and above.
  A missing share counts as one.
- **Gifts to NPCs.** DOS keeps an NPC's morale when it receives an item.
  With **Gifts to NPCs** enabled, a trade adds one morale for every 100 gp of
  item value, up to 100. Taking an item from the NPC subtracts as much. The
  option is off by default.
- **Area visibility.** DOS hides the map and coordinates where a script
  marks the party lost. **Always show the position** is on by default in
  OpenGoldBox. Turning it off honors those restrictions.

- **Party leader** (2026-10-08). The original asked who speaks at every parley.
  OpenGoldBox has a standing leader, who parleys with the original's reaction
  score for their Charisma and buys first in shops.
  [LEADER-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-leader-1-2026-10-08-a-party-leader-speaks-for-the-party).

- **Ready-made characters** (2026-10-12). The original had only the characters
  a player created. OpenGoldBox adds a Character Pool of ready-made
  characters, who start with gold and no equipment like any new character.
  [START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it).

- **Default parties** (2026-11-14). Each original game shipped a pre-rolled
  party as its saved game A. OpenGoldBox's Play with Default Party starts
  with its own six per game, under the original rules or the SRD, made by the
  game's creation rules with their items given readied, and never reads the
  player's saved games (the user, 2026-11-14).
  [DEFAULT-PARTIES.md](PROJECT-REFERENCE.md#docs-default-parties).

- **Party gold** (2026-10-13). DOS keeps one purse for each character.
  OpenGoldBox uses a shared party purse, exposes it to character-based scripts,
  and gives coins no carried weight. In Pool of Radiance a platinum piece is
  worth 5 gp in Original Rules and 10 gp in SRD.
  [Decision](https://github.com/stdarg/OpenGoldBox/issues/232), [coin
  payments](CAMPAIGN-GUIDE.md#phlan-coin-payments).

- **Treasure pile** (2026-11-05, user's request). The original's
  after-combat Treasure Menu (View, Take, Pool, Share, Detect, Exit) becomes a
  shop-like list of the items: the selected member takes the highlighted one.
  Coins go straight to the party's purse. Leaving with items left asks first,
  as the original did. Under the original rules a Detect button stays beside
  the list while the selected member has Detect Magic memorized, and the
  magic items are marked with a * while the spell lasts, as in the original
  (2026-11-30). [Exploration and encounter conversion](CAMPAIGN-GUIDE.md).

- **Camp interruptions**. DOS resets the counter on load and uses the DOS random
  generator. OpenGoldBox saves the counter and uses the saved script random
  state, so loading does not reroll the rest. [Script
  evidence](RECOVERY-GUIDE.md#recovery-camp-interruption-evidence).

- **The rest's spells** (2026-11-15). The original's casters choose the
  spells to memorize before the rest, whose time the camp proposes from
  them; OpenGoldBox's camp asks for them as the rest ends, as its camp
  always has, and rests on while they need more time, so the spells and the
  clock come out as the original's: the camp waits for them, and a rest
  encounter the rest's time brings comes once they are chosen. With
  nothing to prepare the camp proposes a day, where the original proposes
  no time. A spell marked for scribing that an interrupted rest left undone
  stays marked for the next rest, where the original's camp clears the
  mark as it closes (2026-11-15).

- **Scroll use** (#1459, 2027-01-01). Inventory **Use** offers **Cast** and
  **Write to Spellbook** for each readable spell. An Original Rules reader
  can cast straight from the pack and keeps their equipped gear. Writing
  marks the spell for the next rest. Fireball, Lightning Bolt and Haste
  are reserved for combat in this dialog. While shopping, Charm Person
  targets the current shopkeeper, who makes a spell saving throw. If the
  shopkeeper fails, purchases cost half the usual price, rounded up to the
  next whole coin, until the party leaves that shop.

- **Rune scrolls** (2026-10-24). Words a script shows in runes (Sokal Keep's
  elf scroll) appear translated; the original needed the box's code wheel.
  [SOKAL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-sokal-1-2026-10-24-sokal-keep).

- **Shop stock and prices** (2026-10-23). With Original shops off (Options;
  the user, 2026-11-13; on, the shops sell the original's items at their
  records' values), each New Phlan shop sells what its
  `data/shops` record lists, at its prices, with its shopkeeper's portrait,
  all edited with the Shop & Temple Manager. The records start from the
  original's lists and values, plus the gear the game adds to general stores.
  Stock limits are not kept yet: every item a shop sells is unlimited, as in
  the original.
  [#275](https://github.com/stdarg/OpenGoldBox/issues/275).

## Interface, art and saves

- **Visible dice.** DOS typically reports the result of an action, such as who
  was hit and how hard. OpenGoldBox exposes player-facing combat and
  exploration checks, with the roll, required result and outcome as
  applicable. Exploration has a roll visibility option and separate colors
  for original text, dice and ordinary text. Hidden checks, such as failed
  passive searches, stay out of the player log.
  [Exploration settings](CAMPAIGN-GUIDE.md#exploration-dialogue).
- **Encounter approach.** OpenGoldBox shows the nearest sprite on the
  party's square, the middle sprite with one open square ahead and the
  smallest with two. The first available sprite holds for any skipped time.
  A mouse click or key continues from the close-up.
- **Minimap.** The exploration map has a key for symbols such as doors,
  portals and discovered locations. Secret doors look like walls until
  found. The development Admin Panel can preview undiscovered doors without
  marking them discovered.
- **Portraits and replacement art.** DOS selects a portrait during character
  creation. OpenGoldBox also allows changing it from the Character Record.
  Enabled [asset packs](ASSET-PACKS.md) provide optional replacement portraits,
  wall art and combat art. Wherever a pack supplies no replacement, the
  original art is available.
- **Save files.** OpenGoldBox uses its own versioned campaign saves.
  [DOS imports and the winning party](CAMPAIGN-GUIDE.md#docs-saves).

- **Combat speed** (2026-11-30). The original's game speed, 0 (fastest) to 9
  (slowest), is set in its combat menu and in camp and kept in each saved
  game. OpenGoldBox sets it on the Options screen (Combat speed, `[combat]
  combat_speed`), for every game and saved with the other settings; 1, the
  original's default, waits 0.65 seconds after each action of a creature the
  computer plays, and each step adds as much. 0 waits only for the shots and
  spells to land.

- **No code wheel** (2026-11-30). The Gold Box games ask, before play, for
  a word from the code wheel or the manual in their box (copy protection;
  *Pool of Radiance*'s `copyprot.pas` gives three tries at its translation
  wheel, then quits). OpenGoldBox never asks: each game starts as if the
  word was given. The elvish runes a script shows for the wheel to
  translate appear translated (Rune scrolls, above).

- **Modify Character's window** (2026-11-16). DOS edits scores, Hit Points and
  name on the character sheet. OpenGoldBox uses a separate editor. Up and Down
  choose a row, Left and Right change its value, Enter keeps the changes and
  Escape cancels.

- **A film celebrates each win** (2026-11-14, the user's design). DOS ends on
  the closing story. OpenGoldBox first plays an ending film when one is
  available, then shows the story and win notice. A click or key skips the film.
  [Ending films](PROJECT-REFERENCE.md#docs-ending-films).

- **Startup has menus, and every title takes a click** (2026-11-14, the   user's
  design). DOS opens its title pictures and goes straight to party creation.
  OpenGoldBox has a main menu and a game menu with Continue, Load game, Options,
  Play with default party and Create new party. A click or key advances the
  title and Escape goes back.

- **Shops name their keepers and tell what an item does** (2026-11-08).
  OpenGoldBox identifies the shopkeeper and shop type, allows a purchase by
  double-click, and previews equipment statistics for the selected buyer.

- **Tyranthraxus's name** (2026-11-01). The original's record for his human
  form misspells him TYRANITHRAXUS. OpenGoldBox spells it Tyranthraxus.

- **Modern shell.** A Godot interface that follows the Gold Box screens'
  structure without their DOS-era limits.
  [PRD §5.2](PROJECT-REFERENCE.md#docs-prd).

- **Party members show the weapon they attack with** (2026-11-02). A character holding
  a sword draws its carried bow to shoot, drawn by the same equipment compositor as
  its other sprites, and shows its sword again when it strikes, without the shield if
  it took that off. The original showed one icon throughout a fight.

- **Missiles that miss fly on** (2026-10-30). Shots and throws fly with the
  original's `COMSPR.DAX` art: an arrow for bows and crossbows, the axe for every
  thrown weapon, a stone for slings, a flask for thrown oil, acid and alchemist's
  fire. A hit ends on the target. A miss sails four
  squares past it, which is new. The next creature acts once the shot has landed.

- **Giants throw the rock they hold** (2026-11-03). With the replacement art
  enabled, a giant throws a tumbling rock based on the rock in its ready pose.
  The original projectile is used when no replacement is available.

- **Every spell has its own look** (2026-10-31). OpenGoldBox plays
  spell-specific projectiles and area effects. For example, Fireball travels to
  its aim point and explodes before the player sees the casualties.

- **Winning parties banked** (the user, 2026-11-24;
  [SAVES.md](CAMPAIGN-GUIDE.md#docs-saves-the-winning-party)). The original carried characters
  on only as the player saved or removed them. OpenGoldBox also banks the
  party at the win, in the game's save folder as
  `winning-party.ogs`, and the next game's party screen offers it first.

- **Winning NPCs** (the user, 2026-11-24). The original games' imports read
  the characters a player removed to the save folder, and their manuals say
  nothing of an NPC coming along; an NPC is the computer's and leaves when
  dismissed. OpenGoldBox brings a winning party's permanent NPCs across too.
  A permanent NPC is one in either of the party's two NPC positions at the
  win and alive: one who left the party before the win, or fell, stays
  behind (`opengold::winners`). It is made again under the next game's rules
  as a player character of that game is (its numbers, levels, experience
  and items, *Matrix Cubed* its whole record), keeps its morale and stays
  an NPC: it joins in an NPC position, the computer plays it in fights, and
  it brings no money. Its NPC identity is marked as the earlier game's
  (`from:<FOLDER>:`), so the next game's own NPC of the same creature
  record is never taken for it. Only a winning party offers its NPCs; another
  save offers its player characters, as the original does.

- **Shop order and exit.** DOS lists items in stock-record order and leaves
  the party on the shop square. OpenGoldBox sorts the list by name and
  returns the party to its entry square when it leaves the shop.


## Corrections to DOS behavior

The table records gameplay and script errors found in the original. Routine
names and script addresses refer to the DOS source and campaign data.

| DOS behavior | OpenGoldBox |
| --- | --- |
| When both sides roll surprise, the SURPRISE command sets 3, both, and then writes 2 over it, so only the monsters are surprised (`eclvm.pas`, `EclSurprise`), though a fight reads one bit a side | Both sides are surprised (the user, 2026-12-23) |
| A party of eight refusing ADD NPC still gives the incoming NPC's morale, NPC flag and hostility to the current member (`eclvm.pas`, `EclAddNpc`). | A full party changes no one (#898). |
| New Phlan's training hall names a candidate to a party of eight and says that the party is too large only once the player accepts one, and after the hire that makes eight still asks whether to consider someone else (ECL3:11, `9EABh`, `A0CDh`, `9F23h`) | A party of eight that seeks a partner is told at once that it is too large, in the script's own words, and the hire that makes eight ends the hiring (#1458) |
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
| Kovel Mansion's lock is picked against the member's pick-pockets chance (ECL3:14 9F91h reads record byte A5h) | Its open-locks chance (2026-11-30) |
| Valjevo Castle's trap door stones the member who looks down when its d20 is at or above its petrification save, so the better the save, the likelier the stoning (ECL5:7 9C5Dh) | Stoned on a failed save, the d20 below it. A better saving throw now improves the odds. The engine reads the roll one higher and reverses the comparison, leaving the original files intact (2026-11-30) |
| Scribing marks the first byte equal to the spell's number on any item the character carries, readable or not: when a wand or potion comes first, its byte (charges or power) is changed and the scroll's spell is never scribed (`camp.pas`, `CampScribeMenu`) | Only a spell on a scroll the character can read |
| Haste marks the creature it has aged with bit 0x10 of its strength, which is the caster's level, so a caster of level 16 to 31 sets it already and its Haste never ages anyone (`effhndlr.pas`, `EffHasted`) | It ages them as any Haste does (the user, 2026-11-14) |
| Enlarge cast above level 6 gives whatever Strength the last Enlarge left, as no table row sets it (`magic.pas`, `SpellEnlarge`) | The most the table gives |
| Strength cast on a creature of a class the spell does not name adds an unrolled die (`magic.pas`, `SpellStrength`). | Other creatures receive a d4. Fighter types receive a d8 and can reach exceptional Strength. |
| Dispel Magic cannot take mummy rot away, only bring its next month on, and tries what it renewed again, so one casting could run it to its victim's end (`magic.pas`, `SpellDispelMagic`; `effhndlr.pas`, `EffMummyRot`) | One casting brings on one month at most |
| Modify lowers a score below its class's minimum to its race's minimum, which may be lower still: a fighter's Strength of 9 lowered becomes 3 (`chargen.pas`, `ModifyCharacterMenu`) | It stops at the higher of the two, as from *Curse* on |
| Modify's change of Wisdom awards a cleric's bonus slots of the second and third levels again at each step, with no ceiling (`chargen.pas`, `ModifyCharacterMenu`) | The slots are worked out from Wisdom, so a change of it changes them once |
| Modify's Add on the Hit Points sets them to their highest, which lowers Hit Points creation left above it (the kit's knight), and Subtract likewise raises those below the lowest; a change of Constitution only pulls them back the one way (`chargen.pas`, `ModifyCharacterMenu`; `modify.c`) | A raise never lowers them and a lowering never raises them |
| the NPCs' share of a won fight's coins is kept in a byte, so where a share of a coin would be over 255 they take only its remainder after 256 (`postcbt.pas`, NpcTreasureShare) | The whole share (2026-11-30) |
| the spell ban (`antimagic`, which the lizard men's keep sets) takes Cast from the player's menus and Use from the items, but the computer's choice of spell never looks at it, so monsters and members on Quick still cast (`combatai.pas`, SelectSpellToCast) | No one casts while it holds, as *Pools of Darkness*' computer already obeys its own (2026-11-30) |
| Sokal Keep's camp is safe only once more than four patrols are beaten (ECL4:21 0x9A29), though patrols stop coming on foot at four (0x9D99), so until a fifth meets the party in camp every rest may be broken | Safe at four (2026-11-30) |
| Norris's loot is offered by a cell (0x4A0F, set as he falls at ECL8:29 0x9F09) that every new script clears, so a party that leaves Kuto's Well before stepping into his hideout's treasure room never finds it | Offered while he is beaten and it is untaken (2026-11-30) |
| the western wilderness's roaming roll 15 (ECL6:25 0xAB70) goes to the buccaneers' base's arrival (0x9D87) instead of the buccaneer group (0xAD76), which nothing reaches, so no buccaneers roam there | Roll 15 meets the buccaneer group (2026-11-30) |
| the lizard men's keep counts the giant lizards left from the pools' treasure flags (0x4A5E) instead of those killed (0x4A5F; ECL8:16 0x99AD), so the groups come at full size until ten have died | Counted from those killed (2026-11-30) |
| Stojanow Gate's alarm sets its end hour from scratch memory (0x9800) instead of the hour (ECL2:9 0x9C0C), so it most often never ends by time, or ends at once | It ends an hour after it rang (2026-11-30) |

## SRD campaign adaptation

Pool of Radiance can also use SRD 5.2.1 characters and combat on the
original campaign data. These campaign choices were recorded during that
adaptation. Their linked decisions preserve the dated rationale and test
evidence. [SRD rules reference](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).

### Combat and equipment

- **Battle squares** (2026-10-15). In the original a combat square is 10
  feet: the manual's "Protection From Evil, 10' Radius" reaches "everyone
  within 1 square", and a Lightning Bolt (40 or 80 feet in AD&D) is "4 or 8
  squares long" (Manual pp. 26–27). OpenGoldBox keeps the original's
  battlefields square for square but counts each square as 5 feet, the SRD's
  grid, so every Speed, range and area is measured in 5-foot squares. One
  exception: Revivify reaches 10 feet, two squares
  ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)).
  [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#docs-original-rules).

- **Monsters** (2026-10-02). The original's AD&D monster records become SRD
  stat blocks, unchanged.
  [MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks).

- **Targets** (2026-10-29). In the original a creature kept its target, else
  took a random enemy in view, and never read Hit Points or AC. OpenGoldBox
  keeps that on Easy and Normal; above Normal every creature the computer
  plays goes after the weakest enemy, and on Nightmare and Infernal they all
  go after the same one and finish downed characters.
  [CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices).

- **Ogre leader's squares** (2026-10-29). Each monster fills the squares its
  record names, as in the original, but the ogre leader's record names one
  square while its art stands two tall. OpenGoldBox gives it two squares, one
  above the other, like every other ogre.
  [FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills).

- **Tyranthraxus's guards** (2026-11-03). The original's 8th level fighters
  have 87 Hit Points. OpenGoldBox gives them the SRD Knight's 52: the encounter
  sizing rates each at the Knight's 700 XP, so a level-10 party of eight met
  eight 87-Hit-Point guards and won one fight in two to one in eight. With 52 the
  party wins nine in ten or more and keeps about half its Hit Points for
  Tyranthraxus. The old town's 8th level fighters are the same creature.
  [CASTLE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-castle-1-2026-10-25-valjevo-castle).

- **Encounter size** (2026-10-02). The original ran its groups as written.
  OpenGoldBox shrinks an encounter over the SRD budget or with more creatures
  than living characters, and never grows one. Experience and treasure stay the
  original encounter's. [MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks).

- **Difficulty** (2026-10-21). The original had no difficulty setting.
  OpenGoldBox has five levels, Easy to Infernal. Its monsters used their
  readied wands at all times and never a potion or scroll; here monsters use
  their potions, wands and scrolls on Hard and above and no items on Normal and
  below. [DIFF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-diff-1-2026-10-21-difficulty-and-monsters-that-use-their-items).
  Each level also sets how many monsters a fight has, their Hit Points, attack rolls
  and morale, and Easy spares the party after a win and always lets it flee (2026-11-02,
  [DIFF-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-diff-2-2026-11-02-each-level-changes-the-fights-not-only-the-tactics)).

- **Empty fights** (2026-10-10). With no room for a whole band, the original
  started an empty fight the party won at once. OpenGoldBox places the band's
  first monster on the nearest free square the party can reach.
  [PLACE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-place-1-2026-10-10-starting-positions-as-the-original-game-had-them).

- **Experience for a flight, SRD rules** (2026-10-08). The original pays no
  experience to a party that flees; under the SRD a flight earns the
  experience of the monsters it killed. Under the original rules a flight
  earns nothing, as in the original (2026-11-30).
  [FLEE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did).

- **Flame Tongue** (2026-10-17). The original's Long Sword +2 Flame Tongue
  becomes the SRD's Flame Tongue with its +2 kept: a Bonus Action lights the
  blade for an extra 2d6 Fire damage. Like every item, it needs no
  attunement ([MAGIC-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-4-2026-10-20-no-attunement)).
  [MAGIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor).

- **Charged items** (2026-10-19). The original's wands, potions and other
  charged items keep their charges but work as their SRD 5.2.1 counterparts:
  Potion Extra Healing's three small doses are three Potions of Greater
  Healing, the Necklace of Missiles' missiles are 8d6 Fireballs, the Javelin of
  Lightning's bolt returns after a Long Rest instead of being spent, and the
  Manual of Bodily Health gives +2 Constitution.
  [MAGIC-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-3-2026-10-19-wands-potions-and-other-charged-items).

- **Identifying with the Identify spell** (2026-10-18). In the original only
  a shop's ID revealed a magic item's name. OpenGoldBox keeps it and adds the
  SRD's Identify spell.
  [MAGIC-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-2-2026-10-18-identifying-magic-items).

- **Worn items** (2026-10-20). A Ring of Protection adds its bonus to saving
  throws as well as Armor Class, and it keeps working beside magic armor, which
  in the original cancelled it. Gauntlets of Ogre Power give the SRD's
  Strength 19 instead of 18/00. The second Cloak of Displacement record, which
  gives no Armor Class in the original, gives the same +2 as the first.
  [MAGIC-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-5-2026-10-20-rings-bracers-and-other-worn-items).

- **Spell scrolls** (2026-10-20). A scroll's spells are SRD 5.2.1 spells, with
  stand-ins for the five SRD 5.2.1 lacks, cast at the SRD scroll's DC. In the
  original a scroll had to be readied in both hands; here a spell is read
  from the inventory or the Items menu. Druids and Rangers read cleric
  scrolls. The original's magic-user and cleric spells SRD 5.2.1 lacks are
  Wizard and Cleric spells as stand-ins. Copying a spell into a Wizard's spellbook, free in the original,
  takes two hours a spell level and a bottle of Magic Ink, a new item, of the
  spell's level or higher, at 1000 gp a level. Casters also write scrolls of
  their own spells in camp, which the original never allowed. Read Magic reveals all the caster's scrolls at once instead of each
  scroll opened while it lasts.
  [MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls).

- **Alignment-bound swords** (2026-10-22). The original's three bound swords
  served only their exact alignment (Lawful Good, Lawful Evil). Here only the
  good-evil half counts: any Good member wields the Lawful Good sword, any Evil
  member the Lawful Evil ones. The damage is the original's, as Force.
  [MAGIC-7](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-7-2026-10-22-alignment-bound-swords).

- **Fire and Acid** (2026-10-08). With Original shops off, New Phlan's general store also sells Acid and
  Alchemist's Fire at SRD prices, and every starting kit has a Torch, so any
  party can keep a troll down.
  [GEAR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-gear-1-2026-10-08-fire-and-acid-for-every-party).

- **Poisoner's Kit, Basic Poison and Thieves' Tools** (2026-10-22, 2026-10-24).
  Three SRD items the original lacks: a Rogue carrying a Poisoner's Kit can
  poison with Cunning Strike, a vial of Basic Poison coats a weapon, and a Rogue
  carrying Thieves' Tools has twice the chance to pick a lock
  ([LOCK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock)).
  The Shop & Temple Manager can add them to custom stock. The Rogue's Shop
  carries them when that shop is active
  ([#271](https://github.com/stdarg/OpenGoldBox/issues/271)).

- **Computer play** (2026-10-21). The original's AI walked toward an enemy it
  could not see, rolled each ally's saving throw to judge an area spell (so
  monsters cast nearly regardless), and drew three random spells at each
  priority. OpenGoldBox's computer waits until it sees an enemy, keeps every
  caster's allies out of its areas without a hidden roll, picks one spell at
  random among those that make sense, treats cantrips as attacks, never casts a
  helpful spell twice on one creature, counts a weapon's melee attacks a turn
  in its rating, and makes its random choices from the fight's state so a fight
  replays the same. The original breathed by chance each round; a Breath Weapon
  here goes off only where it catches an enemy and no ally.
  [AI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-ai-1-2026-10-21-computer-play-as-the-original-game-had-it),
  [AI.md](PROJECT-REFERENCE.md#docs-ai). Weapon choice rises with the difficulty (2026-10-31): the
  original's rule is Normal; Easy chooses at random; Hard and up use the weapon
  with the highest expected damage, its chance to hit and the close-range
  Disadvantage counted; Nightmare also keeps its distance; Infernal also picks
  the target where the attack stops the most harm and always casts its strongest
  spells. A party member on Quick always plays at Infernal, where the original's
  Quick characters played as its monsters did; above Normal a creature walks only
  for an enemy it can strike this turn, or else the nearest.
  On Nightmare and Infernal a downed character is struck only when no standing
  enemy can be (2026-11-01). The original's creature gave up after being
  blocked three times; one here whose way in is held by its own side goes
  around the creatures to another free side of the enemy (2026-11-03).

- **Hearing in combat** (2026-10-31). The original's monsters went only for what
  they could see. A creature here also hears enemies within 100 feet, through
  walls ([AI.md](PROJECT-REFERENCE.md#docs-ai)).

- **A reload's dice** (2026-11-01). On Easy every roll replays after a reload.
  Above Easy a load draws new dice from the clock, so what comes next cannot be
  known ([Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#docs-original-rules)).

- **A monster that cannot get away charges in panic** (2026-11-01, MORALE-2). In the
  original a broken monster that failed to get away stayed and fought on, and could
  stand at the far edge of the field while nothing happened. Here it tries once a
  turn, and after two turns of getting nowhere it runs at the party, wherever the
  party is, and strikes at random at whoever is in reach, friend or foe, with
  Disadvantage, while attacks on it have Advantage. It has no Bonus Actions or
  Reactions and casts no spells. Confused creatures gave the model, without their
  turn-wasting d10.

### Advancement, training and rest

- **Starting gold** (2026-10-11). Every class starts with the manual's
  3d6 × 10 gp, not START.EXE's per-class dice, whose use in Pool of Radiance is
  unconfirmed. [START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it).

- **Levels anywhere.** The original raised levels only at a training hall, for
  1,000 gp. OpenGoldBox raises them from the roster's Advance button anywhere,
  up to level 15 for every class ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)), in place of the hall's
  original limits of 8th level fighter, 9th level thief and 6th level cleric
  and magic-user ([CAP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cap-1-2026-10-14-the-original-training-halls-limits)).

- **Halls sell experience.** One session per level grants half the experience
  to the next level, for 1,000 gp at level 1, doubling at each level.

- **Halls train skills.** Skills from the hall's classes' lists: proficiency
  250 gp, Expertise 500 gp, one per level. Tools and languages, also
  approved, wait on DM-1, which removed them from the game.

- **Experience kept.** The original clamped experience to just below the next
  threshold after training. OpenGoldBox keeps it all.

- **Hall classes.** The original's four halls train the 12 SRD classes by
  AD&D 2nd edition's class groups. A multiclass character may use the hall of
  any of its classes ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)).

- **Multiclassing** (2026-11-05). In the original only non-human characters
  could be multi-class: they chose their classes at creation, split every
  experience award between them and averaged their hit points. OpenGoldBox
  follows SRD 5.2.1 instead: any character, of any species, may take its next
  level in another class whose 13s it meets, with one experience pool and
  each class's own die
  ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)). The original's
  scripts see such a character as each of its classes.

- **Short and Long Rests** (2026-09-30). Camp offers the SRD's Short and Long
  Rests in place of the original's rest. An interrupted rest ends and grants
  nothing. Camp restrictions and the paid inn rest stay the original's.
  [Rest workflow approval](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-rest-workflow-approval),
  [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).

### Encounters, shops and services

- **Podol Plaza** (2026-10-22). The Pitt's buccaneer, a 4th-level fighter
  in the original, is the SRD Pirate; wizard-locked doors open to Knock or a
  DC 35 Bash or Pick, where the original needed magic or exceptional Strength;
  robbery takes coins but no items; none of the free-for-all's monsters
  fights on the party's side (SRD rules only); and a cancelled auction with no group rolled yet meets a fresh
  plaza group.
  [PODOL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-podol-1-2026-10-22-podol-plaza).

- **Cadorna Textile House** (2026-10-24). Its monsters are SRD stat blocks; the
  Wight and the Large Scorpion keep the original's Hit Points (23 and 10, the
  latter on the Giant Scorpion's stat block). Only a Rogue in Light or no
  armor can climb down the dry well, with a Strength (Athletics) check, where
  the original rolled a thief's climb-walls chance. (Cadorna's 20 gems for
  the sealed box are the original's own: the watch at the west gate takes the
  box and the clerk pays.)
  [CADORNA-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cadorna-1-2026-10-24-the-cadorna-textile-house).

- **Mendor's Library** (2026-10-24). Its monsters are SRD stat blocks with the
  original's Hit Points; the Spectre drains Hit Point maximums instead of
  levels, and the Basilisk's gaze Restrains before it Petrifies. The mad
  fighter who joins is a level-1 Fighter. The green slime allows an SRD
  saving throw (Constitution, DC 13) where the original rolled its own.
  [MENDOR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mendor-1-2026-10-24-mendors-library).

- **The wilderness map** (2026-10-24). The displacer beast, which the SRD
  lacks, fights as an Owlbear; wilderness fights are drawn on the original's
  field.
  [OVERLAND-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-overland-1-2026-10-24-the-wilderness-map).

- **Kovel Mansion** (2026-10-24). Casting Knock on a locked cabinet needs a
  member with the spell. The original looked only at the first member's
  memorized spells, a slip in its code; any member may cast it here (the
  user's choice, 2026-11-08). Thief skills the
  scripts roll are a Rogue's Sleight of Hand checks. A trap that hurts the
  whole party rolls each member's damage on its own.
  [KOVEL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-kovel-1-2026-10-24-kovel-mansion).

- **Dirten's armor** (2026-10-24). The bishop's priest wears a Chain Shirt,
  the chain an SRD Cleric is trained in, where the original gave him chain
  armor. [BANE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-bane-1-2026-10-24-the-temple-of-bane).

- **The healed valley** (2026-10-24). When Yarash's pollution stops, the
  wilderness's rivers open, but its valley tiles keep their art; the
  original recoloured them.
  [PYRAMID-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-pyramid-1-2026-10-24-the-pyramid).

- **One member robbed** (2026-10-25). A script that robs one member (the
  kobold caves' pool) takes that member's share of the party's shared purse;
  the original took from that member's own coins and items.
  [KOBOLD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-kobold-1-2026-10-25-the-kobold-caves).

- **Sunlight Sensitivity** (2026-10-24). Kobolds and Wights have Disadvantage
  on attack rolls and ability checks on a square open to the sky by day; the
  original had no sunlight.
  [CADORNA-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cadorna-1-2026-10-24-the-cadorna-textile-house).

- **Temple services** (2026-10-22). The original's temples cast AD&D spells.
  Each service now casts an SRD 5.2.1 spell under its original name: Cure
  Serious and Cure Critical Wounds are Cure Wounds from a level-3 and a level-5
  slot, the three other cures Lesser Restoration, Stone to Flesh Greater
  Restoration, and Raise Dead returns a member with 1 Hit Point and −4 to D20
  Tests. On Easy and Normal the temples also cast Resurrection, which the
  original's did not. Each temple may have its own prices, edited with the
  Shop & Temple Manager; they start at the original's, which were the same
  everywhere.
  [TEMPLE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services).

- **No ammunition** (2026-09-25, 2026-10-23). Bows, crossbows and slings shoot
  without ammunition, and there are no arrows or quarrels: no shop, treasure or
  monster gives any, a random roll for them is rolled again, and Arrow +1 is
  gone. A shot has the bow's own magic. Darts and javelins stay as thrown
  weapons, and a throw never spends them. Each game's arrows and quarrels are
  known by its own item types: 73 and 28 in Pool of Radiance, Curse and
  Gateway, 30 and 12 in the games that renumber their types (Champions and
  Death Knights of Krynn, Secret, Treasures, Pools of Darkness), where 28 is
  a sling and stays (2026-11-30).
  [AMMO-UNLIMITED](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-unlimited-ranged-ammunition--approved-exception).

- **The Rogue's Shop** (2026-10-29). Only with Original shops off (Options;
  the user, 2026-11-13). The original has no rogue's shop and no
  secret door in New Phlan. OpenGoldBox opens one at (4,13), the back half of
  the inn at (4,12): a wall now closes it from the inn, whose event no longer
  runs there, and its way in is a secret, locked door in the south wall, from
  the alley. The party finds the door with the original's search rolls, a
  Rogue picks it or a member casts Knock, and once open it stays open. It
  sells Thieves' Tools, the Poisoner's Kit and Basic Poison, and magic items,
  which no shop of the original sells: Magic Lock Picks (OpenGoldBox's own),
  the original's Dagger, Short Sword and Short Bow +1 and Dust of
  Disappearance, Leather Armor +1, and the SRD's Boots and Cloak of
  Elvenkind, Stone of Good Luck and Wand of Secrets, which also points out
  the Pyramid's and Kuto's Well's secret doors and Kovel Mansion's and the
  kobold caves' traps.
  [SECRET-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door),
  [#271](https://github.com/stdarg/OpenGoldBox/issues/271).

## Sources

- [Earlier deviations register](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md).
- [Original Rules audit](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ORIGINAL-RULES.md).
- [Campaign guide and rules reference](CAMPAIGN-GUIDE.md#docs-original-rules).

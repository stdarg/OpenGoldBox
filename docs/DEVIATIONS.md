# Deviations from the original game

OpenGoldBox follows Pool of Radiance first ([PRD](PRD.md)). This page lists
every deliberate departure from the original game, with the decision that
records it. Changes the SRD makes to a rule (a spell left out, no spell
components) are not listed here; [SRD-DECISIONS.md](SRD-DECISIONS.md) records
those. Missing features and bugs are not deviations.

Add an entry whenever a new departure is decided.

## Rules and combat

- **Rules system** (2026-09-06). The original used AD&D combat calculations,
  class restrictions and spell memorization. OpenGoldBox uses SRD 5.2.1 behind
  a replaceable rules library. Campaign scripts and encounter identities and
  counts are kept through conversion adapters.
  [PRD §1](PRD.md#1-product-summary), [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules). Since 2026-11-11
  the SRD rules are an option: the original rules are the default, and a new
  game's first question is which rules it plays by
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md), being built). Departures within the
  original rules are listed under [The original rules](#the-original-rules).
- **Battle squares** (2026-10-15). In the original a combat square is 10
  feet: the manual's "Protection From Evil, 10' Radius" reaches "everyone
  within 1 square", and a Lightning Bolt (40 or 80 feet in AD&D) is "4 or 8
  squares long" (Manual pp. 26–27). OpenGoldBox keeps the original's
  battlefields square for square but counts each square as 5 feet, the SRD's
  grid, so every Speed, range and area is measured in 5-foot squares. One
  exception: Revivify reaches 10 feet, two squares
  ([LEVELS-2](SRD-DECISIONS.md#levels-2-2026-10-15-level-cap-15)).
  [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules).
- **Monsters** (2026-10-02). The original's AD&D monster records become SRD
  stat blocks, unchanged.
  [MON-1](SRD-DECISIONS.md#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks).
- **Targets** (2026-10-29). In the original a creature kept its target, else
  took a random enemy in view, and never read Hit Points or AC. OpenGoldBox
  keeps that on Easy and Normal; above Normal every creature the computer
  plays goes after the weakest enemy, and on Nightmare and Infernal they all
  go after the same one and finish downed characters.
  [CLOSE-1](SRD-DECISIONS.md#close-1-2026-10-29-the-last-srd-choices).
- **Ogre leader's squares** (2026-10-29). Each monster fills the squares its
  record names, as in the original, but the ogre leader's record names one
  square while its art stands two tall. OpenGoldBox gives it two squares, one
  above the other, like every other ogre.
  [FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills).
- **Tyranthraxus's guards** (2026-11-03). The original's 8th level fighters
  have 87 Hit Points. OpenGoldBox gives them the SRD Knight's 52: the encounter
  sizing rates each at the Knight's 700 XP, so a level-10 party of eight met
  eight 87-Hit-Point guards and won one fight in two to one in eight. With 52 the
  party wins nine in ten or more and keeps about half its Hit Points for
  Tyranthraxus. The old town's 8th level fighters are the same creature.
  [CASTLE-1](SRD-DECISIONS.md#castle-1-2026-10-25-valjevo-castle).
- **Encounter size** (2026-10-02). The original ran its groups as written.
  OpenGoldBox shrinks an encounter over the SRD budget or with more creatures
  than living characters, and never grows one. Experience and treasure stay the
  original encounter's. [MON-1](SRD-DECISIONS.md#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks).
- **Difficulty** (2026-10-21). The original had no difficulty setting.
  OpenGoldBox has five levels, Easy to Infernal. Its monsters used their
  readied wands at all times and never a potion or scroll; here monsters use
  their potions, wands and scrolls on Hard and above and no items on Normal and
  below. [DIFF-1](SRD-DECISIONS.md#diff-1-2026-10-21-difficulty-and-monsters-that-use-their-items).
  Each level also sets how many monsters a fight has, their Hit Points, attack rolls
  and morale, and Easy spares the party after a win and always lets it flee (2026-11-02,
  [DIFF-2](SRD-DECISIONS.md#diff-2-2026-11-02-each-level-changes-the-fights-not-only-the-tactics)).
- **Empty fights** (2026-10-10). With no room for a whole band, the original
  started an empty fight the party won at once. OpenGoldBox places the band's
  first monster on the nearest free square the party can reach.
  [PLACE-1](SRD-DECISIONS.md#place-1-2026-10-10-starting-positions-as-the-original-game-had-them).
- **Flee button** (2026-10-08). The original had no flee command; a member
  fled by moving off the battlefield's edge, which OpenGoldBox keeps. A
  **Flee** button beside End turn hands the party to the AI to run for the
  edges. [FLEE-1](SRD-DECISIONS.md#flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did).
- **Experience for a flight, SRD rules** (2026-10-08). The original pays no
  experience to a party that flees; under the SRD a flight earns the
  experience of the monsters it killed. Under the original rules a flight
  earns nothing, as in the original (2026-11-30).
  [FLEE-1](SRD-DECISIONS.md#flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did).
- **Flame Tongue** (2026-10-17). The original's Long Sword +2 Flame Tongue
  becomes the SRD's Flame Tongue with its +2 kept: a Bonus Action lights the
  blade for an extra 2d6 Fire damage. Like every item, it needs no
  attunement ([MAGIC-4](SRD-DECISIONS.md#magic-4-2026-10-20-no-attunement)).
  [MAGIC-1](SRD-DECISIONS.md#magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor).
- **Charged items** (2026-10-19). The original's wands, potions and other
  charged items keep their charges but work as their SRD 5.2.1 counterparts:
  Potion Extra Healing's three small doses are three Potions of Greater
  Healing, the Necklace of Missiles' missiles are 8d6 Fireballs, the Javelin of
  Lightning's bolt returns after a Long Rest instead of being spent, and the
  Manual of Bodily Health gives +2 Constitution.
  [MAGIC-3](SRD-DECISIONS.md#magic-3-2026-10-19-wands-potions-and-other-charged-items).
- **Identifying with the Identify spell** (2026-10-18). In the original only
  a shop's ID revealed a magic item's name. OpenGoldBox keeps it and adds the
  SRD's Identify spell.
  [MAGIC-2](SRD-DECISIONS.md#magic-2-2026-10-18-identifying-magic-items).
- **Magic items are seen to be magic** (2026-11-05). In the original an
  unidentified magic sword was only a "Long Sword". OpenGoldBox names it "Long
  Sword (unidentified magic)" until it is identified; its bonus and powers stay
  hidden.
  [EQUIP-1](SRD-DECISIONS.md#equip-1-2026-11-05-auto-equip-better-gear).
- **Auto-equip** (2026-11-05). In the original a character put on gear only
  when the player readied it. OpenGoldBox, unless the Options screen turns it
  off, puts a better weapon, armor, shield, ring, necklace, bracers, cloak,
  gauntlets or boots on the character who gains it, by
  each character's Maximize defense or Maximize damage.
  [EQUIP-1](SRD-DECISIONS.md#equip-1-2026-11-05-auto-equip-better-gear).
- **Selling and dropping** (2026-11-05). The original's Sell and Drop work
  on any item but a cursed one, which stays even when it is only in the pack
  and not yet known to be cursed. A shop pays half what the shops sell the
  item for, not half the item's own stored value: a monster's Short Sword
  fetches the same as a bought one (2026-11-07). The higher Charisma of the
  seller and the leader adds or takes 10% a point, a shop that sells nothing
  of the item's type pays 25% less, and an unidentified item fetches half its
  unenchanted version's price. A partly used stack sells for its share, and a
  stack goes whole.
  [SELL-1](SRD-DECISIONS.md#the-sale-price).
- **Worn items** (2026-10-20). A Ring of Protection adds its bonus to saving
  throws as well as Armor Class, and it keeps working beside magic armor, which
  in the original cancelled it. Gauntlets of Ogre Power give the SRD's
  Strength 19 instead of 18/00. The second Cloak of Displacement record, which
  gives no Armor Class in the original, gives the same +2 as the first.
  [MAGIC-5](SRD-DECISIONS.md#magic-5-2026-10-20-rings-bracers-and-other-worn-items).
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
  [MAGIC-6](SRD-DECISIONS.md#magic-6-2026-10-20-spell-scrolls).
- **Alignment-bound swords** (2026-10-22). The original's three bound swords
  served only their exact alignment (Lawful Good, Lawful Evil). Here only the
  good-evil half counts: any Good member wields the Lawful Good sword, any Evil
  member the Lawful Evil ones. The damage is the original's, as Force.
  [MAGIC-7](SRD-DECISIONS.md#magic-7-2026-10-22-alignment-bound-swords).
- **Fire and Acid** (2026-10-08). With Original shops off, New Phlan's general store also sells Acid and
  Alchemist's Fire at SRD prices, and every starting kit has a Torch, so any
  party can keep a troll down.
  [GEAR-1](SRD-DECISIONS.md#gear-1-2026-10-08-fire-and-acid-for-every-party).
- **Poisoner's Kit, Basic Poison and Thieves' Tools** (2026-10-22, 2026-10-24).
  Three SRD items the original lacks: a Rogue carrying a Poisoner's Kit can
  poison with Cunning Strike, a vial of Basic Poison coats a weapon, and a Rogue
  carrying Thieves' Tools has twice the chance to pick a lock
  ([LOCK-1](SRD-DECISIONS.md#lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock)).
  No shop sells them by default; the Shop & Temple Manager can add them to any
  shop, and can make a shop a Rogue's Shop or a Magic User's Shop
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
  [AI-1](SRD-DECISIONS.md#ai-1-2026-10-21-computer-play-as-the-original-game-had-it),
  [AI.md](AI.md). Weapon choice rises with the difficulty (2026-10-31): the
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
- **Quick ends with the fight** (2026-11-07). The original kept a member on
  Quick in later fights until the player took control. OpenGoldBox returns
  every member to the player when a fight ends; the Options screen's Keep
  Quick after a fight (off by default) keeps the original's way
  ([QUICK-1](SRD-DECISIONS.md#quick-1-2026-10-09-quick-combat-as-the-original-game-had-it),
  [CONFIGURATION](CONFIGURATION.md)).

- **Hearing in combat** (2026-10-31). The original's monsters went only for what
  they could see. A creature here also hears enemies within 100 feet, through
  walls ([AI.md](AI.md#1-movement-and-sight)).
- **Dice shown** (2026-11-03, the user). The original showed no dice, only who
  hit and how hard. The fight's log shows each attack's d20 and, after a damage
  total, the dice behind it ("hits for 14 damage (2d8: 4 + 6, + 4 = 14)"); out of
  fights the panel shows the party's rolls: searches, door checks, arrows and
  traps, with their saving throws. Rolls the original kept hidden, such as
  wandering-monster checks, stay hidden and go only to the log file
  ([TECH.md](TECH.md#diagnostic-log)).
- **A reload's dice** (2026-11-01). On Easy every roll replays after a reload.
  Above Easy a load draws new dice from the clock, so what comes next cannot be
  known ([Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules)).
- **A monster that cannot get away charges in panic** (2026-11-01, MORALE-2). In the
  original a broken monster that failed to get away stayed and fought on, and could
  stand at the far edge of the field while nothing happened. Here it tries once a
  turn, and after two turns of getting nowhere it runs at the party, wherever the
  party is, and strikes at random at whoever is in reach, friend or foe, with
  Disadvantage, while attacks on it have Advantage. It has no Bonus Actions or
  Reactions and casts no spells. Confused creatures gave the model, without their
  turn-wasting d10.

## The original rules

Departures from the original game's own rules, when OpenGoldBox plays by them
([ORIGINAL-RULES.md](ORIGINAL-RULES.md)).

- **Racial ability adjustments** (the user, 2026-11-11). The original's
  creation never applied them: a leftover variable made every character roll
  as a human. OpenGoldBox adds them to each 3d6 roll as the original meant
  to: a dwarf +1 Constitution and −1 Charisma, an elf +1 Dexterity and −1
  Constitution, a halfling −1 Strength and +1 Dexterity, a half-orc +1
  Strength, +1 Constitution and −2 Charisma. An elf can now have a Dexterity
  of 19, and a dwarf a Constitution of 19.
- **A Ring of Wizardry put away: the keeping option** (the user, 2026-12-01).
  By default the ring plays as the original's: as it comes off, taken off,
  sold, dropped or taken, the memorized magic-user spells past the slots it
  leaves are forgotten (`ToggleItemEffect`). The Options screen's Ring of
  Wizardry's spells set to Off keeps them memorized instead, cast none past
  the slots the readied rings give, so they come back if the ring is
  readied again before a rest ([CONFIGURATION.md](CONFIGURATION.md),
  `[ring_spells]`). Either way a character may memorize as many as two rings
  would give; the rest offers it what its readied rings allow.
- **Fire Shield's kills and Gloves of Thievery** (2026-11-30, obvious bugs,
  [ORIGINAL-RULES.md](ORIGINAL-RULES.md), Bugs). In *Curse* and *Gateway* a
  creature a Fire Shield kills mid-attack strikes no more with its other
  attack form; Gloves of Thievery's 5 never makes a skill fall to none.
- **A Pool of Radiance character's items in Curse** (2026-11-30, an obvious
  bug, [ORIGINAL-RULES.md](ORIGINAL-RULES.md#bugs-in-the-original)). The
  original looks for them in a file *Pool of Radiance* never writes, so a
  character brought across arrives without them; OpenGoldBox brings them.
- **A dual-class human's saving throws** (2026-11-30, *Curse* and
  *Gateway*). The original never lets the earlier class's saving throws
  count again, though its other powers do; OpenGoldBox counts them once the
  new class has passed the earlier one, as it counts the rest
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#bugs-in-the-original)).
- **Curse's camp Fix** (2026-11-30). Its rest's length is counted from a
  count the original never sets to 0, and a member who cannot cast takes the
  casting times of the member before it. OpenGoldBox counts from 0 and adds
  no time for one who cannot cast, as for *Secret*'s Fix
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#bugs-in-the-original)).
- **Secret's Periapt of Health** (the user, 2026-12-01). The original's
  handler for its effect is empty, so a readied periapt does nothing.
  OpenGoldBox keeps disease off its wearer, from Cause Disease and Harm, as
  the cluebook says it should. A disease taken before it is readied stays.
- **Secret's mines after the mayor's thanks** (the user, 2026-12-01; an
  option, off by default). The original's mines turn dangerous again once
  the mayor has thanked the party, as his script leaves the soul's cell at a
  value the mines' scripts do not know. With the Options screen's Secret's
  mines on they stay safe, as the cluebook says
  ([CONFIGURATION.md](CONFIGURATION.md)).
- **Gateway's ghouls and elves** (the user, 2026-12-02; an option, off by
  default). The original's ghoul paralyzes elves too. With the Options
  screen's Gateway's ghouls on, an elf is spared the ghoul's touch, the AD&D
  2nd edition rule ([CONFIGURATION.md](CONFIGURATION.md)).
- **Gateway's stone golem** (the user, 2026-12-02; an option, off by
  default). The original's stone golem takes harm from any magic weapon.
  With the Options screen's Gateway's stone golem on, only a weapon of +2 or
  better harms it, as the cluebook describes it; it gains no proof against
  spells ([CONFIGURATION.md](CONFIGURATION.md)).
- **The vault's menu** (the user, 2026-12-02: vaults only as the originals
  have them). Every vault has its original's menu (*Secret*'s View, Take,
  Pool and Exit; *Gateway*'s Deposit, Withdraw, Vault, Pool, Share and Exit;
  the later games' View, Take, Pool, Money, Items and Exit), with three
  departures the screen cannot avoid: View (*Gateway*'s Deposit), the
  original's character sheet, is a list of the party's kinds of coin and
  its members' items; a kind of coin is left or taken whole, where the
  originals ask how many; and an item taken goes to the member chosen, where
  the originals give it to the character selected with the arrow keys.
  Every vault is kept where its original keeps it: *Secret*'s one vault for
  all its saved games in OpenGoldBox's own file, not its `vault.dat`; the
  others' with each saved game, in the save.
- **Exceptional Strength for paladins and rangers** (the user, 2026-11-28).
  Most games rolled the percentile dice on a Strength of 18 for fighters
  alone; only *Pools of Darkness* and the *Krynn* games gave them to paladins
  or rangers. OpenGoldBox rolls them for every fighter, paladin and ranger in
  every game, as AD&D does, and Modify raises a paladin's or ranger's 18
  into exceptional Strength in every game too.
- **The computer's way round walls** (the user, 2026-11-13, answers 2 and
  3). The original's AI steps straight toward the enemy it has locked onto,
  trying five directions in its approach pattern's order; when none is open,
  or the only one turns it back, it changes pattern, then drops its lock,
  then stops. A wall between the sides could stop it for good, so a fight
  neither side could end went on forever. In OpenGoldBox a monster or NPC
  whose turn leaves it that way, with no attack made and no way to fight or
  get away, takes the shortest way round walls and creatures to a square
  beside the nearest enemy it may single out instead of stopping, and keeps
  to it until it fights again. Party members the player sets to Quick move
  as the original moves them. With no way to any enemy it stops, as in the
  original. Guards the original left behind walls now join the fight, so
  some fights are harder than the original's: *Curse*'s fight with
  Dracandros in his courtyard is one.
- **Dexterity above 18** (the user, 2026-11-12). In the original, 19 and 20
  are worth no more in a fight than 18. OpenGoldBox starts each higher step two
  points sooner:

  | Dexterity | 18 | 19–21 | 22–25 |
  |---|---|---|---|
  | Armor Class | 4 better | 5 better | 6 better |
  | Missile to-hit and initiative | +3 | +4 | +5 |

  The original gave 5 better and +4 from 21, and 6 better and +5 from 24.
- **Thief skills and Dexterity** (the user, 2026-11-12). Pick Pockets at
  Dexterity 10 is −10 (the original's −19) and Open Locks at 16 is +5 (its −5),
  in step with their neighbors. The original's table covers Dexterity 9 to 19;
  lower scores use its 9 row and higher ones its 19 row. No chance falls below
  0, where the original wrapped around past 200%.
- **Aging** (the user, 2026-11-12). Each game chooses Off, As the original or
  AD&D when it starts ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#decisions)). The
  original only changed the scores at creation, by the starting age, and left
  out AD&D's +1 Constitution for young adults. Off and AD&D depart from it:
  Off ignores age, and AD&D adds that Constitution and changes the scores again
  as a character grows older, also with the game's years.
- **Damage below zero** (the user, 2026-11-12). The original adds a hit's
  dice and its modifier in a byte, so a total below zero (a 1d4−2 attack
  rolling 1) wraps around to more than 250 damage and kills anything; its own
  check for damage below zero can never succeed. OpenGoldBox counts such a hit
  as 0 damage.
- **Armor and movement** (the user, 2026-11-12). The original set a creature's
  movement to 9 in armor of 151 to 399 coins and 6 in heavier armor, whatever
  its own movement, so a slower creature moved faster in armor. Armor slows a
  creature only by its weight in the load it carries; the load's tables
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#encumbrance)) only ever slow.
- **Distance and missiles** (the user, 2026-11-12). The original made a
  missile's target harder to hit with distance, and for a weapon of range 3 or
  less it counted every target as far, even next to the shooter. A target
  within the weapon's range has no distance penalty.
- **Backstab** (BACKSTAB-1, 2026-11-30, an obvious bug fixed). *Pool of
  Radiance*'s code multiplies a backstab by the thief's level div 4 + 2, so
  a level-4 thief already does triple damage and a level-8 one quadruple.
  OpenGoldBox uses (level - 1) div 4 + 2, as AD&D, the cluebook and the later
  games: double to level 4, triple to 8, quadruple from 9.
- **Bandaging** (the user, 2026-11-12). The original's Bandage saved the first
  dying party member anywhere on the field. The one who bandages must stand
  next to the dying member.

- **Unlimited Adventures' services** (2026-11-14). The kit's shops, temples,
  vaults, taverns and treasure menu have Pool, Share and Take for each
  member's own coins, since its members carry their own; OpenGoldBox's party
  has one purse (Party gold, below), so those are left out and every price
  is paid from it, who pays pays from it, and a treasure's money goes into
  it whole. A shop sells, buys and identifies for the selected member, and
  appraises the party's gems and jewels. A temple cures one member a
  service: a member who does not need it is turned away rather than asked
  whether to pay anyway (the kit asks, then charges and casts for nothing),
  and the free Fix of a high temple waits for the rules to have it. A vault keeps the party's money and its
  members' items. An item's name leaves out the count the kit puts before a stack's name, and its plural:
  the inventory shows the quantity. A design's NPC who is a monster (race 6)
  joins as a human.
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
- **Unlimited Adventures' camp** (2026-11-14). The kit's camp menu offers
  Rest, Alter and Fix as the kit does; its View, Magic, Load and Save are
  the game's own screens, and Alter's Speed, Icon and Level the game's own
  settings (the party's combat icons are its creation's; the original rules
  play at Normal). Fix casts the party's memorized healing and
  curing spells as the game's camp casts them, on the most wounded or the
  one each would cure, where the kit pools its healing and rolls it
  together.
- **Unlimited Adventures' rot** (2026-11-15). The kit's mummy rot says
  "Rots..." as each month takes its Charisma and "Dies rots away" as it
  kills; outside a fight OpenGoldBox shows neither: the sheet shows the
  Charisma lost, and the member dead.
- **Where Treasures' creatures held back come in** (2026-11-15). A
  *Treasures* script that holds creatures back (cell 44h) also names where
  they come in, a square and a direction for each side (cells 45h to 4Ah),
  from which the original walks a spiral of free places. OpenGoldBox places
  each where the fight would have placed it at the start, or on the free
  square nearest it from which its enemies can be walked to (since
  2026-11-15: Mirabar's council put a sorceress inside its table, out of
  everyone's reach, and the fight never ended).
- **Unlimited Adventures' party icons** (2026-11-14). The kit gives a party
  member the combat icon made in its own icon editor (`CBODY.TLB` and
  `COMSPR.TLB`). A party made in OpenGoldBox has the combat icon its
  creation gives it, from the DAX games' art, as on their combat screens;
  the design's monsters keep the kit's own icons (`CPIC.TLB`).
- **Pools of Darkness's gazes, an option** (the user, 2026-11-15). The
  original registers handlers for the gaze spider's paralyzing gaze (its
  effect 114) and the vampires' charming gaze (its 124) but no condition of
  its fights runs them, so they never gaze. The Options screen's Darkness's
  gazes (`[darkness_gazes]`, [CONFIGURATION.md](CONFIGURATION.md)) plays
  them, on, as those handlers describe: the paralyzing gaze holds its
  target for 10 rounds unless it saves against paralysis at +3 or meets
  gazes unharmed, a mirror turning it back on the gazer; the charming gaze
  casts Charm Person. Off, the default, they do nothing, as in the original.
- **Original movement, an option** (the user, 2026-11-21). Every game's
  fights under the original rules move as its original by default: a square
  costs its terrain table's movement cost, a diagonal step may pass a
  wall's corner, a large creature pays for its top-left square, the computer
  steps only while it keeps some movement, and a last half-move is lost as a
  move ends ([ORIGINAL-RULES.md](ORIGINAL-RULES.md), Movement). The Options
  screen's Original movement (`[original_movement]`, per game,
  [CONFIGURATION.md](CONFIGURATION.md)) off plays OpenGoldBox's earlier
  movement, a departure from the original: every walkable square costs one
  step, no diagonal passes a wall's corner, a large creature pays for its
  dearest square, the computer spends its last half-moves, and a last
  half-move is kept. The SRD rules move as before either way.
- **The party's area spells** (the user, 2026-11-21). The original's AI
  plays the party's members on Quick, and its companions, as it plays the
  monsters: it casts an area spell at a random enemy unless a friend stands
  within the spell's own blast radius, which Lightning Bolt and Cone of Cold
  set at none, so a member's bolt or cone ran through the party. A computer-
  run member of the party now weighs each aim's likely harm to the party
  against its likely harm to the enemies, as the player would, and casts
  only where the player's limits allow
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md), Party area spells; the Options
  screen's Party area spells, [CONFIGURATION.md](CONFIGURATION.md)).
  Monsters and the creatures against the party keep the original's AI.
- **The Buck Rogers games' ship combat, three options** (the user,
  2026-11-20; [games/countdown.md](games/countdown.md), "Ship combat"). Each
  is set per game on the Options screen while a Buck Rogers game plays
  ([CONFIGURATION.md](CONFIGURATION.md)), and the default departs from the
  original:
  - COMMAND every round (`[command_every_round]`): the original offers
    COMMAND once a round even with the pilot well, so a second member may
    ram again in the same round. By default it is offered only while the
    pilot is dead or incapacitated, as the Rule Book says; on plays the
    original's way.
  - Empty helm dodges (`[empty_helm_dodges]`): with no one at the helm the
    original's ship dodges a ram by its own pilot value, 100 for the
    Maelstrom Rider, better than most pilots. By default an empty helm
    dodges with 0, and the enemy weighs that dodge; on plays the
    original's way.
  - Fuel from a boarded ship (`[boarding_fuel]`): after a boarding the
    original's repairs take no fuel (*Matrix Cubed* reads it from a ship
    that is gone). By default the captured ship's fuel is transferred, as the
    Rule Book says, by the share the repairs take after a kill; off plays the
    original's way.
- **A ship fight no one can end ends** (the user, 2026-11-20). When no team
  member can act and the enemy can neither destroy the team's ship nor get
  away, the original's fight never ends. After a round in which the enemy did
  nothing that could change the fight, it breaks off, and the fight ends as
  when the enemy is lost from the scanners: outcome 1, no experience.
- **Curse's Find Traps in the Cave of the Beholder** (2026-11-30). The dead
  elf's pouch clears the spell it found in the record's name instead of its
  spells (ECL4:34 0x87EF), so the original left Find Traps memorized and cut
  the caster's name short. OpenGoldBox spends the spell, as the Shrine of
  Bane's altar does, and keeps the name ([Bugs](ORIGINAL-RULES.md#bugs-in-the-original)).
- **Curse's and Secret's robbery, item by item** (the user, 2026-11-30;
  *Secret* 2026-12-01). ROB takes each
  item at its chance, 50 less for one heavier than 24 coins and 90 less above
  255. The original lowered the chance for good at the first heavy item, so
  every item after it was safer; here each item counts its own weight
  ([Bugs](ORIGINAL-RULES.md#bugs-in-the-original)). *Pool of Radiance* keeps
  its coins-only robbery (PODOL-1).
- **Secret's mine level 2 keeps its flags** (the user, 2026-12-01). Two
  trapped-chest rooms test their chest's flag by writing the test's result
  back into the flag cell (ECL2:49 8869h and 88B1h), so walking into either
  room cleared the level's other flags and its loot and staff piece could be
  taken again. The test writes the scratch cell, as every other such test
  does ([Bugs](ORIGINAL-RULES.md#bugs-in-the-original)).
- **Secret's illusions take a save** (the user, 2026-12-01). The Dungeon's
  tortured prisoner and weeping image, and the Headquarters' illusion, let
  each member up roll 0 to 20 against the record's cell 7C9Eh to see
  through them, a cell the original never fills, so its first member up
  always saw through. The cell holds the member's save against spells
  (*Pool of Radiance*'s fifth save cell), and the first member to roll it
  or more sees through.
- **Vala's cage needs the Ring of Tyr** (the user, 2026-12-01). The
  original frees Vala as soon as the Lizard King's fight is won, though its
  words, and the cluebook, have the ring open her cage. Without Derf's ring
  the king's fight is won and his treasure taken but the cage stays shut;
  each return pushes the party back until it has the ring, and then the
  cage opens with no second fight.
- **Gateway's Elven Long Sword +2 vs Undead** (the user, 2026-12-02). The
  original's record, found in Ascore's mirror-room pit, is a plain +1 long
  sword whatever its name says. OpenGoldBox makes it +2 against the undead
  (creature type 4), 1 better at hitting them and 1 more damage, and keeps
  it +1 against everything else, as its name and the cluebook give no more.
- **Gateway's AC 4 Bracers** (the user, 2026-12-02). The bracers Ascore's
  Zhentarim magic-user leaves (ITEM6 list 33) are named AC 4 but carry a
  bonus of 4, so they gave AC 6. They carry 6 and give AC 4, as the
  cluebook says and as the Kraken mage's own Bracers AC 4 do.
- **Ascore's trapped chest** (the user, 2026-12-02). Disarming the chest
  the mummies guard (ECL6:20 0x86B4) sprang its trap in the original when
  a roll of 0 to 100 came at or under the member's Open Locks, so the
  better the thief, the likelier the trap. The comparison is turned round:
  the trap springs when the roll is at or above the skill. The script's
  bytes are unchanged; OpenGoldBox reads its two operands the other way
  round.
- **Loudwater's roadblock counts** (the user, 2026-12-02). The script
  (ECL3:15 0x9C57, 0x97D8, 0x998E) counts Vaalgamon's main force as 27 less
  the guards and patrols the party has beaten, and his manticores as 5 less
  the patrols. With all six patrols beaten both went below zero and wrapped
  round, so the party met his full attack and a fight with some 55
  manticores. Each count stops at zero: Vaalgamon rides away, no one is left
  to fight, and Rishpal surrenders.
- **Purple Rocks' scrags fight** (the user, 2026-12-02). A rest interrupted
  there (ECL4:12 0x84FB) showed "SCRAG ATTACK!" and loaded two or three
  scrags, then skipped the fight. The rest's attack is a fight with them,
  played by the COMBAT of the village's other scrag attack (0x8593).
- **Gateway's gifts of arrows** (the user, 2026-12-02). The Garden Society
  man's gift in Neverwinter (ITEM3 list 16) and the tribute in Luskan's
  fortress (ITEM4 list 22) are 20 arrows +1 each, which the lack of
  ammunition (above) removes, so they gave nothing. The gift is a Long Bow
  +1 and the tribute a Light Crossbow +1, item types of the game's own,
  each of its plain kind's weight and worth 1000, as the game's +1
  Composite Long Bow is.
- **The NPCs' share of the treasure** (2026-11-30). After a won fight in
  *Pool of Radiance*, each NPC still up takes its record's share of every
  kind of coin, as the original does. The original kept each share in a
  byte, so a share of more than 255 coins came out as its remainder after
  256; OpenGoldBox takes the whole share. This also plays under the SRD's
  rules.
- **The lizard men's keep's spell ban holds for everyone** (2026-11-30). The
  original took Cast and item Use from the player's menus there, but its
  computer still chose spells for monsters and for members on Quick.
  OpenGoldBox lets no one cast while the ban holds.
- **Pool of Radiance's script slips** (2026-11-30), mended under both rules
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#bugs-in-the-original), Bugs):
  Sokal Keep is safe to rest in once four patrols are beaten, not five;
  Norris's loot still waits for a party that left Kuto's Well before taking
  it; buccaneers roam the western wilderness, where the original sent that
  roll to their base's door; the lizard men's keep counts the giant lizards
  left from those killed; and Stojanow Gate's alarm lasts an hour.
- **Kovel Mansion's lock** (2026-11-30, an obvious bug). The script that lets
  a member pick the lock (ECL3:14 0x9F91) rolls against the record's first
  thief skill, pick pockets, not open locks. In *Pool of Radiance* that byte
  holds the member's open-locks chance, the only script that reads it; every
  other thief skill byte holds its own skill.
- **Valjevo Castle's trap door** (2026-11-30, an obvious bug). A member who
  looks down through it (ECL5:7 0x9C4E) turns to stone in the original when
  its d20 is at or above its petrification save, so a better save makes the
  stoning likelier: a 5 is stoned 80% of the time, a 13 40%. Here the member
  is stoned on a failed save, a d20 below it. The script's own numbers are
  read differently (OpenGoldBox reads its roll one higher and compares it the
  other way round); the files are unchanged. Under the SRD rules the glance
  is a Constitution save against DC 13, a failure Petrified
  ([CASTLE-1](SRD-DECISIONS.md#castle-1-2026-10-25-valjevo-castle)).

## Party and parley

- **Party leader** (2026-10-08). The original asked who speaks at every parley.
  OpenGoldBox has a standing leader, who parleys with the original's reaction
  score for their Charisma and buys first in shops.
  [LEADER-1](SRD-DECISIONS.md#leader-1-2026-10-08-a-party-leader-speaks-for-the-party).
- **Ready-made characters** (2026-10-12). The original had only the characters
  a player created. OpenGoldBox adds a Character Pool of ready-made
  characters, who start with gold and no equipment like any new character.
  [START-1](SRD-DECISIONS.md#start-1-2026-10-11-starting-gold-as-the-original-game-gave-it).
- **Default parties** (2026-11-14). Each original game shipped a pre-rolled
  party as its saved game A. OpenGoldBox's Play with Default Party starts
  with its own six per game, under the original rules or the SRD, made by the
  game's creation rules with their items given readied, and never reads the
  player's saved games (the user, 2026-11-14).
  [DEFAULT-PARTIES.md](DEFAULT-PARTIES.md).

- **Winning parties banked** (the user, 2026-11-24;
  [SAVES.md](SAVES.md#the-winning-party)). The original carried characters
  on only as the player saved or removed them. OpenGoldBox also saves each
  game's party itself at its win, in the game's save folder as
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
- **Characters from the original games in *Curse*** (the user, 2026-11-30;
  [games/curse.md](games/curse.md#characters-from-the-original-games)).
  *Curse*'s Add Character, From Where: Curse, Pool or Hillsfar, reads them
  from its own save folder: *Curse*'s characters saved alone, *Pool of
  Radiance*'s saved alone and its saved games' members, and *Hillsfar*'s.
  OpenGoldBox reads *Pool of Radiance*'s from that game's own SAVE folder
  too, and also offers *Curse*'s saved games' members, which the original
  lists only from *Pool of Radiance*. *Hillsfar*'s characters (`.HIL`)
  cannot be brought in. A character comes without the effects saved with it
  (`.FX`, `.SPC`): the rules give it its race's and class's own, and a
  spell running when it was saved ends.

## Money

- **Starting gold** (2026-10-11). Every class starts with the manual's
  3d6 × 10 gp, not START.EXE's per-class dice, whose use in Pool of Radiance is
  unconfirmed. [START-1](SRD-DECISIONS.md#start-1-2026-10-11-starting-gold-as-the-original-game-gave-it).
- **Party gold** (2026-10-13). The original kept a purse per character, pooled
  for party purchases. OpenGoldBox keeps one purse for the party that pays for
  everything; scripts see it as every member's money
  ([#232](https://github.com/stdarg/OpenGoldBox/issues/232)). The user confirmed on
  2026-10-22 that the party's money is always pooled and coins weigh nothing,
  where the original counted them toward a character's load; the original's
  Take, Pool and Share commands are not needed. Every shop, temple, inn and
  training hall takes any coin and gives the correct change (user's decision,
  2026-11-04), and the town shows the party's money as its coins' worth in gold.
  [TRAINING-HALL.md](TRAINING-HALL.md#decisions-2026-10-13),
  [New Phlan](CAMPAIGN-GUIDE.md#phlan-coin-payments).
- **Curse's unnamed price scales** (2026-11-30). *Curse*'s shops scale the
  list price by cell 7F6Dh; a scale other than its seven (the 16 that
  Tilverton's shops save) lists the item's value but charges whatever price
  was set last, an original bug. OpenGoldBox charges the value it lists
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#bugs-in-the-original)).
- **Treasure pile** (2026-11-05, user's request). The original's
  after-combat Treasure Menu (View, Take, Pool, Share, Detect, Exit) becomes a
  shop-like list of the items: the selected member takes the highlighted one.
  Coins go straight to the party's purse. Leaving with items left asks first,
  as the original did. Under the original rules a Detect button stays beside
  the list while the selected member has Detect Magic memorized, and the
  magic items are marked with a * while the spell lasts, as in the original
  (2026-11-30). [Exploration and encounter conversion](CAMPAIGN-GUIDE.md#expedition).

## Advancement and training

All decided 2026-10-13 and recorded in
[TRAINING-HALL.md](TRAINING-HALL.md#decisions-2026-10-13). The halls are
in the game: answering YES at a hall lists its services in the dialogue
([At the hall](TRAINING-HALL.md#at-the-hall)).

- **Levels anywhere.** The original raised levels only at a training hall, for
  1,000 gp. OpenGoldBox raises them from the roster's Advance button anywhere,
  up to level 15 for every class ([LEVELS-2](SRD-DECISIONS.md#levels-2-2026-10-15-level-cap-15)), in place of the hall's
  original limits of 8th level fighter, 9th level thief and 6th level cleric
  and magic-user ([CAP-1](SRD-DECISIONS.md#cap-1-2026-10-14-the-original-training-halls-limits)).
- **Halls sell experience.** One session per level grants half the experience
  to the next level, for 1,000 gp at level 1, doubling at each level.
- **Halls train skills.** Skills from the hall's classes' lists: proficiency
  250 gp, Expertise 500 gp, one per level. Tools and languages, also
  approved, wait on DM-1, which removed them from the game.
- **Experience kept.** The original clamped experience to just below the next
  threshold after training. OpenGoldBox keeps it all.
- **Hall classes.** The original's four halls train the 12 SRD classes by
  AD&D 2nd edition's class groups. A multiclass character may use the hall of
  any of its classes ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing)).
- **Multiclassing** (2026-11-05). In the original only non-human characters
  could be multi-class: they chose their classes at creation, split every
  experience award between them and averaged their hit points. OpenGoldBox
  follows SRD 5.2.1 instead: any character, of any species, may take its next
  level in another class whose 13s it meets, with one experience pool and
  each class's own die
  ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing)). The original's
  scripts see such a character as each of its classes.

## Rest

- **Short and Long Rests** (2026-09-30). Camp offers the SRD's Short and Long
  Rests in place of the original's rest. An interrupted rest ends and grants
  nothing. Camp restrictions and the paid inn rest stay the original's.
  [Rest workflow approval](SRD-DECISIONS.md#rest-workflow-approval),
  [SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation).
- **Camp interruptions.** The original reset its interruption count on loading
  and rolled with the DOS random generator. OpenGoldBox saves the count and
  rolls with the saved script random state, so reloading cannot reroll a camp.
  [Campaign recovery services](RECOVERY-GUIDE.md#recovery-camp-interruption-evidence).
- **Fix does not count a stoned member's Hit Points** (2026-12-03; the
  user's answer). *Curse*'s and *Gateway*'s Fix counted every member's
  missing Hit Points (`camp.pas`, PartyHitPointsMissing) but cannot heal a
  stoned one, so a stoned member lengthened *Curse*'s rest and made
  *Gateway*'s rest all four times. *Secret*'s and the later games' Fix,
  which may cure the stoning first, count them still
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md), the camp's Fix).
- **Gateway's Fix memorizes nothing** (2026-12-02). The original's Fix also
  rested for, and finished, the spells already chosen to be memorized
  (`camp.pas`, CampFixMenu, PartySpellPrepTime and FinishSpellPreparation).
  OpenGoldBox's camp has its casters choose their spells as a rest ends, so
  no spell waits to be memorized when the Fix begins; Rest memorizes them
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md), *Gateway*'s camp's Fix).

- **Podol Plaza** (2026-10-22). The Pitt's buccaneer, a 4th-level fighter
  in the original, is the SRD Pirate; wizard-locked doors open to Knock or a
  DC 35 Bash or Pick, where the original needed magic or exceptional Strength;
  robbery takes coins but no items; none of the free-for-all's monsters
  fights on the party's side (SRD rules only); and a cancelled auction with no group rolled yet meets a fresh
  plaza group.
  [PODOL-1](SRD-DECISIONS.md#podol-1-2026-10-22-podol-plaza).
- **Cadorna Textile House** (2026-10-24). Its monsters are SRD stat blocks; the
  Wight and the Large Scorpion keep the original's Hit Points (23 and 10, the
  latter on the Giant Scorpion's stat block). Only a Rogue in Light or no
  armor can climb down the dry well, with a Strength (Athletics) check, where
  the original rolled a thief's climb-walls chance. (Cadorna's 20 gems for
  the sealed box are the original's own: the watch at the west gate takes the
  box and the clerk pays.)
  [CADORNA-1](SRD-DECISIONS.md#cadorna-1-2026-10-24-the-cadorna-textile-house).
- **Mendor's Library** (2026-10-24). Its monsters are SRD stat blocks with the
  original's Hit Points; the Spectre drains Hit Point maximums instead of
  levels, and the Basilisk's gaze Restrains before it Petrifies. The mad
  fighter who joins is a level-1 Fighter. The green slime allows an SRD
  saving throw (Constitution, DC 13) where the original rolled its own.
  [MENDOR-1](SRD-DECISIONS.md#mendor-1-2026-10-24-mendors-library).
- **The wilderness map** (2026-10-24). The displacer beast, which the SRD
  lacks, fights as an Owlbear; wilderness fights are drawn on the original's
  field.
  [OVERLAND-1](SRD-DECISIONS.md#overland-1-2026-10-24-the-wilderness-map).
- **Kovel Mansion** (2026-10-24). Casting Knock on a locked cabinet needs a
  member with the spell. The original looked only at the first member's
  memorized spells, a slip in its code; any member may cast it here (the
  user's choice, 2026-11-08). Thief skills the
  scripts roll are a Rogue's Sleight of Hand checks. A trap that hurts the
  whole party rolls each member's damage on its own.
  [KOVEL-1](SRD-DECISIONS.md#kovel-1-2026-10-24-kovel-mansion).
- **Dirten's armor** (2026-10-24). The bishop's priest wears a Chain Shirt,
  the chain an SRD Cleric is trained in, where the original gave him chain
  armor. [BANE-1](SRD-DECISIONS.md#bane-1-2026-10-24-the-temple-of-bane).
- **The healed valley** (2026-10-24). When Yarash's pollution stops, the
  wilderness's rivers open, but its valley tiles keep their art; the
  original recoloured them.
  [PYRAMID-1](SRD-DECISIONS.md#pyramid-1-2026-10-24-the-pyramid).
- **One member robbed** (2026-10-25). A script that robs one member (the
  kobold caves' pool) takes that member's share of the party's shared purse;
  the original took from that member's own coins and items.
  [KOBOLD-1](SRD-DECISIONS.md#kobold-1-2026-10-25-the-kobold-caves).
- **Rune scrolls** (2026-10-24). Words a script shows in runes (Sokal Keep's
  elf scroll) appear translated; the original needed the box's code wheel.
  [SOKAL-1](SRD-DECISIONS.md#sokal-1-2026-10-24-sokal-keep).
- **Sunlight Sensitivity** (2026-10-24). Kobolds and Wights have Disadvantage
  on attack rolls and ability checks on a square open to the sky by day; the
  original had no sunlight.
  [CADORNA-1](SRD-DECISIONS.md#cadorna-1-2026-10-24-the-cadorna-textile-house).
- **Temple services** (2026-10-22). The original's temples cast AD&D spells.
  Each service now casts an SRD 5.2.1 spell under its original name: Cure
  Serious and Cure Critical Wounds are Cure Wounds from a level-3 and a level-5
  slot, the three other cures Lesser Restoration, Stone to Flesh Greater
  Restoration, and Raise Dead returns a member with 1 Hit Point and −4 to D20
  Tests. On Easy and Normal the temples also cast Resurrection, which the
  original's did not. Each temple may have its own prices, edited with the
  Shop & Temple Manager; they start at the original's, which were the same
  everywhere.
  [TEMPLE-1](SRD-DECISIONS.md#temple-1-2026-10-22-temple-services).
- **No ammunition** (2026-09-25, 2026-10-23). Bows, crossbows and slings shoot
  without ammunition, and there are no arrows or quarrels: no shop, treasure or
  monster gives any, a random roll for them is rolled again, and Arrow +1 is
  gone. A shot has the bow's own magic. Darts and javelins stay as thrown
  weapons, and a throw never spends them. Each game's arrows and quarrels are
  known by its own item types: 73 and 28 in Pool of Radiance, Curse and
  Gateway, 30 and 12 in the games that renumber their types (Champions and
  Death Knights of Krynn, Secret, Treasures, Pools of Darkness), where 28 is
  a sling and stays (2026-11-30).
  [AMMO-UNLIMITED](SRD-DECISIONS.md#unlimited-ranged-ammunition--approved-exception).
- **Shop stock and prices** (2026-10-23). With Original shops off (Options;
  the user, 2026-11-13; on, the shops sell the original's items at their
  records' values), each New Phlan shop sells what its
  `data/shops` record lists, at its prices, with its shopkeeper's portrait,
  all edited with the Shop & Temple Manager. The records start from the
  original's lists and values, plus the gear the game adds to general stores.
  Stock limits are not kept yet: every item a shop sells is unlimited, as in
  the original.
  [#275](https://github.com/stdarg/OpenGoldBox/issues/275).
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
  [SECRET-1](SRD-DECISIONS.md#secret-1-2026-10-29-the-rogues-shop-and-its-secret-door),
  [#271](https://github.com/stdarg/OpenGoldBox/issues/271).

## Sound

- **The later games' sound effects play without a click** (2026-11-13, the
  user's answer). *Pools of Darkness* and *Treasures of the Savage Frontier*
  keep most effects as Amiga sound files, and the original played each whole
  at 9000 samples a second, so its 104-byte header sounded as a click before
  the sound and the file's own rate was ignored. OpenGoldBox plays the sound
  alone at the rate its header names (1772 to 10,980 a second); effects that
  are not sound files still play whole at 9000
  ([later-sound.md](games/later-sound.md)).

## Interface and saves

- **Combat speed** (2026-11-30). The original's game speed, 0 (fastest) to 9
  (slowest), is set in its combat menu and in camp and kept in each saved
  game. OpenGoldBox sets it on the Options screen (Combat speed, `[combat]
  combat_speed`), for every game and saved with the other settings; 1, the
  original's default, waits 0.65 seconds after each action of a creature the
  computer plays, and each step adds as much. 0 waits only for the shots and
  spells to land.
- **The position where an area hides it** (the user, 2026-11-30). Where an
  area's script keeps the party lost (Pool of Radiance's cell 49FBh, set in
  16 areas such as the kobold caves, Valjevo Castle and the Rope Guild; each
  later game's own cell), the original refuses the area map and, except in
  *Secret* and the Buck Rogers games, shows no coordinates. OpenGoldBox hides
  them too, showing only the party's facing and an empty map, unless the Options screen's Always show the position
  (`[exploration] always_show_position`, off by default) is on. *Unlimited
  Adventures*' designs, which keep the cell in the kit's own way, still show
  them.

- **The Buck Rogers games' solar map** (the user, 2026-11-20;
  [games/countdown.md](games/countdown.md), "The solar map"). It sits in the
  exploration screen: the map in the 3D view's place, the team's cards
  beside it (the original hides the team there), and in the side column the
  body's picture, the rocket's cell and heading, the fuel, always shown (the
  original shows it only while moving), and the game clock's date and time
  (the original shows no clock there). The map's menu is the original's
  Move, Rocket and Change; Save stays under the Menu button, as on every
  other screen; Rocket shows the ship's systems as text, and Change opens the
  Options, whose settings take the place of the original's Change menu.
  Additions to the original's map, which has only stars:
  - The five orbits show as faint dots, and the name of the body under the
    pointer shows beside it.
  - Fly at once (`[direct_flight]`, on by default): the pad and the arrow
    keys fly the rocket a cell at once. Off plays the original's Move mode:
    Move first, then fly, and Done to stop.
  - Course flown (`[course_flown]`, off by default): on, dots mark the
    cells the rocket has flown since the solar map opened.
- **Buck Rogers skill groups as tabs** (the user, 2026-11-20). The original's
  skill screen shows one group at a time and pages through them with Prev
  and Next. OpenGoldBox shows a tab for each group, the career's first, then
  Technical, Intelligence, Dexterity, Charisma, Wisdom and all the general
  skills, so any group is one click away
  ([CHARACTER-CREATION.md](CHARACTER-CREATION.md#the-buck-rogers-games)).
- **Buck Rogers attributes with their race and career numbers** (the user,
  2026-11-20). The original's roll shows the scores only, raising a low one
  to the career's minimum without saying so. OpenGoldBox's attributes page
  shows each score's race adjustment and career minimum beside it.
- **Buck Rogers skill points taken back later** (2026-11-20). The original
  keeps the points spent once the skill screen is left. OpenGoldBox's
  creation pages go back and forth, so the skill page keeps its points and
  lets them be taken back until the character is finished.

- **The Buck Rogers games' ship combat screen** (the user, 2026-11-20;
  [games/countdown.md](games/countdown.md), "The ship combat screen"). The
  original draws its ship scene in a small window and menus a line long.
  OpenGoldBox's screen shows the same things in the combat screen's style,
  with these departures:
  - The orders that cannot be given stand greyed out in their places, so
    the menu keeps its layout; the original leaves them out.
  - A range track under the scene marks the range and how far each of the
    team's weapons reaches, an OpenGoldBox addition.
  - The enemy ship's picture grows smaller the farther away it is, filling
    the scene at range 1 or less and four tenths of it at range 8: Ship
    picture by range (`[ship_picture_shrinks]`, per game,
    [CONFIGURATION.md](CONFIGURATION.md)), on by default; off draws it at
    one size, as the original does.
  - View offers the ship's figures and the acting member's ship skills in
    the fight's log; the original opens the ship's details screen and the
    character screen.
- **No code wheel** (2026-11-30). The Gold Box games ask, before play, for
  a word from the code wheel or the manual in their box (copy protection;
  *Pool of Radiance*'s `copyprot.pas` gives three tries at its translation
  wheel, then quits). OpenGoldBox never asks: each game starts as if the
  word was given. The elvish runes a script shows for the wheel to
  translate appear translated (Rune scrolls, above).
- **Modify Character's window** (2026-11-16). The originals edit the scores,
  Hit Points and name in place on the character's sheet, from a menu that
  differs from game to game (*Pool of Radiance*'s Keep Exit, where Enter
  moves to the next row; *Secret*'s and *Pools of Darkness*'s Add Subtract
  Keep Exit; the kit's Next Previous Add Sub Keep Exit, where Escape does
  nothing). OpenGoldBox's party screen opens one window for every game, a
  row for each score and the Hit Points with lower and raise buttons: Up and
  Down choose a row, Left and Right change it, Enter keeps the changes and
  Escape leaves them. The limits are each game's
  ([ORIGINAL-RULES.md](ORIGINAL-RULES.md#modify-character)).
- **A film celebrates each win** (2026-11-14, the user's design). The
  originals end on their closing words (*Pool of Radiance* on its closing
  story). OpenGoldBox plays the game's ending film first, when one is among
  the game's files: `src/OpenGoldBox/godot/endings/<FOLDER>.ogv` (POOLRAD,
  CURSE, SECRET, GATEWAY, DARKNESS, TREASURE, UA), a Theora film that any key
  or click ends. Without a film the closing words, ending "You have won.",
  stand alone. The films are to be made with AI video and music, the heroes
  shown in shadow or from behind, each ending its game's story with a
  satisfying conclusion ([ENDING-FILMS.md](ENDING-FILMS.md)).
- **Secret of the Silver Blades has a win** (2026-11-14, the main session's
  design). The original has no ending of its own: script 99 tells of the soul
  gem's shattering and Eldamar's and Oswulf's spirits rising (it sets cell
  4CD9 to 1), and the game goes on, New Verdigris celebrating until the mayor
  thanks the party. OpenGoldBox wins the game as the event that frees the
  soul ends: "Eldamar's soul is free, and the Dreadlord is no more. You have
  won." is shown (the win, with its film when one is there) until the player
  goes on, and the game then goes on as the original's does
  ([secret.md](games/secret.md), The ending).
- **Curse of the Azure Bonds goes on after its win** (the user, 2026-11-30
  and 2026-12-02). The original's win (PROGRAM 8 after Tyranthraxus falls)
  heals and raises the party, opens the party menu with training in any
  class at the usual 1,000 gp (TRAIN_MASK FFh), offers to save and quits to
  DOS. OpenGoldBox heals and raises the party, opens its training hall for
  every class, a change of class included, at the same fee once the closing
  story is read, then saves the party as the winning party (the bank of
  [SAVES.md](SAVES.md#the-winning-party), which Load game lists as "Winning
  party") as it leaves the hall, and plays on as the script goes; there is
  no quit. The ending film, which the original shows before the training,
  plays as the game is won, after it. The Options screen's Training after
  the win set to Off skips the hall: the game is won and saved at once
  ([CONFIGURATION.md](CONFIGURATION.md), `[win_training]`).
- **Treasures of the Savage Frontier has a win** (2026-11-14, as *Secret*'s).
  The original has no ending of its own: script 38 tells of Freezefire's
  fall in its lair (it sets cell 25Ch to 1), the dwarves carrying the party to
  Icewolf, the feast, Luskan's withdrawal and Waterdeep's honors, and the game
  goes on, on the overland outside Waterdeep. OpenGoldBox wins the game as
  that event ends: its own closing words are followed by "You have won." (the
  win, with its film when one is there) until the player goes on, and the game
  then goes on as the original's does ([treasure.md](games/treasure.md), The
  ending).
- **Startup has menus, and every title takes a click** (2026-11-14, the
  user's design). The originals start with their title pictures and go
  straight to their party creation menu; *Pool of Radiance* and *Curse* take
  no mouse. OpenGoldBox shows its own title, then a main menu and a menu for
  each game (Continue, Load game, Options, Play with default party, Create
  new party, Main menu, Exit to desktop). *Pool of Radiance* shows its new
  title rather than its two original pictures; the other games show their
  own pictures, without the credits screens that follow them. In every game
  any key or click passes a title, and Escape goes back
  ([GAMES](GAMES.md), phase 2, step 7).

- **Shops name their keepers and tell what an item does** (2026-11-08). The
  original's shops list their stock in one column under the town's heading.
  OpenGoldBox names each shopkeeper (a random name, editable in the Shop &
  Temple Manager) and shows the name and the shop's type over the portrait,
  lists the stock in three columns, buys an item on a double click, and tells
  on hover a weapon's roll to hit Armor Class 13 and damage, or armor's Armor
  Class, for the chosen buyer ([PARTY](CAMPAIGN-GUIDE.md#party), [PHLAN](CAMPAIGN-GUIDE.md#phlan)).
- **Shops list their stock alphabetically, and leaving one puts the party
  outside** (2026-11-09). The original lists a shop's items in its list's
  order and leaves the party standing in the shop's square. OpenGoldBox sorts
  the list by name, reading down each column, and after Leave shop the party stands on the square it came
  in from, its back to the door ([PHLAN](CAMPAIGN-GUIDE.md#phlan)). Where the shop's script
  walks the party out itself, as Gateway's do, OpenGoldBox moves it no
  further ([Gateway](games/gateway.md#scripts)).

- **Portraits change at any time** (2026-11-11). The original chose a
  character's head and body once, at creation; only its combat icon could be
  changed later (Encamp, Alter, Icon). OpenGoldBox's **Change portrait…** on a
  member's sheet changes its portrait whenever the player likes. A character
  that never built an original portrait (one made while new portraits show, or
  saved before they could be chosen) gets a random head and body
  ([PARTY](CAMPAIGN-GUIDE.md#party)).

- **Tyranthraxus's name** (2026-11-01). The original's record for his human
  form misspells him TYRANITHRAXUS. OpenGoldBox spells it Tyranthraxus.
- **New art** (2026-10-29). The original drew its own walls and combat icons.
  OpenGoldBox shows new walls in the 3D view and new figures for monsters in a
  fight, and (2026-11-06) new animated close-ups wherever the Combat Sprite
  Catalog has art drawn from a close-up's written description; the Options
  screen's 3D view art and Combat art bring back the original game's, at once. Party members keep their figures either way.
  Characters have new portraits too, and (2026-11-11) the Options screen's
  Portraits bring back the original's head-and-body portraits, which also show
  for any new portrait that cannot be loaded
  ([#274](https://github.com/stdarg/OpenGoldBox/issues/274),
  [CONFIGURATION](CONFIGURATION.md)). Since 2026-11-12 the new art is a
  separate, optional download, chosen on the Options screen's **New art
  folder**; without it the game shows the original game's art, and every
  character its original portrait.
- **Modern shell.** A Godot interface that follows the Gold Box screens'
  structure without their DOS-era limits.
  [PRD §5.2](PRD.md#52-modern-shell-original-game).
- **Save files.** OpenGoldBox uses its own versioned save format. Importing
  original saves is wanted but not yet supported. [PRD §14](PRD.md#14-save-games), [SAVES.md](SAVES.md).
- **New wall art.** The first-person view draws the new wall art from the new
  art download (`new-art-pack/walls` in the repository), at four times the original resolution, in place of each
  original appearance it covers. Appearances without new art keep the
  original pieces from the player's game files.
  [#272](https://github.com/stdarg/OpenGoldBox/issues/272),
  [new-art-pack/walls](../new-art-pack/walls/README.md).
- **Party members show the weapon they attack with** (2026-11-02). A character holding
  a sword draws its carried bow to shoot, drawn by the same equipment compositor as
  its other sprites, and shows its sword again when it strikes, without the shield if
  it took that off. The original showed one icon throughout a fight.
- **Monsters from the Combat Sprite Catalog** (2026-10-23). A creature the
  catalog exported to `data/monsters` fights under the catalog's name, in its
  new art for the weapon set it readies, and switches to the set it attacks
  with: its sword and shield to strike, its bow to shoot (2026-10-30), where
  the original showed one icon throughout. It carries only the original items
  the catalog kept: an item left out is neither used in the fight nor left
  behind. Gear the catalog added as an original item type is carried and left
  behind as a plain item of that type, when New Phlan's shop lists hold one. A
  human-shaped creature hits with the weapon it holds, at its stat block's
  bonuses ([MON-1](SRD-DECISIONS.md#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)).
  It shoots or throws only with a ranged weapon in its gear (2026-10-30),
  though its SRD stat block has a shot; spells and a giant's rocks need none.
  One holding a shield spends its Action taking it off before it shoots a
  weapon that needs both hands, as a character does (2026-11-01), and has 2 lower
  Armor Class with it off (2026-11-02), though not every stat block's Armor Class
  counted the catalog's shield. The shield stays off for the fight; until the
  catalog has art without it, the creature shows it again when it next strikes
  in melee.
  Quicklings carry nothing, so they fight in melee only and never charm, though
  the SRD Sprite standing in for them has a charming bow.
  A creature without new art shows its original icon with its action
  pose. [#274](https://github.com/stdarg/OpenGoldBox/issues/274),
  [data/monsters](../data/monsters/README.md).
- **Missiles that miss fly on** (2026-10-30). Shots and throws fly with the
  original's `COMSPR.DAX` art: an arrow for bows and crossbows, the axe for every
  thrown weapon, a stone for slings, a flask for thrown oil, acid and alchemist's
  fire. A hit ends on the target. A miss sails four
  squares past it, which is new. The next creature acts once the shot has landed.
- **Giants throw the rock they hold** (2026-11-03). A thrown boulder is the rock
  from the hill giant's new ready pose, cut from that picture and drawn twice the
  size it is in the giant's hand, tumbling a quarter turn as it flies, not the original's
  `COMSPR.DAX` boulder. The demo, which ships no new monster art, keeps the
  original's.
- **Every spell has its own look** (2026-10-31). Each spell cast in a fight plays
  its own animated effect, drawn by the game rather than taken from the original's
  art: Magic Missile sends glowing darts, Fireball a comet that bursts across its
  whole area, Sleep drifting Z's, Hideous Laughter a stream of grinning faces. An
  effect fills the squares the spell really affects, spreading out from its center
  or its caster, and a ranged spell attack that misses flies past its target. Like a
  shot, the next creature waits for it to finish. The table is
  `src/OpenGoldBox/spell_effects.h`, the drawings `scenes/spell_effects.gd`.

# SRD coverage ledger

This ledger tracks the [audit](audits/srd-5.2.1-rules.md) against the
[incremental plan](PROJECT-REFERENCE.md#srd-implementation). The
[GitHub issue index](https://github.com/stdarg/OpenGoldBox/issues/186) links every
planned increment and recurring work queue. All use `SRD_improvements`.
The all-twelve-class level-four milestone is
[#8](https://github.com/stdarg/OpenGoldBox/issues/8).

The [level-four spell inventory](SRD-CONTENT-REFERENCE.md#spell-inventory) records **90 required
spells** (106 before [DM-3](SRD-DECISIONS.md#dm-3-2026-10-04-spells-a-crpg-cannot-use)
removed 17, and 139 before [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)
removed 33 DM-adjudicated spells; [GUIDE-1](SRD-DECISIONS.md#guide-1-2026-10-12-guidance-restored)
restored Guidance), including source discrepancies between class tables and
descriptions; all 90 are implemented. Spells of levels 3–8 for levels 5–15 are
tracked in the [levels 5–10](SRD-CONTENT-REFERENCE.md#levels-5-10-inventory) and
[levels 11–15](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory) inventories; every spell kept there
is implemented ([final reconciliation](#final-reconciliation-185)).

Scope since the [2026-09-30 simplification](SRD-DECISIONS.md#2026-09-30-simplification):
progression targets level 15; multiclassing, first deferred ([SCOPE-1](SRD-DECISIONS.md#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)), was delivered later ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing)).
Tools, languages, DM-adjudicated spells and Ritual Adept are removed (DM-1);
Savage Attacker, Sneak Attack, Hit Dice and Versatile grip are automatic (AUTO-1);
natural sleep, dropped gear and rest resumption are gone (SIMPLIFY-1); spells
have no components and Subtle Spell is gone (CLASS-11). Entries below that
describe those features are delivery history, not current behavior. So are the
dated delivery entries generally: they describe the code when they were
written. The [audit finding status](#audit-finding-status) table and the
[final reconciliation](#final-reconciliation-185) describe it now.

## Shop weapon previews

The shop displays the selected rules module's target Armor Class and minimum
natural attack roll. Its comparison target is AC 13 in SRD and AC 7 in
Original rules. SRD previews include the Champion's expanded critical range
for both melee and ranged weapons. The native regression tests are
[auto-equip](../tests/auto_equip_tests.cpp),
[Champion](../tests/champion_tests.cpp), and
[Original combat](../tests/original_combat_tests.cpp).

## Basic Poison

Rules 0.6.248 adds SRD 5.2.1 Basic Poison (authored item 213, 100 gp), carried
gear. In combat, a character carrying a vial is offered "Basic Poison: coat
weapon" as a Bonus Action, which spends one vial. For a minute (ten rounds),
the next Piercing or Slashing damage the character deals with a weapon adds
1d4 Poison damage (doubled on a Critical Hit, reduced by resistance), and that
spends the coat. There is no ammunition to coat (AMMO-UNLIMITED). The campaign
removes the spent vials after the fight. Combat checkpoints become `OGCOMBAT 68`.

## Cadorna Textile House monsters

Rules 0.6.250 adds the Cadorna Textile House's SRD 5.2.1 stat blocks: Skeleton,
Giant Frog, Giant Scorpion (and the Large Scorpion on its stat block), Wight,
Priest (Grishnak) and Tough (Skullcrusher), by
[CADORNA-1](SRD-DECISIONS.md#cadorna-1-2026-10-24-the-cadorna-textile-house).
New monster mechanics: a Multiattack whose last attack differs (the Sting), one
that may shoot (the Wight's bow, the Priest's Radiant Flame), Life Drain (a
lowered Hit Point maximum until a Long Rest or Greater Restoration), Sunlight
Sensitivity on squares open to the sky by day (Wights and kobolds), and daily
innate spells cast without slots (the Priest's Spirit Guardians and Divine Aid,
the latter as a Bonus Action). Combat checkpoints become `OGCOMBAT 69`.

## Central Wilderness monsters

Rules 0.6.252 adds the Central Wilderness's SRD 5.2.1 stat blocks: Stirge,
Drider, Bandit Captain and the Owlbear (for the displacer beast), and the
Bandit with the original's 6 Hit Points, by
[OVERLAND-1](SRD-DECISIONS.md#overland-1-2026-10-24-the-wilderness-map). New monster
mechanics: a Stirge's Proboscis attaches it to its target, which it drains as
its turns start, until a creature beside the target pulls it off with an
action; innate spells that recharge (a Drider's Magic of the Spider Queen,
Recharge 5-6); and Web Walker.

## Kovel Mansion monsters

Rules 0.6.253 adds Kovel Mansion's thieves on SRD 5.2.1 stat blocks with the
original's Hit Points, by
[KOVEL-1](SRD-DECISIONS.md#kovel-1-2026-10-24-kovel-mansion): the Bandit for a
1st-level thief and the Spy for a 6th-level one. A monster's `cunning_action`
row gives it the Rogue's Cunning Action (Dash, Disengage or Hide as a Bonus
Action), which the computer already plays. The rules also answer the chance
that an ability check reaches a difficulty (`check_chance`), which the
scripts' thief-skill rolls use.

## Temple of Bane monsters

The Temple of Bane's half-orc cleric is the SRD 5.2.1 Priest with the
original's 25 Hit Points and its orc archers the Orc shooting a Shortbow, by
[BANE-1](SRD-DECISIONS.md#bane-1-2026-10-24-the-temple-of-bane). Dirten, who
joins for the temple, is a level-5 Cleric.

## Nomad camp monsters

The nomad camp's headman Hassad is the SRD 5.2.1 Warrior Veteran (two
Greatsword or Heavy Crossbow attacks) with the original's 45 Hit Points, his
guards the Bandit Captain with 30, and the shaman a level-4 Wizard profile
with 20, by [NOMAD-1](SRD-DECISIONS.md#nomad-1-2026-10-24-the-nomad-camp).
Both keep their Parry (a monster's `parry` row).

## Pyramid monsters

The Pyramid's Yarash is the SRD 5.2.1 Mage (three Arcane Bursts; Fireball,
Invisibility, Cone of Cold and Misty Step as innate spells) with the original's
27 Hit Points, its minotaurs the Minotaur of Baphomet (Abyssal Glaive), its
trapped cleric the Priest Acolyte and its fighters the Warrior Veteran, by
[PYRAMID-1](SRD-DECISIONS.md#pyramid-1-2026-10-24-the-pyramid). Yarash has
the Mage's Protective Magic ([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)) and the minotaurs their Gore
after a charge ([MONSTER-3](SRD-DECISIONS.md#monster-3-2026-10-28-the-last-monster-abilities)). The game has no Fly.

## Wilderness window monsters

Rules 0.6.254 adds the western and eastern wilderness windows' SRD 5.2.1 stat
blocks with the original's Hit Points: Sprite, Guard, Giant Venomous Snake,
Ankheg, Centaur Trooper, Tiger, Boar, Hippogriff, Wyvern and Phase Spider, by
[WEST-1](SRD-DECISIONS.md#west-1-2026-10-25-the-western-wilderness) and
[EAST-1](SRD-DECISIONS.md#east-1-2026-10-25-the-eastern-wilderness). The beast
forms' traits become monster rows (`bloodied_fury`, `charge`, `prone_on_hit`,
`prone_large`), and a new `nimble_escape` row gives Disengage or Hide as a
Bonus Action. The Sprite's bow charms, the Ankheg sprays acid, the
Hippogriff has Flyby and the Wyvern's Sting poisons ([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)). The
Centaur Trooper tramples and the Phase Spider jaunts and paralyzes ([MONSTER-3](SRD-DECISIONS.md#monster-3-2026-10-28-the-last-monster-abilities)).

## Kobold caves monsters

The kobold caves' efreeti is the SRD 5.2.1 Efreeti (three attacks, Heated
Blade or Hurl Flame; fire immunity) with the original's 55 Hit Points, by
[KOBOLD-1](SRD-DECISIONS.md#kobold-1-2026-10-25-the-kobold-caves), with
Magic Resistance ([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)); the computer casts none of its spells. Princess
Fatima, who joins,
is a level-4 Fighter.

## Western wilderness sites' monsters

The Buccaneers' base and the Zhentil outpost use SRD 5.2.1 stat blocks with
the original's Hit Points, by
[SITES-1](SRD-DECISIONS.md#sites-1-2026-10-25-the-western-wilderness-sites):
the Pirate (two Daggers, Enthralling Panache), the Warrior Veteran, the
Pirate Captain (three Rapier or Pistol attacks), the Guard and the Guard
Captain (two Longsword or Javelin attacks). The Pirate Captain has Captain's
Charm, Riposte and the Rapier's Advantage ([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## Valjevo Castle monsters

Valjevo Castle's Medusa (two Claws and Snake Hair or three Poison Rays,
Petrifying Gaze), Knight
guards (two Greatsword or Heavy Crossbow attacks with radiant damage) and
Tyranthraxus, the Adult Bronze Dragon (three Rends with lightning, Lightning
Breath recharging on a 5 or 6, Repulsion Breath, Legendary Actions (Guiding
Light, Pounce, Thunderclap), Legendary Resistance, lightning immunity), keep
the original's Hit Points, by
[CASTLE-1](SRD-DECISIONS.md#castle-1-2026-10-25-valjevo-castle) and
[MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders). Of the dragon's spells only Guiding Bolt acts in a fight. The Knight
parries.

## Valjevo old town monsters

The old town's Fire Giant (two Flame Sword or Hammer Throw attacks, fire
immunity) is the SRD 5.2.1 stat block with the original's 59 Hit Points, by
[TOWN-1](SRD-DECISIONS.md#town-1-2026-10-25-valjevos-old-town); its temple's
priest is the Temple of Bane's Priest with 29. The Hammer Throw pushes and
gives Disadvantage on the next attack roll ([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## Stojanow Gate monsters

Stojanow Gate's Hill Giant (two Tree Club or Trash Lob attacks, a hit
knocking a Large or smaller target Prone) and Ettin (Battleaxe and
Morningstar) are SRD 5.2.1 stat blocks with the original's Hit Points, by
[GATE-1](SRD-DECISIONS.md#gate-1-2026-10-25-stojanow-gate). Trash Lob
poisons and the Morningstar gives Disadvantage on the next attack roll
([MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## Valhingen Graveyard monsters

Valhingen Graveyard's undead are SRD 5.2.1 stat blocks with the original's Hit
Points, by [GRAVE-1](SRD-DECISIONS.md#grave-1-2026-10-25-valhingen-graveyard):
the Wraith (Life Drain, flying, Incorporeal Movement, Create Specter), the Minotaur Skeleton's
Slam for the giant skeleton, the Ogre Zombie for the juju zombie, the Mummy
(two Rotting Fists and their curse, Dreadful Glare, Fire Vulnerability), the Vampire (two
Grave Strikes, its Charm and its Bite on a creature it has Charmed or that is
Incapacitated or Restrained, Legendary Actions and Legendary Resistance) and
the Wolf (Pack Tactics, a Bite that knocks Prone), with [MONSTER-2](SRD-DECISIONS.md#monster-2-2026-10-25-legendary-actions-and-monster-riders);
the giant skeleton gores after a charge and the Ghoul's Claw paralyzes
([MONSTER-3](SRD-DECISIONS.md#monster-3-2026-10-28-the-last-monster-abilities)). The Vampire's grapple is dropped with grappling ([SCOPE-2](SRD-DECISIONS.md#scope-2-2026-09-30-exploration-halves-and-marginal-features)).
The mystic who joins is a level-6 Wizard.

## Mendor's Library monsters

Rules 0.6.251 adds Mendor's Library's SRD 5.2.1 stat blocks: Specter, Basilisk
and Guard (the mad fighter), by
[MENDOR-1](SRD-DECISIONS.md#mendor-1-2026-10-24-mendors-library). New monster
mechanics: Life Drain on every hit (the Specter's), flight over Difficult
Terrain, Incorporeal Movement through creatures and walls, condition
immunities (an immune creature shakes off the effect), and the Basilisk's
Petrifying Gaze, a Bonus Action Cone with Recharge 4-6 that Restrains and then
Petrifies. Hazards outside combat may allow a saving throw that avoids them.

## Thieves' Tools

Rules 0.6.249 adds SRD 5.2.1 Thieves' Tools (authored item 214, 25 gp), carried
gear. Picking a lock still needs a conscious Rogue; one carrying Thieves' Tools
has twice the chance
([LOCK-1](SRD-DECISIONS.md#lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock)).

## Torches, Acid, Alchemist's Fire and Oil

Rules 0.6.135 adds the Torch to the weapon table (a Simple Melee weapon dealing
1 Fire damage) and Acid, Alchemist's Fire and Oil as carried gear; see
[GEAR-1](SRD-DECISIONS.md#gear-1-2026-10-08-fire-and-acid-for-every-party).

Rules 0.6.136 uses them in combat. A character carrying a Torch it does not
wield can make a "Torch attack" (the SRD lets a weapon be equipped with each
attack of the Attack action). Acid, Alchemist's Fire and Oil are thrown in place
of an attack at a creature within 20 feet, which makes a Dexterity save against
8 + the thrower's Dexterity modifier and Proficiency Bonus; each throw uses one,
and the campaign removes it from the inventory. Alchemist's Fire sets the target
Burning (1d4 Fire at the start of each of its turns until it uses its action to
roll on the ground, which leaves it Prone); Oil makes its next Fire damage within
ten rounds deal 5 more. In the combat screen these are reached with the A key.
Combat checkpoints become `OGCOMBAT 42`.

Rules 0.6.138 makes melee reach adjacent squares only, as in the original game
([MELEE-1](SRD-DECISIONS.md#melee-1-2026-10-08-adjacent-only-melee)): the SRD's
10-foot reach (polearms, the whip, the Troll) is not used. Rules 0.6.139 lets a
character draw a carried bow or crossbow to "Shoot" as part of the Attack
action, and a shield-bearer "Take off shield" (an action) to free both hands
for one; the shield stays off for the rest of the fight. Combat checkpoints
become `OGCOMBAT 43`. Rules 0.6.140 shows Burning and Covered in oil as
conditions and marks regenerating creatures in the combat snapshot. Rules
0.6.141 saves what each character carries in combat checkpoints, so a carried
Torch or bow can still be drawn after a saved fight is loaded (`OGCOMBAT 44`).
Rules 0.6.142 names the weapons of the Troll, Ogre, Hobgoblin, Gnoll Warrior,
Lizardfolk, Giant Lizard, Norris the Gray and the magic-user for the hover
panel.
Rules 0.6.143 offers a Wild Shape form no Torch, bow or thrown item, since a
form cannot wield its equipment.
Rules 0.6.144 lets a party member flee a fight by running off the field's edge
([FLEE-1](SRD-DECISIONS.md#flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did)),
with a new "fled" outcome; combat checkpoints become `OGCOMBAT 45`.
Rules 0.6.145 adds monster morale: broken creatures flee in panic or surrender
([MORALE-1](SRD-DECISIONS.md#morale-1-2026-10-09-monster-morale-as-the-original-game-had-it));
combat checkpoints become `OGCOMBAT 46`.
Rules 0.6.146 stops a mover whose route a reaction made illegal, as a
Champion's free move already did: a creature the Wolf's bite knocks Prone
mid-route that cannot crawl the rest stops where it is, keeping its movement.
Rules 0.6.147 bandages whoever is still dying when a fight is won, as the
original game did, instead of rolling their remaining death saves (SIMPLIFY-1).
Rules 0.6.148 announces a fight's outcome once; "Victory." was logged again
on each later outcome check.
Rules 0.6.149 lists "Fleeing in panic" among a panicked creature's conditions.
Rules 0.6.150 has a broken creature that failed to get away fight on, instead
of running back to the edge between its attacks.
Rules 0.6.151 lists each creature's spells in the combat snapshot, so Quick
combat can leave them out
([QUICK-1](SRD-DECISIONS.md#quick-1-2026-10-09-quick-combat-as-the-original-game-had-it)).
Rules 0.6.152 keeps a Grease's spell DC in the Grease itself, so the Grease
lasts its minute after its caster flees the fight; combat checkpoints become
`OGCOMBAT 47`.
Rules 0.6.153 has a broken creature fight on from the moment it fails to get
away; until its next turn it still showed "Fleeing in panic" and could spend
its Action on a Dash back toward the edge.
Rules 0.6.269 (`OGCOMBAT 72`) replaces that with MORALE-2: a broken monster keeps
trying to flee, and after two turns of getting nowhere charges in panic.
Rules 0.6.154 has a script's arrows (`DAMAGE`) meet the member's worn armor
and shield, as the original engine did, instead of an unarmored AC. A creature
that surrenders as its turn begins, right after a party member drops, now
leaves the field at once; its surrender used to leave it standing.
Rules 0.6.169 applies Bardic Inspiration and Cutting Words without asking
([BARD-1](SRD-DECISIONS.md#bard-1-2026-10-13-bardic-inspiration-and-cutting-words-without-asking)),
and adds the die to repeated saves, Concentration saves and checks too.
Rules 0.6.168 ends Wild Shape when the fight ends or the Druid flees
([WILD-1](SRD-DECISIONS.md#wild-1-2026-10-13-wild-shape-lasts-until-the-fight-ends))
and lets Lay On Hands cure Poisoned in camp.
Rules 0.6.167 applies a Wild Shape form carried into a fight from its start,
not from the Druid's first turn, so its AC and Speed count and dropping to 0
Hit Points ends it.
Rules 0.6.166 gives Halflings Luck: a d20 that shows 1 is rolled again on
attack rolls, saving throws (repeated end-of-turn saves and death saves
included), Initiative and ability checks, in fights and in the campaign. It is
taken automatically, as AUTO-1 takes other always-better choices, and the log
says when it rerolled an attack or save. The Halfling issue
([#70](https://github.com/stdarg/OpenGoldBox/issues/70)) stays open for
Naturally Stealthy (which waits on Hide, #219); Brave has nothing to act on,
since nothing in the game frightens a character yet.
Rules 0.6.187 lets Cutting Words spoil an enemy's ability check: breaking free
or a Search ([Bard](BARD.md#bardic-inspiration-and-cutting-words)).
Rules 0.6.186 gives Heightened Spell's target Disadvantage on every save
against the spell, repeated saves included ([Sorcerer](SORCERER.md#metamagic-level-2)).
Rules 0.6.185 lets Hellish Rebuke, Stone's Endurance and Storm's Thunder answer
any damage, not only an attack's ([Reactions to damage](REACTIONS.md)).
Rules 0.6.184 gives the Goliath its Giant Ancestry boons ([Species](SPECIES.md#giant-ancestry)).
Rules 0.6.183 makes Divine Spark always deal Radiant damage
([SPARK-1](SRD-DECISIONS.md#spark-1-2026-10-14-divine-spark-always-radiant)).
Rules 0.6.182 completes the Human: Versatile's Origin feat and Resourceful's
Heroic Inspiration ([Species](SPECIES.md),
[HEROIC-1](SRD-DECISIONS.md#heroic-1-2026-10-14-heroic-inspiration-without-asking)).
Rules 0.6.181 closes the Warlock's invocation gaps ([Warlock](WARLOCK.md)):
Agonizing Blast, Eldritch Spear and Repelling Blast each name a damaging
Warlock cantrip and may be taken again for another; Lessons of the First Ones
offers Skilled; a pact weapon may deal Necrotic, Psychic or Radiant damage.
Rules 0.6.180 adds [Hide](HIDE.md): the Hide action, the Rogue's Cunning
Action Hide, the Search action and Halfling Naturally Stealthy, with enemies
finding a hidden creature by Passive Perception
([HIDE-1](SRD-DECISIONS.md#hide-1-2026-10-14-finding-hidden-creatures); checks in
`opengold_hide_tests`).
Rules 0.6.179 gives the Dragonborn its Breath Weapon; 0.6.178 the Elf's and
Tiefling's lineage spells; 0.6.177 the species' creation choices (lineage,
legacy, ancestry, size, Keen Senses, Skillful). See [Species](SPECIES.md).
Rules 0.6.176 lets a character replace a cantrip, a spell, an Eldritch
Invocation or a Metamagic option on gaining a level
([Replacing choices](LEVEL-SWAPS.md); campaign format 29).
Rules 0.6.175 lets the rest window change the Hunter's Prey after any rest
and the Druid's land after a Long Rest (campaign format 28).
Rules 0.6.174 lets Scorching Ray strike a downed party member.
Rules 0.6.173 turns a Scorching Ray ray whose foe has dropped to another foe
([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays)).
Rules 0.6.172 offers the Warlock's Pact of the Tome: three cantrips and two
level-1 spells from any class's list
([TOME-1](SRD-DECISIONS.md#tome-1-2026-10-13-pact-of-the-tome-without-rituals)).
Rules 0.6.171 gives the Boar form its charge: 20 feet or more straight toward
a Medium or smaller target right before a Gore hit adds 1d6 Piercing damage
and knocks the target Prone.
Rules 0.6.170 gives Halflings Nimbleness: a Halfling moves through the space
of a creature larger than itself, friend or foe, but cannot stop there. The
user kept it on 2026-10-13 although SCOPE-2 dropped the other size-difference
movement cases.
Rules 0.6.165 gives Orcs Relentless Endurance: dropped to 0 Hit Points but not
killed outright, an Orc drops to 1 instead, once per Long Rest (taken
automatically, as AUTO-1 takes other always-better choices). The spent use is an
effect that a Long Rest removes, so no save format changes. With Adrenaline Rush
already in the game and Darkvision mattering only where the campaign marks dark
areas, the Orc's traits are complete
([#72](https://github.com/stdarg/OpenGoldBox/issues/72)).
Rules 0.6.164 gives Gnomes Gnomish Cunning (Advantage on Intelligence, Wisdom
and Charisma saves, repeated end-of-turn saves included) and makes Gnomes and
Halflings Small; checked in `opengold_species_tests`. The emptied Gnome lineages
were cut by SCOPE-2, and Darkvision matters only where the campaign marks dark
areas, so the Gnome's traits are complete
([#68](https://github.com/stdarg/OpenGoldBox/issues/68)).
Rules 0.6.163 lets Lay On Hands spend 5 points to end Poisoned.
Rules 0.6.162 changes the movement left when a Druid takes or leaves a Wild
Shape form mid-turn (the Wolf moved 30 feet in the turn it took its 40-foot
form), and checks checkpoint movement against the form's Speed.
Rules 0.6.161 aims Magic Missile's darts and Scorching Ray's rays one click at
a time, at one foe or several
([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays); checks
in `opengold_wizard_spell_tests`).
Rules 0.6.160 lets [Fire Bolt](SPELLCASTING-GUIDE.md#fire-bolt) target any creature, like the
other attack cantrips, and fixes Quickened Spell, which could not quicken a
spell aimed at any creature (Poison Spray, Ray of Frost, Shocking Grasp, Chill
Touch). [Cure Wounds and Healing Word](SPELLCASTING-GUIDE.md#healing-spells) are checked for
every class route.
Rules 0.6.159 adds the [training halls'](TRAINING-HALL.md) skill lessons, a
`training_hall` grant source, and stops Scholar offering Expertise held from
another source. `opengold_attained_levels_tests` is the final integration
check of every class's levels 1 to 4: a created Fighter and Wizard, and a
ready-made Character Pool character of each other class, fight at every level
using a class action (Rage, Wild Shape, Flurry of Blows, Innate Sorcery, a
spell slot and so on), the spent use comes back to the party, the campaign
reads back exactly and the next fight plays out the same, a Short Rest
recovers what it should, a Long Rest restores everything, and it advances with
its class's choices and subclass. It closes the Fighter
([#89](https://github.com/stdarg/OpenGoldBox/issues/89)) and Wizard
([#102](https://github.com/stdarg/OpenGoldBox/issues/102)) integration issues;
the other classes' integration issues also wait on their own open feature
issues.
Rules 0.6.158 adds [Magic Initiate](MAGIC-INITIATE.md) from the Acolyte and
Sage backgrounds, the level-four feat choice and Lessons of the First Ones, with
its once-per-Long-Rest free cast; vital state becomes `SRD12` and combat
checkpoints `OGCOMBAT 50`.
Rules 0.6.157 drops the Musket and Pistol from the Weapon Mastery choices.
Firearms never appear in Pool of Radiance's world or its shops, so a mastery in
one could never be used.
Rules 0.6.156 restores the Guidance cantrip for Clerics and Druids
([GUIDE-1](SRD-DECISIONS.md#guide-1-2026-10-12-guidance-restored)): 1d4 on
Athletics checks to escape and Medicine checks to stabilize, offered once per
skill. Sacred Weapon's damage is now the player's choice when it is used, the
weapon's own or Radiant, instead of one picked from the target's resistances
([SACRED-1](SRD-DECISIONS.md#sacred-1-2026-10-12-sacred-weapons-damage-is-the-players-choice)).
Combat checkpoints become `OGCOMBAT 49` (Guidance's roll in a pending Medicine
check, and Sacred Weapon's stored choice).
Rules 0.6.155 has a downed troll get back up as the original game's did
([MON-1](SRD-DECISIONS.md#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)):
with all its Hit Points, once 3d6 rounds have passed since it fell, rather
than regenerating on its next turn. Acid or Fire on it still kills it; someone
standing on its square now keeps it down rather than killing it, and it gets
up once the square is clear. Combat checkpoints become `OGCOMBAT 48` (the round
it may get up). A creature may also stop on any creature at 0 Hit Points, as
the original's downed left the map; crossing one costs what it did. Dying
fighters walling in the last one had left a troll and that fighter unable to
reach each other, and a play-test fight ran over a thousand rounds.

## Slums set-encounter creatures

Rules 0.6.133 adds the Hobgoblin Warrior, Ogre and Troll and a level-3
magic-user profile, with three creature rows: `reach`, `regeneration` and
`ranged_extra_damage` (a ranged hit's second damage type). A creature with
Regeneration regains its Hit Points at the start of each turn; Acid or Fire
damage stops it for that turn. At 0 HP it makes no death saves and can still be
targeted; it dies if its turn starts at 0 HP without regenerating. Combat
checkpoints become `OGCOMBAT 41`. Rules 0.6.134 follows the original game for
killing trolls: a fight ends once every enemy is down (downed trolls then stay
dead), a downed troll's square can be stood on, and standing there keeps it
from regenerating. Rules 0.6.257 adds the Troll's Charge, the Gnoll Warrior's
Rampage, the Ghoul's paralyzing Claw, the minotaurs' Gore, the Phase
Spider's Ethereal Jaunt and paralyzing venom, and the Centaur Trooper's
Trampling Charge ([MONSTER-3](SRD-DECISIONS.md#monster-3-2026-10-28-the-last-monster-abilities)).
It also added the Troll's Loathsome Limbs, which rules 0.6.258 takes out
again by the user's choice.

## Creature equipment

Rules 0.6.131 adds `equipment` rows to combat.rules: the Slums goblin and orc
leaders wear metal armor, so Heat Metal can target them. See
[creature equipment](CREATURE-EQUIPMENT.md).

## No spell components

Rules 0.6.129 removes spell components for all casters: a weapon, wand or
shield in hand never blocks casting, Silence no longer stops spells, and Subtle
Spell is no longer offered. See [spell components](SPELL-COMPONENTS.md).

## Wild Shape and Land's Aid

Rules 0.6.127 adds the Druid's Wild Shape (Wolf, Boar, Giant Lizard and Giant
Snake) and the Circle of the Land's Land's Aid, finishing the Druid through
level 4. See [Druid](DRUID.md#wild-shape-and-lands-aid).

## Flame Blade, Moonbeam, Spike Growth and Heat Metal

Rules 0.6.126 adds the Druid's Flame Blade, Moonbeam, Spike Growth and Heat
Metal (also Bard). See
[Druid](DRUID.md#flame-blade-moonbeam-spike-growth-and-heat-metal).

## Druid spellcasting

Rules 0.6.125 makes the Druid a preparing caster through level 4 with a Primal
Order, Produce Flame, Shillelagh, Barkskin and the Circle of the Land's Circle
Spells. See
[Druid](DRUID.md#spellcasting-primal-order-and-the-circle-of-the-land).

## Bardic Inspiration and Cutting Words

Rules 0.6.124 adds Bardic Inspiration and the Lore Bard's Cutting Words; rules
0.6.169 applies both without asking and extends the die to every save and the
fight's checks. See [Bard](BARD.md#bardic-inspiration-and-cutting-words).

## Bard spellcasting

Rules 0.6.123 makes the Bard a preparing caster through level 4 with Vicious
Mockery, Starry Wisp, Dissonant Whispers, Faerie Fire, Jack of All Trades and
the College of Lore. See
[Bard](BARD.md#spellcasting-jack-of-all-trades-and-the-college-of-lore).

## Fiend Patron

Rules 0.6.122 adds the Warlock's Fiend Patron. See
[Warlock](WARLOCK.md#the-fiend-patron-level-3).

## Eldritch Invocations

Rules 0.6.121 adds the Warlock's Eldritch Invocations through level 4 and
makes magical Darkness its own zone. See [Warlock](WARLOCK.md#eldritch-invocations).

## Warlock Pact Magic

Rules 0.6.120 makes the Warlock a preparing caster through level 4 with Pact
Magic slots, Hex, Hellish Rebuke and Magical Cunning. See
[Warlock](WARLOCK.md#pact-magic-hex-hellish-rebuke-and-magical-cunning).

## Metamagic

Rules 0.6.119 adds the Sorcerer's ten Metamagic options, readied before a
spell. See [Sorcerer](SORCERER.md#metamagic-level-2).

## Font of Magic

Rules 0.6.118 adds the Sorcerer's Font of Magic. See
[Sorcerer](SORCERER.md#font-of-magic-level-2).

## Sorcerer spellcasting

Rules 0.6.117 makes the Sorcerer a preparing caster through level 4 with
Sorcerous Burst, Innate Sorcery and Draconic Sorcery. See
[Sorcerer](SORCERER.md#spellcasting-innate-sorcery-and-draconic-sorcery).

## Deflect Attacks and Open Hand Technique

Rules 0.6.116 adds the Monk's Deflect Attacks (a hit Reaction, with an optional
redirect) and Open Hand Technique; checkpoints become `OGCOMBAT 40`. See
[Monk](MONK.md#deflect-attacks-and-open-hand-technique-level-3).

## Monk levels 2–4

Rules 0.6.115 lets Monks advance to level 4 with Monk's Focus, Unarmored
Movement and Uncanny Metabolism. See [Monk](MONK.md#levels-24).

## Monk Martial Arts

Rules 0.6.114 adds the Monk's Martial Arts. See [Monk](MONK.md#martial-arts-level-1).

## Barbarian levels 2–4

Rules 0.6.113 lets Barbarians advance to level 4 with Danger Sense, Reckless
Attack, the Berserker's Frenzy and Primal Knowledge. See
[Barbarian](BARBARIAN.md#levels-24).

## Barbarian Rage

Rules 0.6.112 adds the Barbarian's Rage. See [Barbarian](BARBARIAN.md#rage-level-1).

## Thief

Rules 0.6.111 records the Rogue's Thief subclass and Fast Hands at level
three; Fast Hands waits for magic items, and Second-Story Work is cut. See
[Rogue attacks](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROGUE-ATTACKS.md#thief-level-3).

## Gust of Wind

Rules 0.6.109 adds Gust of Wind and Line areas. See
[Wizard](WIZARD.md#gust-of-wind).

## Charm Person

Rules 0.6.108 adds Charm Person and the Charmed condition. See
[Wizard](WIZARD.md#charm-person).

## Dragon's Breath

Rules 0.6.107 adds Dragon's Breath. See [Wizard](WIZARD.md#dragons-breath).

## True Strike

Rules 0.6.106 adds the True Strike cantrip for Wizards and Sorcerers. See
[Wizard](WIZARD.md#true-strike).

## Enlarge/Reduce

Rules 0.6.105 adds Enlarge/Reduce. See [Wizard](WIZARD.md#enlargereduce).

## Knock

Rules 0.6.104 adds Knock, the first spell cast while exploring: it opens a
locked door. See [Wizard](WIZARD.md#knock).

## Flaming Sphere

Rules 0.6.103 adds Flaming Sphere. See [Wizard](WIZARD.md#flaming-sphere).

## Invisibility, See Invisibility and Darkness

Rules 0.6.102 adds the Invisible condition and three level-two Wizard spells.
See [Wizard](WIZARD.md#invisibility-see-invisibility-and-darkness).

## Blur, Mirror Image and Magic Weapon

Rules 0.6.101 adds two level-two Wizard defenses and a weapon buff. See
[Wizard](WIZARD.md#blur-mirror-image-and-magic-weapon).

## Acid Arrow, Mind Spike and Ray of Enfeeblement

Rules 0.6.100 adds three level-two Wizard spells and starts Concentration for
single-target save spells (Hideous Laughter had not). See
[Wizard](WIZARD.md#acid-arrow-mind-spike-and-ray-of-enfeeblement).

## Misty Step

Rules 0.6.99 adds Misty Step, the first aimed Bonus Action spell. See
[Wizard](WIZARD.md#misty-step).

## Shield

Rules 0.6.98 adds the Wizard's Shield, the first Reaction to an attack's hit,
asked with React/Decline; checkpoints become `OGCOMBAT 39` (a pending Shield
question). See [Wizard](WIZARD.md#shield).

## Grease and Web

Rules 0.6.97 adds Grease and Web, lasting areas that knock creatures Prone or
Restrain them; checkpoints become `OGCOMBAT 38` (a zone's end time). See
[Wizard](WIZARD.md#grease-and-web).

## Sleep, Hideous Laughter and Color Spray

Rules 0.6.96 adds three Wizard control spells and the drowsy, asleep, laughing
and spell-Blinded effects. See
[Wizard](WIZARD.md#sleep-hideous-laughter-and-color-spray).

## Ray of Sickness, Ice Knife, Chromatic Orb and Acid Splash

Rules 0.6.95 adds four Wizard attack spells and the Poisoned condition, and
level-two area spells now spend a level-two slot. See
[Wizard](WIZARD.md#ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash).
Rules 0.6.246 gives Poisoned its Disadvantage on ability checks as well:
Initiative, Stealth, Search, Medicine, Athletics to break free, the Maze's
Investigation, Arcana for a scroll, Dispel Magic's check and forcing or picking
a door. Heroes' Feast's immunity lifts it, as for attack rolls.

## Mage Armor, False Life and Expeditious Retreat

Rules 0.6.94 adds three Wizard self-buffs. See
[Wizard](WIZARD.md#mage-armor-false-life-and-expeditious-retreat).

## Evoker

Rules 0.6.93 adds the Wizard's Evoker subclass at level three: Potent Cantrip
and Sculpt Spells. See [Wizard](WIZARD.md#evoker-level-3).

## Burning Hands, Thunderwave and Shatter

Rules 0.6.92 adds cone and cube areas and three Wizard damage spells. See
[Wizard](WIZARD.md#burning-hands-thunderwave-and-shatter).

## Wizard shared spells

Rules 0.6.91 puts Fog Cloud, Hold Person, Longstrider and Protection from Evil
and Good on the Wizard list. See [Wizard](WIZARD.md).

## Prayer of Healing

Rules 0.6.90 adds Prayer of Healing as a whole-party camp spell. See
[Cleric](CLERIC.md#prayer-of-healing).

## Spiritual Weapon

Rules 0.6.89 adds Spiritual Weapon for Clerics. See
[Cleric](CLERIC.md#spiritual-weapon).

## Resistance and Silence

Rules 0.6.88 adds the Resistance cantrip and Silence for Clerics. Combat
checkpoints become `OGCOMBAT 37`. See [Cleric](CLERIC.md#resistance-and-silence).

## Sanctuary, Warding Bond and Protection from Poison

Rules 0.6.87 adds Sanctuary, Warding Bond and Protection from Poison for
Clerics, and records CLASS-7 to CLASS-9. See
[Cleric](CLERIC.md#sanctuary-warding-bond-and-protection-from-poison).

## Hold Person and Paralyzed

Rules 0.6.86 adds Hold Person for Clerics and the Paralyzed condition. See
[Cleric](CLERIC.md#hold-person-and-paralyzed).

## Guiding Bolt, Bane and Spare the Dying

Rules 0.6.85 adds Guiding Bolt, Bane and Spare the Dying for Clerics. See
[Cleric](CLERIC.md#guiding-bolt-bane-and-spare-the-dying).

## Aid

Rules 0.6.84 adds Aid, always prepared by Life Domain Clerics, and a rules call
for the raised Hit Point maximum. See [Cleric](CLERIC.md#aid).

## Life Domain

Rules 0.6.83 adds the Cleric's Life Domain at level three (Disciple of Life,
Preserve Life, its always prepared spells) and Lesser Restoration. See
[Cleric](CLERIC.md#life-domain-level-3).

## Cleric Channel Divinity

Rules 0.6.82 adds the Cleric's Channel Divinity at level two: Divine Spark and
Turn Undead. See [Cleric](CLERIC.md#channel-divinity).

## Fog Cloud

Rules 0.6.81 adds Fog Cloud for Rangers: a Heavily Obscured sphere that blocks
sight. Combat checkpoints become `OGCOMBAT 36`. See [Ranger](RANGER.md#fog-cloud).

## Entangle and area aiming

Rules 0.6.80 adds aimed area spells (CLASS-5) with Entangle for Rangers.
Combat checkpoints become `OGCOMBAT 35`. See
[Ranger](RANGER.md#entangle-and-aiming-area-spells).

## Ensnaring Strike and Restrained

Rules 0.6.79 adds Ensnaring Strike for Rangers and the Restrained condition.
Combat checkpoints become `OGCOMBAT 34`. See
[Ranger](RANGER.md#ensnaring-strike-and-restrained).

## Goodberry

Rules 0.6.78 adds Goodberry for Rangers as a camp heal of up to 10 HP
([CLASS-6](SRD-DECISIONS.md#class-6-2026-10-05-goodberry)).

## Hunter

Rules 0.6.77 adds the Ranger's level three: the Hunter with Hunter's Lore and
Hunter's Prey (Colossus Slayer or Horde Breaker). Combat checkpoints become
`OGCOMBAT 33`. See [Ranger](RANGER.md#hunter-level-3).

## Druidic Warrior

Rules 0.6.76 adds the Ranger's Druidic Warrior: two Druid cantrips at level two
instead of a Fighting Style feat. See [Ranger](RANGER.md#druidic-warrior).

## Ranger spellcasting and Favored Enemy

Rules 0.6.75 gives Rangers Wisdom spellcasting with prepared spells, Favored
Enemy's free Hunter's Marks, Hunter's Mark and Longstrider. See
[Ranger](RANGER.md).

## Healing in camp

Rules 0.6.74 adds the Camp dialog's Cast / Use row: Lay On Hands and the
prepared healing spells outside combat. See
[Rest resources](RECOVERY-GUIDE.md#rest-resources-cast--use-in-camp).

## Channel Divinity and the Oath of Devotion

Rules 0.6.73 adds the Paladin's level three: Channel Divinity, the Oath of
Devotion, Sacred Weapon and the always prepared oath spells; Divine Sense is left
out ([CLASS-4](SRD-DECISIONS.md#class-4-2026-10-05-divine-sense)). See
[Paladin](PALADIN.md#channel-divinity-and-the-oath-of-devotion).

## Blessed Warrior

Rules 0.6.72 adds the Paladin's Blessed Warrior: two Cleric cantrips at level
two instead of a Fighting Style feat. See [Paladin](PALADIN.md#blessed-warrior).

## Command

Rules 0.6.71 adds Command (Cleric and Paladin) with Approach, Flee, Grovel and
Halt; Drop is left out because the game has no dropped gear. See
[Paladin](PALADIN.md#buffs-and-concentration).

## Protection from Evil and Good

Rules 0.6.70 adds Protection from Evil and Good (Cleric and Paladin) without its
holy water ([CLASS-3](SRD-DECISIONS.md#class-3-2026-10-05-holy-water-and-casting-outside-combat)).
See [Paladin](PALADIN.md#buffs-and-concentration).

## Bless and choosing several creatures

Rules 0.6.69 adds Bless (Cleric and Paladin) and the CLASS-2 way of choosing
several creatures, kept in combat checkpoints (`OGCOMBAT 32`). See
[Paladin](PALADIN.md#buffs-and-concentration).

## Concentration, Shield of Faith, Heroism and Divine Favor

Rules 0.6.68 makes Concentration playable in combat and adds Shield of Faith
(Cleric and Paladin), Heroism and Divine Favor (Paladin). Combat checkpoints
become `OGCOMBAT 31`. A click on an ally now targets it whenever the selected
action can. See [Paladin](PALADIN.md#buffs-and-concentration).

## Paladin's Smite, Divine Smite and Searing Smite

Rules 0.6.67 adds [#141](https://github.com/stdarg/OpenGoldBox/issues/141) and the
Divine Smite and Searing Smite spells: Bonus Action casts right after the
Paladin's own melee hit, Paladin's Smite's always-prepared Divine Smite with one
free cast per Long Rest, Searing Smite's start-of-turn burn and save, and SRD
creature types in the rules content. Vital state becomes `SRD11` and combat
checkpoints `OGCOMBAT 30`. See [Paladin](PALADIN.md#smites).

## Paladin Lay On Hands

Rules 0.6.66 adds Lay On Hands in combat for [#139](https://github.com/stdarg/OpenGoldBox/issues/139):
a five-per-level pool refilled by a Long Rest, a Bonus Action touch healing what
an ally within 5 feet is missing. Vital state becomes `SRD10` and combat
checkpoints `OGCOMBAT 29`. Out-of-combat use and curing Poisoned are pending.
See [Paladin](PALADIN.md#lay-on-hands).

## Paladin spellcasting

Rules 0.6.65 adds Paladin spellcasting through level four for
[#138](https://github.com/stdarg/OpenGoldBox/issues/138): Charisma, slots 2/2/3/3,
prepared spells 2/3/4/5 from the Paladin list, one replacement per Long Rest.
Cleric and Paladin now share one class-list caster table. The Paladin list
holds only implemented spells (Cure Wounds). See [Paladin](PALADIN.md).

## Cleric preparation and Divine Order

Rules 0.6.63 delivers [#91](https://github.com/stdarg/OpenGoldBox/issues/91) through
level four ([CLERIC-1](SRD-DECISIONS.md#cleric-1-2026-10-02-cleric-preparation-and-divine-order)):
prepared spells from the Cleric list at creation, level-up and after each Long
Rest (4/5/6/7, implemented spells only, the rest pending); a required Divine
Order (Protector training, Thaumaturge cantrip and Arcana/Religion bonus); and
the level-four cantrip as a pending choice. Clerics no longer know Cure Wounds
implicitly. Cantrip replacement on gaining a level: [Replacing choices](LEVEL-SWAPS.md).
Evidence and limits: [Cleric preparation](SPELLCASTING-GUIDE.md#cleric-preparation).

## Wizard spell learning and preparation controls

Runtime `db864c8` (SRD module 0.6.51) completes
[#37](https://github.com/stdarg/OpenGoldBox/issues/37) for the implemented Wizard
catalog through level four. WIZCHOICE-1/2/3 deliver independent creation choices,
two-page advancement and preparation
plus one optional cantrip replacement after each completed Long Rest. Presets
receive pre-generated selections. Existing knowledge/preparation, wounds, spent
resources and equipment survive chronological replay.

The [delivery packet](SPELLCASTING-GUIDE.md#wizard-spell-choices) records SRD source, frozen scope,
actual 0.6.50 writer fixtures, conditional campaign16/PC34 compatibility and
reproduction commands. All 51 native/tool and 26 Godot checks pass on the final
integrated tree. New creator/advancement/book/rest flows, keyboard/cancellation,
sequential Wizard choices and whole UI-save comparisons pass in main EN/ES and
demo EN at both supported sizes. 922 translated messages validate. Measured
preflight-to-verified-runtime-commit: 50m16s including approval wait/builds.

This delivers one original control-workflow requirement. No new issues or spell
effects were added. Spellbook copying and book replacement/loss from
[#97](https://github.com/stdarg/OpenGoldBox/issues/97) are not pursued (SCOPE-1);
[#165](https://github.com/stdarg/OpenGoldBox/issues/165) retains missing spells.
SRD counts remain intact with unsupported selections visibly pending. Other
classes, Evoker and higher levels remain their existing issues; Ritual Adept was
removed by DM-1.

## Wizard Scholar

Runtime `4ce541a` (SRD module 0.6.50) completes
[#100](https://github.com/stdarg/OpenGoldBox/issues/100) through Wizard levels 2–4:
choose exactly one proficient skill from the six SRD candidates, gain sourced
Expertise, and retain it through advancement, combat and persistence. SCHOLAR-1's
level-two dropdown preserves prior selections, wounds and expenditure.

The [delivery packet](FEATS-GUIDE.md#scholar) records source/acceptance, actual 0.6.49 writer
fixtures, conditional campaign15/PC33 compatibility, commands and limitations.
51 native/tool checks and 26 Godot runtime checks pass; Scholar and existing
Review Training UI flows pass, as do complete UI-save comparisons. Main EN/ES and
demo EN renders/input pass at both supported sizes; 907 translations validate.
Measured freeze-to-verified-runtime-commit: 29m36s, including approval wait/builds.
Evoker and broader Wizard integration remain separate requirements (Ritual Adept
was removed by DM-1).

## Wizard Arcane Recovery

Runtime `642c7a1` (SRD module 0.6.49) completes
[#99](https://github.com/stdarg/OpenGoldBox/issues/99) through Wizard levels 1–4:
legal expended-slot allocations after Short Rest, one use per Long Rest, exact
transactional expenditure and save continuation. AR-1's
shared Rest dropdown/button is keyboard accessible and preserves camp/inn saves.

The [delivery packet](SPELLCASTING-GUIDE.md#arcane-recovery) contains the source, fixed acceptance,
prior-writer provenance, architecture and measured timing. Final verification:
51 native/tool tests; 26 Godot runtime checks (43 entries with prerequisites);
game EN/ES and demo EN renders at 1120×800 and 1920×1080; 902 translations valid.
Other Wizard features and later progression remain separate requirements.

## Approved exception: unlimited ranged ammunition

The user explicitly declined ammunition tracking on 2026-09-25. [#57](https://github.com/stdarg/OpenGoldBox/issues/57)
is no longer planned: a ranged weapon has unlimited ammunition, with no inventory
prerequisite, expenditure or recovery. This retains existing behavior, not newly
implemented SRD expenditure/recovery. Since 2026-10-23 there are no ammunition
items at all. Since [SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation) Thrown weapons work the same way. [Policy and evidence](AMMUNITION.md)
record the decision, runtime `79558fd`, all-class weapon tests and compatibility.
Do not reopen tracking as a missing SRD feature without explicit approval.

## Thrown weapon inventory

**Current behavior ([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)):** throwing works like ammunition. The
weapon stays held or carried; there is no landing square, ground item, spent
quantity, pickup or stowing. The Thrown weapon dropdown and Throw button remain
so carried Thrown weapons can be thrown. The history below records #58.

Runtime `5d7813d` (module 0.6.47) completes [#58](https://github.com/stdarg/OpenGoldBox/issues/58):
all seven Thrown weapons can be drawn from real carried stacks, thrown once,
located on the target square on hit/miss, and retrieved through pickup or approved
safe recovery. The Q43/Q44 game/demo dropdown shows quantities and necessary
stowing. Core preserves quantities, inventory identities and provenance; the
static SRD library owns hand timing, rule outcomes and physical item locations.
[Thrown packet](FEATS-GUIDE.md#thrown-weapons) records acceptance, compatibility and evidence.

All 49 native/tool tests and 26 Godot runtime checks pass (42 with prerequisites).
The matrix covers 154 supported weapon/class/level routes, million-unit stacks,
companion transfer, recovery, canceled/rejected operations and pending Savage/
Champion continuation. Main EN/ES and demo EN controls render and pass keyboard/
mouse checks at 1120×800 and 1920×1080; 896 localized messages validate.
Actual 0.6.46 fixtures remain unchanged.
No other issue or excluded equipment property is claimed complete.

## Fighter Champion through level four

Runtime `6324a51` (module 0.6.46) completes [#88](https://github.com/stdarg/OpenGoldBox/issues/88).
Ordinary Fighter level-three confirmation grants Champion; level four retains it.
Weapon and Unarmed Strike attacks critically hit on 19–20, Initiative and
Strength/Athletics gain Advantage, and each critical permits immediate optional
half-Speed movement without opportunity attacks or normal movement expenditure.
The Q41/Q42 game/demo controls preserve spent actions and interrupted movement.
[Champion packet](FEATS-GUIDE.md#champion) records acceptance, compatibility, limitations,
verification commands and timing. No future Athletics actions or spell-access
sources were added to this batch.

All 48 native/tool tests and 25 Godot runtime checks pass (40 with prerequisites).
Main EN/ES and demo EN rendered controls pass at 1120×800 and 1920×1080;
891 localized messages validate. Actual 0.6.45 writer fixtures prove prior combat
continuation, while campaign comparisons allow only approved fixed-grant additions
and existing migrations. Historical fixture bytes remain unchanged. Rules remain
in the statically linked SRD library, with no SRD arithmetic in Core or UI.

Measured start 15:26 UTC, focused checks/render review by 15:50, final native pass
by 16:04:31 and runtime committed at 16:06:21 on 2026-09-25: about 40 minutes to
verified runtime. One of one selected original requirements delivered, no added
issues or scope. Recorded Astra/high retained; no switch or agents. Token/cost
deltas unavailable. The packet records corrections and limits; the full SRD goal
remains active and incomplete.

## Medicine stabilization and Tactical Mind

Runtime revision `ce04673` (module 0.6.45) completes [#32](https://github.com/stdarg/OpenGoldBox/issues/32)
and [#87](https://github.com/stdarg/OpenGoldBox/issues/87). All twelve classes at
currently supported levels can attempt DC 10 Wisdom (Medicine) stabilization;
Fighters gain Tactical Mind at level 2 and use the existing Second Wind pool
through level 4. Failed/declined checks spend the original Action, successful
boosts alone spend Second Wind, and stabilization never heals or wakes.
[Feature packet](FEATS-GUIDE.md#medicine-tactical-mind) records source/level coverage,
limitations, codecs, commands and the existing-check-path audit.

The approved Q38/Q39 controls work in game/demo with mouse, keyboard targeting,
Escape cancellation and exclusive failed-check decisions. Main EN/ES and demo EN
were rendered at 1120×800/1920×1080, including the combined Cunning/Wake/Stabilize
row. The main footer identifies the keyboard target; no combat-saving controls
were added. All calculations and resource decisions remain in the STATIC SRD
library. Core only selects the first rules-offered pending choice for AI.

Verification: all 47 native/tool tests, all 24 Godot runtime tests (38 with
prerequisites), focused graphical checks in both applications, and localization
of 886 messages pass on the delivered runtime tree. The last test-script change
only adds a screenshot and visible-footer assertion, also passing in both apps.
Actual 0.6.42/0.6.43 writer fixtures remain byte-identical; expected campaign
migrations add only the legitimate fixed Fighter grant, alongside existing
migrations. PC30 entitlement and pending combat17 states reject invalid old
identities and preserve RNG, spent Action type and targets. Existing checkpoint
shapes remain for states without a pending check. See the feature packet for logs.

Measured continuation: 14:46 UTC start, focused rules passing by 14:58, initial
renders by 15:04, full native pass by 15:20, final UI/render checks by 15:24:20
on 2026-09-25 (about 38 minutes since continuation). Implementation/review and
build phases overlap; no unique-effort sum is inferred. Original preflight start
04:41:34 and its approval wait remain recorded separately. Two of two selected
original requirements delivered; no new issues or expanded scope. Routing kept
the recorded Astra/high assignment, no model switch or delegation. Token/cost
deltas unavailable. Five old migration/profile expectations and two keyboard/
presentation gaps were corrected during verification; no repeated-fix escalation.

## Chill Touch class paths and healing prevention

Rules 0.6.44 completes the bounded class-cantrip increment under #165/#35:
Wizard levels 1–4 and level-one Sorcerer/Warlock choices and casting, melee
Necrotic damage, sourced healing prevention through the end of the caster's next
turn, and Q40's approved earned Stable recovery. [Mechanics, scope and evidence](SPELLCASTING-GUIDE.md#chill-touch)
include the actual grant routes, damage/action/component checks, all HP recovery
paths, death saves, overlapping effects, skipped caster turns, deterministic
campaign/combat continuation and old saves. SRD mechanics remain in the STATIC
library; Core and public interfaces have no changes. Existing Spell/Cast and
creator patterns are reused without new controls or combat save buttons.

Verification: tested runtime revision `0c76685`, delivered to `origin/main`,
passes all 46 native/tool checks and all 23 Godot runtime checks (36 with
prerequisites). The first regression run exposed a stale hard-coded module
identity in the Cunning Action test header; updating that assertion and rebuilding
made its native and dependent Godot checks pass. No runtime fix was required.
Actual frozen 0.6.43 saves were captured before the writer change. Prior EN/ES
combat and creator renders at 1120×800 and 1920×1080 remain valid because Q40
changes no layout. Both applications rebuilt; demo sleep and creator checks are
recorded in the feature packet. Localization validates 876 messages.

Commands/evidence: native targets and `opengoldbox_test_project` built with
`cmake --build build/mac-check --target ... -j6`; CTest native `-E '^opengold_godot_' -j6`
and Godot `-R '^opengold_godot_' -E '^opengold_godot_prepare$' --fixture-exclude-setup godot_project`.
Logs `/tmp/chill-final-native-{build,tests}.log`, `/tmp/chill-q40-godot.log`,
`/tmp/chill-q40-training-{build,test}.log`, `/tmp/chill-q40-cunning.log` and
`/tmp/chill-q40-demo-{build,sleep,creator}.log`. Focused checks also cover the
shared recovery timeline and legacy clocks (`/tmp/chill-earned-{build,tests}.log`).

Delivered one bounded spell increment, no new issues or issue closures. The
inventory now has twelve partial playable spells and 127 missing; #165 and #35
remain open for their full acceptance. Object targeting, feat/species access and
higher class progression are explicitly incomplete. Routing retained the recorded
Astra/high assignment, no agents/model switch. Original start 04:56:05 UTC;
independent verification ended 05:28:59, followed by the Q40 approval wait.
Q40 work resumed 14:23:53; focused implementation/build passed by 14:32,
final application verification completed by 14:36:55 (13m02s after resumption).
Documentation/delivery followed. Token/cost deltas unavailable.

## Workflow maintenance — not SRD functionality

2026-09-24: adopted batch execution in [AGENTS.md](../AGENTS.md) and
[workflow](SRD-WORKFLOW.md), with a compact [repository map](SRD-REPO-MAP.md),
[decision register](SRD-DECISIONS.md). Related requirements share implementation/evidence;
mandatory ticket splitting is superseded without reducing acceptance.
This ledger is the canonical completion record. Feature docs hold behavior and
durable evidence, the spell inventory holds source/coverage requirements, and
issue updates/handoff link here instead of reproducing delivery narratives.
Historical records are retained; new work follows this ownership convention.

Validation: local Markdown links, explicit map paths and named native test targets
resolve; conflicting old active-workflow phrases were removed; diff whitespace
checks pass. Documentation-only change: no game build or gameplay test rerun.
Observed implementation-to-verification interval: 21:52:55–21:56:28 UTC (3m33s);
earlier investigation timing is unknown, so this is not total task time.
No token saving or faster feature throughput is claimed yet. No SRD issues closed,
no compatibility reduction, no agents/new tasks/model changes; goal remains paused.

## Delivered batch B — rest workflow

**Current behavior ([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)):** a rest completes in one step or is
interrupted and grants nothing; there is no resumable activity, partial credit,
natural sleep, Wake ally, dropped gear, Ground item/Pick up or safe recovery.
A character resting when an encounter interrupts starts awake and Prone, and a
won fight bandages its dying characters, who become Stable. [Rest resources](RECOVERY-GUIDE.md#rest-resources-current-behavior-simplify-1-2026-09-30)
and [Recovery clocks](RECOVERY-CLOCKS.md) describe it. The history below
records the #30/#193 delivery.

#30/#193 are delivered with the reviewed #192 player rest controls. The existing campaign adapter's unverified high-chance
profiles now reject rather than masquerading as guaranteed city-watch events.
Independent regressions failed before the guard correction and pass afterward;
[scope and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#rest-batch-b-verified-profile-boundary).
Native resumable activity now records sleep/light/exertion, interruptions and Q32
fresh segments, rejects stale requests, and persists in campaign saves.
Safe-camp/inn atomic callers consume the same engine.
[Mechanics, compatibility and tests](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#resumable-activity-persistence-and-evidence).
The complete combat-victory regression additionally preserves XP/loot across the
interrupted rest, save/load and completion; unrelated edits remain locked.
Original ECL damage and encounter requests now interrupt rests automatically;
earned recovery choices finish before combat starts, and committed dice survive
a rejected encounter. [Adapter scope and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#193-event-adapter-increment).
Natural sleep, waking and persistent Prone are implemented. Combat equipment drops, pickup, inventory transfer and saved detached items are implemented; natural-sleep camp drops now survive waking and interruption into combat; Q37 safe standing/collection and verified city-watch scheduling now complete #193/#30.
[Sleep/posture scope and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#natural-sleep-and-posture-increment-193-q3335).
[Combat equipment scope and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#combat-held-equipment-increment-193-q35).
[Camp equipment scope and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#natural-sleep-ground-equipment-at-camp-193-q35).
[Final safe recovery, city-watch behavior and complete verification](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#safe-recovery-and-city-watch-completion-193-q37).
Q29–35 and Q37 are approved; Q37 supersedes Q36. See the
[register](SRD-DECISIONS.md).

The shared game/demo Rest dialog now delivers Q29–31: Short/Long choice,
per-member eligibility/resources, sequential committed dice, Finish/Escape,
camp/inn saving, reload and retained-rest Resume/End (the last removed by SIMPLIFY-1). Original permissions and
inn payment remain authoritative. [Controls and acceptance evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/REST-RESOURCES.md#player-rest-controls-192).
`opengold_godot_rest` exercises actual controls and keyboard actions; campaign
restart tests cover pending spending through the real save/load host.

## Delivered increments

The Persistence column records save handling at delivery. Since the
[pre-1.0 save cutoff](SAVES.md#save-versions-and-migration), older formats are rejected
and no migration code remains.

| Increment / feature | Authority and supported scope | Implementation and verification | Persistence |
| --- | --- | --- | --- |
| [#45](https://github.com/stdarg/OpenGoldBox/issues/45): creatures fill the squares their art fills | SRD 5.2.1 p. 13 (Creature Size and Space), adapted by [FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills): footprints follow the original's art (1 by 2, 2 by 1, 2 by 2), for monsters, Wild Shape and Polymorph forms and summoned creatures. Movement, reach, Opportunity Attacks, occupancy, areas and saves, sight, pushes, teleports and placement use every square. | `opengold_footprint_tests` (the troll: placement, reach, occupancy and routes, its two squares moving together, Opportunity Attacks, Thunderwave over its lower square and its push, checkpoints, a Wild Shape Wolf finding room), `opengold_combat_grid_tests` (a tall footprint's steps, costs and stops), sprite draw order and drawing checks, and the DOS probe's twelve fights with two-square monsters ([Usage and workflow](../dev_tools/dos_probe/README.md#dos-probe-findings)). | Rules 0.6.256, combat checkpoint 70 (each actor's footprint). |
| [#29 / #189](https://github.com/stdarg/OpenGoldBox/issues/29): complete training grants and saved-choice review | All twelve starting class skill packages, supported background/tool/language grants, duplicate provenance and Expertise. Q28's Review Training dialog was later removed at the [pre-1.0 save cutoff](SAVES.md#save-versions-and-migration). | [Training scope and reproducible checks](TRAINING.md#verification). Shared game/demo dialog locks old choices, rejects advancement conflicts, supports keyboard/cancel and blocks combat. Native comparison proves only training changes. 44 native/tool tests, 20 registered Godot tests, game/demo review checks and all-class creator check pass; English/Spanish layouts inspected at both sizes. | Rules 0.6.40 / PC28, campaign 11 and combat 13–15 unchanged. Migrated prior-save wounds, resources, equipment, advancement and history retained. No new save controls or compatibility reduction. |
| [#228](https://github.com/stdarg/OpenGoldBox/issues/228): Sorcerer starting cantrips | SRD pp.64–65,67; four explicit starting choices and Charisma casting through the implemented catalog. | [Scope/evidence](SPELLCASTING-GUIDE.md#sorcerer-cantrips); source/attack/effect/persistence cases and creator/combat checks. Complete catalog, leveled spells, Innate Sorcery and later levels remain #132. | Rules 0.6.40 / PC28; campaign 11, combat 13–15 and FX1–3 unchanged. Actual 0.6.39 prior writer retains exact continuation. |
| [#227](https://github.com/stdarg/OpenGoldBox/issues/227): Warlock Poison Spray | SRD pp.75,153; explicit level-one Pact Magic source and Charisma casting. New presets fill both supported cantrips; old choices remain. | [Scope/evidence](SPELLCASTING-GUIDE.md#warlock-poison-spray), native source/attack/persistence and actual creator/dropdown casting. Later levels #160 and other sources #202 remain. | Rules 0.6.39 / PC27; campaign 11, combat 13–15 and FX1–3 unchanged. Actual 0.6.38 prior-writer continuation retained. |
| [#226](https://github.com/stdarg/OpenGoldBox/issues/226): Wizard Shocking Grasp | SRD p.162; sourced Wizard levels 1–4, melee spell Lightning damage and target-turn Opportunity Attack suppression without spending/refunding Reactions. | [Scope and evidence](SPELLCASTING-GUIDE.md#shocking-grasp); actual spell selection, combat controls, interrupted movement and campaign continuation. Parent #223 remains open for other sources. | Rules 0.6.38 / PC26 / FX3; campaign 11 and combat 13–15 unchanged; real 0.6.37 prior-writer fixtures. |
| [#224](https://github.com/stdarg/OpenGoldBox/issues/224): level-one Warlock cantrip path | SRD pp. 71, 127; explicit Pact Magic cantrip selection and Charisma-based Eldritch Blast against creatures. | [Scope and evidence](SPELLCASTING-GUIDE.md#eldritch-blast); native rules/persistence, creator and combat controls. Objects #225, later levels #160 and parent #204 remain open. | Rules 0.6.37 / PC25; campaign 11 and combat 13–15 unchanged. Real 0.6.36 fixtures preserve old missing choices and continuation. |
| [I01 / E5](https://github.com/stdarg/OpenGoldBox/issues/20): starting-class weapon proficiency | SRD 5.2.1 pp. 49, 61, 91. Rogue gains martial Finesse or Light; Monk gains martial Light. Applies to the implemented catalog, including Shortsword/Scimitar. Other starting-class grants remain intact. | [weapons.h](../src/OpenGold.Rules.Srd5/src/weapons.h) records Light; [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) uses the same training query for profiles, equipment notes and combat. [party_tests.cpp](../tests/party_tests.cpp), `class_weapon_proficiency`, verifies all twelve classes, actual +5 attacks for Dexterity-16 Rogue/Monk, equipment explanations and deterministic campaign/combat reload. The regression failed before the fix. | Module 0.6.1; campaign schema unchanged. Existing 0.6.0 and earlier supported campaigns reconstruct the corrected bonuses without losing equipment or wounds. [save_tests.cpp](../tests/save_tests.cpp) verifies 0.6.0 campaign upgrade. Standalone combat checkpoints require exact module identity. |
| [I02 / E2–E3](https://github.com/stdarg/OpenGoldBox/issues/21): death-save turn entry and stabilization | SRD 5.2.1 pp. 17–18. An unstable actor at 0 HP rolls once on turn entry, including the initial initiative slot. A natural 20 permits the recovered actor's turn. Stabilization clears both counters. | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) shares one turn-entry path. [rules_tests.cpp](../tests/rules_tests.cpp), `death_save_turn_entry_tests`, covers initial/later entry, all four outcomes, stable/dead skipping and deterministic checkpoint continuation. The regression failed before the fix. [party_tests.cpp](../tests/party_tests.cpp), `stabilization_handoff`, verifies campaign handoff and reload with spent resources preserved. | Module 0.6.2; campaign schema unchanged. Supports 0.6.1 and earlier supported campaigns. Legacy stable counters normalize when rules hydrate vitals. [save_tests.cpp](../tests/save_tests.cpp) verifies 0.6.0/0.6.1 campaign upgrades. Checkpoint restoration performs no turn-entry roll; standalone combat checkpoints still require exact module identity. |
| [I03 / E1](https://github.com/stdarg/OpenGoldBox/issues/22): Constitution and HP history | SRD 5.2.1 p. 23. Gain fixed HP with the previous modifier before applying the Constitution increase per attained level. Prior minimum-one gains persist; Dwarven Toughness remains additive. | [character_rules.cpp](../src/OpenGold.Rules.Srd5/src/character_rules.cpp) initializes modifier history; [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) replays and validates it for advancement and combat profiles. [advancement_tests.cpp](../tests/advancement_tests.cpp), `hp_history`, verifies the 9-HP Wizard, odd/even modifier boundaries, Dwarves, wounds, unconsciousness, resource expenditure and campaign/combat reconstruction. The regression failed before the fix. | Module 0.6.3 and PC4 combat profiles; campaign format remains 6. Existing saved choices reconstruct history. A rules-owned migration preserves living HP deficits and zero-HP/dead state. [save_tests.cpp](../tests/save_tests.cpp), `hp_migration`, uses a frozen 0.6.2 save to verify correction and reload without double application. Prior-module standalone combat saves still reject. |
| [I04 / E4](https://github.com/stdarg/OpenGoldBox/issues/23): ability-bonus provenance | SRD 5.2.1 pp. 23, 83, 87. Background allocations and level-four Ability Score Improvement are distinct grants. | [character_rules.h](../src/OpenGold.Rules/include/opengold/character_rules.h) exposes source IDs, acquisition levels and individual amounts. Creation/advancement emit separate records; game and demo modifier dialogs render each contribution. [advancement_tests.cpp](../tests/advancement_tests.cpp), `ability_sources`, verifies Soldier +2 and feat +2, grants outside the background list, totals, preview/rejection and reload. Both Godot advancement checks verify actual dialog text and reconstruction; the new game regression failed before the fix. | Module 0.6.3, PC4 and campaign format 6 unchanged. Sources are derived by replaying existing saved choices, including the frozen prior-module fixture in [save_tests.cpp](../tests/save_tests.cpp). Numeric scores, vitals and combat continuation are unchanged. |
| [I05 / G12](https://github.com/stdarg/OpenGoldBox/issues/24): remaining turn resources | SRD 5.2.1 pp. 13–14. Existing melee/ranged attacks and damaging spells preserve unused movement and Bonus Actions. Explicit End Turn advances initiative; AI uses available recovery and then ends. | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) retains the turn after attacks/reaction resolution. [rules_tests.cpp](../tests/rules_tests.cpp), `turn_budget_tests`, covers all six offensive verbs, pre/post-attack movement, Second Wind, spell slots, spent-action rejection, ordered reactions and enemy completion. The regression failed before the fix. [party_tests.cpp](../tests/party_tests.cpp), `remaining_turn_handoff`, checks campaign time and spent recovery through completed combat and reload. [combat_view_tests.gd](../tests/combat_view_tests.gd) exercises actual ranged input, keyboard movement, End Turn and AI return. | Module 0.6.4; checkpoint 5 and campaign 6 unchanged. Post-attack/reaction checkpoints continue deterministically with no resource refund. Supported 0.6.3 and earlier campaigns migrate; prior-module combat checkpoints require the exact identity. |
| [I06 / G12](https://github.com/stdarg/OpenGoldBox/issues/25): opportunity triggers and presentation facing | [SRD 5.2.1 p. 15](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Turning toward a weapon/spell target creates no reaction. Leave-reach movement still pauses before the step, respecting sight, Disengage and the reaction budget. Incapacitating the mover stops movement and the queue. | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) removes runtime facing queues. [rules_tests.cpp](../tests/rules_tests.cpp) verifies left/right turns, party/enemy actors, every targeted offensive verb, ordered movement reactions, spent-reaction limits, interruption, atomic rejection and deterministic migration. The no-reaction regression failed before the fix. Existing status-effect tests verify Blinded visibility. [opportunity_view_tests.gd](../tests/opportunity_view_tests.gd) uses real Load/Save and keyboard controls to verify migrated facing, remaining movement and pending queues. | Module 0.6.5 / combat format 6. Frozen 0.6.4 fixtures prove migration cancels only valid obsolete facing queues, invalidates their command tickets and preserves resources/time/RNG. Real movement retains partial queue position and matches the prior writer after resolution. Unrelated combat identities reject; supported campaigns through 0.6.4 upgrade with campaign format 6 unchanged. |
| [I07 / G12](https://github.com/stdarg/OpenGoldBox/issues/26): allied transit | [SRD 5.2.1 p. 14](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Allied spaces are transit cells at normal terrain cost; every selected endpoint must be free. Hostile, size-dependent and general Incapacitated transit remain F13. | Shared [movement_grid.cpp](../src/OpenGold.Rules/src/movement_grid.cpp) governs planning, execution and restore. The corridor regression failed before the fix. [combat_grid_tests.cpp](../tests/combat_grid_tests.cpp) checks normal/difficult allied costs, budget boundaries, walls and 9,686 exhaustive layouts. [rules_tests.cpp](../tests/rules_tests.cpp) covers both sides, successive allies, atomic occupied-stop rejection, shared-cell reactions, malformed overlap, knockdown, healing, death and natural-20 recovery. [party_tests.cpp](../tests/party_tests.cpp) verifies a real campaign fight and save/reload; the rendered Godot demo clicks across two allies and rejects an occupied arrow destination. | Module 0.6.6 / combat format 7 retains an involuntary-overlap marker so interrupted movement and later recovery reload correctly. Accepted paused routes validate their remaining budget and free endpoint. Supported 0.6.4/0.6.5 combat and campaign saves upgrade without refilling resources. Prone and size-dependent co-occupancy effects remain explicitly tracked in #35/#44; the marker is persistence state, not a claim that Prone is implemented. |
| [I08 / G9](https://github.com/stdarg/OpenGoldBox/issues/27): Versatile grip | [SRD 5.2.1 pp. 90–91](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Quarterstaff/Spear use 1d6/1d8; Battleaxe/Longsword/Trident/Warhammer/War Pick use 1d8/1d10. Two hands affect melee only. | Since [AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging) the grip is automatic: two-handed when the other hand is empty (no shield or second weapon), otherwise one-handed; the damage line names it. No grip control or stored grip. [versatile_tests.cpp](../tests/versatile_tests.cpp) checks all seven weapons with and without a shield, a second weapon, fixed normal/critical/miss dice, the logged grip, thrown attacks, reactions and campaign handoff; party and town inventory checks cover the shield toggling the grip. | The grip is derived from equipment, not saved. Weapon/shield artwork remains the existing catalog; new poses and remaining equipment properties are outside I08. |
| [F01](https://github.com/stdarg/OpenGoldBox/issues/28): feature and feat provenance | [SRD 5.2.1 pp. 47, 83, 87–88](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Soldier's Origin feat and the implemented level-four choices have separate entitlements; prerequisites, repeatability and ability choices are validated. | [feature_grants.cpp](../src/OpenGold.Rules.Srd5/src/feature_grants.cpp) centralizes creation grants, advancement sources, choices and validation. [feature_grant_tests.cpp](../tests/feature_grant_tests.cpp) covers all twelve Soldier classes, distinct sources, malformed/duplicate/prerequisite rejection, totals and saved continuation. Existing advancement checks exercise both acquired feats in the normal game/demo sheet. | Module 0.6.8 / campaign 8 / PC6 persist grant records and choices. Formats 1–7 reconstruct grants from creation/history; frozen 0.6.7 files verify wounds/resources/totals and exact combat continuation against the previous writer. Older combat recipes retain validated effects without invented provenance. New feats and complete class features remain separate increments; the starting Fighting Style selector is recorded below. |

| [F02a](https://github.com/stdarg/OpenGoldBox/issues/187): training rules and persistence | [SRD 5.2.1 pp. 8–9, 20, 61–62, 83](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Rogue/Criminal skills, Thieves’ Tools, Expertise and languages; Common plus two standard languages for every class. Duplicate proficiency sources contribute one bonus; skill/tool proficiency reports Advantage. | [training.cpp](../src/OpenGold.Rules.Srd5/src/training.cpp) supplies choice validation, all eighteen skill modifiers and source records. [training_tests.cpp](../tests/training_tests.cpp) covers eligibility, overlap, proficiency boundaries, pending choices, malformed records and advancement totals. | Module 0.6.9 / campaign 9 / PC7. Frozen 0.6.8 saves verify pending choices, preserved wounds/resources and exact combat continuation. Creation controls #188 are delivered below; [saved-choice completion #189](https://github.com/stdarg/OpenGoldBox/issues/189) remains open, so parent F02 is not complete. Other class/background packages and campaign skill uses remain separate. |

| [F02b](https://github.com/stdarg/OpenGoldBox/issues/188): training creation controls | Uses the F02a choices and grants with the approved Training step after Class. Presets come with complete training. | Shared [training_control.h](../src/OpenGoldBox/training_control.h) serves the game/demo, with fixed grants, counts, keyboard access and sourced sheets. [training_tests.cpp](../tests/training_tests.cpp) verifies creator validation/pruning and all 48 presets with campaign round trips; [training_view_tests.gd](../tests/training_view_tests.gd) exercises real controls, focus/scrolling, dependencies and party handoff. Existing creator, party and Spanish localization checks cover the new step. | No module or save-format change. #189 remains open for Review Training; other class/background packages remain separate. Completion describes only the supported choices. [Scope](TRAINING.md). |

| [F03a](https://github.com/stdarg/OpenGoldBox/issues/190): Hit Dice and rest resource rules | [SRD 5.2.1 pp. 47–48, 185, 187](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf). Starting die sizes for all twelve classes; one die per attained level; Constitution healing with a minimum of 1 before the HP cap; one Second Wind use per Short Rest; full supported resource/Hit Dice Long Rest recovery. | The SRD module supplies typed queries and single-die commits; the campaign spends them until full HP or out of dice ([AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging)). [rest_resource_tests.cpp](../tests/rest_resource_tests.cpp) covers golden rolls, Dwarven Toughness, negative Constitution, caps, rejection, advancement, training review, effects, healing and campaign/combat continuation. See [scope and caller obligations](RECOVERY-GUIDE.md#rest-resources). | Module 0.6.10 / SRD4 / combat 9; campaign 9 and PC7 unchanged. Frozen 0.6.9 files preserve old state and the prior writer’s opportunity-attack result, adding unspent dice only. [Campaign flow #191](https://github.com/stdarg/OpenGoldBox/issues/191) is delivered below; [controls #192](https://github.com/stdarg/OpenGoldBox/issues/192) remain open, so F03 is not complete. |

| [F03b](https://github.com/stdarg/OpenGoldBox/issues/191): campaign rest transactions | SRD 5.2.1 pp. 185, 187. Individual active-member eligibility, precise Long Rest cooldowns, a completed hour before Hit Dice spending, one Heal with Hit Dice action per member that spends dice until full HP or out of dice ([AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging), superseding a decision after each die), and zero-die completion. | [campaign_rest.cpp](../src/OpenGold.Core/src/campaign_rest.cpp) stages time/effects/resources atomically. [campaign_rest_tests.cpp](../tests/campaign_rest_tests.cpp) verifies mixed parties, reserves, effect/RNG timing, duplicate/expired requests, original camp restrictions, inn rollback and next combat. No UI layout changed. | Campaign 10 persists the completed spending window and revision ticket; old formats gain no pending entitlement. Resources remain module 0.6.10 / SRD4 / combat 9 / PC7. Save/load of the spending window and malformed continuation rejection are covered. [Rest controls #192](https://github.com/stdarg/OpenGoldBox/issues/192), [late interruptions/resumption #193](https://github.com/stdarg/OpenGoldBox/issues/193) remain outside this delivery. |

| [F04a](https://github.com/stdarg/OpenGoldBox/issues/194): mortality recovery clocks | SRD 5.2.1 pp. 17–18. Shared death-save, stabilization, damage and healing transitions; one rolled 1d4-hour Stable delay, combat elapsed countdown and exact next-turn death-save timing. | [life_cycle.cpp](../src/OpenGold.Rules.Srd5/src/life_cycle.cpp) stores value-based recovery state. [recovery_clock_tests.cpp](../tests/recovery_clock_tests.cpp) verifies golden RNG/rolls, deadlines, damage/healing, migration, rejected timers, campaign/combat persistence, training/advancement and pending reactions. No new controls. | Module 0.6.11 / SRD5 / combat 10; campaign 10 and PC7 unchanged. Frozen 0.6.10 saves preserve spent dice/slots, Stable and unstable members, a dead member, a reserve and pending movement. Legacy delays initialize without inventing elapsed time or rolling on load. [Campaign scheduling #195](https://github.com/stdarg/OpenGoldBox/issues/195) completes F04 separately. |

| [F04c](https://github.com/stdarg/OpenGoldBox/issues/195): campaign recovery | SRD 5.2.1 pp. 17–18. One rolled Stable deadline continues through exploration, waits, rests and encounter boundaries. The six-second outside-combat death-save turns were replaced by [SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation): remaining death saves resolve at once when campaign time passes, and a won fight bandages the dying. | [recovery_timeline.cpp](../src/OpenGold.Rules.Srd5/src/recovery_timeline.cpp) combines mortality and effect deadlines. [campaign_recovery_tests.cpp](../tests/campaign_recovery_tests.cpp) verifies fixed rolls, time partitions, reserves, saves, encounters, rest eligibility and failed-event rollback; the Godot route exercises a zero-HP companion and reserve through original camp/temple/inn callbacks. | Module 0.6.12; existing campaign 10 / combat 10 / SRD5 / PC7 schemas. No load-time rolls, double combat processing, rest benefits from natural recovery or UI changes. Completes #31; Help/Medicine remains #32. |

| [F05](https://github.com/stdarg/OpenGoldBox/issues/33): typed damage and defenses | SRD 5.2.1 pp. 16–17, 84, 91, 146. Typed damage; nonstacking resistance/vulnerability/immunity; type-specific rounding; Dwarf Poison resistance. | [damage.cpp](../src/OpenGold.Rules.Srd5/src/damage.cpp) resolves mixed damage and sourced defenses. [damage_tests.cpp](../tests/damage_tests.cpp) runs Poison attacks against Dwarves in all twelve classes, every supported weapon, Fire Bolt/Scorching Ray/Magic Missile, migration and malformed data. Existing Godot Modifiers/log presentation is reused. | Module 0.6.13 / PC8; campaign/combat 10 and SRD1–5 retained. Frozen 0.6.12 writer fixtures preserve resources, RNG, clocks and pending reactions; newly supported fixed resistance is sourced to the saved species. Temporary HP #34, remaining Dwarf traits #66 and full spell conformance remain separate. |

| [F05b1](https://github.com/stdarg/OpenGoldBox/issues/196): Temporary HP native foundation | SRD 5.2.1 pp. 17–18. Separate sourced pool, explicit keep/replace, damage absorption after defenses, zero-HP consequences and individual Long Rest expiry. | [life_cycle.cpp](../src/OpenGold.Rules.Srd5/src/life_cycle.cpp) and [temporary_hp_tests.cpp](../tests/temporary_hp_tests.cpp) cover independent arithmetic, actual Poison combat, healing, training, advancement, PC/NPC/reserve rest, malformed state and prior-writer continuation. | Module 0.6.14 / combat 11 / SRD6; campaign 10 and PC8 retained. This is a native API foundation. [Orc Adrenaline Rush and reviewed controls #197](https://github.com/stdarg/OpenGoldBox/issues/197) are delivered below; parent #34 stays open. See [scope](RECOVERY-GUIDE.md#temporary-hp). |

| [F05b2](https://github.com/stdarg/OpenGoldBox/issues/197): Orc Adrenaline Rush and replacement UI | SRD 5.2.1 pp. 17–18, 86. Bonus Action Dash, PB uses and Temporary HP, full Short/Long Rest recharge, explicit nonstacking replacement. | [adrenaline_tests.cpp](../tests/adrenaline_tests.cpp) covers all twelve Orc classes, costs, damage-buffer source choices, stale tickets, migration, movement reactions and campaign continuation. [Godot controls](../tests/adrenaline_view_tests.gd) cover the labeled feature, keyboard decision and HP presentation. | Module 0.6.15 / combat 12 / PC9 / SRD7; campaign 10 retained. Frozen 0.6.14 fixtures retain actual previous-writer state. Exploration activation remains unavailable; player saving is restricted to camp/inn, #34 stays open. [Details](RECOVERY-GUIDE.md#temporary-hp). |


| [EQ03](https://github.com/stdarg/OpenGoldBox/issues/55): Heavy weapon requirements | SRD 5.2.1 pp. 89, 91. Strength 13 for Heavy melee weapons, Dexterity 13 for Heavy ranged weapons; lower scores impose attack Disadvantage. Applies to all nine Heavy weapons across all twelve classes (the last four added in EQ02). | [heavy_weapon_tests.cpp](../tests/heavy_weapon_tests.cpp) checks independent attack/damage rolls, stacking/cancellation, Small species, spell/unarmed exceptions, opportunity attacks, equipment changes, ASI, rejected commands and saved continuation. Existing Modifiers text explains the source in English/Spanish. | Module 0.6.16; PC9/combat 12/campaign 10/SRD7 retained. Frozen 0.6.15 writer files preserve existing grants, HP, resources, clocks, RNG and pending movement; future affected attacks use the corrected rule. The complete catalog is delivered in #54. [Details](HEAVY-WEAPONS.md). |


| [EQ02](https://github.com/stdarg/OpenGoldBox/issues/54): complete weapon catalog | SRD 5.2.1 pp. 16, 89–91. All 38 weapon definitions and source properties, including Blowgun's fixed damage. | [weapon_catalog_tests.cpp](../tests/weapon_catalog_tests.cpp) checks the independent full table and actual normal/critical/miss attacks for every weapon/class combination, range, hands, Heavy, purchase/equip, rejection and campaign continuation. English/Spanish names and explanations use existing UI. | Module 0.6.17; existing schemas retained. Frozen 0.6.16 fixtures prove preservation of original weapon conversions, existing grants/resources and exact combat continuation. Loading/ammunition/Light/mastery actions and mounted Lance use remain #56–60/#173. [Scope](WEAPON-CATALOG.md). |

| [EQ01](https://github.com/stdarg/OpenGoldBox/issues/53): armor catalog and training | SRD 5.2.1 p. 92 and all twelve core class tables. Twelve armor suits and Shield, AC/Dexterity rules, Strength/Stealth penalties and class training. | [armor_catalog_tests.cpp](../tests/armor_catalog_tests.cpp) checks the independent full table, all 156 class/equipment combat combinations, actual initiative/attack/spell restrictions, equipped ability checks, boundary values, shield/hands rejection and campaign/save continuation. Existing Modifiers text and names are localized. | Module 0.6.18; PC9/combat 12/campaign 10/SRD1–7 retained. Frozen 0.6.17 saves preserve existing state and prior-writer continuation. Don/doff timing and shield Utilize actions ([#198](https://github.com/stdarg/OpenGoldBox/issues/198)) are not pursued (SCOPE-1); optional class grants, starting packages and unsupported original conversions remain open. [Scope](ARMOR.md). |

| [F07a](https://github.com/stdarg/OpenGoldBox/issues/199): Wizard spell knowledge and preparation | SRD 5.2.1 pp. 77–78. Sourced cantrip/book entries, first acquisition levels, independent preparation and pending entitlements through level 4 for existing spells. | [spell_access_tests.cpp](../tests/spell_access_tests.cpp) verifies knowledge retention, actual casting/slot use, invalid grants, atomic advancement, campaign replay and frozen-writer continuation. Existing Modifiers text is checked through the Godot creation flow in Spanish. | Module 0.6.19 / PC10; campaign 10/combat 12/SRD1–7 retained. Old campaigns recover only preset/history-backed selections; old combat retains its recorded access. Controls #37 are delivered above; copying #97 and free casts #200 remain open; parent #36 stays open. [Scope](SPELLCASTING-GUIDE.md#spell-access). |

| [FT03](https://github.com/stdarg/OpenGoldBox/issues/76): Savage Attacker | SRD 5.2.1 p. 87. Nonrepeatable sourced feat; once per turn weapon damage is rolled twice and the higher total kept automatically and logged ([AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging)), including opportunity hits. | [savage_attacker_tests.cpp](../tests/savage_attacker_tests.cpp) checks independent all-class rolls, the log line and RNG use, acquisition, exclusions, critical/Versatile dice, defenses and movement continuation. | No pending decision is saved. Human/starting-package choices remain their own issues. [Details](SAVAGE-ATTACKER.md). |

| [F09a](https://github.com/stdarg/OpenGoldBox/issues/201): spell components and Somatic hands | SRD 5.2.1 pp. 90, 105 and the six existing spell descriptions. Explicit V/S requirements, weapon/wand plus shield blocking, verbal-only exceptions; a two-handed Versatile grip never blocks casting ([AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging)). | [spell_component_tests.cpp](../tests/spell_component_tests.cpp) covers real spell commands, slots, rejected-command atomicity, inventory/equipment and frozen migration; [spell_component_view_tests.gd](../tests/spell_component_view_tests.gd) covers game/demo action controls and game keyboard casting. Existing Modifiers explanations are localized. | Module 0.6.21; campaign 10/combat 13/PC10/resource formats retained. Actual 0.6.20 fixtures preserve state and verbal-cast continuation. Speech-blocking sources (#39), non-costly materials and focus hands are not pursued (SCOPE-1); costly or consumed materials remain #40. [Scope](SPELL-COMPONENTS.md). |
| [S08a](https://github.com/stdarg/OpenGoldBox/issues/206): Poison Spray and explicit Wizard cantrip choices | SRD 5.2.1 pp. 77–78, 153, 187, 191. Sourced cantrip choices, level-1–4 Poison ranged attack, valid living targets, defenses and zero-HP attack modifiers. | [Native](../tests/poison_spray_tests.cpp), [creator UI](../tests/cantrip_view_tests.gd), [combat UI](../tests/poison_view_tests.gd); prior-writer campaign and Fire Bolt continuation. | Rules 0.6.22 / campaign 11 / PC11; combat 13 and SRD1–7 retained. Approved questions 12–14 add playable Wizard controls. Other sources, live speech blocking and full spell selection remain #202/#39/#37. [Scope](SPELLCASTING-GUIDE.md#poison-spray). |
| [S09](https://github.com/stdarg/OpenGoldBox/issues/203): Sacred Flame, partial Cleric path | SRD 5.2.1 pp. 36–37, 159, 191. Sourced cantrip choice, Dexterity save, Radiant damage, sight and zero-HP automatic physical-save failure. | [Native](../tests/sacred_flame_tests.cpp), [creator](../tests/cleric_cantrip_view_tests.gd), [combat UI](../tests/sacred_view_tests.gd), prior-writer campaign/Cure Wounds continuation. | Rules 0.6.23 / PC12; campaign 11/combat 13/SRD1–7 retained. Approved questions 15–16 add playable Cleric controls. Later rules removed spell components (CLASS-11) and partial cover (COVER-1), and Magic Initiate, Pact of the Tome, Thaumaturge and Blessed Warrior deliver the other routes, so #203 is complete. [Scope](SPELLCASTING-GUIDE.md#sacred-flame). |
| [S11 control preparation](https://github.com/stdarg/OpenGoldBox/issues/205): shared known-cantrip selector | User-approved question 18; presentation consumes existing knowledge and legal commands. | Poison/Sacred/component Godot checks cover choice filtering, keyboard dropdown, Cast, ally targeting, A/Space and disabled states; English/Spanish at both sizes. | Rules and save formats unchanged. Replaces individual main-game cantrip buttons; does not implement Ray of Frost or close #205. [Scope](CANTRIP-CONTROLS.md). |
| [S11 Ray of Frost](https://github.com/stdarg/OpenGoldBox/issues/205) | SRD 5.2.1 p. 157; sourced Wizard choice, ranged Cold attack and nonstacking caster-turn Speed reduction. | Independent level 1–4 damage/RNG, multiple casters, movement/Dash, effects, checkpoint/campaign/camp continuation; actual creation and Godot casting controls. | Partial: speech blockers #39 and additional grant integrations remain. PC14/FX2/combat 15; campaign 11. [Evidence and limits](SPELLCASTING-GUIDE.md#ray-of-frost). |
| [F08a concentration transitions](https://github.com/stdarg/OpenGoldBox/issues/207) | SRD 5.2.1 p. 179; source replacement, damage saves, incapacity, release and expiry. | Independent state/RNG/DC/time-partition tests; existing effects and Ray regressions pass. | Foundation only: no live spell/save hooks yet. #208/#209 deliver combat/player and campaign integration; #38/#39 remain open. [Limits](CONCENTRATION.md). |
| [Dwarven Toughness explanation #210](https://github.com/stdarg/OpenGoldBox/issues/210) | SRD 5.2.1 p. 84; current +1 per attained level in the existing racial section. | Independent HP/source checks: all 12 starting classes; Fighter/Cleric/Wizard through 4; Constitution increases and reloads. | Display correction only; arithmetic/formats unchanged. Dwarf #66 stays open. [Details](DAMAGE.md#dwarven-toughness-source-display). |
| [Sage fixed training #211](https://github.com/stdarg/OpenGoldBox/issues/211) | SRD 5.2.1 p. 83: Arcana, History and Calligrapher's Supplies with background provenance. | All 12 starting classes, Rogue Expertise, tool/skill checks, ASI and actual 0.6.25 migration; existing Training display. | Rules 0.6.26 / PC15. No new choices, items or feat grant. Sage #63 remains open. [Evidence and limits](SAGE-TRAINING.md). |
| [Acolyte/Soldier fixed training #212](https://github.com/stdarg/OpenGoldBox/issues/212) | SRD 5.2.1 p. 83: Acolyte Insight, Religion, Calligrapher's Supplies; Soldier Athletics, Intimidation. | All 12 starting classes, Rogue Expertise, ASI, actual 0.6.26 migration and existing translated Training display. | Rules 0.6.27 / PC16. #61/#64 remain open for remaining package choices. [Evidence and limits](BACKGROUND-TRAINING.md). |
| [Archery #78](https://github.com/stdarg/OpenGoldBox/issues/78) | SRD 5.2.1 p. 87: +2 with Ranged weapons; prerequisite and nonrepeatability. | Actual Fighter/Paladin/Ranger grants, ordinary levels1–4, attack/category oracles, campaign/recruited/reload and main/demo controls. | Rules0.6.53 completes supported source routes. [Style-route evidence](FEATS-GUIDE.md#fighting-style-routes). |
| [Fighter styles #85](https://github.com/stdarg/OpenGoldBox/issues/85) | Starting choice and replacement whenever gaining a Fighter level. | Training and separate advancement control; initial and independently acquired feats retain distinct provenance. | All four SRD styles and mastery through4 delivered; see the Weapon Mastery integration completion record below. [Scope](FIGHTER-STYLES.md). |
| [Starting class skills #213](https://github.com/stdarg/OpenGoldBox/issues/213) | SRD 5.2.1 Core Traits tables for all twelve classes; exact skill lists and counts. | Shared Training controls, generated presets, sourced bonuses, all-class/background native oracles, actual prior-writer migration and keyboard checks. | Rules 0.6.30 / PC19. Missing old choices remain pending; full class packages remain in their trackers. [Evidence and limits](CLASS-SKILLS.md). |
| [Bard instruments #214](https://github.com/stdarg/OpenGoldBox/issues/214) | SRD 5.2.1 pp. 31, 94: three of ten instrument proficiencies. | Normal Training, generated presets, sourced sheet/check bonuses, all 120 triples, prior-writer campaign/combat and translated keyboard/render checks. | Rules 0.6.31 / PC20. Old choices stay pending; equipment, Utilize actions and remaining Bard features stay separate. Removed 2026-09-30 by [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells). |
| [Monk tools #215](https://github.com/stdarg/OpenGoldBox/issues/215) | SRD 5.2.1 pp. 49, 93–94: one artisan tool or instrument from all 27 options. | Training, generated presets, sourced checks, overlap and class-change preservation, prior-writer continuation. | Rules 0.6.32 / PC21; old choices pending. Equipment, Utilize and other Monk features remain separate. Removed 2026-09-30 by [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells). |
| [Druid Herbalism Kit #216](https://github.com/stdarg/OpenGoldBox/issues/216) | SRD 5.2.1 pp. 41, 94: fixed class tool proficiency. | Ordinary creation/presets, sourced checks and fixed display, validated old-ledger migration with exactly the owed grant. | Rules 0.6.33 / PC22. Equipment, crafting/Utilize and other Druid features remain separate. Removed 2026-09-30 by [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells). |
| [Soldier Gaming Set #217](https://github.com/stdarg/OpenGoldBox/issues/217) | SRD 5.2.1 pp. 83–94: one of four Gaming Set variants. | Normal Training, presets, sourced checks, all 48 class/variant combinations, actual prior-save continuation and completion. | Rules 0.6.34 / PC23; old choices pending. Equipment/wealth and Utilize remain separate. Removed 2026-09-30 by [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells). |
| [Great Weapon Fighting #80](https://github.com/stdarg/OpenGoldBox/issues/80) | SRD 5.2.1 p. 88: eligible two-hand Melee damage dice1/2 count as3. | Independent actual dice/RNG oracles, critical/Savage/reaction/grip/thrown/Ranged exclusions and sourced acquisition through Fighter/Paladin/Ranger. | Rules0.6.53, STYLE-1 automatic benefit approved; PC36/campaign17 and retained historical fixtures. [Evidence](GREAT-WEAPON-FIGHTING.md). |
| [FTR02](https://github.com/stdarg/OpenGoldBox/issues/86): Action Surge through level four | SRD 5.2.1 p. 48. Fixed Fighter level-two grant, one restricted extra action, one use per Short/Long Rest through level 4. | [Native](../tests/action_surge_tests.cpp), [combat controls](../tests/action_surge_view_tests.gd), actual 0.6.23 writer campaign/Dash fixtures. | Rules 0.6.24 / PC13 / combat 14 when a Surge-capable Fighter participates / spent resource SRD8; campaign 11 retained. Historical campaigns gain their justified fixed grant; old combat retains recorded access. Approved mouse/keyboard button, remaining uses and disabled states verified in English/Spanish; #86 complete. [Scope](RECOVERY-GUIDE.md#action-surge). |

Light extra attacks, Monk Martial Arts and optional feature-granted proficiency
remain their own issues; multiclass-entry proficiency is deferred (SCOPE-1). EQ02 adds the complete
catalog and Rapier/Hand Crossbow proficiency examples; it does not establish
complete Rogue or Monk support.

Validation for I01: rebuilt and passed the five native suites for party, save,
rules, character and content behavior. No Godot layout or control code changed;
equipment explanation checks exercise the shared rules output.

Validation for I02: rebuilt and passed the rules, party, save, status-effect and
advancement native suites. No Godot layout or control code changed. Death saves
and natural recovery outside combat are now completed by [F04 #31](https://github.com/stdarg/OpenGoldBox/issues/31);
the existing all-unconscious-party defeat policy remains unchanged.

Validation for I03: the rules, party, save, status-effect, advancement, character
and content native suites pass. The Godot GDExtension is rebuilt against the
updated shared character data. No UI layout or controls changed. Higher levels
and additional classes retain their separate advancement issues.

Validation for I04: advancement, save, character and party native suites pass;
game and demo Godot advancement checks pass with the installed original assets.
English/Spanish catalogs and the localization UI check pass. Existing dialogs
retain their layout and controls. The general feature/feat grant ledger is delivered in
[F01 #28](https://github.com/stdarg/OpenGoldBox/issues/28).

## Audit finding status

Status refers to the current implementation. The audit retains its original
commit-specific findings as historical evidence.

| Finding | Status | Primary work |
| --- | --- | --- |
| E1: Constitution/HP history | Fixed | [I03 #22](https://github.com/stdarg/OpenGoldBox/issues/22) |
| E2: initial death save | Fixed | [I02 #21](https://github.com/stdarg/OpenGoldBox/issues/21) |
| E3: stabilization counters | Fixed | [I02 #21](https://github.com/stdarg/OpenGoldBox/issues/21) |
| E4: bonus provenance | Fixed | [I04 #23](https://github.com/stdarg/OpenGoldBox/issues/23) |
| E5: Rogue/Monk weapon proficiency | Fixed for all 38 SRD weapons (Rapier: Rogue, not Monk) | [I01 #20](https://github.com/stdarg/OpenGoldBox/issues/20) |
| G1: complete class features/advancement | All twelve classes advance to level 15 ([LEVELS-2](SRD-DECISIONS.md#levels-2-2026-10-15-level-cap-15)) | [Level-four milestone #8](https://github.com/stdarg/OpenGoldBox/issues/8) and its class issues |
| G2: species/background grants | Complete: every species trait and background grant is implemented or decided (tools and languages DM-1, Darkvision LIGHT-1, Draconic Flight, Large Form, Stonecunning and the Gnome lineages SCOPE-2, Powerful Build CARRY-1, Drow DROW-1, starting packages START-1); the level-5 lineage spells, Dwarven Resilience against Poisoned and Breath Weapon with Extra Attack came with #185 | [Species #51](https://github.com/stdarg/OpenGoldBox/issues/51), [backgrounds #50](https://github.com/stdarg/OpenGoldBox/issues/50), [SPECIES](SPECIES.md) |
| G3: feat entitlements/choices | Complete: Alert, Magic Initiate, Savage Attacker, Skilled, Ability Score Improvement and the four Fighting Style feats (#74–#82); Grappler removed by SCOPE-2; Epic Boons come at level 19, beyond the level-15 cap (SCOPE-1) | [Feats #49](https://github.com/stdarg/OpenGoldBox/issues/49) |
| G4: spell access/learning/preparation | Delivered for every spellcasting class and grant route; spellbook copying not pursued ([SCOPE-1](SRD-DECISIONS.md#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)) | [F07 #36](https://github.com/stdarg/OpenGoldBox/issues/36) and class-specific integration |
| G5: spells/shared casting mechanics | Every spell through character level 4 is implemented ([inventory](SRD-CONTENT-REFERENCE.md#spell-inventory)), and every higher-level spell kept, Teleport last ([TELEPORT-1](SRD-DECISIONS.md#teleport-1-2026-10-29-teleport-to-a-maps-central-spot)) | [Spell inventory #165](https://github.com/stdarg/OpenGoldBox/issues/165) and named spell/mechanic issues |
| G6: full progression/multiclassing | Every class reaches level 15 (the cap); multiclassing delivered ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing), [advancement](ADVANCEMENT.md#multiclassing)) | [Higher levels #176](https://github.com/stdarg/OpenGoldBox/issues/176); multiclassing [#179](https://github.com/stdarg/OpenGoldBox/issues/179) |
| G7: rests/recharge | Complete: Short and Long Rests, the Hit Dice pool (spent automatically, AUTO-1), every class resource's Short or Long Rest recharge, Arcane Recovery and its kin (AR-1); Trance's shorter rest cut (SCOPE-2); interrupted rests simply end (SIMPLIFY-1); Relentless Rage's Short Rest reset came with #185 | [F03 #30](https://github.com/stdarg/OpenGoldBox/issues/30), [RECOVERY](RECOVERY-GUIDE.md#recovery) |
| G8: death/recovery outside combat | Fixed, including Help/Medicine #32 | [F04 #31](https://github.com/stdarg/OpenGoldBox/issues/31) |
| G9: equipment/properties | Complete: all 38 weapons and their properties, the eight masteries, all armor; melee is adjacent only (MELEE-1), ammunition unlimited (#57), mounted Lance and armor don/doff timing not pursued (SCOPE-1), starting packages START-1, components removed (CLASS-11); Loading's one shot per action came with #185 | [Equipment #48](https://github.com/stdarg/OpenGoldBox/issues/48), [Versatile I08 #27](https://github.com/stdarg/OpenGoldBox/issues/27) |
| G10: conditions/effects/creature state | Every SRD condition is modeled except Exhaustion, which nothing in the game gives ([MONSTER-3](SRD-DECISIONS.md#monster-3-2026-10-28-the-last-monster-abilities)); Deafened is cut ([DEAF-1](SRD-DECISIONS.md#deaf-1-2026-10-13-blindnessdeafness-without-deafness)) | [Conditions #35](https://github.com/stdarg/OpenGoldBox/issues/35), [damage #33](https://github.com/stdarg/OpenGoldBox/issues/33), multi-square footprints delivered ([#45](https://github.com/stdarg/OpenGoldBox/issues/45), [FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)); grappling and size-difference transit not planned ([SCOPE-2](SRD-DECISIONS.md#scope-2-2026-09-30-exploration-halves-and-marginal-features)) |
| G11: precise capability/documentation coverage | Reconciled at [final closure #185](https://github.com/stdarg/OpenGoldBox/issues/185): stale support claims in the docs and the game's own text corrected | [Final reconciliation](#final-reconciliation-185) |
| G12: turn/facing/transit policies | Fixed: attacks keep the rest of the turn, turning provokes nothing, allies can be crossed (the initial four decisions); size-difference transit not planned (SCOPE-2) | [I05 #24](https://github.com/stdarg/OpenGoldBox/issues/24), [I06 #25](https://github.com/stdarg/OpenGoldBox/issues/25), [I07 #26](https://github.com/stdarg/OpenGoldBox/issues/26) |

Each subsequent delivery adds a feature row with the SRD source, actual class/
level/options supported, code/tests, save version and any reviewed adaptation.
Do not mark a tracking issue complete solely because its first child works.

## Final reconciliation (#185)

On 2026-10-29 every audit finding (E1–E5, G1–G12), every species trait and
background grant, every class and subclass feature from level 1 to 15, every
feat and every spell the three inventories keep was checked against the code
and its tests. The [audit finding status](#audit-finding-status) table above
gives the result. What the check found missing was built (rules 0.6.260,
`OGCOMBAT 74`):

- **Loading:** a Loading weapon fires once per action, so Extra Attack's later
  attacks cannot fire a crossbow again; Action Surge's action, Haste's action
  and a Light Bonus Action can (`opengold_training_tests`).
- **Relentless Rage** resets on a Short Rest; the rest screen reports the full
  Short Rest return of Pact Magic slots and, from Font of Inspiration, Bardic
  Inspiration (`opengold_rest_resource_tests`).
- **Lineage spells at level 5:** Darkness, Hold Person or Ray of Enfeeblement
  for a Tiefling, Misty Step for a High Elf, each with its free cast
  (`opengold_species_tests`).
- **Dwarven Resilience** on saves against Poisoned, **Fey Ancestry** on spells'
  charms and the saves that end Dominate and Irresistible Dance, **Brave** on
  Fear and Eyebite's panic (`opengold_wizard_levels_tests`).
- **Breath Weapon** replaces one attack of an Attack action, leaving Extra
  Attack's others (`opengold_species_tests`).
- **Dark One's Own Luck** on ability checks: Athletics, Stealth,
  Investigation and the Dispel Magic check (`opengold_hide_tests`).
- **Improved Elemental Fury:** Potent Spellcasting's 300 more feet of cantrip
  range (`opengold_druid_levels_tests`).
- Tests for traits that had none: Freezing Sphere, Naturally Stealthy, Trance's
  sleep immunity, the Chthonic Tiefling's Chill Touch, the High Elf's Detect
  Magic and the Wood Elf's Longstrider, and a Short Rest's Rage and Focus.

The game's own text that still called species, background and class features
unimplemented was corrected, as were the stale claims in these docs.

The audit's other departures are recorded where the user asked for them: the
starting class's 13 minimum and unlimited rerolls
([CHARACTER-CREATION](CHARACTER-CREATION.md)), Confirm to advance with fixed
Hit Points ([ADVANCEMENT](ADVANCEMENT.md)), and a level-up that keeps spent
resources and wakes no one ([RECOVERY](RECOVERY-GUIDE.md#recovery)).

The last open choices were settled by
[CLOSE-1](SRD-DECISIONS.md#close-1-2026-10-29-the-last-srd-choices): Find
Steed, Faithful Steed and Gaze of Two Minds stay out; the High Elf changes its
cantrip after a Long Rest (`opengold_species_tests`); Shillelagh offers a
Force strike (`opengold_druid_tests`); the defeat when every party member is
down stays; `supported_features()` is gone from the rules interface; attacks
and healing take any creature, and above Normal the computer's creatures
target the weakest enemy, converging on it and finishing downed characters
on the two hardest levels
(`opengold_cleric_channel_tests`, `opengold_ai_policy_tests`).

SRD-derived rules use the attribution in
[NOTICE](../data/rules/srd-5.2.1/NOTICE.md); see the
[official SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

### Rogue level-two Cunning Action increment (#218)

Rogue ordinary advancement reaches level two (300 XP, fixed-average d8 HP,
source grant, preserved training/vitals). Bonus Action Dash/Disengage reuse the
shared movement and opportunity-attack lifecycle and have approved combat controls.
See [Cunning Action](CUNNING-ACTION.md) for acceptance evidence. Hide remains #219;
parent #113 and later Rogue advancement #116 remain open. Barbarian/Monk Unarmored
Defense was already present in character AC calculation and existing party tests;
no duplicate implementation was needed.

### Rogue Sneak Attack through level four (#112/#220/#221)

Rules0.6.52 connects sourced Sneak Attack to ordinary Rogue creation, advancement,
combat, reactions, rest and campaign reload through all four levels. Since
[AUTO-1](SRD-DECISIONS.md#auto-1-2026-09-30-automatic-choices-with-logging) it applies automatically to the first eligible hit each
turn and is logged; the earlier optional dialog is removed. Extra dice, criticals, ally and
roll-mode eligibility, signed damage/resistance and separate Savage rolls remain
SRD-owned. Recruited Rogues have explicit cases.
No campaign-format bump or combat-saving controls.

Verified integrated runtime: all78 checks (51native/tool,27Godot), main/demo
asset-backed advancement and exact native-save comparison, both-size rendered
combat/advancement checks,934-message localization validation. The full training
suite passed again after the final recruited/malformed-save test additions.
Commands and limits: [batch evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROGUE-ATTACKS.md#verified-implementation-and-remaining-work).
Mechanics and durable tests: [Sneak Attack](SNEAK-ATTACK.md).

### Rogue Steady Aim (#114)

Ordinary Rogue levels3/4 grant Steady Aim: a Bonus Action before any movement
this turn, Advantage on the next attack roll (consumed on hit or miss), and
Speed0 through turn end. Unused Advantage expires; opposing roll modifiers
cancel normally. Dash cannot restore movement; returning to the starting square
does not restore eligibility. No rest pool. Source/level, spent-budget and
pending-hit saves validate strictly; current and historical continuations pass.

Main and demo have approved Bonus Action dropdowns. All three commands—Dash,
Disengage and Aim—match independent native saved results under keyboard use;
spent budgets disable controls. Main EN/ES and demo EN render/input checks pass
at1120×800 and1920×1080. Demo neighbor controls and layout checks pass. Ordinary
advancement/rest/reload through4 and recruited routes use the same tested rules.
See [batch evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROGUE-ATTACKS.md#approved-demo-completion--2026-09-26).
Rules runtime7f3ab30; final demo completion runtime8ee62fe.
#116 remains open for full Rogue completion; Thief, Hide and mastery are not
claimed complete.

### Unconscious enemy transit (#222, bounded child of #44)

Existing zero-HP Unconscious creatures can be crossed by either side, with the
correct nonstacking Difficult Terrain cost and no occupied voluntary endpoints.
Search/execution share the occupancy model. Interrupted enemy overlap preserves
spent movement through recovery and reload. See [Unconscious transit](RECOVERY-GUIDE.md#unconscious-transit).
Tiny/size differences, large footprints, other Incapacitated sources and the Prone
consequence remain tracked by #44/#45/#35; this increment does not close them.

### Fighting Style routes (#78/#79/#80)

Rules0.6.53 implements Archery, Defense and Great Weapon Fighting through actual
Fighter starting/replacement and Paladin/Ranger level-two grants, plus independent
level-four feats. Defense is armor-only; shields alone do not grant its bonus.
Fighter replacement history remains separate from starting Training and feat
choices. Saves preserve source and acquisition level. Rules stay in the static SRD library.

[Packet and verification](FEATS-GUIDE.md#fighting-style-routes) records the final runtime
revision and commands. Main EN/ES and demo EN advancement controls pass at both
sizes; saved results match independent native advancement. Training and Review
Training exercise GWF; recruited routes, spent resources, wounds, rest and old
save continuations pass. #85/#140/#147 retain other styles, mastery and cantrip
alternatives. Whole Paladin/Ranger classes and later levels remain incomplete.

### Light attacks, Two-Weapon Fighting and Loading (#59/#81/#56)

Runtime/test commit `69771eb`, rules0.6.55, delivers the three original
requirements on `codex/srd-light-attacks`. All three issues are closed after push.
The [fixed packet](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/LIGHT-ATTACKS.md#integrated-implementation--rules0655) records
mechanics, scope, commands, compatibility and timings. Actual two-hand equipment
was delivered in`c539347`.

An Attack action qualifies a later Bonus Action attack with a different physical
Light weapon, including misses, thrown units and identical weapon types. Actual
held weapon selection supports ordinary attacks and eligible reactions. TWF is
available through Fighter starting/replacement choices, Paladin/Ranger level-two
choices and independent level-four feats, with provenance and nonrepeatability.
Its modifier applies once; negative modifiers, Savage, Sneak and critical damage
remain correct. Loading respects separate Action/Surge/Bonus Action transactions.
Saves retain selected identities and pending Light damage.

All78 integrated checks pass on fresh binaries (61.48s final run). Focused main
EN/ES + demoEN combat/advancement tests pass at both supported sizes, with exact
native combat-state and six campaign-save comparisons. Actual PC/recruited safe
recovery and rest/save paths are covered.960 localized messages validate. An
unchanged party test caught delayed initialization of non-thrown Light weapon
identities; initializing them at encounter creation fixed live/restored divergence.
Core gained no SRD calculations. No new issues, agents, ammunition tracking or
combat-save controls were added. Nick/mastery, level-five Extra Attack, other
styles and remaining class/spell requirements stay open under their existing scope.

### Ability Score Improvement conformance (#82)

Reconciled by test/build commit`c3a88b4` on`codex/srd-asi-conformance`; #82 closed.
The existing rules0.6.55 implementation was verified rather than duplicated.
[Acceptance, limits and evidence](FEATS-GUIDE.md#asi-conformance):252 allocation/class/ownership
cases, all-ability caps, all12 early-entitlement checks, exact provenance,
modifiers/saves/skills/combat effects, Constitution HP, wounds/resources, rests
and saved histories. Duplicate use of one entitlement is rejected; ASI remains
repeatable when further legal entitlements become available. The current1–4 band
provides one; unavailable class progression and later levels remain open.

The extended advancement suite passes. Existing controls pass for six classes,
mainEN/ES + demoEN at both sizes, and all18 saved UI results match native
advancement exactly. Production code/formats are unchanged from the78-check
Light batch baseline. The obsolete embedded single-page Wizard check is noted
as deferred test maintenance; current two-page checks pass. No broader Fighter,
class integration or higher-level completion is claimed.

### Weapon Mastery acquisition checkpoint (batch incomplete)

The feature-branch commit containing this entry implements the acquisition part
of [Weapon Mastery](FEATS-GUIDE.md#weapon-mastery): five starting class routes, all38 eligible
weapon kinds, Fighter4 additional selection, preset choices, pending historical
training, chosen-grant validation and conditional PC39 recipes. Rules remain in
`opengold_rules_srd5`; Core passes choice context and UI renders approved controls.
The branch rules identity is0.6.56; no main/release integration is claimed.

Fresh native regression51/51 passes (`/tmp/mastery-native-final.log`); mainEN/ES
and demoEN Training/Review Training/Fighter4 ASI controls pass at both sizes,
with five UI saves matching native expectations. Genuine0.6.55 campaign/combat
fixtures retain exact continuation.972 localized messages validate. The committed
acquisition tree is the tested revision; full batch verification is still due.

**No original issue closed:** eight combat properties and completed-Long-Rest
replacement transactions/UI remain outstanding. The pure replacement policy is
unit-tested, not yet a playable rest path. This entry is partial evidence, not a
claim that #60/#85 or the class issues are complete.

Weapon Mastery Long Rest checkpoint (commit containing this entry): five-class
PC/NPC replacement, one-use completed-rest windows, original source preservation,
level/rest history replay and conditional campaign18 are implemented. Interrupted,
ineligible and reserve members do not gain windows; applying or keeping a choice
preserves vitals, inventory and advancement.

Fresh native51/51 passes (4.03s). MainEN/ES and demoEN rest controls pass at both
sizes, including keyboard/Cancel, sequential members, spell-before-training and
pending-codec reload; the existing full rest-control suite also passes.976 messages
validate. See [packet evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#long-rest-implementation-evidence-wip).
Combat masteries remain unfinished. Saving pending choices is verified in the
codec, but an accessible Save button in the modal awaits MASTERY-7 approval.
No issue closure or completed full mastery implementation is claimed.

Weapon Mastery Sap/Vex checkpoint (commit containing this entry): chosen weapons
now apply sourced automatic combat effects, with next-roll consumption, exact
source-turn expiry, shared Advantage/Disadvantage, typed damage gating and
conditional FX6 persistence. Native coverage includes all applicable weapons,
PC/NPC physical/Light/thrown attacks, reactions, Surge, Sneak/Savage/Champion
continuation, bounds and legacy rejection. **51/51 native PASS**, mainEN/ES and
demoEN visible attack/log flows at both sizes pass;980 messages validate.
See [packet](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#sap-and-vex-combat-checkpoint) and
[tests](../tests/mastery_combat_checks.h). Six combat properties and pending
MASTERY-5/6/7 remain; #60/#85 are not closed. No added scope or new issues.


Weapon Mastery Nick checkpoint (commit containing this entry): chosen Nick kinds
now offer the approved physical-weapon selector and targeted extra attack, sharing
Light's once-per-turn allowance while preserving the Bonus Action. Current Attack
action timing, Surge, Two-Weapon Fighting, thrown items, Sneak/Savage/Vex/Champion
and combat continuation have native evidence. **51/51
native PASS**; mainEN/ES and demoEN Nick and neighboring Light UI/native checks
pass at both sizes;988 messages validate. See
[packet](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#nick-combat-checkpoint) and
[tests](../tests/nick_attack_checks.h). Three of eight properties are delivered;
Cleave/Graze/Push/Slow/Topple and MASTERY-5/6/7 remain. #60/#85 stay open.


Slow lifecycle checkpoint (commit containing this entry) supplies bounded sourced
Slow effects, stacking/expiry and shared movement/persistence consumers in SRD
rules0.6.58. **51/51 native PASS**,989 messages validate.
[Evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#slow-effect-lifecycle-checkpoint-combat-integration-incomplete).
This is partial rules support: the weapon-hit decision is not integrated and
Slow is not counted as a fourth playable property. No issue closure or new UI
verification is claimed. MASTERY-5/6/7 remain pending.

Weapon Mastery pending-save control (commit containing this entry): approved
MASTERY-7 Save game opens the existing campaign SaveSlots window and returns to
the same unapplied mastery selections after Cancel or saving. Reload retains
the entitlement and original grants; Apply then resolves it. Newly loaded town
views stay hidden while SaveSlots owns the exclusive window. MainEN/ES and
demoEN controls pass at1120×800/1920×1080; native grants/rest/save checks3/3 and
neighboring rest controls pass.989 localization messages validate.
[Evidence and commands](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#pending-mastery-save-control). MASTERY-5/6
are now approved but their combat implementation remains. No issue closed.

Graze checkpoint (commit containing this entry): both eligible weapons now offer
Use/Skip after a miss, retaining Action/Reaction costs and applying only the
attack ability modifier with the approved reduction/cap policy. Main/demo actual
controls and retained pending/reaction continuation work. All51 native checks,
mainEN/ES + demoEN at both sizes, neighboring Savage/Champion controls and993
localized messages pass. [Evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#graze-playable-checkpoint)
and [native tests](../tests/graze_checks.h). Four of eight mastery properties are
playable. Slow/Topple choices, Cleave, Push and simultaneous ordering remain;
#60/#85 are still open. No added issue or scope.

### Weapon Mastery integration complete (#60/#85)

The commit containing this record completes all eight mastery properties in the
[approved batch](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#frozen-batch), including creation/review,
Fighter's fourth kind at4, Long Rest replacement and retained-save continuation.
Slow/Topple/Cleave/Push now use actual hits and the approved optional controls;
simultaneous Champion movement preserves separate entitlements and interrupted
routes. All calculations and decisions stay in the static SRD library.
[Mechanics, commands and evidence](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#optional-hit-mastery-integration).

51/51 native checks pass; mainEN/ES and demoEN rendered controls
pass at1120×800/1920×1080;1005 localized messages validate. This completes #60 and
Fighter #85's level1–4 style/mastery scope, with all four SRD styles supplied by
this and the preceding style/Light deliveries. #140/#147/#111/#103 retain their
other original requirements; Barbarian progression and later-level requirements
through level 15 remain (multiclassing is deferred). No issue or feature scope was added. Source: [SRD Fighting
Style feats](https://www.dndbeyond.com/sources/dnd/br-2024/feats#FightingStyleFeats).

### Alert complete (#74)

Tested implementation **2320701**, pushed on`codex/srd-alert`; #74 closed
2026-09-26T16:39:33Z. GitHub GraphQL confirms141 open SRD issues. Criminal
characters from all12 creation/preset routes receive the fixed grant; existing
six level4 feat routes offer Alert without duplicate acquisition. Initiative
Proficiency and optional pre-turn swaps work through the approved main/demo
dialog, including multiple holders, incapacitation and exact pending saves.
Mechanics remain in the static SRD library.

51/51 native tests pass in9.06s after affected rebuilds. MainEN/ES and demoEN
keyboard/mouse checks pass at1120×800/1920×1080; creation, Fighter advancement
with native save comparison and adjacent Savage/Champion controls pass.1014
localized messages validate. [Scope, mechanics, commands and timing](FEATS-GUIDE.md#alert),
[native evidence](../tests/alert_checks.h), [rendered controls](../tests/alert_view_tests.gd).
One original requirement closed in approximately26 minutes after approval;
this excludes preflight and approval wait. No new issue or scope was added.
Human's independent extra Origin-feat source remains#71; background equipment
and other class progression remain their original issues. Main stays375f58f;
branch delivery is not a merge or release claim.

### Skilled complete (#77)

Tested implementation on `srd-skilled`, branched from `main` at 066be00. Skilled
is offered at every supported level-four feat entitlement and grants three
proficiencies chosen from the whole catalog: 18 skills and 37 tool variants, the
latter completed here with Disguise Kit, Forgery Kit, Navigator's Tools and
Poisoner's Kit. Entries the character already holds are not offered, so an
already-known pick fails the membership check instead of adding a second grant.
Picks become ordinary `skill:`/`tool:` grants sourced to `feat:skilled`, which is
why check effects need no new query: a pick supplies the proficiency bonus, a
skill and tool pair reports `tool_advantage`, and proficiency cannot stack
because the query tests presence. Expertise is unchanged. [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells) later
removed tool proficiencies; Skilled now offers the 18 skills only.

Rules 0.6.62. Skilled adds no combat state. Repeatable: Skilled joins ASI as exempt from the non-repeatable feat set,
with duplicate use of one entitlement still rejected. Only one level-four
entitlement exists, so a second acquisition is unreachable and none was invented.

Control SKILLED-1 as approved: a Skilled Training page inside the existing
700×670 window, reusing the (24,70) 652×475 scroll area, one prefixed checkbox
list with a shared `Selected: n/3`, and the existing Back/Cancel/Next-Confirm
positions. `advancement_spell_page_` became a three-state page enum, because a
Wizard taking Skilled needs choices → Skilled → spells and a flag cannot express
it; Back is now visible on any page after the first rather than only a Wizard's
spell page.

50/50 native tests pass after affected rebuilds. New `--skilled` acceptance covers
options and provenance, real check effects, nine rejections, PC41 persistence and
canonical reload, and the frozen 0.6.61 saves migrating with no invented Skilled
acquisition. `skilled_view_tests.gd` passes for all six progression classes in
main EN/ES and demo EN at 1120×800/1920×1080, covering the catalog offered once
each, the count and three-pick limit, the Confirm gate, Back preserving picks,
switching feat discarding them, Cancel and window close committing nothing, and
keyboard commitment through every page. `asi_view_tests.gd` passes for all six
classes, so the page refactor broke no existing flow. 1026 localized messages
validate; every touched file was already in the formatter's layout.

[Scope, mechanics, commands and timing](FEATS-GUIDE.md#skilled),
[native evidence](../tests/skilled_checks.h),
[rendered controls](../tests/skilled_view_tests.gd).

Two view defects were found by running the real UI and are fixed here. Next was
unreachable because the preview validated picks the player could not yet make;
it now previews an unreached page with a valid stand-in, as the Wizard spell page
already did. Page state did not follow the feat dropdown, so selecting Skilled
left Confirm reading "Confirm". A third defect was **pre-existing on main**, not
introduced by this work: `advancement_changed` read `Spell{i}` for every catalog
entry while only four checkboxes exist, so the Cleric's five spell options
requested a missing `Spell4` and aborted every Cleric level-up. Verified by
restoring the old bound and watching `asi_view_tests.gd` fail for the Cleric on
that exact node, then pass with the bound restored to the four controls actually
built. #84 starting equipment, #89 other Fighter 4 acceptance, #97/#165 spellbooks
and missing spells, and #98/#101 Wizard work remain their original issues.
Human's independent extra Origin-feat source remains #71.

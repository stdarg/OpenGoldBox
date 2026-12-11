# Species

The species traits a party member gets from SRD 5.2.1 pp. 83-86, as the game
plays them. [SRD-DECISIONS](SRD-DECISIONS.md) records the traits that were cut
(Elf Trance's shorter rest, Goliath Large Form, Dragonborn Draconic Flight,
Dwarf Stonecunning, the Forest and Rock Gnome lineages, Tiefling Thaumaturgy and
High Elf Prestidigitation). Trance's other half stays: magic cannot put an Elf
to sleep. Darkvision has no effect, since the game has no dark places
([LIGHT-1](SRD-DECISIONS.md#light-1-2026-10-26-no-dark-areas)).

## Choices at creation

The race page lists each species' choices under its description. Each starts
on its first option, so a new character is always complete.

| Species | Choice | Options |
| --- | --- | --- |
| Elf | Elven Lineage | High Elf, Wood Elf (no Drow: [DROW-1](SRD-DECISIONS.md#drow-1-2026-10-14-no-drow-lineage-for-now)) |
| Elf | Keen Senses | Insight, Perception or Survival, less a background skill |
| Elf, Tiefling | Spellcasting ability | Intelligence, Wisdom or Charisma |
| High Elf | Cantrip | any Wizard cantrip in the game |
| Tiefling | Fiendish Legacy | Abyssal, Chthonic, Infernal |
| Tiefling, Human | Size | Medium or Small |
| Dragonborn | Draconic Ancestry | the ten dragons |
| Goliath | Giant Ancestry | Cloud, Fire, Frost, Hill, Stone, Storm |
| Human | Skillful | any skill the background does not give |
| Human | Versatile | an Origin feat the background does not give: Skilled (three skills checked below it, apart from the background's and Skillful's), Alert, Magic Initiate (Cleric, Druid or Wizard; spells on the spell page) or Savage Attacker |

The class's skill list then leaves out the skills these choices took
([SKILL-1](SRD-DECISIONS.md#skill-1-2026-10-14-no-repeated-skill-picks)). A new
background that gives one of Skilled's skills takes it away, and the creator
refills the choice with the first skill left.

A sheet stores each choice as a grant (`lineage:`, `legacy:`, `size:`,
`skill:`, `dragon:`, `giant:`, `spellcasting_ability:`, `cantrip:`).

- **Small:** a Small Tiefling or Human is Small for the rules that ask.
- **Wood Elf:** Speed 35 feet; Longstrider at level 3.
- **Resistances:** the Fiendish Legacy's (Poison, Necrotic or Fire) and the
  Draconic Ancestry's damage type.

## Lineage spells

An Elf's or Tiefling's lineage spells use the chosen spellcasting ability and
are always prepared. The cantrip comes at level 1 (a Tiefling's from its legacy,
the High Elf's chosen Wizard cantrip); the level-1 spell comes at level 3 and
is cast once per Long Rest without a slot (a Tiefling's Hellish Rebuke, Ray of
Sickness or False Life; a High Elf's Detect Magic; a Wood Elf's Longstrider).
A High Elf may change its Wizard cantrip after a Long Rest, in the rest
window ([CLOSE-1](SRD-DECISIONS.md#close-1-2026-10-29-the-last-srd-choices)).
The level-2 spell comes at level 5 the same way: an Infernal Tiefling's
Darkness, an Abyssal one's Hold Person, a Chthonic one's Ray of Enfeeblement,
a High Elf's Misty Step (a Wood Elf's Pass without Trace is cut, DM-3). A class
with slots may also cast them with a slot. The rest window shows the free cast as "Lineage: {spell}".

## Breath Weapon

A Dragonborn replaces the Attack action's attack with a 15-foot Cone or a
30-foot Line 5 feet wide, chosen each time (`breath_weapon_cone`,
`breath_weapon_line`). Each creature in the area makes a Dexterity save against
8 + Constitution modifier + Proficiency Bonus and takes 1d10 damage of the
ancestry's type, or half on a success. It deals 2d10 from level 5 and 3d10
from level 11. With Extra Attack the breath replaces one of the attacks, and
the others are still made; only one attack of each Attack action can be a
breath (#185).

Uses equal the Proficiency Bonus (2 through level 4) and return with a Long
Rest. The spent count is a lasting effect (`trait_uses`), cleared by a Long
Rest like the Orc's Relentless Endurance; the rest window and the combat
resources show "Breath Weapon" with the uses left.

In combat, A cycles to "Breath Weapon (cone)" or "Breath Weapon (line)";
Space or a click starts aiming it, as for an area spell.

## Giant Ancestry

A Goliath's boon has as many uses as the Proficiency Bonus (2 through level
4), back after a Long Rest; the rest window and combat resources show it under
the boon's name. Each use is asked about with the React and Decline buttons,
like Hellish Rebuke, except Cloud's Jaunt.

- **Cloud's Jaunt:** a Bonus Action. A cycles to "Cloud's Jaunt"; it is aimed
  like Misty Step, at an unoccupied square within 30 feet in sight. It is not a
  spell, so it does not end hiding, Invisibility or Sanctuary.
- **Fire's Burn, Frost's Chill, Hill's Tumble:** after the Goliath's attack
  roll hits a creature and damages it without dropping it, React adds 1d10
  Fire damage, or 1d6 Cold damage and Speed 10 feet lower until the start of
  the Goliath's next turn, or knocks a Large or smaller creature Prone (not
  asked when it already is). A Critical Hit doubles the boon's die. A spell
  with several attack rolls, such as Scorching Ray, asks once.
- **Stone's Endurance:** when any damage is about to reach the Goliath, React
  lessens it by 1d12 + Constitution modifier.
- **Storm's Thunder:** when a creature within 60 feet damages the Goliath,
  React deals it 1d8 Thunder damage ([Reactions to damage](REACTIONS.md)).

The Quick-play AI uses each boon at its first chance.

## Powerful Build

A Goliath counts as one size larger for its carrying capacity: Strength times
30 pounds instead of 15 ([CARRY-1](SRD-DECISIONS.md#carry-1-2026-11-05-carrying-capacity-by-weight);
[carrying capacity](CAMPAIGN-GUIDE.md#party-carrying-capacity)). The character sheet lists it
with the other species traits.

## Saves against conditions

Dwarven Resilience gives Advantage on the saves against Poisoned: Stinking
Cloud, Contagion and its repeated saves, Eyebite's sickness and a Rogue's
Cunning Strike poison with its repeated saves. Fey Ancestry gives Advantage on
the saves against Charmed: Podol Plaza's buccaneer's Enthralling Panache,
monsters' charms, Charm Person and the other charming spells, Hypnotic Pattern,
and the saves that end Dominate and Irresistible Dance. Brave gives Advantage
on the saves against Frightened: Intimidating Presence (the first and the
repeated ones), Fear and Eyebite's panic. A new save against one of those
conditions must check the trait.

## Naturally Stealthy

A Halfling may [Hide](HIDE.md) when the only thing between it and an enemy is
a creature at least one size larger.

## Resourceful

A Human gains Heroic Inspiration on finishing a Long Rest (a new character has
none yet). It is used without asking on the first failed attack roll, saving
throw or ability check a reroll could save: the d20 is rolled again and the
new roll stands ([HEROIC-1](SRD-DECISIONS.md#heroic-1-2026-10-14-heroic-inspiration-without-asking)).
The rest window and combat resources show it.

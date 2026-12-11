# AI lab

For the shared local installation layout, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`
in the shell before launching. The tool uses the game's folder finder; an explicit
Pool of Radiance folder can also be supplied as documented below. See
[local game locations](../../docs/CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

Replays real campaign fights through the game's own combat and computer play, so
a change to the computer's play can be measured in seconds. It is a command-line
research tool: the game never uses it. See the [guide](README.md#ai-lab).

```bash
dev_tools/ai_lab/run.sh --party-of 0026 --min-foes 4 --seeds 16
```

The first run builds the lab and makes its scenario pack from your original files,
found as the game finds them (`OPENGOLD_GAME_DIR` names a folder to look in
first). `--new-pack` makes the pack again.

<a id="ai-lab"></a>
## Usage and workflow

`opengold_ai_lab` replays real campaign fights through the game's own combat and
policy, so a change to the computer's play can be measured in seconds. It answers
two questions: do the difficulty levels get harder in order, and does a change to
[`opengold/ai_tuning.h`](../../src/OpenGold.Core/include/opengold/ai_tuning.h) help?

The lab lives in [`dev_tools/ai_lab`](.) and is a command-line program. Its
script builds an optimised copy in `build/ai-lab`, since a debug build is many times
slower, and passes on what it is given:

```
dev_tools/ai_lab/run.sh --list
dev_tools/ai_lab/run.sh --party-of 0026 --min-foes 4 --seeds 16
```


<a id="ai-lab-the-scenario-pack"></a>
### The scenario pack

The expedition test plays the campaign's route and can keep every fight it meets:
the party as it stood, and the enemies as the game built them, gear included. The
script's first run does this, from Pool of Radiance's files found as the game finds
them (`OPENGOLD_GAME_DIR` names a folder to look in first). It takes about
a minute and a half.

A pack comes from your original game files, so it is never committed. Replaying one
does not need them. Make a new pack with `run.sh --new-pack` when the route, the
monsters or the party's gear change, or when a replay reports that a party save no
longer loads.


<a id="ai-lab-replay"></a>
### Replay

`--party-of` matters: the route's party grows too strong for most fights to tell
anything, so give every fight an earlier party. Running the lab with no options
lists them all. Some common runs:

| Question | Options |
|---|---|
| Do monsters get harder in order? | `--party-of 0026 --min-foes 4 --seeds 16` |
| Does a Quick party play best at the top level? | `--party easy,normal,hard,nightmare,infernal --monsters normal --base normal:normal` plus the above |
| How do six bandit captains do on this field? | `--fights 0026 --enemies 'bandit-captain*6' --seeds 100` |
| One kind of fight only | `--only lizardfolk --by-fight` |

A run with `--every 2 --seeds 4`, 2,200 games, takes about a minute on 10 threads and
is enough to see a large effect. The whole of the first run takes several minutes;
replaying the route itself took 10 minutes for 160 fights.


<a id="ai-lab-reading-the-results"></a>
### Reading the results

The first table gives each pairing's win rate, the party's Hit Points left, and
members down and dead at the end. **Do not judge by Hit Points left alone**: it once
made the top levels look easy when they were killing far more characters.

The second table plays the same fights with the same dice against one pairing, so
luck largely cancels. The `±` is one standard error: a difference under about
twice that may be noise.

A **stall** is a fight no one finished within 4,000 commands. There should be none
(MORALE-2); one means a change broke something.


<a id="ai-lab-accuracy"></a>
### Accuracy

The fights run through the game's own combat, computer play and difficulty rules;
only the choice of fights and the tables are the lab's. To keep it honest,
`opengold_expedition_tests` replays every twentieth fight of the route through the
lab with the route's dice at Normal, and fails unless it comes out the same: the
same commands, winner, Hit Points left, members down and members dead.


<a id="ai-lab-limits"></a>
### Limits

- Each level replays the fight as the game would stage it for that party and level
  (DIFF-2): the band sized at the default encounter challenge, and the monsters'
  Hit Points, attack bonus, morale and items set by the level, with Easy's safety
  net. Only monster abilities a level switches off are not replayed.
- Party members play with Quick magic on, and go looking for enemies out of sight
  (`Searching::party`), as the game's own checks do.
- Each fight starts from the party's save, so it does not measure a whole campaign:
  `opengold_campaign_sim` ([Campaign-arc simulator](README.md#docs-campaign-sim)) does that.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#ai-lab).

## Consolidated topics

- [Campaign-arc simulator](#docs-campaign-sim)


<a id="docs-campaign-sim"></a>
## Campaign-arc simulator

`opengold_campaign_sim` estimates how often a party gets through the Slums and
then Kuto's Well. Each run is one seed: a level-one party from the curated
character pool, in its class starting kits, plays a fixed arc of twenty-two
fights and two arrow volleys and gains levels as it earns experience. Both sides use the automated
demo policy (`choose_demo_command`).

```sh
build/opengold_campaign_sim /path/to/POOLRAD 50 user-data/campaign-sim [PARTY]
```

Arguments: the original game directory, runs per party (default 20), the
output directory (default `user-data/campaign-sim`) and optionally one party
name.

<a id="docs-campaign-sim-the-arc"></a>
### The arc

Fights, in order: street kobolds, the four-orc search event, street goblins,
street orcs, guild kobolds, street goblins, guild goblins, street orcs, guild
orcs, street goblins, guild orcs, guild orcs. Roaming groups follow the
original ECL2:20 mix from the party's strength (as
`tools/encounter_balance.cpp` documents it). Then the Slums' set encounters, each
in its own room: the hobgoblins arguing over gold (5 hobgoblins), the monster
leaders (an ogre, 2 gnolls, 2 hobgoblin leaders) and the trolls and ogres (2
ogres, 4 trolls). As in the original, a downed troll stays down once the fight
is won, and during it gets back up 3d6 rounds after it fell unless Acid or Fire
hit it, or later if someone stands on it.

Kuto's Well follows (its fights on `GEO8:29` and `GEO8:32`): plaza gnolls,
the sickly kobolds (2 kobolds, 4 leaders), plaza kobolds, the well's kobolds
(6 and 3 leaders), the lizardman patrol (a lizardfolk and 4 giant lizards),
plaza lizardmen, the catacombs' volley of 4 arrows and the dim archer's 1,
then Norris the Gray's band (Norris, 5 lizardfolk, 9 kobold leaders). Roaming
groups follow ECL8:29's table at `0xAFA2`: gnolls at a third of the party's
strength, kobolds at half with three kobold leaders, lizardmen at a quarter.
Arrows are the campaign's `DAMAGE` attacks (+4, 1d6 piercing on a random
conscious member); a volley that leaves nobody standing is a defeat. Every encounter, the four-orc
search included, is fitted to the XP budget at the default encounter challenge
and to one creature per living member, as the campaign session does. Each living member gains the original encounter's
experience, less a creature's share for each monster that got away.

Monsters check morale as in the game ([MORALE-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-morale-1-2026-10-09-monster-morale-as-the-original-game-had-it)),
with each fight's morale from its script: the four-orc search 99, the arguing
hobgoblins 75, the monster leaders 80, the trolls and ogres 75, the sickly
kobolds 25, the well's kobolds 67, the lizardman patrol 75 and Norris's band 70.
A roaming group's morale depends in the scripts on how the meeting opened; the
simulator uses the neutral opening: in the Slums 50 (55 with leaders, 65 with a
bugbear: ECL2:20 at `0x9D40`, `0xB1BF` and `0xB1E9`), at Kuto's Well ECL8:29's
table at `0xAFB1` (gnolls 75, kobolds 50, lizardmen 90). No creature here has
a morale of its own; their Intelligence comes from their records (lizardfolk
and giant lizards 3, so they fight on when outpaced rather than surrender).

Measured with 50 runs per party (2026-10-09), morale changed success little
(within two runs either way; 8 defeats in 750 runs, against 10 without) and
lowered deaths: six Fighters went from 60% to 72% flawless, six Rogues from 48%
to 64%, six Monks from 70% to 76%. Most broken monsters surrender, about 20 a
run, since a party nearly always has someone faster; parties as slow as their
foes see them run instead (six Rogues: 3 escape a run, none surrender). Simulated
parties never flee: with so few defeats, fleeing would change nothing measurable.

Re-measured with 20 runs per party (2026-10-10): 1 defeat in 300 runs (six
Wizards, at the trolls). Before then the simulator stopped on the `casters`
party: a creature that surrendered as its turn began, just after a member
dropped on its own turn, stayed on the field until the next command, and an
attack on it crashed when a reaction to that attack was answered.

Re-measured with 20 runs per party (2026-10-11, rules 0.6.155, a downed troll
getting up after 3d6 rounds with all its Hit Points): 3 defeats in 320 runs,
all six Warlocks' (street orcs, plaza lizardmen and, new, the trolls and ogres).
Every other party succeeded every time. Flawless runs: classic 90%, martial
85%, casters 100%, no-fire 65% (0.35 deaths a run), six Fighters 90%, six
Rangers 95%, six Warlocks 75%, six Wizards 90%, the other classes 100%. Under
rules 0.6.154 the same seeds gave the same figures but for martial's deaths
(0.20 a run, against 0.15) and one Warlock defeat fewer. Six Fighters with no
Fire or Acid clear the arc as often as six with them, losing more members on
the way (0.35 deaths a run against 0.15).

Re-measured with 50 runs per party (2026-10-11, rules 0.6.155, with fights
starting where the original engine placed each side, PLACE-1): 6 defeats in
800 runs, all six Warlocks' (88% success): two at the trolls and ogres and one
each at the four orcs, the street orcs, the guild orcs and the plaza
lizardmen; two of these left no one dead. Every other party succeeded every
time. Flawless runs: classic 88%, martial 94%, casters 98%, no-fire 76% (0.24
deaths a run), six Fighters 92%, six Monks 98%, six Rangers 96%, six Rogues
94%, six Warlocks 78% (0.30 deaths a run), six Wizards 88%, the other classes
100%. Every fight here starts in contact (distance 0), so six Warlocks, who
fight mostly with Eldritch Blast, begin each fight beside their foes.

Martial parties' remaining deaths (2026-10-09) were neither the fight areas nor
their gear: shields taken off for bows preceded only 4 of 27 Fighter and
Barbarian deaths, and the troll arena is won at every width. Three in four
deaths came from rolling out the dying's death saves when a fight was won.
Bandaging them instead, as the original game did, raised the flawless rate of
six Fighters from 72% to 94%, six Monks from 76% to 96%, six Rogues from 64% to
92% and six Wizards from 68% to 94%, with success unchanged.

Monsters' real gear and shields (2026-11-02, 20 runs a party, 320 runs): the
simulator now stages monsters through the game's own function, with the weapons
and shields of `data/monsters`. Against stat-block weapons, real gear, and real
gear with a shield taken off for a bow, 304 of 320 runs completed each time, and
deaths a run were 0.006, 0.022 and 0.013. No effect shows, but this arc is too easy
to show one: 13 of 16 parties complete every run, ending near level 8.

Six Druids completed 25% of those runs, stalling with no deaths. The computer chose
Moonbeam, could not aim it at a square out of sight, gave it up and chose it again
without end; a Breath Weapon did the same. It now aims Moonbeam only where it can,
and does not choose again a spell it gave up that turn. Six Druids complete 100%
(20 runs, 2026-11-02).

Each member sets out with its class kit (a Torch included) and 2 Oil and 2
Alchemist's Fire, as if bought at New Phlan's general store; the simulator does
not track gold. The `no-fire` party is the exception: it carries no Torch, Oil,
Acid or Alchemist's Fire.

After a victory, dying members are bandaged (as in the game) and the Stable
regain a Hit Point over four hours. Members level up with the default choices, with
spells the policy uses well (Moonbeam, Spiritual Weapon, Hex, Healing Word and
so on) swapped in where the rules accept them. The party takes a Short Rest
when anyone is below half Hit Points and a Long Rest every third fight, when
still below half, or when fewer than half of the party's spell slots are left
(as a player would rest before going on; without it six Bards reached the
trolls with no slots and succeeded 28% of the time, with it 100%); rests are
never interrupted. A defeat ends the run; dead
members stay dead.

<a id="docs-campaign-sim-troll-arena"></a>
### Troll arena

`opengold_campaign_sim --troll-arena GAME_DIR [RUNS [OUT_DIR [PARTY]]]` plays
only the Slums' trolls-and-ogres fight (2 ogres and 4 trolls, fitted as the
campaign fits it, with its script's morale of 75) for each party at level four, rested, in open areas 1, 2, 4,
8 and 16 squares wide (ogres in front of trolls in a one-square corridor) and in
the trolls' own room in the Slums. Each party fights with four loadouts: the
starting kit (with its torch and bow), and 2 Oil, 2 Alchemist's Fire, or both,
per member. It prints win rates and writes `arena.csv`.

Measured with 20 runs per party and area (2026-10-11, rules 0.6.155, a downed
troll getting up after 3d6 rounds): every party wins at least 90% in every area
with every loadout. The `no-fire` party wins 90% to 100%. Without Alchemist's
Fire, six Bards win 95% in the open areas, six Fighters 95% in the areas 4 or
more squares wide and in the trolls' own room, six Rogues 90% and six Wizards
95% in that room. Every party carrying Alchemist's Fire wins every time.

<a id="docs-campaign-sim-parties"></a>
### Parties

`classic` (two fighters, cleric, rogue, wizard, paladin), `martial`, `casters`,
`no-fire` (six Fighters in their class kit without its Torch, carrying no Fire
or Acid, as the play-test's created Fighters; in the troll arena it plays only
the kit loadout) and `six-<class>` for each class.

<a id="docs-campaign-sim-output"></a>
### Output

- `runs.csv`: one row per run: outcome (`complete`, `defeated` or `stalled`),
  fights won, the fight lost, deaths and the classes that died, rests taken,
  final levels, and the monsters that escaped and that surrendered.
- `summary.csv`: per party: the share of runs that cleared the Slums, success
  rate (the whole arc), flawless rate (complete with no
  deaths), average fights won, deaths and level, and average monsters escaped
  and surrendered.
- `usage.csv`: how often each class chose each command, to check the policy
  uses the class features.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/CAMPAIGN-SIM.md).

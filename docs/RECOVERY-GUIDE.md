# Recovery, resources and combat state

[Documentation index](../README.md#documentation)

SRD recovery, vitality, status effects and action-resource integration. Original-rule campaigns use [their own rules](CAMPAIGN-GUIDE.md#docs-original-rules). Historical codec versions identify when a feature was introduced; current save support is defined by [save versions and migration](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration). Superseded sleep, dropped-gear and rest-resumption delivery instructions are retained only in the historical records.

## Contents

- [Campaign recovery services](#recovery)
- [Rest resources](#rest-resources)
- [Status effects](#status-effects)
- [Temporary Hit Points](#temporary-hp)
- [Movement through unconscious creatures](#unconscious-transit)
- [Action Surge](#action-surge)


<a id="recovery"></a>
## Campaign recovery services

<a id="recovery-supported-behavior"></a>
### Supported behavior

- In combat, an unstable member at 0 HP makes one death save on turn entry,
  including the initial initiative slot. A natural 20 restores 1 HP and permits
  that turn; becoming Stable clears both death-save counters. Combat checkpoint
  restoration adds no roll, and campaign handoff preserves stabilization and
  spent resources. Stable status now records its one rolled recovery delay;
  combat time counts it down and restores 1 HP. [Recovery clocks](RECOVERY-GUIDE.md#docs-recovery-clocks)
  also survive healing, damage and save/load. A won fight bandages whoever is
  still dying, as the original game did; outside combat a dying member rolls
  its remaining death saves at once as soon as campaign time passes
  ([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
  Campaign time advances Stable recovery for active members and reserves,
  interleaved with lasting effects; repeated combat snapshots cannot apply
  elapsed time twice.
- The original four-orc Slums fight grants **300 XP per living active member**
  on its first victory, an explicitly authored conversion. Its reward key is
  `por:ECL2:20:search1:orcs:v1`; restarting it or using a different seed cannot
  award it again. This amount is a conversion policy, not decoded original XP or a
  general monster-XP calculation. Dead and reserve members receive no award.
- Every class uses [manual advancement](FEATS-GUIDE.md#docs-advancement) to level 15, the game's
  cap ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)). XP
  enables a small arrow beside the name; Confirm applies one level, while
  Cancel changes nothing. Fixed-average HP, feats, spells, class features,
  Constitution changes and new resource capacity apply together. Existing
  expenditure is preserved; advancement does not wake or revive a character.
- A Long Rest checks each active member at its start: at least 1 HP, alive and
  at least 16 hours since the previous completion. Eligible members recover HP,
  spent Hit Dice and supported resources after eight hours; ineligible/reserve
  members gain no rest benefits. Time, effects and mortality advance once for
  the whole roster.
  If nobody is eligible, the request changes nothing. Removal/rejoin preserves
  individual timers. Short Rest transactions recharge each class resource the
  SRD restores on a Short Rest (one Second Wind, Rage, Channel Divinity or Wild
  Shape use; all of Action Surge, Focus, Adrenaline Rush, Pact Magic slots,
  Relentless Rage's DC and, from Font of Inspiration, Bardic Inspiration) and
  offer Heal with Hit Dice after the hour, with persistent tickets and
  immediate resource/RNG commits. A rest completes in one step or is interrupted
  and grants nothing; it never unequips gear. See [rest support](RECOVERY-GUIDE.md#rest-resources)
  for the APIs, persistence and effect handling.


<a id="recovery-original-campaign-mappings"></a>
### Original campaign mappings

**Camp [C]** runs ECL entry 2 before any recovery. It sets the area's camp
profile: `6DD2` is the check interval and `6DD3` the chance. `6DD3=255` denies rest.
Otherwise the rest is checked in five-minute steps, as the original engine does:
each step counts toward the interval, and on reaching it the count restarts and
d100 at or below the chance interrupts the rest. The count carries over between
rests and is saved with the campaign. The d100 uses the campaign's saved script
random state, so a reload repeats the same outcomes. A rest with no interruption
completes as usual: a Short Rest takes one hour, a Long Rest eight hours, for
eligible members.

An interrupted rest advances time to the interrupting step, grants no rest
benefits and runs entry 3. There is nothing to resume, and mortality and effect
timers still advance. When the exploration event finishes, the text window says
"The rest was interrupted. Rest again to recover."
Supported profiles:

- `0/0`, or a zero interval or chance: the rest is never interrupted.
- New Phlan's city watch, `1/100` or `1/101`: the first step always interrupts,
  five minutes in. Choose **GO** to leave peacefully; **STAY** fights the
  watch ([fights in New Phlan](CAMPAIGN-GUIDE.md#phlan-fights-in-new-phlan)), after which
  the city's temples and shops refuse the party.
- A Slums street, `24/24`: a 24% check every two hours. A Long Rest has four
  checks and is interrupted about two times in three (1 − 0.76⁴); a Short Rest
  (12 steps) reaches a check only every second rest. Entry 3 starts an original
  roaming encounter. Its menu (Fight, Wait, Flee, Advance, Parley) and surprise
  behave as for roaming encounters, and the text window adds "Your camp is
  attacked!" Combat starts with every member resting, so each conscious member
  wakes up Prone ([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
  After a victory, the party returns to exploration and can rest again.

Every other profile follows the same steps. A failure in the camp event rolls back
the party, time, the step count and the script random state.

<a id="recovery-rewards"></a>
#### Rewards

Each reward the game grants is claimed once, by a stable identifier in the
campaign's claimed rewards or by the original script's own flag, so revisiting,
restarting an encounter or re-entering its script cannot grant it again:

| Reward | Source | What it grants | Once by |
| --- | --- | --- | --- |
| The four orcs in the Slums | `ECL2:20`, search 1 | 300 XP per living active member (authored) and the orcs' original money and items | `por:ECL2:20:search1:orcs:v1` and `:loot` |
| Any other won fight | the area's script | each creature's XP from its stat block (authored) and its original money and items | `por:ECL<bank>:<script>:roaming:<n>` and `:loot` |
| Ohlo's potion | `ECL2:20` TREASURE at `0xA390` | the original's treasure ([Original quests](CAMPAIGN-GUIDE.md#docs-quests-reward)) | `por:ECL2:20:treasure:a390:v1` |
| City Hall's Podol Plaza commission | `ECL3:8`, flag table at `0x4AA6`, slot 10 at `0x9EC2` | 250 gp and 200 pp (original) | the script sets `0x4AB0` to 255 ([audit](PROJECT-REFERENCE.md#docs-audits-podol-plaza)) |

XP for fights is OpenGoldBox's SRD conversion; money, items and the City Hall
payment are the original's decoded values.

<a id="recovery-camp-interruption-evidence"></a>
#### Camp interruption evidence

The Slums pre-camp entry (`ECL2.DAX` record 20, entry 2 at `0x9a0e`, from
`opengold_scripts --inspect`) chooses the profile:

| Condition | Profile |
| --- | --- |
| `4A0B == 255` (`0x9a0e`) | `24/24` (`0x9a3c`) |
| `4ABB >= 254` (`0x9a19`) | `0/0` (`0x9a2f`) |
| `6E82 == 0` (`0x9a24`) | `24/24` |
| otherwise | `0/0` |

- `6E82` is the party cell's event number, `C04F & 127` (`0x996b`, `0x9987`).
  The search entry dispatches on it (`ON GOTO` at `0x99c9`). Plain streets are
  0, so camping on them is checked; special-event cells, such as event 21 around
  `(8,5)` and the Old Rope Guild's 17 and 18, are safe.
- `4A0B` is area-local, cleared on entering the Slums (`4A00..4A1F`). The
  fortune teller sets it to 251 when visited (`0xa642`) and to 255 when murdered
  (`0xa74f`, "THE GODS HAVE NOTED YOUR ACTIONS"). While it is 255, every Slums
  camp is checked, even after the Slums are cleared.
- `4ABB` counts completed Slums events. The subroutine at `0xb69c` adds one
  per call and saturates at 254 from 25 (`0xb6b5`), the "Slums cleared" state.
  It is called after fixed events finish, for example the four orcs' fight
  (`0x9e73`) and Ohlo's reward (`0xa3b2`).

The interruption entry (entry 3, `0x9a49`) saves 200 to `4A1F`, 0 to `6DCB` and
the party strength to `9808`, then jumps to `0x9b68`. That is the roaming-encounter
selection the search entry uses (`0x9b2a`–`0x9b67` roll for it first): it
picks kobolds, goblins or orcs scaled by party strength (`0x9b8a`), rolls
surprise (`0x9c01`) and offers the encounter menu or a surprised combat.

The step loop follows the Gold Box engine's resting routine as reconstructed in
Simeon Pilgrim's [coab](https://github.com/simeonpilgrim/coab) (`9dc46f1`,
`engine/ovr021.cs` `resting()`, from line 516). Each five-minute step increments
`gbl.rest_incounter_count`; on reaching `rest_incounter_period` it resets the count
and interrupts when `roll_dice(100, 1) <= rest_incounter_percentage` ("Your repose
is suddenly interrupted!"). The count is a global, not area memory, so it
carries over between rests; coab resets it only when a game starts or loads
(`engine/seg001.cs` lines 268 and 362). It also resets the profile when an area's
script loads (`engine/ovr008.cs`). coab targets *Curse of the Azure Bonds*, so its
field offsets (`Area2.cs`, `0x5a4`/`0x5a6`) are not PoR addresses. `6DD2` and
`6DD3` are matched to the two fields by role: the pre-camp entry sets them, and
New Phlan's `1/100` profile interrupts after exactly one step.

See [Pool of Radiance Deviations](POOL-OF-RADIANCE-DEVIATIONS.md#exploration-party-and-money)
for how the interruption counter and rolls behave after a reload.

The original inn's **PROGRAM 9** request follows its own pre-camp subroutine and
payment dialogue. A safe, eligible request completes a long rest; when no one
may benefit from another Long Rest within a day (SRD 5.2.1), the night still
passes, eight hours without its benefits, as the original's inn always let the
party stay (since 2026-10-25). The script
collects one platinum piece from the party purse, for the chosen member, and
[makes change](CAMPAIGN-GUIDE.md#phlan-coin-payments) from gold and silver when needed.
Failed services restore the event checkpoint, including any payment.

The training halls' **PROGRAM 0** request (`ECL3:11` at `0xA049`) opens the
hall's services ([training halls](RECOVERY-GUIDE.md#docs-training-hall)). Under the SRD rules
these are sessions of experience and skill lessons paid from the party's gold,
and a hall never raises a level; members advance from the roster. **Cancel** asks the hall's question
again, and **NO** then continues the hall's script; a
fault after a purchase restores the event checkpoint, purchase included.
**PROGRAM 8** appears once, after Tyranthraxus falls in Valjevo Castle's inner
tower (`ECL5:7` at `0xA82A`), where the original shows its victory and lets the
party go on playing. OpenGoldBox does the same: no one is healed, as in the
original, the closing words are shown, and the script goes on,
back to the civilized city ([Valjevo Castle audit](PROJECT-REFERENCE.md#docs-audits-valjevo-castle)).

The original temple **COMBAT** request with `6DE2=1` opens the temple's **Heal
list** ([TEMPLE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services)): its services with their prices, and **Leave**.
Choosing a service lists the active members it would help; choosing a member
shows the price to confirm with **Pay** or **Back**. Each service casts an SRD
5.2.1 spell with an authored Wisdom +3 temple caster, paid from the party's coins,
any of them with change: the Cures heal (Cure Light Wounds is Cure Wounds, **2d8 + 3**, for
100 gp), the others end blindness, disease, poison, curses or petrification, and
Raise Dead and, on Easy and Normal, Resurrection bring a member back. Prices
come from `data/shops`. Dice are deterministic and campaign-owned; the rules
module applies each spell without refilling slots or Second Wind.

Unaffordable, unneeded, reserve and stale-ticket requests do not charge or
change HP, resources or RNG. The party may buy several services; **Leave**
clears `6DE2` and resumes the waiting original script. A later unsupported instruction rolls back the
entire event, including healing, payment and RNG.

Campaign minutes are authoritative for recovery. ECL minute/hour/day fields are
synchronized from a noon, day-one starting point, using a bounded 30-day-month,
12-month calendar. Successful forward steps advance the game's step time (a
minute, ten in search mode, as every original, unless the Options screen sets
another); a full combat
round advances six seconds. Milliseconds within a minute and precise rest
completion offsets survive saves, so timing is retained across encounters.
Turning, looking, blocked steps and menus consume no time. Lasting effects
advance during movement, combat, waits and rests; see [status effects](RECOVERY-GUIDE.md#status-effects). General
campaign scheduling remains open; script treasure money follows [Original quests](CAMPAIGN-GUIDE.md#docs-quests-reward).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#recovery).

<a id="rest-resources"></a>
## Rest resources

<a id="rest-resources-cast--use-in-camp"></a>
### Cast / Use in camp

[CLASS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-3-2026-10-05-holy-water-and-casting-outside-combat):
healing outside combat happens in the Camp dialog (C), before a rest starts.

- Select the member who acts in the list; the **Cast / Use** row then offers its
  Lay On Hands (while its pool lasts) and its prepared healing spells (Cure
  Wounds, Healing Word, and their level-two forms while slots last; Goodberry,
  up to 10 HP; Prayer of Healing, which heals several members and hides the
  target list). Choose the
  member to heal in the second list and press **Use**. The result line shows
  the Hit Points restored. Members with nothing to use show no row.
- A wounded living member must be chosen, including one at 0 Hit Points. Lay On
  Hands restores what is missing, up to the pool, and spends only that; a spell
  spends its slot and heals its dice plus the spellcasting modifier. Spells need
  no free hand. A character in untrained armor cannot cast.
- The row shares its place with Arcane Recovery, which appears only during a
  Short Rest; Cast / Use appears only before one. Detect Magic, Identify,
  Revivify and other outside-combat spells also appear in this row.
- Rules: `RulesModule::camp_actions` and `use_camp_action`; Core:
  `CampaignParty::camp_actions` and the atomic `use_camp_action`. Verified by
  `opengold_camp_action_tests` and the Cast / Use stage of `opengold_godot_rest`.


<a id="rest-resources-current-behavior-simplify-1-2026-09-30"></a>
### Current behavior (SIMPLIFY-1, 2026-09-30)

- A rest completes in one step: `CampaignParty::rest(kind)` captures the eligible
  members, advances the rest's time once and grants its benefits. There is no
  rest activity, sleep/light/exertion accounting, partial Short Rest credit,
  extra hour per interruption or resumption.
- An encounter or event that interrupts a rest simply interrupts it: nothing is
  granted and the party rests again. Time advances to the interruption: five
  minutes for New Phlan's city watch, a two-hour check on a Slums street
  ([camp profiles](RECOVERY-GUIDE.md#recovery-original-campaign-mappings)). The exploration text
  says "The rest was interrupted. Rest again to recover." Camp restrictions and
  the paid inn Long Rest are unchanged.
- Resting never puts anyone to sleep and never unequips or drops gear. A
  character resting when an encounter interrupts its rest starts that combat
  awake and Prone (`Participant::resting`); see
  [Recovery clocks](RECOVERY-GUIDE.md#docs-recovery-clocks) for death saves after combat.
- The rest dialog has no Resume Long Rest or End Rest; it offers Start, then
  Heal with Hit Dice and Finish after a Short Rest.
- The campaign save stores no rest activity and no detached (ground) items. It
  stores the camp interruption step count.
- Evidence: `alternate_rules_boundary`, `campaign_services`,
  `watch_interruption_and_rollback`, `safe_camp_profile`, `slums_street_profile`,
  `camp_interruptions_survive_reload` and `failed_interruption_rolls_back` in
  `opengold_campaign_rest_tests`, the Slums camp ambush in
  `opengold_expedition_tests`, the
  rest-never-unequips check in `opengold_champion_tests`, and the Long Rest step
  of the Godot rest check.


<a id="rest-resources-architecture-and-api"></a>
### Architecture and API

`RulesModule::recovery_info` reads die size, remaining/maximum dice, vitality
eligibility and named supported resource pools. Each pool reports its capacity,
remaining uses and Short Rest recharge amount. `can_rest` checks vitality only;
activity and cooldown checks belong to the campaign.

`recover_short_rest` applies recharge after the caller establishes completed-rest
eligibility. The rules module's `spend_hit_die` commits one die and returns its
roll, Constitution modifier, actual healing and remaining dice. These resource operations do not
independently authorize resting or spending at any time. `recover` remains the
Long Rest resource operation.

The statically linked SRD module owns arithmetic, capacities, validation and codecs,
plus rest timing and completion benefits.
Its rest transitions use engine-independent values; Core applies the outcomes
and owns campaign membership, tickets, clocks and save transactions. Core and Godot
consume typed queries and preserve the opaque continuation, without interpreting
SRD resource strings. The C++20/RAII and Godot GDExtension boundaries are unchanged.


<a id="rest-resources-campaign-transactions"></a>
### Campaign transactions

`CampaignParty::rest_info(kind)` returns each active member's recovery resources,
eligibility denial and precise remaining cooldown. Dead/zero-HP members are
ineligible. Reserves are absent. Eligibility is captured at the start: becoming
eligible during another member's rest does not grant benefits retrospectively.

`rest(kind)` requires the host to establish a safe location and interruption
profile. It stages elapsed time, effect recovery rolls and individual benefits
in one owned state copy. All roster effects advance once; only eligible active
members receive recharge and Long Rest completion timestamps. No eligible member
means no elapsed time or other changes. The existing `rest()` wrapper selects
Long Rest. Removal/rejoin and save/load preserve each member's cooldown.

A successful Short Rest creates a `ShortRestSession` at the completed hour, with
eligible member IDs and a session/revision ticket.
`CampaignParty::heal_with_hit_dice(ticket, member)` spends that member's dice
one at a time until full HP or out of dice, commits every roll, healing and
expenditure at once, returns each roll and increments the revision. It rejects,
changing nothing, when no die can heal (full HP or none left); a die whose
healing is blocked stops the loop. Repeated callbacks with the previous ticket
reject. The window stays open for the other eligible members and for rest
choices such as Arcane Recovery. `finish_short_rest(ticket)` closes the window,
including with zero dice spent, without reverting healing, dice, recharge or time.

The rest dialog offers **Heal with Hit Dice** for the selected member while
healing is possible, and lists every die rolled with its healing and the dice
remaining (Q30's **Spend 1 Hit Die** is superseded).

Ordinary party mutations and town events are barred while spending is pending;
selection and save/load are allowed. Positive elapsed time or a successful combat
handoff closes the window. Failed time updates or combat initialization preserve
it. Further rests require finishing the current window. Trusted native checkpoint
restoration remains available for load and campaign event rollback; the spending
flow never uses it for cancellation.

`RolfTourSession::camp(kind)` runs original ECL entry 2 for both kinds. Forbidden
camping grants nothing. An interruption (New Phlan's city watch, a Slums
street or any other area's profile) advances time to the interrupting step and
runs entry 3, granting no recovery or spending session. Safe camp
completes the requested kind. Camp [C] offers the approved Short/Long Rest picker; the original paid inn PROGRAM 9 still requests Long
Rest. Failed inn continuations restore the entire event, including payment,
resources, cooldowns, time and RNG. See [recovery mappings](RECOVERY-GUIDE.md#recovery).

A rest has no persistent activity: the camp and inn services call the one-step
`rest(kind)`, and an interruption advances only its own time and grants nothing
([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#rest-resources).

<a id="status-effects"></a>
## Status effects

<a id="status-effects-one-model-for-pcs-npcs-and-monsters"></a>
### One model for PCs, NPCs and monsters

All combat actors own `detail::EffectState` by value. Its vector owns individual
applications, and its increasing counter assigns IDs local to that creature.
Each application stores:

- its ID/application order and effect-definition kind;
- the originating encounter scope, caster ID and caster name;
- the save DC fixed at application time;
- remaining duration and time until the next recovery check, in milliseconds.

The target is the owner of the collection. Sources are provenance IDs, with no
owned or borrowed actor pointers. An effect survives the source actor leaving or
dying. The definition supplies the condition and recovery behavior; instances
carry parameters and timing. Adding another kind requires explicit rules and
validation. No arbitrary executable expressions are loaded from saves.

`status_effects.h/.cpp` owns dice-mode resolution, save arithmetic, the shared
class saving-throw proficiency table, effect lifecycle and bounded effect codec.
Character sheets and created combat profiles use the same proficiency table.
Curated monsters have explicit six-ability save bonuses in `combat.rules`.
Original creature bytes remain unchanged. Authored legacy/synthetic content
without a `saves` row retains zero bonuses.

Base statistics stay unchanged when effects are applied or removed. Queries
derive sight and attack modifiers from current effects. Blind attackers have
disadvantage; attacks against blinded targets have advantage. Opposing sources
cancel, and repeated sources never add extra d20s. Blinded creatures cannot
perform opportunity attacks or cast spells requiring sight (such as
Blindness, Magic Missile and Healing Word). Fire Bolt, Scorching Ray and weapon
attacks remain available against known creatures with a clear path, subject to
disadvantage. Touch-range Cure Wounds remains usable.

Dodge imposes attack disadvantage only when its user can see the attacker.
Adjacent enemies impose ranged-attack disadvantage only when they can see the
attacker. Multiple blindness applications each retain their own duration and
recovery check, while their shared condition contributes only once. Removing
one application leaves remaining applications effective.


<a id="status-effects-time-recovery-and-campaign-handoff"></a>
### Time, recovery and campaign handoff

Time advances through accepted gameplay, independently of display frames:

- A complete combat round is exactly 6,000 ms. Fixed initiative slots partition
  that interval using integer boundaries, including dead and unconscious slots.
  Differences between successive boundaries sum to exactly 6,000 for any actor
  count. A finishing combat action completes its current slot.
- Recovery checks occur at target turn ends. Imported campaign effects retain
  their duration and align their next check with the new target initiative.
  Combat checkpoint restore preserves the exact existing check schedule.
- A successful forward exploration step advances a minute, ten in search
  mode, as every original does (explore.pas, MovePartyForward3D), unless the
  Options screen sets another time for the game
  ([First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)). Turning, looking,
  blocked steps, menus, drawing, saving and loading advance no time.
- Existing waits and rests advance their specified game time. Outside combat,
  recovery checks continue every six seconds until success or expiration.

The effect scheduler finds the next expiration/recovery boundary across all
subjects. Simultaneous events use entity ID then application order. Expiration
takes precedence over a recovery roll at the same instant. This makes one large
time advance equivalent to many smaller advances, including identical RNG use.
Dead creatures consume no recovery rolls; their effects still expire.

Combat exclusively updates participating actors. `CampaignParty` receives their
rules-owned `VitalState` and advances the campaign clock by the newly observed
combat time. It advances reserve members' effects separately. Reapplying the
same snapshot advances no time. Effect updates, clock updates and RNG changes
are prepared in an owned candidate before replacing live campaign state.


<a id="status-effects-persistence-and-boundaries"></a>
### Persistence and boundaries

- **OGCOMBAT 77** checkpoints contain source scope,
  elapsed time and each actor's effect collection. The checkpoint byte limit is
  4 MiB; each creature supports at most 128 simultaneous applications. A full
  collection offers no further Blindness command.
- Rules-owned **SRD13** continuation embeds the structured **FX9** effect codec.
  Effect counters remain saved after expiration.
- FX9 ends with a single Prone flag. The natural-sleep flag and sleeping
  combatants were removed by
  [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation):
  a character whose rest an encounter interrupts starts awake and Prone, and
  Prone does not outlast combat.
- **OPENGOLD-CAMPAIGN 64** stores sub-minute time, precise rest-completion offsets
  and the next encounter scope. Versions 59–63 migrate; version 64 loads directly.
  The rules module must match, but a rules-version or content-hash change alone
  does not reject a campaign. See [save compatibility](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
- Campaign saves and PC44 profiles store acquired feature/feat provenance and
  choices, separately from spent resources and timed effects.
- They also store training choices and sources alongside effects, wounds and
  resources; see [training support](FEATS-GUIDE.md#docs-training).
- SRD13 combines spent Hit Dice with the existing resources and FX9 effect state.
  The combat checkpoint retains remaining dice through turns and campaign handoff.
  See [rest resources](RECOVERY-GUIDE.md#rest-resources).
- PCs and recruited NPCs carry effects through campaign handoff, reserve status,
  healing, advancement, saves and subsequent encounters. Current encounter-only
  monsters retain effects for their encounter and its checkpoints.
- Campaign saves remain restricted to existing idle boundaries. This increment
  does not introduce mid-combat campaign saving or persistent world monsters.

Godot displays rules-produced condition labels in the existing combat roster and
uses offered commands for targeting. The Blindness button uses the same styles,
keyboard focus and targeting interaction as existing spells. Save rolls and
recovery messages appear in the existing log. The character sheet's persistent
state summary also reports blindness carried out of combat.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#status-effects).

<a id="temporary-hp"></a>
## Temporary Hit Points

<a id="temporary-hp-adrenaline-rush-and-controls"></a>
### Adrenaline Rush and controls

The sourced level-one Orc trait grants uses equal to proficiency bonus (two to
five at the supported levels 1–15). It spends one use and a Bonus Action, performs
Dash using the actor's actual Speed, and grants Temporary HP equal to proficiency
bonus. Ordinary Action Dash can also be used, for three movement allowances.
Movement still provokes opportunity attacks. Short and Long Rests restore all
uses. Training, advancement and new encounters preserve expenditure; advancement
adds only any newly gained capacity. Curated original-game Orc monsters do not
silently acquire the player-species trait.

Adrenaline Rush is visibly labeled beside Dash beneath the existing turn
controls, with remaining/capacity counts, keyboard focus and an explanatory
tooltip. The older action grid remains hidden. A first pool applies immediately.
An existing pool opens a centered window showing both amounts and sources, with
Keep current and Use new buttons. Neither is automatically submitted. The grant's
use and Bonus Action remain spent while other commands and movement wait. A
smaller new pool is a valid choice. Stale command tickets cannot duplicate the
grant or decision. Automated combat adjudicates its own choice by retaining the
larger pool; the player's interface always asks.

Ordinary HP is green at full health, yellow when wounded above 20%, and red at
20% or below (including zero). Separate Temporary HP is green on character sheets
and the combat roster. HP hints identify Constitution, Dwarven Toughness and the
Temporary HP source where applicable. Missing ordinary HP is identified as such: historical attacks and script HP
losses have not been individually recorded, so hints do not invent their cause.
An unrelated condition such as Blinded is not described as an HP penalty.


<a id="temporary-hp-rules-and-caller-contract"></a>
### Rules and caller contract

Temporary HP is a separate nonnegative amount with a bounded source identifier.
It may exceed maximum HP. A granting feature establishes entitlement, spends
its action/resources and obtains an explicit keep-current or use-new decision.
`grant_temporary_hit_points` commits that decision atomically; it never adds the
two amounts or automatically chooses the larger one. Keeping requires an
existing pool, and a new grant must be positive and have a valid source. The
shared operation grants no species, spell or class entitlement by itself.

Typed damage adjustments, resistance, vulnerability and immunity resolve first.
The resulting damage consumes Temporary HP before ordinary HP; any remainder
uses the existing unconsciousness and massive-damage transitions. Depletion
clears the exhausted source. Healing, Hit Dice, temple services, advancement and
training completion preserve the pool. An original script's absolute HP
assignment changes actual HP and bypasses the damage buffer.

Temporary HP does not heal, stabilize or wake a creature. Absorbing HP loss does
not mean that no damage was taken: at zero HP, positive resolved damage still
ends Stable and causes one death-save failure, or two for a Critical Hit. Damage
at zero HP reaching the HP maximum still causes death. Damage reduced to zero
by defenses has none of these consequences. Concentration checks likewise use
damage taken, not just the ordinary HP lost ([concentration](SPELLCASTING-GUIDE.md#docs-concentration)).

The default pool lasts until depleted or until its recipient completes a Long
Rest. Waiting eight hours, a Short Rest or another member's Long Rest does not
expire it. Existing campaign rest eligibility determines which active members
complete the rest; reserves and ineligible members retain their pools. Features
with a specific overriding lifetime must implement that lifetime when added.


<a id="temporary-hp-persistence-and-architecture"></a>
### Persistence and architecture

In **OGCOMBAT 77**, in addition to the sourced
pool, actor rows retain Adrenaline Rush uses and whether its movement allowance
was used this turn. A final section stores the optional unresolved offer. Restore
validates entitlement, amount/source, spent costs, movement capacity, conscious
recipient and absence of a competing opportunity queue before committing.
**PC44** requires the fixed sourced Orc grant.
**SRD13** records uses with existing resources, pool, Hit Dice, mortality clocks
and effects. Orc use counts survive reloads.
Malformed counters, source IDs, pending offers and trailing fields reject before
replacing live state.

The source and amount are available through `RecoveryInfo` and `CombatantView`.
The shared life-cycle value type owns the pool; no ownership uses raw pointers,
and Core/Godot do not decode the SRD resource string. Rules remain C++20 and
independent of Godot. No new runtime or framework is introduced. Godot controls display rules-owned
queries; Core and presentation never parse SRD13 themselves.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#temporary-hp).

<a id="unconscious-transit"></a>
## Movement through unconscious creatures

<a id="unconscious-transit-behavior"></a>
### Behavior

Both sides can cross living Unconscious enemies. Entering their square costs
ten feet on the current grid; underlying Difficult Terrain does not add a second
surcharge. Allies retain ordinary ground costs. Conscious enemies still block,
corpses retain existing treatment, and no creature's occupied square becomes a
voluntary destination. Existing mouse/keyboard targeting and movement previews
consume the corrected legal destinations without a new control layout.

The value-owned movement snapshot carries occupancy and incapacitation. It
uses the strongest restriction if creatures overlap: a conscious enemy blocks,
an Unconscious enemy imposes Difficult Terrain, and an ally adds no surcharge.
The same step calculation drives search, execution and saved-route validation.

Other conscious enemies can interrupt a crossing with an opportunity attack.
The paid prefix stays paid. If the mover falls unconscious in the occupied
square, its involuntary position persists through healing, death/recovery and
exit. The shared-space helper now recognizes opposing sides, and the existing
involuntary-overlap marker is cleared when a creature leaves or dies.


<a id="unconscious-transit-gear-and-posture-simplify-1-2026-09-30"></a>
### Gear and posture (SIMPLIFY-1, 2026-09-30)

Under [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)
an Unconscious character keeps its held weapon and shield: nothing drops to the
ground, its armor class is unchanged and there is no Pick up action. It still
lies Prone and is Incapacitated for transit as above. Prone does not outlast
combat: when a fight is won everyone stands. `downed_keeps_gear` in
`opengold_posture_tests` covers an actual knockout.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#unconscious-transit).

<a id="action-surge"></a>
## Action Surge

<a id="action-surge-rules"></a>
### Rules

Rules 0.6.24 grants `feature:action_surge`, sourced to `class:fighter` at level
2, through ordinary advancement. It has one use through level 15, the level
cap (the SRD's second use comes at 17), restored by both Short and Long
Rests. Other classes and level-one Fighters gain no use.

Activation is available on the Fighter's turn and spends its use immediately.
It adds one non-Magic action without consuming the ordinary action, Bonus Action,
Reaction or movement. It can precede or follow the ordinary action. The separate
allowance expires at the end of that turn, with no refund if unused. Non-Magic
actions spend this allowance first, preserving the ordinary action for Magic.
Magic never spends the restricted allowance. Activation consumes no dice or time.
Pending reactions, Temporary HP decisions and Savage Attacker choices resolve
before activation or another action.

The current non-Magic actions include attacks, Dash, Dodge and Disengage. Every
extra attack rolls independently; an extra Dash adds the normal Speed to movement.
Two Dashes and an Orc's separate Adrenaline Rush can provide four times Speed.
Savage Attacker retains its once-per-turn limit across both actions. Spending
either attack can pause for its existing damage-choice dialog while retaining
an unspent action. The first use does not refresh any other resource.


<a id="action-surge-persistence-and-architecture"></a>
### Persistence and architecture

`ActionBudget` is a rules-owned value with separate ordinary and restricted
allowances. Core and Godot continue to consume legal commands, display snapshots
and named recovery pools; no new runtime or ownership mechanism is introduced.

PC44 validates the class grant. OGCOMBAT 77 stores remaining uses, activation
this turn and the unspent extra allowance. SRD13 vital continuation stores spent
uses alongside existing slots, Second Wind, Hit Dice, mortality clocks,
Temporary HP, Orc uses and effects.

A Fighter acquires the fixed feature when its recorded advancement reaches
level 2. Expenditure
survives training, advancement, healing, elapsed time and campaign handoff.
Player saving follows [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat. Internal combat checkpoints are
for deterministic continuation and tests.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#action-surge).

## Consolidated topics

- [Creature equipment](#docs-creature-equipment)
- [Typed damage and defenses](#docs-damage)
- [Reactions to damage](#docs-reactions)
- [Death saves and recovery clocks](#docs-recovery-clocks)
- [SRD delivery and verification ledger](#docs-srd-coverage)
- [Training halls](#docs-training-hall)


<a id="docs-creature-equipment"></a>
## Creature equipment

Rules sometimes need to know what a monster carries. Heat Metal, for one, targets
only a creature wearing metal armor
([#231](https://github.com/stdarg/OpenGoldBox/issues/231)). Player characters are
judged from their actual equipment; monsters from `equipment` rows in
[combat.rules](../data/rules/srd-5.2.1/combat.rules), next to their stat lines:

```
equipment slums-orc-leader metal_armor MON2CHA.DAX:5 chain_mail
```

The row names the combat creature, the fact (`metal_armor`: Medium or Heavy
armor other than Hide, the rule Heat Metal uses), the original record it comes
from and the armor. A creature without a row wears no metal armor. The loader
rejects a row for an unknown creature, an unknown fact, a repeated creature or
missing or extra fields. Only facts are stored; no original data is copied.

<a id="docs-creature-equipment-deriving-the-rows"></a>
### Deriving the rows

The facts come from the armor each creature's original record readies, which
is also the armor its authored stat line assumes (a leader is its base stat
block wearing that armor). `opengold_creatures` prints the rows from the
player's install for review:

```sh
build/opengold_creatures /path/to/POOLRAD --equipment
```

It converts each record's readied armor with the game's own item conversion
(ignoring magic bonuses) and prints a row when that armor is metal, or a
comment otherwise:

| Creature | Record | Armor | Metal |
| --- | --- | --- | --- |
| slums-kobold | MON2CHA.DAX:0 | none | no |
| slums-kobold-leader, -sword | MON2CHA.DAX:1, 11 | studded leather | no |
| slums-goblin | MON2CHA.DAX:2 | studded leather | no |
| slums-goblin-leader | MON2CHA.DAX:3 | scale mail | yes |
| slums-orc | MON2CHA.DAX:4 | none | no |
| slums-orc-leader, -archer | MON2CHA.DAX:5 | chain mail | yes |
| slums-bugbear | MON2CHA.DAX:63 | none | no |
| slums-hobgoblin | MON2CHA.DAX:6, 7 | none | no |
| ogre | MON2CHA.DAX:8 | none | no |
| troll | MON2CHA.DAX:31 | none | no |
| gnoll-warrior | MON2CHA.DAX:73 | none | no |
| slums-magic-user | MON2CHA.DAX:94 | none | no |

The training profiles (bandit, vanguard, scout, adept, healer) have no original
record and no rows. Encounter art is a tie-breaker only where a record and its
art disagree; none do yet.

<a id="docs-creature-equipment-held-weapons"></a>
### Held weapons

Weapons come from the Combat Sprite Catalog's export, not from rows: a creature
drawn at a humanoid height hits with the weapon it holds there, original or
added in the catalog ([#274](https://github.com/stdarg/OpenGoldBox/issues/274),
[data/monsters](../dev_tools/combat_sprite_catalog/README.md#data-monsters-readme)). The game hands the rules module
its melee and ranged weapons as item keys on the participant, and the weapon's
dice, damage type and enchantment replace the stat line's while its bonuses
stay ([MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CREATURE-EQUIPMENT.md).

<a id="docs-damage"></a>
## Typed damage and defenses

[F05 #33](https://github.com/stdarg/OpenGoldBox/issues/33) supplies typed damage,
resistance, vulnerability and immunity, including the Poison resistance part of
Dwarven Resilience. It uses the existing C++20 rules module, value containers and
Godot combat log/Modifiers dialog. There are no new controls or layout choices.

Authority: [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
damage and defenses pp. 16–17, Dwarf p. 84, weapons p. 91, Magic Missile p. 146.

<a id="docs-damage-resolution"></a>
### Resolution

`damage.h/.cpp` defines all thirteen damage types and a pure resolver. A damage
instance may contain several types. Callers first apply damage-roll bonuses,
penalties, critical dice and save multipliers. The resolver combines components
of each type, halves resistant damage with rounding down, doubles vulnerable
damage and prevents immune damage. Matching type-specific and all-type sources
apply once each; neither resistance nor vulnerability stacks. Resistance and
vulnerability both apply rather than canceling the rounding step. The SRD's
28 minus 5 example resolves to 23, then 11, then 22.

Amounts are nonnegative and checked for overflow. Zero damage remains zero:
it cannot wake or destabilize a creature, add death failures or cause massive
damage. HP/death transitions use the resolved amount through the shared life
cycle. Resolution consumes no RNG and does not replenish actions or resources.

All currently supported weapons carry their SRD damage type. Unarmed strikes
are Bludgeoning. Curated creature attacks have explicit authored damage-type
rows. Fire Bolt and each Scorching Ray attack deal Fire; each Magic Missile dart
deals Force. Darts resolve resistance separately before their results are summed,
retaining the existing per-dart dice and simultaneous HP application: each foe
takes all its darts as one hit, so a foe dropped by the first dart takes no
separate later hit. Darts split among foes follow
[SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays).
Existing attack rolls, critical dice, Savage Attacker and spent turn resources
are preserved. When defenses change an amount, the existing combat log shows
the type and before/after values, localized in English and Spanish.

<a id="docs-damage-dwarves-and-content"></a>
### Dwarves and content

Every created or reconstructed Dwarf receives
`trait:dwarven_resilience`, source `species:dwarf`, acquisition level 1. The
existing racial explanation lists Poison resistance, and combat uses it for any
class. Dwarven Toughness continues independently. This did not complete the
Poisoned-condition saving-throw advantage, Darkvision or Stonecunning (#66/#35,
since closed: the Advantage came later, Stonecunning was cut by SCOPE-2 and
Darkvision has no dark places to act on). Other species' choices and
resistances were their own issues.

Creature content can declare:

```text
damage_types creature_key melee_type ranged_type
affinity creature_key source_id resistance|vulnerability|immunity damage_type|all
```

Types are lowercase rules IDs. Rows require an existing creature; duplicate type
rows, duplicate source IDs, unknown types/kinds, missing fields and trailing data
reject. A creature has at most 128 affinity sources. Several distinct sources may
grant the same defense without multiplying it. Older authored packs without a
type row retain the Bludgeoning default; the installed pack supplies explicit
rows for every current profile. No original AD&D numbers imply a new SRD defense.
Original script HP assignments remain explicit state assignments, not inferred
Poison damage or an invented hazard conversion.

<a id="docs-damage-saves"></a>
### Saves

**PC44** recipes require the sourced Dwarf resistance. Records must contain it;
missing, forged or wrongly sourced grants reject. A save loads identically on
the next pass.

<a id="docs-damage-verification"></a>
### Verification

`opengold_damage_tests` checks independent SRD arithmetic, all damage types,
overlap, mixed instances, separate-instance rounding, malformed data and overflow.
It runs actual Poison melee attacks against newly created Dwarves in all twelve
classes, compares them with Human damage, and checks action expenditure, RNG,
checkpoint continuation and stale-command rejection. An independent weapon table
checks all 26 supported damaging weapons against an immune target; Fire Bolt,
Scorching Ray and Magic Missile exercise the same live path. Training and
advancement are covered.
The game `--party-check` now creates a Dwarf, verifies the existing Modifiers
explanation, and continues through shopping, combat, advancement and recovery.

Temporary HP and replacement choices came with F05b #34; see [Temporary HP](RECOVERY-GUIDE.md#temporary-hp). This increment
adds no new player spell entitlement, creature catalog encounter or UI action.

Delivery checks: both native Godot libraries built; all 16 selected native suites
and all six Godot control/ownership checks passed. The game Dwarf route and the
existing demo party route passed with the current pack, as did the localization
UI check and all 574 English/Spanish catalog entries. The game party route still
reports the previously observed eight ObjectDB instances at shutdown; the
dedicated node ownership check passes. This increment does not claim to repair
that existing integration-route cleanup warning.

<a id="docs-damage-dwarven-toughness-source-display"></a>
### Dwarven Toughness source display

[#210](https://github.com/stdarg/OpenGoldBox/issues/210) corrects the racial section
of the character sheet after leveling. It now shows the attained contribution
(+1 through +4 maximum HP), using the same translated message as combat HP
sources. The former level-one-only explanation could remain visible even when
the underlying maximum HP already included the later species bonuses.
Authority: [SRD 5.2.1 p. 84](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=84).

This is a presentation correction: HP arithmetic, wounds, resources, grants and
save formats are unchanged. Reconstructing existing saved advancement choices
also reconstructs the corrected explanation. Advancement tests verify all twelve
classes at creation, Fighter/Cleric/Wizard levels 1–4, independent HP totals,
Constitution increases, wounded/unconscious characters and campaign reloads.
Other classes' advancement came later. Dwarf tracker #66 is closed; see
above for Darkvision, Stonecunning and Poisoned-save Advantage.

Validation for #210: rebuilt advancement, character and save tests pass; the
Godot advancement check now advances a Dwarf Wizard, verifies the actual Modifiers
text contains +4, and reloads the campaign to verify the same dialog text.
English/Spanish localization validates 743 messages. Existing control placement
and styling are unchanged.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DAMAGE.md).

<a id="docs-reactions"></a>
## Reactions to damage

Hellish Rebuke (Warlocks and Infernal Tieflings), Stone's Endurance and
Storm's Thunder (Goliaths) answer damage. The game asks with the React and
Decline buttons; play waits for the answer.

<a id="docs-reactions-who-dealt-the-damage"></a>
### Who dealt the damage

The SRD's Hellish Rebuke and Storm's Thunder answer damage "from a creature".
The game takes that creature to be the one acting when the damage lands: the
creature whose turn it is, or the one making an Opportunity Attack. So:

- An attack, a spell (Magic Missile's darts, Burning Hands, a save for half),
  Spiritual Weapon, Flaming Sphere and Heat Metal are answered: their caster
  acts.
- Damage a creature takes at the start or end of its own turn (Searing
  Smite's burn, Moonbeam, Acid Arrow) or while moving (Spike Growth) has no
  creature to answer, so neither Reaction is offered.
- Warding Bond's shared damage is answered as damage from the attacker.

Stone's Endurance needs no source: any damage may be lessened, except damage
from a turn that ends outside a command (a creature fled or fell), which
cannot stop play to ask.

<a id="docs-reactions-when-it-is-asked"></a>
### When it is asked

- After an attack: right after its damage and riders (Hex, Divine Favor, a
  Goliath's Fire's Burn), before the next attack of the same command.
- Any other damage: once the command is done, so an area spell finishes before
  anyone answers it. A creature damaged several times in one command is asked
  once.
- Stone's Endurance: before each damage is applied; asked once per command.

Verification: `opengold_warlock_tests` (Magic Missile asks for Hellish Rebuke
once) and `opengold_species_tests` (Stone's Endurance against a dart).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/REACTIONS.md).

<a id="docs-recovery-clocks"></a>
## Death saves and recovery clocks

[F04a #194](https://github.com/stdarg/OpenGoldBox/issues/194) adds rules-owned recovery
clocks and shared vitality transitions. [Campaign scheduling #195](https://github.com/stdarg/OpenGoldBox/issues/195)
completes [F04 #31](https://github.com/stdarg/OpenGoldBox/issues/31) by continuing them
outside combat. Help/Medicine controls came with [#32](https://github.com/stdarg/OpenGoldBox/issues/32)
([Medicine stabilization](FEATS-GUIDE.md#medicine-tactical-mind)).
No new controls or UI layout are introduced here. The existing all-unconscious
party defeat policy is unchanged.

Authority: [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
pp. 17–18, Death Saving Throws and Stabilizing a Character.

<a id="docs-recovery-clocks-rules-and-combat"></a>
### Rules and combat

`life_cycle.h/.cpp` owns value-based vitality transitions and clock validation.
Actors retain this state by value; there is no resource ownership through raw
pointers and no Godot dependency.

- An unstable living creature at zero HP rolls at turn entry, including the
  initial initiative slot. Three successes make it Stable and clear both counters;
  three failures kill it. A natural 1 adds two failures; a natural 20 restores
  one HP and permits that turn without replenishing resources.
- Becoming Stable rolls its 1d4-hour recovery delay once. Repeated stabilization
  preserves the existing delay. Combat elapsed time reduces the countdown and
  restores exactly one HP at its deadline. Ordinary turns remain governed by
  initiative; waking between slots does not grant an immediate extra turn.
- Any positive damage at zero HP ends Stable and cancels its recovery deadline.
  It adds one death-save failure, or two for a critical hit. Massive damage and
  normal enemy death-at-zero policy remain intact. The existing commands do not
  newly offer unconscious targets; their broader condition/targeting rules remain
  separate work.
- Positive healing clears mortality timers and both counters. Zero healing or
  zero damage does not change the recovery state. Script HP changes now use the
  rules adapter, preserving spent pools while clearing obsolete timers.
- A new encounter schedules death saves on its initiative slots. A restored
  encounter retains exact saved timing and adds no roll. After a death save,
  the next-turn countdown starts at six seconds and decrements with combat time.
- When a fight is won, every creature still dying is bandaged, as in the
  original game: it becomes Stable and recovers on the usual Stable clock. The
  combat log says "{name} is bandaged and stable." Everyone then stands: Prone
  does not outlast combat. A defeat rolls nothing.
  ([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation))

<a id="docs-recovery-clocks-campaign-time"></a>
### Campaign time

`recovery_timeline.h/.cpp` merges mortality and lasting-effect deadlines. Outside
combat there is no six-second death-save timeline (F04c's scheduler is removed by
SIMPLIFY-1): as soon as campaign time passes, an unstable living member rolls its
remaining death saves at once, in entity order, before any other deadline. A
member can be dying outside combat only through script damage, since a won fight
bandages its dying. Stable recovery heals exactly one HP at its saved
deadline and does not leave the character Prone. Simultaneous later events use
entity ID, then effect application ID; death suppresses that creature's subsequent
effect saving throws. Effect expiry still precedes an effect save at the same
instant.

Successful exploration steps, waits, camp interruptions and rests advance active
PCs, recruited NPCs and reserves through this one sequence. Large intervals and
arbitrary subdivisions preserve the same vitality, effects and RNG. Zero elapsed
time, queries and load never roll or rewrite a continuation. Combat snapshots
advance only reserves through campaign time; participating actors retain the
combat-owned continuation, and repeated snapshots apply zero additional time.

Rest eligibility is captured at the start: a member recovering during someone
else's rest gains one HP but no rest recharge, Hit Dice or completion timestamp. Healing
and advancement retain their existing resource rules. Candidate state and RNG
commit together, so malformed participants, clock overflow, rejected combat
snapshots and failed original events cannot partially advance recovery.

<a id="docs-recovery-clocks-persistence"></a>
### Persistence

In **OGCOMBAT 77**, each actor row stores the remaining death-save and
Stable-recovery milliseconds after its Hit Dice count. **SRD13** vital
continuation carries both clocks alongside existing pools, counters, Hit Dice
and FX9 effects. **PC44** includes the fixed Dwarf resistance grant;
see [typed damage](RECOVERY-GUIDE.md#docs-damage).

Clocks must agree with vitality: healthy/dead creatures have none, Stable
creatures have no death-save timer, and unstable creatures have no Stable timer.
Death-save intervals cannot exceed six seconds and a Stable countdown cannot
exceed four hours. Malformed clocks reject before replacing live state.
Loading, viewing and saving alone never roll a duration or heal a character.

<a id="docs-recovery-clocks-verification"></a>
### Verification

`opengold_recovery_clock_tests` checks independent fixed rolls and RNG values,
third-success stabilization, one-time duration selection, exact recovery deadlines,
healing/damage/death transitions, overflow and malformed timer rejection. Combat
and campaign checkpoints retain timers and resource expenditure; training review,
advancement and temple healing keep or cancel them as appropriate. Existing death-save turn-entry,
shared-space, grant, training, rest, party, save and effect tests remain required.

F04a delivery checks passed: twelve targeted native suites (including fuzz smoke),
the demo and game `--party-check` routes, six Godot integration checks and
localization validation for all 559 English/Spanish messages. Both extensions
were rebuilt. Scope review confirms the existing C++20/RAII and Godot boundaries;
this increment makes no independent UI layout or control choices.

`opengold_campaign_recovery_tests` adds independent fixed-roll event ordering,
32 seeded partition/reordering cases, large elapsed time,
PC/NPC/reserve saves, combat exclusion, rejected snapshot rollback, rest eligibility
and original exploration/event rollback. The Godot recovery route begins with a
Stable companion and unstable reserve; its original five-minute interruption must
wake both using exactly one death-save draw before temple/inn/next-combat checks.


F04c delivery checks passed: thirteen targeted native suites (including rebuilt
fuzz smoke), the rebuilt demo's existing `--party-check`, the rebuilt game's
expanded companion/reserve route, six Godot integration checks and localization
validation (559 messages). The game route still reports an ObjectDB cleanup
warning on exit; its acceptance assertions and the node-ownership check pass.
Scope review confirms C++20/RAII, borrowed synchronous views and unchanged UI
controls/layout. The increment changed no save schemas and introduced no
load-time recovery.

The combat checkpoint stores sourced Temporary HP after the recovery clocks; SRD13
carries both. Natural recovery and death-save healing retain the pool. See
[Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

SIMPLIFY-1 evidence: `bandaged_at_victory` and `campaign_death_saves` in
`opengold_posture_tests` check the bandaging at victory and its log lines, and that
combat keeps turn-entry saves; `opengold_campaign_recovery_tests` checks the
immediate outside-combat resolution with fixed rolls and RNG values.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/RECOVERY-CLOCKS.md).

<a id="docs-srd-coverage"></a>
## SRD delivery and verification ledger

<a id="docs-srd-coverage-audit-finding-status"></a>
### Audit finding status

Status refers to the current implementation. The audit retains its original
commit-specific findings as historical evidence.

| Finding | Status | Primary work |
| --- | --- | --- |
| E1: Constitution/HP history | Fixed | [I03 #22](https://github.com/stdarg/OpenGoldBox/issues/22) |
| E2: initial death save | Fixed | [I02 #21](https://github.com/stdarg/OpenGoldBox/issues/21) |
| E3: stabilization counters | Fixed | [I02 #21](https://github.com/stdarg/OpenGoldBox/issues/21) |
| E4: bonus provenance | Fixed | [I04 #23](https://github.com/stdarg/OpenGoldBox/issues/23) |
| E5: Rogue/Monk weapon proficiency | Fixed for all 38 SRD weapons (Rapier: Rogue, not Monk) | [I01 #20](https://github.com/stdarg/OpenGoldBox/issues/20) |
| G1: complete class features/advancement | All twelve classes advance to level 15 ([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)) | [Level-four milestone #8](https://github.com/stdarg/OpenGoldBox/issues/8) and its class issues |
| G2: species/background grants | Complete: every species trait and background grant is implemented or decided (tools and languages DM-1, Darkvision LIGHT-1, Draconic Flight, Large Form, Stonecunning and the Gnome lineages SCOPE-2, Powerful Build CARRY-1, Drow DROW-1, starting packages START-1); the level-5 lineage spells, Dwarven Resilience against Poisoned and Breath Weapon with Extra Attack came with #185 | [Species #51](https://github.com/stdarg/OpenGoldBox/issues/51), [backgrounds #50](https://github.com/stdarg/OpenGoldBox/issues/50), [SPECIES](FEATS-GUIDE.md#docs-species) |
| G3: feat entitlements/choices | Complete: Alert, Magic Initiate, Savage Attacker, Skilled, Ability Score Improvement and the four Fighting Style feats (#74–#82); Grappler removed by SCOPE-2; Epic Boons come at level 19, beyond the level-15 cap (SCOPE-1) | [Feats #49](https://github.com/stdarg/OpenGoldBox/issues/49) |
| G4: spell access/learning/preparation | Delivered for every spellcasting class and grant route; spellbook copying not pursued ([SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)) | [F07 #36](https://github.com/stdarg/OpenGoldBox/issues/36) and class-specific integration |
| G5: spells/shared casting mechanics | Every spell through character level 4 is implemented ([inventory](SRD-CONTENT-REFERENCE.md#spell-inventory)), and every higher-level spell kept, Teleport last ([TELEPORT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-teleport-1-2026-10-29-teleport-to-a-maps-central-spot)) | [Spell inventory #165](https://github.com/stdarg/OpenGoldBox/issues/165) and named spell/mechanic issues |
| G6: full progression/multiclassing | Every class reaches level 15 (the cap); multiclassing delivered ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing), [advancement](FEATS-GUIDE.md#docs-advancement-multiclassing)) | [Higher levels #176](https://github.com/stdarg/OpenGoldBox/issues/176); multiclassing [#179](https://github.com/stdarg/OpenGoldBox/issues/179) |
| G7: rests/recharge | Complete: Short and Long Rests, the Hit Dice pool (spent automatically, AUTO-1), every class resource's Short or Long Rest recharge, Arcane Recovery and its kin (AR-1); Trance's shorter rest cut (SCOPE-2); interrupted rests simply end (SIMPLIFY-1); Relentless Rage's Short Rest reset came with #185 | [F03 #30](https://github.com/stdarg/OpenGoldBox/issues/30), [RECOVERY](RECOVERY-GUIDE.md#recovery) |
| G8: death/recovery outside combat | Fixed, including Help/Medicine #32 | [F04 #31](https://github.com/stdarg/OpenGoldBox/issues/31) |
| G9: equipment/properties | Complete: all 38 weapons and their properties, the eight masteries, all armor; melee is adjacent only (MELEE-1), ammunition unlimited (#57), mounted Lance and armor don/doff timing not pursued (SCOPE-1), starting packages START-1, components removed (CLASS-11); Loading's one shot per action came with #185 | [Equipment #48](https://github.com/stdarg/OpenGoldBox/issues/48), [Versatile I08 #27](https://github.com/stdarg/OpenGoldBox/issues/27) |
| G10: conditions/effects/creature state | Every SRD condition is modeled except Exhaustion, which nothing in the game gives ([MONSTER-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-3-2026-10-28-the-last-monster-abilities)); Deafened is cut ([DEAF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-deaf-1-2026-10-13-blindnessdeafness-without-deafness)) | [Conditions #35](https://github.com/stdarg/OpenGoldBox/issues/35), [damage #33](https://github.com/stdarg/OpenGoldBox/issues/33), multi-square footprints delivered ([#45](https://github.com/stdarg/OpenGoldBox/issues/45), [FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)); grappling and size-difference transit not planned ([SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features)) |
| G11: precise capability/documentation coverage | Reconciled at [final closure #185](https://github.com/stdarg/OpenGoldBox/issues/185): stale support claims in the docs and the game's own text corrected | [Final reconciliation](RECOVERY-GUIDE.md#docs-srd-coverage-final-reconciliation-185) |
| G12: turn/facing/transit policies | Fixed: attacks keep the rest of the turn, turning provokes nothing, allies can be crossed (the initial four decisions); size-difference transit not planned (SCOPE-2) | [I05 #24](https://github.com/stdarg/OpenGoldBox/issues/24), [I06 #25](https://github.com/stdarg/OpenGoldBox/issues/25), [I07 #26](https://github.com/stdarg/OpenGoldBox/issues/26) |

Each subsequent delivery adds a feature row with the SRD source, actual class/
level/options supported, code/tests, save version and any reviewed adaptation.
Do not mark a tracking issue complete solely because its first child works.


### New Phlan hiring-hall conversions (#1465)

The eight arena-master candidates have supported SRD companion definitions, with
record-based class, level, identity and converted equipment. The hall keeps its
original offers, hire terms and capacity checks. Original Rules still creates
these NPCs from their native records. The level-1 Acolyte's definition supplies
his starting spell choices. No save or rules version changes.

`opengold_hiring_hall_tests` hires every candidate through the installed hall,
checks declined/full-party visits, compares both rulesets' identities, equipment
and spells, and round-trips the SRD recruits through a save.
`opengold_companion_data_tests` verifies all fourteen definitions and the optional
starting-spells field. See [campaign guide](CAMPAIGN-GUIDE.md) for the
campaign integration. Verified on 2027-01-02 (UTC), Linux/GCC 16: all eight
focused companion/data/hall checks and SRD/Original campaign runs passed on the
#1465 changes based on `4af55ac7d`; the wider integrated suite is tracked by the
delivery run. MSVC and Clang were not run.

### Quick healing (#1455)

Quick clerics prioritize badly wounded allies over unrelated actions, respecting
legal spell targets and Quick Magic. SRD selection recognizes every offered Cure
Wounds and Healing Word slot and Heal; Original selection rechecks its most urgent
patient when a delayed cure completes. No save or rules version changes.

`opengold_quick_tests` and `opengold_original_combat_tests` cover competing allies,
range, Quick Magic off, alternative actions, higher-level healing and Original
bleeding versus stable unconscious allies. The `opengold_godot_quick` and
`opengold_godot_original_due_spells` checks use Quick's keyboard controls and verify
actual Hit Point gains. See the [campaign guide](CAMPAIGN-GUIDE.md) for the policy.

### Persistent recruit portraits and generated identity (#1457)

A companion definition may omit race or gender. The campaign chooses each absent
value from its creation rules' valid class-compatible candidates; supplied
identity is retained. New Phlan's Acolyte uses this path for his unspecified race
under SRD. Original Rules retains its native-record identity.

The exploration presenter assigns an exact race/gender/class portrait to NPCs
without a saved choice, including the Original Magic-User/Wizard and Thief/Rogue
class equivalents. Missing matches and unavailable packs keep the normal
portrait fallback. Existing portraits, player choices and simulacra are retained.
Identity and portrait use existing saved character fields; no schema change.

`opengold_companion_data_tests` exercises every SRD race/gender combination and
preset identity. `opengold_godot_training_hall` walks from idle arena-door saves,
accepts real hiring offers, checks roster and Character Record portraits, reloads
saved choices, and covers both Original class equivalents and missing-match/no-pack
fallbacks. It also verifies a saved choice survives a switch to another matching
pack. The isolated test profile uses Easy to retain the fixture's dice on load.

Verified on 2027-01-02 (UTC), Linux/GCC 16: eleven focused native, fixture and
Godot checks passed on the #1457 changes based on `9673aab40`, including both
campaign routes and the existing creation-portrait fallback check. The Godot
project was prepared separately before that run. No failures or skips remained;
the wider integrated suite is tracked by the delivery run. MSVC and Clang were
not run.

<a id="docs-srd-coverage-final-reconciliation-185"></a>
### Final reconciliation (#185)

On 2026-10-29 every audit finding (E1–E5, G1–G12), every species trait and
background grant, every class and subclass feature from level 1 to 15, every
feat and every spell the three inventories keep was checked against the code
and its tests. The [audit finding status](RECOVERY-GUIDE.md#docs-srd-coverage-audit-finding-status) table above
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
([CHARACTER-CREATION](PROJECT-REFERENCE.md#docs-character-creation)), Confirm to advance with fixed
Hit Points ([ADVANCEMENT](FEATS-GUIDE.md#docs-advancement)), and a level-up that keeps spent
resources and wakes no one ([RECOVERY](RECOVERY-GUIDE.md#recovery)).

The last open choices were settled by
[CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices): Find
Steed, Faithful Steed and Gaze of Two Minds stay out; the High Elf changes its
cantrip after a Long Rest (`opengold_species_tests`); Shillelagh offers a
Force strike (`opengold_druid_tests`); the defeat when every party member is
down stays; `supported_features()` is gone from the rules interface; attacks
and healing take any creature, and above Normal the computer's creatures
target the weakest enemy, converging on it and finishing downed characters
on the two hardest levels
(`opengold_cleric_channel_tests`, `opengold_ai_policy_tests`).

SRD-derived rules use the attribution in
[NOTICE](../README.md#data-rules-srd-521-notice); see the
[official SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).

### Historical delivery evidence

The following entries describe their original commits, test counts, codecs and
then-open follow-ups. They are not the current backlog or current test results.
Use the [status table above](#docs-srd-coverage-audit-finding-status), the class
sections and [save compatibility](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration)
for current behavior. In particular, the early level-four limits, unfinished
masteries and tool-proficiency choices below have been superseded.

<a id="docs-srd-coverage-rogue-level-two-cunning-action-increment-218"></a>
#### Rogue level-two Cunning Action increment (#218)

Rogue ordinary advancement reaches level two (300 XP, fixed-average d8 HP,
source grant, preserved training/vitals). Bonus Action Dash/Disengage reuse the
shared movement and opportunity-attack lifecycle and have approved combat controls.
See [Cunning Action](FEATS-GUIDE.md#docs-cunning-action) for acceptance evidence. Hide remains #219;
parent #113 and later Rogue advancement #116 remain open. Barbarian/Monk Unarmored
Defense was already present in character AC calculation and existing party tests;
no duplicate implementation was needed.

<a id="docs-srd-coverage-rogue-sneak-attack-through-level-four-112220221"></a>
#### Rogue Sneak Attack through level four (#112/#220/#221)

Rules0.6.52 connects sourced Sneak Attack to ordinary Rogue creation, advancement,
combat, reactions, rest and campaign reload through all four levels. Since
[AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging) it applies automatically to the first eligible hit each
turn and is logged; the earlier optional dialog is removed. Extra dice, criticals, ally and
roll-mode eligibility, signed damage/resistance and separate Savage rolls remain
SRD-owned. Recruited Rogues have explicit cases.
No campaign-format bump or combat-saving controls.

Verified integrated runtime: all78 checks (51native/tool,27Godot), main/demo
asset-backed advancement and exact native-save comparison, both-size rendered
combat/advancement checks,934-message localization validation. The full training
suite passed again after the final recruited/malformed-save test additions.
Commands and limits: [batch evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/ROGUE-ATTACKS.md#verified-implementation-and-remaining-work).
Mechanics and durable tests: [Sneak Attack](FEATS-GUIDE.md#docs-sneak-attack).

<a id="docs-srd-coverage-rogue-steady-aim-114"></a>
#### Rogue Steady Aim (#114)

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
See [batch evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/ROGUE-ATTACKS.md#approved-demo-completion--2026-09-26).
Rules runtime7f3ab30; final demo completion runtime8ee62fe.
#116 remains open for full Rogue completion; Thief, Hide and mastery are not
claimed complete.

<a id="docs-srd-coverage-unconscious-enemy-transit-222-bounded-child-of-44"></a>
#### Unconscious enemy transit (#222, bounded child of #44)

Existing zero-HP Unconscious creatures can be crossed by either side, with the
correct nonstacking Difficult Terrain cost and no occupied voluntary endpoints.
Search/execution share the occupancy model. Interrupted enemy overlap preserves
spent movement through recovery and reload. See [Unconscious transit](RECOVERY-GUIDE.md#unconscious-transit).
Tiny/size differences, large footprints, other Incapacitated sources and the Prone
consequence remain tracked by #44/#45/#35; this increment does not close them.

<a id="docs-srd-coverage-fighting-style-routes-787980"></a>
#### Fighting Style routes (#78/#79/#80)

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

<a id="docs-srd-coverage-light-attacks-two-weapon-fighting-and-loading-598156"></a>
#### Light attacks, Two-Weapon Fighting and Loading (#59/#81/#56)

Runtime/test commit `69771eb`, rules0.6.55, delivers the three original
requirements on `codex/srd-light-attacks`. All three issues are closed after push.
The [fixed packet](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/LIGHT-ATTACKS.md#integrated-implementation--rules0655) records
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

<a id="docs-srd-coverage-ability-score-improvement-conformance-82"></a>
#### Ability Score Improvement conformance (#82)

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

<a id="docs-srd-coverage-weapon-mastery-acquisition-checkpoint-batch-incomplete"></a>
#### Weapon Mastery acquisition checkpoint (batch incomplete)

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
validate. See [packet evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#long-rest-implementation-evidence-wip).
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
See [packet](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#sap-and-vex-combat-checkpoint) and
[tests](../tests/mastery_combat_checks.h). Six combat properties and pending
MASTERY-5/6/7 remain; #60/#85 are not closed. No added scope or new issues.


Weapon Mastery Nick checkpoint (commit containing this entry): chosen Nick kinds
now offer the approved physical-weapon selector and targeted extra attack, sharing
Light's once-per-turn allowance while preserving the Bonus Action. Current Attack
action timing, Surge, Two-Weapon Fighting, thrown items, Sneak/Savage/Vex/Champion
and combat continuation have native evidence. **51/51
native PASS**; mainEN/ES and demoEN Nick and neighboring Light UI/native checks
pass at both sizes;988 messages validate. See
[packet](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#nick-combat-checkpoint) and
[tests](../tests/nick_attack_checks.h). Three of eight properties are delivered;
Cleave/Graze/Push/Slow/Topple and MASTERY-5/6/7 remain. #60/#85 stay open.


Slow lifecycle checkpoint (commit containing this entry) supplies bounded sourced
Slow effects, stacking/expiry and shared movement/persistence consumers in SRD
rules0.6.58. **51/51 native PASS**,989 messages validate.
[Evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#slow-effect-lifecycle-checkpoint-combat-integration-incomplete).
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
[Evidence and commands](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#pending-mastery-save-control). MASTERY-5/6
are now approved but their combat implementation remains. No issue closed.

Graze checkpoint (commit containing this entry): both eligible weapons now offer
Use/Skip after a miss, retaining Action/Reaction costs and applying only the
attack ability modifier with the approved reduction/cap policy. Main/demo actual
controls and retained pending/reaction continuation work. All51 native checks,
mainEN/ES + demoEN at both sizes, neighboring Savage/Champion controls and993
localized messages pass. [Evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#graze-playable-checkpoint)
and [native tests](../tests/graze_checks.h). Four of eight mastery properties are
playable. Slow/Topple choices, Cleave, Push and simultaneous ordering remain;
#60/#85 are still open. No added issue or scope.

<a id="docs-srd-coverage-weapon-mastery-integration-complete-6085"></a>
#### Weapon Mastery integration complete (#60/#85)

The commit containing this record completes all eight mastery properties in the
[approved batch](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#frozen-batch), including creation/review,
Fighter's fourth kind at4, Long Rest replacement and retained-save continuation.
Slow/Topple/Cleave/Push now use actual hits and the approved optional controls;
simultaneous Champion movement preserves separate entitlements and interrupted
routes. All calculations and decisions stay in the static SRD library.
[Mechanics, commands and evidence](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#optional-hit-mastery-integration).

51/51 native checks pass; mainEN/ES and demoEN rendered controls
pass at1120×800/1920×1080;1005 localized messages validate. This completes #60 and
Fighter #85's level1–4 style/mastery scope, with all four SRD styles supplied by
this and the preceding style/Light deliveries. #140/#147/#111/#103 retain their
other original requirements; Barbarian progression and later-level requirements
through level 15 remain (multiclassing is deferred). No issue or feature scope was added. Source: [SRD Fighting
Style feats](https://www.dndbeyond.com/sources/dnd/br-2024/feats#FightingStyleFeats).

<a id="docs-srd-coverage-alert-complete-74"></a>
#### Alert complete (#74)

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

<a id="docs-srd-coverage-skilled-complete-77"></a>
#### Skilled complete (#77)

Tested implementation on `srd-skilled`, branched from `main` at 11d3efd. Skilled
is offered at every supported level-four feat entitlement and grants three
proficiencies chosen from the whole catalog: 18 skills and 37 tool variants, the
latter completed here with Disguise Kit, Forgery Kit, Navigator's Tools and
Poisoner's Kit. Entries the character already holds are not offered, so an
already-known pick fails the membership check instead of adding a second grant.
Picks become ordinary `skill:`/`tool:` grants sourced to `feat:skilled`, which is
why check effects need no new query: a pick supplies the proficiency bonus, a
skill and tool pair reports `tool_advantage`, and proficiency cannot stack
because the query tests presence. Expertise is unchanged. [DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells) later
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

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SRD-COVERAGE.md).

<a id="docs-training-hall"></a>
## Training halls

New Phlan has four training halls, one for each of Pool of Radiance's class
groups. Under the original rules a hall trains as the original's does
([original rules](CAMPAIGN-GUIDE.md#docs-original-rules)), and lists only the
members it can train now. Under the SRD rules a hall does not raise
levels: characters level up from
the roster's Advance button anywhere, as in other D&D games. A hall instead
sells **sessions of experience** and teaches **skill lessons**, all paid from
the party's gold.

**Status.** The halls' rules are in the game and saved with the campaign
([#9](https://github.com/stdarg/OpenGoldBox/issues/9)). Answering YES at a hall
lists its services in the dialogue, as the temple does
([At the hall](RECOVERY-GUIDE.md#docs-training-hall-at-the-hall)).

<a id="docs-training-hall-how-training-works"></a>
### How training works

<a id="docs-training-hall-which-hall-trains-whom"></a>
#### Which hall trains whom

Each hall trains the SRD classes of one AD&D 2nd edition class group. A member
of another group's class is not listed. A multiclass member may use the hall
of any of its classes ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)).

| Hall | Trains |
| --- | --- |
| Fighters' | Fighter, Barbarian, Paladin, Ranger |
| Clerics' | Cleric, Druid |
| Magic-users' | Wizard, Sorcerer, Warlock |
| Thieves' | Rogue, Bard, Monk |

Only active, living party members train. Reserve members and the dead do not.

<a id="docs-training-hall-sessions-of-experience"></a>
#### Sessions of experience

A session grants **half the experience between the character's level and the
next**. The other half has to be earned adventuring, so gold alone never gains
a level. A character can buy **one session per level**, even with no
experience toward the next level yet. The fee is **1,000 gp at level 1 and
doubles at each level**.

| Level | Experience granted | Fee |
| --- | --- | --- |
| 1 → 2 | 150 | 1,000 gp |
| 2 → 3 | 300 | 2,000 gp |
| 3 → 4 | 900 | 4,000 gp |
| 4 → 5 | 1,900 | 8,000 gp |
| 5 → 6 | 3,750 | 16,000 gp |
| 6 → 7 | 4,500 | 32,000 gp |
| 7 → 8 | 5,500 | 64,000 gp |
| 8 → 9 | 7,000 | 128,000 gp |

A level-15 character, at the game's cap, is refused. The table's later rows
follow the same doubling.

A session never pushes a character past a level it could already take: a
member who already has the experience for the next level is told to advance
first. Experience is never taken away afterwards; the original's clamp to just
below the next level is not kept.

For example, Arden, a level-1 Fighter with no experience, buys a session at
the Fighters' hall for 1,000 gp and has 150 experience. After earning 150 more
in the Slums, Arden advances to level 2 from the roster. At level 2 a new
session costs 2,000 gp and grants 300.

<a id="docs-training-hall-skill-lessons"></a>
#### Skill lessons

A hall teaches **one lesson per level**:

- **Proficiency** in a skill on any of the hall's classes' skill lists that the
  character lacks: **250 gp**. The Fighters' hall therefore also teaches the
  Ranger's Stealth and the Paladin's Medicine. The Thieves' hall teaches the
  Bard's whole list, which is every skill.
- **Expertise** in a skill the character is already proficient in: **500 gp**.
  Expertise doubles the proficiency bonus for that skill.

A skill or Expertise the character already has is not offered. A Wizard's
Scholar, at level 2, then leaves out Expertise the hall has already taught.

Tools and languages, which the halls were also to teach, were removed from the
game earlier
([DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)).
The halls teach skills and Expertise only unless that decision changes.

<a id="docs-training-hall-paying"></a>
#### Paying

Every fee is paid from the party's coins, any of them with change, like the
shops', the temples' and the inns' prices ([party gold](POOL-OF-RADIANCE-DEVIATIONS.md#exploration-party-and-money),
[coin payments](CAMPAIGN-GUIDE.md#phlan-coin-payments)). A purchase is all or nothing: a
refused session or lesson charges nothing and changes nothing.

<a id="docs-training-hall-when-a-hall-says-no"></a>
#### When a hall says no

| Reason | Session | Lesson |
| --- | --- | --- |
| The member's class trains at another hall | yes | yes |
| Not an active, living member | yes | yes |
| Already at the highest level | yes | no |
| Already has the experience for the next level: advance first | yes | no |
| Already bought this level's session, or learned this level's lesson | yes | yes |
| The party's gold cannot pay the fee | yes | yes |

<a id="docs-training-hall-what-is-saved"></a>
#### What is saved

Each lesson is part of the character's history: a reloaded character
rebuilds its skills in the same order and from the same lessons. Each member
also keeps the level of the last session it bought, so reloading never sells a
second session at the same level.

<a id="docs-training-hall-at-the-hall"></a>
### At the hall

The original hall script asks "DO YOU WANT TO TRAIN?". **YES** runs its
`PROGRAM 0`, which lists the hall's services as dialogue choices, the way the
temple lists its healing:

- One session of experience per member the hall trains, with the experience
  and fee ("Arden: session of experience, 150 XP (1,000 gp)"), or why it
  cannot be bought: "(advance a level first)", "(bought at this level)" or
  "(highest level)".
- One skill lesson per member, "(learned at this level)" once taken. Choosing
  it lists the skills and Expertise the hall teaches that member with their
  fees.

Below the list, and never in it, **Cancel** (or Escape) asks the hall's question
again, and **NO** then lets the script go on. Below a member's lessons the same
button is **Back**.

Members of another hall's classes are not listed, and a hall with no one to
train says so. Choosing a service buys it at once from the party's gold and returns to the list with one line saying what
happened ("Arden gains 150 experience.") or why it was refused ("The party's
gold cannot pay 500 gp."). The party's gold shows beside the list. A party may
buy any number of services before leaving. Fees are grouped as each language
writes numbers: "1,000 gp" in English, "1.000 po" in Spanish.

<a id="docs-training-hall-what-the-original-does"></a>
### What the original does

- **Four halls.** The cluebook lists separate training halls for clerics,
  magic-users, fighters and thieves (New Phlan map, entries 6–9). Each hall's
  script (`ECL3.DAX` record 11) stores its class word and asks "WE TRAIN ONLY
  FIGHTERS HERE. DO YOU WANT TO TRAIN?". **YES** runs `PROGRAM 0`, the
  engine's training service; the script then clears the picture and exits.
- **The service.** The manual (Training Hall, Train Character): from the party
  creation menu, choose who trains; the game checks that character's
  experience and takes the cost from that character's money. The character
  gains one level and no game time passes. Train Character is also available
  "at the start of an adventure".
- **Cost and eligibility.** The
  [wish-goldbox measurements](https://wish-goldbox.readthedocs.io/en/latest/api/generated/goldbox.levelup.html)
  of 29 trainings found a flat 1,000 gp at every level, training offered once
  experience reached the next threshold, and experience clamped to just below
  the following threshold afterwards.

<a id="docs-training-hall-decisions-2026-10-13"></a>
### Decisions (2026-10-13)

See [Pool of Radiance training adaptations](POOL-OF-RADIANCE-DEVIATIONS.md#advancement-training-and-rest) for the approved changes.

<a id="docs-training-hall-for-developers"></a>
### For developers

- `src/OpenGold.Core/include/opengold/training_hall.h`: `TrainingHall`,
  `training_hall_for_class` (by class ID, not label), `hall_classes`,
  `training_hall_named` (the script's word in `0x982C`: "FIGHTERS ",
  "CLERICS ", "MAGIC USERS ", "THIEVES "), `experience_session_fee`,
  `skill_training_fee` and `TrainingDenial`.
- `CampaignParty`: `experience_offer` and `buy_experience`;
  `skill_training_denial`, `skill_lessons` and `train_skill`. Purchases are
  atomic. `PartyMember::hall_experience_level` records the last session.
- Rules: a lesson is a grant sourced `training_hall` at the character's level,
  inserted after the last skill or Expertise grant so a save's replay rebuilds
  the same order. `RulesModule::hall_training_options` and `train_at_hall`;
  the rules reject a second lesson at one level, a duplicate and Expertise
  without proficiency. `Character::hall_training()` is the saved history.
- The town: `HallService::open_hall` handles `PROGRAM 0` (the script's
  class word is at `ecl_training_hall_name`, `0x982C`); `show_hall` and
  `choose_at_hall` run the list. Its dialogue and choices are
  `TourSnapshot::host_dialogue` and `host_choices`, messages the view
  translates.
- Saves: the campaign save keeps each member's session level and lessons
  ([Campaign saves](CAMPAIGN-GUIDE.md#docs-saves)).
- Tests: `opengold_training_hall_tests`, `opengold_party_tests`
  (`training_hall_service`), `opengold_expedition_tests` (leaving without
  buying charges nothing; a purchase rolls back if the script then fails) and
  `opengold_godot_training_hall` (original data: the Fighters' hall at (8,0) of
  the training area, in English and Spanish, with a refused session, a bought
  one that then shows as bought, and a lesson).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/TRAINING-HALL.md).

# Recovery, resources and combat state

[Documentation index](OpenGoldBox-Guide.md)

SRD recovery, vitality, status effects and action-resource integration. Original-rule campaigns use [their own rules](ORIGINAL-RULES.md). Historical codec versions identify when a feature was introduced; current save support is defined by [save versions and migration](SAVES.md#save-versions-and-migration). Superseded sleep, dropped-gear and rest-resumption delivery instructions are retained only in the historical records.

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
  combat time counts it down and restores 1 HP. [Recovery clocks](RECOVERY-CLOCKS.md)
  also survive healing, damage and save/load. A won fight bandages whoever is
  still dying, as the original game did; outside combat a dying member rolls
  its remaining death saves at once as soon as campaign time passes
  ([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
  Campaign time advances Stable recovery for active members and reserves,
  interleaved with lasting effects; repeated combat snapshots cannot apply
  elapsed time twice.
- The original four-orc Slums fight grants **300 XP per living active member**
  on its first victory, an explicitly authored conversion. Its reward key is
  `por:ECL2:20:search1:orcs:v1`; restarting it or using a different seed cannot
  award it again. This amount is a conversion policy, not decoded original XP or a
  general monster-XP calculation. Dead and reserve members receive no award.
- Every class uses [manual advancement](ADVANCEMENT.md) to level 15, the game's
  cap ([LEVELS-2](SRD-DECISIONS.md#levels-2-2026-10-15-level-cap-15)). XP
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
  wakes up Prone ([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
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
| Ohlo's potion | `ECL2:20` TREASURE at `0xA390` | the original's treasure ([QUESTS.md](QUESTS.md#reward)) | `por:ECL2:20:treasure:a390:v1` |
| City Hall's Podol Plaza commission | `ECL3:8`, flag table at `0x4AA6`, slot 10 at `0x9EC2` | 250 gp and 200 pp (original) | the script sets `0x4AB0` to 255 ([audit](audits/podol-plaza.md)) |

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

OpenGoldBox differs from that routine in two deliberate ways. The count is
saved rather than reset on load, so saving and reloading cannot reroll a camp.
The d100 uses the saved script random state rather than the DOS generator.

The original inn's **PROGRAM 9** request follows its own pre-camp subroutine and
payment dialogue. A safe, eligible request completes a long rest; when no one
may benefit from another Long Rest within a day (SRD 5.2.1), the night still
passes, eight hours without its benefits, as the original's inn always let the
party stay (since 2026-10-25). The script
collects one platinum piece from the party purse, for the chosen member, and
[makes change](CAMPAIGN-GUIDE.md#phlan-coin-payments) from gold and silver when needed.
Failed services restore the event checkpoint, including any payment.

The training halls' **PROGRAM 0** request (`ECL3:11` at `0xA049`) opens the
hall's services ([training halls](TRAINING-HALL.md)). Under the SRD rules
these are sessions of experience and skill lessons paid from the party's gold,
and a hall never raises a level; members advance from the roster. Leaving continues the hall's script, and a
fault after a purchase restores the event checkpoint, purchase included.
**PROGRAM 8** appears once, after Tyranthraxus falls in Valjevo Castle's inner
tower (`ECL5:7` at `0xA82A`), where the original shows its victory and lets the
party go on playing. OpenGoldBox does the same: no one is healed, as in the
original, the closing words are shown, and the script goes on,
back to the civilized city ([Valjevo Castle audit](audits/valjevo-castle.md)).

The original temple **COMBAT** request with `6DE2=1` opens the temple's **Heal
list** ([TEMPLE-1](SRD-DECISIONS.md#temple-1-2026-10-22-temple-services)): its services with their prices, and **Leave**.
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
campaign scheduling remains open; script treasure money follows [QUESTS.md](QUESTS.md#reward).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#recovery).

<a id="rest-resources"></a>
## Rest resources

<a id="rest-resources-cast--use-in-camp"></a>
### Cast / Use in camp

[CLASS-3](SRD-DECISIONS.md#class-3-2026-10-05-holy-water-and-casting-outside-combat):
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
  [Recovery clocks](RECOVERY-CLOCKS.md) for death saves after combat.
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
([SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#rest-resources).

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
  ([CONFIGURATION.md](CONFIGURATION.md)). Turning, looking,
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
  [SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation):
  a character whose rest an encounter interrupts starts awake and Prone, and
  Prone does not outlast combat.
- **OPENGOLD-CAMPAIGN 56** stores sub-minute time, precise rest-completion offsets
  and the next encounter scope. Older formats and other rules identities reject;
  see the [pre-1.0 format policy](SAVES.md#save-versions-and-migration).
- Campaign saves and PC44 profiles store acquired feature/feat provenance and
  choices, separately from spent resources and timed effects.
- They also store training choices and sources alongside effects, wounds and
  resources; see [training support](TRAINING.md).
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

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#status-effects).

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
damage taken, not just the ordinary HP lost ([concentration](CONCENTRATION.md)).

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

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#temporary-hp).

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

Under [SIMPLIFY-1](SRD-DECISIONS.md#simplify-1-2026-09-30-tabletop-time-and-body-simulation)
an Unconscious character keeps its held weapon and shield: nothing drops to the
ground, its armor class is unchanged and there is no Pick up action. It still
lies Prone and is Incapacitated for transit as above. Prone does not outlast
combat: when a fight is won everyone stands. `downed_keeps_gear` in
`opengold_posture_tests` covers an actual knockout.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#unconscious-transit).

<a id="action-surge"></a>
## Action Surge

<a id="action-surge-rules"></a>
### Rules

Rules 0.6.24 grants `feature:action_surge`, sourced to `class:fighter` at level
2, through ordinary advancement. It has one use through level 4, restored by
both Short and Long Rests. Other classes and level-one Fighters gain no use.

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

PC44 validates the class grant. OGCOMBAT 40 stores remaining uses, activation
this turn and the unspent extra allowance. SRD11 vital continuation stores spent
uses alongside existing slots, Second Wind, Hit Dice, mortality clocks,
Temporary HP, Orc uses and effects.

A Fighter acquires the fixed feature when its recorded advancement reaches
level 2. Expenditure
survives training, advancement, healing, elapsed time and campaign handoff.
Player saving follows [SAVE-1](SRD-DECISIONS.md#save-1-2026-10-25-save-wherever-exploration-is-idle): wherever exploration is idle, never in combat. Internal combat checkpoints are
for deterministic continuation and tests.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#action-surge).

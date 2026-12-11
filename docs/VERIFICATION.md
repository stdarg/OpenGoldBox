# Verification records

[Documentation index](OpenGoldBox-Guide.md)

Test procedures, compatibility evidence and campaign audits. **Spoilers:** routes and audits reveal encounters and endings. Dated results describe the revision tested, rather than guaranteeing the current state.

The [testing guide](TESTING.md) records platform-specific runs, including the
Linux run of 2026-12-03. Read each result with its revision, failures, reruns
and skipped-test counts. A documentation review does not rerun these suites.

[Retired-document evidence and approvals](DOCUMENTATION-HISTORY.md) links the
original records at the last pre-consolidation commit.

## Testing, audits and campaign evidence

- [Native coverage and fuzz testing](TESTING.md)
- [Installed-game playability verification](PLAYABILITY.md)
- [Alert feat delivery packet — testing and evidence](DOCUMENTATION-HISTORY.md#alert)
- [Cadorna Textile House audit (2026-10-24)](audits/cadorna-textile-house.md)
- [Campaign-arc simulator](CAMPAIGN-SIM.md)
- [Central Wilderness audit (2026-10-24)](audits/central-wilderness.md)
- [Character creation — testing and evidence](CHARACTER-CREATION.md)
- [Cleric preparation and Divine Order — testing and evidence](DOCUMENTATION-HISTORY.md#cleric-preparation)
- [Cluebook check (2026-10-08)](audits/cluebook-check.md)
- [Cure Wounds and Healing Word — testing and evidence](DOCUMENTATION-HISTORY.md#healing-spells)
- [Curse of the Azure Bonds: cluebook audit (2026-11-30)](audits/curse-cluebook.md)
- [Death saves and recovery clocks — testing and evidence](RECOVERY-CLOCKS.md)
- [Eastern wilderness audit (2026-10-25)](audits/eastern-wilderness.md)
- [Fighter Action Surge through level four — testing and evidence](DOCUMENTATION-HISTORY.md#action-surge)
- [Fighter Champion — bounded batch #88 — testing and evidence](DOCUMENTATION-HISTORY.md#champion)
- [Fire Bolt through level 4 — testing and evidence](DOCUMENTATION-HISTORY.md#fire-bolt)
- [First adventure audit — issue #13](audits/issue13-first-adventure.md)
- [Gateway to the Savage Frontier: cluebook audit (2026-12-02)](audits/gateway-cluebook.md)
- [Hide — testing and evidence](HIDE.md)
- [Inflict Wounds — testing and evidence](INFLICT-WOUNDS.md)
- [Kobold caves audit (2026-10-25)](audits/kobold-caves.md)
- [Kovel Mansion audit (2026-10-24)](audits/kovel-mansion.md)
- [Kuto's Well audit (2026-10-08)](audits/kutos-well.md)
- [Lizard men's keep audit (2026-10-25)](audits/lizard-keep.md)
- [Magic Initiate — testing and evidence](MAGIC-INITIATE.md)
- [Medicine stabilization and Tactical Mind — testing and evidence](DOCUMENTATION-HISTORY.md#medicine-tactical-mind)
- [Mendor's Library audit (2026-10-24)](audits/mendors-library.md)
- [Monsters without a shot: who lost it, and what it did to the fights](audits/monsters-without-shots.md)
- [Nomad camp audit (2026-10-24)](audits/nomad-camp.md)
- [Podol Plaza audit (2026-10-22)](audits/podol-plaza.md)
- [Pool of Radiance: cluebook audit (2026-11-30)](audits/pool-cluebook.md)
- [Pyramid audit (2026-10-24)](audits/pyramid.md)
- [Ray of Frost through level 4 — testing and evidence](DOCUMENTATION-HISTORY.md#ray-of-frost)
- [Replacing choices on gaining a level — testing and evidence](LEVEL-SWAPS.md)
- [Rest resources — testing and evidence](DOCUMENTATION-HISTORY.md#rest-resources)
- [Rogue attacks — frozen delivery batch — testing and evidence](DOCUMENTATION-HISTORY.md#rogue-attacks)
- [Rolf's tour in C++ and Godot — testing and evidence](DOCUMENTATION-HISTORY.md#rolf)
- [Savage Attacker — testing and evidence](SAVAGE-ATTACKER.md)
- [Saving throws and status effects — testing and evidence](DOCUMENTATION-HISTORY.md#status-effects)
- [Secret of the Silver Blades: cluebook audit (2026-11-30)](audits/secret-cluebook.md)
- [Shared campaign party preview — testing and evidence](DOCUMENTATION-HISTORY.md#party)
- [Shared combat cantrip controls — testing and evidence](CANTRIP-CONTROLS.md)
- [Skill grants — testing and evidence](TRAINING.md)
- [Slums encounter balance audit](audits/slums-encounter-balance.md)
- [Sneak Attack — testing and evidence](SNEAK-ATTACK.md)
- [Sokal Keep audit (2026-10-24)](audits/sokal-keep.md)
- [Spell components — testing and evidence](SPELL-COMPONENTS.md)
- [SRD 5.2.1 rules audit and completion plan](audits/srd-5.2.1-rules.md)
- [Stojanow Gate audit (2026-10-25)](audits/stojanow-gate.md)
- [Temple of Bane audit (2026-10-24)](audits/temple-of-bane.md)
- [Temporary Hit Points — testing and evidence](DOCUMENTATION-HISTORY.md#temporary-hp)
- [Test fixtures](../tests/fixtures/README.md)
- [The whole map with one party (2026-10-25)](audits/whole-map.md)
- [Thrown weapon inventory — batch #58 — testing and evidence](DOCUMENTATION-HISTORY.md#thrown-weapons)
- [Typed damage and defenses — testing and evidence](DAMAGE.md)
- [UI audit](UI-AUDIT.md)
- [Unlimited ranged ammunition — approved SRD exception — testing and evidence](AMMUNITION.md)
- [Valhingen Graveyard audit (2026-10-25)](audits/valhingen-graveyard.md)
- [Valjevo Castle audit (2026-10-25)](audits/valjevo-castle.md)
- [Valjevo old town audit (2026-10-25)](audits/valjevo-old-town.md)
- [Weapon mastery delivery packet — testing and evidence](DOCUMENTATION-HISTORY.md#weapon-mastery)
- [Western wilderness audit (2026-10-25)](audits/western-wilderness.md)
- [Western wilderness sites audit (2026-10-25)](audits/western-sites.md)
- [Wizard spell access — testing and evidence](DOCUMENTATION-HISTORY.md#spell-access)
- [Wizard spell choices — frozen delivery batch — testing and evidence](DOCUMENTATION-HISTORY.md#wizard-spell-choices)


## Earlier platform results from the README

These are historical records retained from the former README, not results of
this documentation review:

| Platform / build | Recorded revision and date | Result |
| --- | --- | --- |
| macOS game | `19805a286`, 2026-12-07 | 461 checks passed. |
| macOS native | `3ab7ac552`, 2026-11-28 | 233 checks passed with installed games. |
| Windows game | `425fe7e6` with MSVC build fixes, 2026-11-27 | 435 of 446 passed in the full run; the other 11 passed individually. |
| Linux game | 2026-11-17 | 337 passed with no skips; both DOS-probe checks and 21 Python tooling tests passed. |

The testing guide contains the [Windows record](TESTING.md#windows-verification-2026-11-23)
and [November Linux route record](TESTING.md#earned-original-rules-campaign-2026-11-17),
as well as the later [December Linux run](TESTING.md#linux-verification-2026-12-03).

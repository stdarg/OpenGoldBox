# OpenGoldBox

An open-source role-playing game engine for SSI's Gold Box games, built with
C++20 and Godot 4.x. It reads your original game data while providing a modern
interface, improved rendering and quality-of-life features.

This project was built using Anthropic's Claude and OpenAI's Codex as a means
to learn how to work with LLMs.

## Games and current status

OpenGoldBox supports every SSI Gold Box game under its original rules.
All games are currently winnable, but many bugs exist; 
an *Unlimited Adventures* design made with the kit also reaches its
designer’s ending. These win conditions do not certify every optional branch.

A new game starts with the original rules; SRD 5.2.1 rules can be chosen
instead for every game but *Unlimited Adventures*, the *Buck Rogers* games and
*The Dark Queen of Krynn*.
See [supported games, dated status and limitations](docs/CAMPAIGN-GUIDE.md#docs-games),
[the player overview](docs/PROJECT-REFERENCE.md#docs-player-overview) and
[SRD feature coverage](docs/RECOVERY-GUIDE.md#docs-srd-coverage) for the detailed records.

**You must supply your own original game files.** They are decoded at runtime
and are not bundled. Optional replacement artwork is available in
[an asset pack](dev_tools/replacement_art_creator/README.md#asset-pack-readme); without it,
the game uses original art.

## Play the game

From a source checkout, install the [build prerequisites](docs/PROJECT-REFERENCE.md#docs-install),
then build and start the game for your platform:

| Platform | Build | Start |
| --- | --- | --- |
| Windows (PowerShell) | `.\build-opengoldbox.cmd` | `.\win-package\opengoldbox.exe` |
| macOS (bash) | `./build.sh` | `open mac-package/OpenGoldBox.app` |
| Linux (bash) | `./build.sh` | `./linux-package/opengoldbox.x86_64` |

On first use, choose a language and point the game at your original game's
folder. See [first-run configuration](docs/CAMPAIGN-GUIDE.md#docs-configuration),
[keyboard shortcuts](docs/CAMPAIGN-GUIDE.md#docs-keyboard),
[command-line options](docs/CAMPAIGN-GUIDE.md#docs-configuration-command-line-options), and
[builds and player packages](docs/PROJECT-REFERENCE.md#docs-build) for details.

## Documentation

- [Campaign guide](docs/CAMPAIGN-GUIDE.md): games, setup, controls, exploration, party flow and saves.
- [Pool of Radiance Deviations](docs/POOL-OF-RADIANCE-DEVIATIONS.md) records differences from the DOS campaign.
- [Feats and characters](docs/FEATS-GUIDE.md): classes, advancement, equipment and combat features.
- [Project reference](docs/PROJECT-REFERENCE.md): architecture, building, tools and contributor workflow.
- [Cross-platform guide](docs/CROSS-PLATFORM-GUIDE.md): what breaks Windows when code is written on macOS or Linux, and how to avoid it.
- [Automated pull request review](docs/NIGHTLY-REVIEW.md): every 30 minutes, the security review, container build and tests, and code review of open pull requests.
- [Asset packs](docs/ASSET-PACKS.md): how the game downloads, checks, installs and loads optional replacement art.
- [Create your own asset pack](docs/CREATE-ASSET-PACKS.md) walks players through installing and sharing their own art.
- [Sound packs plan](docs/SOUND-PACKS-PLAN.md): a plan, not yet built, to extend packs to sound effects.
- [UI style guide](docs/UI-STYLE-GUIDE.md): design goals, screen analysis, OpenGoldBox patterns, colors and review criteria.
- [Recovery guide](docs/RECOVERY-GUIDE.md): rest, resources, conditions and verification records.
- [Spellcasting guide](docs/SPELLCASTING-GUIDE.md): spell behavior, preparation and casting.
- [SRD content reference](docs/SRD-CONTENT-REFERENCE.md): content inventories and approved decisions.
- [Gold Box Easter eggs](docs/EASTER_EGGS.md): hidden content and debug commands in the DOS games (spoilers).

## Security

Report vulnerabilities privately, as the [security policy](SECURITY.md) describes.

## Contributing

Read [contributor guidance](AGENTS.md), [development installation](docs/PROJECT-REFERENCE.md#docs-install)
and [coding style](docs/PROJECT-REFERENCE.md#docs-coding_style). The game, developer tools and reference
demos use the established C++20, Godot 4.x and GDExtension architecture.

For interface reviews, use the [screen worksheet](docs/UI-STYLE-GUIDE.md#3-screen-worksheet)
directly or ask Codex to use the [OpenGoldBox UI skill](.agents/skills/opengoldbox-ui/SKILL.md).
For example, “Use `$opengoldbox-ui` to audit the actions and information needed
when a party enters a training hall under Original rules. Report findings only.”
In Claude Code, invoke the same skill as `/opengoldbox-ui`.

OpenGoldBox was previously named OpenGold. Technical identifiers and save-folder
names retain that name; see [configuration](docs/CAMPAIGN-GUIDE.md#docs-configuration) and
[technical architecture](docs/PROJECT-REFERENCE.md#docs-tech).

## Consolidated topics

- [SRD attribution](#data-rules-srd-521-notice)
- [HQ4x shader attribution and source](#demos-godot-shaders-hqx-readme)


<a id="data-rules-srd-521-notice"></a>
## SRD attribution

This work includes material from the System Reference Document 5.2.1 (“SRD 5.2.1”) by Wizards of the Coast LLC, available at https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative Commons Attribution 4.0 International License, available at https://creativecommons.org/licenses/by/4.0/legalcode.

This work includes material from the System Reference Document 5.1 (“SRD 5.1”) by Wizards of the Coast LLC, available at https://dnd.wizards.com/resources/systems-reference-document. The SRD 5.1 is licensed under the Creative Commons Attribution 4.0 International License, available at https://creativecommons.org/licenses/by/4.0/legalcode. OpenGoldBox uses its Orc and Lizardfolk stat blocks, which the SRD 5.2.1 does not include.

OpenGoldBox extracts a subset of the reference data and implements a limited set of
combat mechanics, character creation and advancement. The fixed party and the Slums
leaders' armor and weapons are authored additions. The character creator's unlimited full-set
attribute rerolls are an OpenGoldBox customization.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/rules/srd-5.2.1/NOTICE.md).

<a id="demos-godot-shaders-hqx-readme"></a>
## HQ4x shader attribution and source

HQx algorithm by Maxim Stepin; C implementation credits Maxim Stepin and
Cameron Zemek; GPU implementation by Jules Blok (CrossVR).

Source: https://github.com/CrossVR/hqx-shader
Pinned revision: 53540f5f0d985c385dc108b41ab89980f2b214f4
Upstream files: glsl/hq4x.glsl, resources/hq4x.png, COPYING.

The shader and lookup table are LGPL-2.1-or-later. See
[the shader license](demos/godot/shaders/hqx/COPYING) and
[adapted shader source](demos/godot/shaders/hqx/hq4x.gdshader);
it can be edited and replaced in the Godot project independently of game code.
Preserve these files and notices when distributing the project and provide the
corresponding shader source with distributions containing this component.

OpenGoldBox modifications: ported to Godot canvas_item syntax, replaced vertex
varyings with fragment texture offsets, expanded YUV matrix and weighted pixel
multiplication into dot products/sums, and explicitly wrote opaque alpha.
The original HQ4x pattern bits, YUV thresholds and 256x256 lookup table are
preserved. The lookup PNG is unmodified and must be sampled as linear data
with nearest filtering, lossless import, and no mipmaps.

This is HQ4x at a fixed 4x scale, not two successive HQ2x passes. Like the xBR
comparison, it filters an image composited onto the demo background first.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/demos/godot/shaders/hqx/README.md).

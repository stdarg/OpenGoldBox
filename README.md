# OpenGoldBox

An open-source role-playing game engine for SSI's Gold Box games, built with
C++20 and Godot 4.x. It reads your original game data while providing a modern
interface, improved rendering and quality-of-life features.

This project was built using Anthropic's Claude and OpenAI's Codex as a means
to learn how to work with LLMs.

## Games and current status

The goal is every SSI Gold Box game under its original rules. The recorded earned routes reach the endings of the eleven fixed
campaigns; an *Unlimited Adventures* design made with the kit also reaches its
designer’s ending. These routes do not certify every optional branch. *Pool of Radiance* also offers SRD 5.2.1 rules.
See [supported games, dated status and limitations](docs/GAMES.md),
[the player overview](docs/PLAYER-OVERVIEW.md) and
[SRD feature coverage](docs/SRD-COVERAGE.md) for the detailed records.

**You must supply your own original game files.** They are decoded at runtime
and are not bundled. Optional replacement artwork is available in
[the new art pack](new-art-pack/README.md); without it, the game uses original art.

## Play the game

From a source checkout, install the [build prerequisites](docs/INSTALL.md),
then build and start the game for your platform:

| Platform | Build | Start |
| --- | --- | --- |
| Windows (PowerShell) | `.\build-opengoldbox.cmd` | `.\win-package\opengoldbox.exe` |
| macOS (bash) | `./build.sh` | `open mac-package/OpenGoldBox.app` |
| Linux (bash) | `./build.sh` | `./linux-package/opengoldbox.x86_64` |

On first use, choose a language and point the game at your original game's
folder. See [first-run configuration](docs/CONFIGURATION.md),
[keyboard shortcuts](docs/KEYBOARD.md), and
[builds and player packages](docs/BUILD.md) for details.

## Documentation

Start with the [documentation index](docs/OpenGoldBox-Guide.md), or choose a route:

- [Player guide](docs/PLAYERS.md): setup, characters, combat, equipment and spells.
- [Campaign guides](docs/CAMPAIGNS.md): individual games and their limitations; routes contain spoilers.
- [Developer guide](docs/DEVELOPERS.md): builds, architecture, formats, tools and art production.
- [Verification records](docs/VERIFICATION.md): test procedures, campaign audits and dated evidence.
- [Project decisions and plans](docs/PROJECT.md): goals, approved decisions, coverage and backlog.

## Contributing

Read [contributor guidance](AGENTS.md), [development installation](docs/INSTALL.md)
and [coding style](docs/CODING_STYLE.md). The game, developer tools and reference
demos use the established C++20, Godot 4.x and GDExtension architecture.

OpenGoldBox was previously named OpenGold. Technical identifiers and save-folder
names retain that name; see [configuration](docs/CONFIGURATION.md) and
[technical architecture](docs/TECH.md).

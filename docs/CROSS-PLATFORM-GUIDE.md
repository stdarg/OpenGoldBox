# Cross-platform guide

[Documentation index](../README.md#documentation)

OpenGoldBox is built and played on Windows, macOS and Linux, and its
contributors (people and AI sessions alike) work on all three. Most work happens
on macOS and Linux, and nothing checks a change on Windows until someone builds
it there: GitHub Actions builds Windows only for a release tag or a manual run.
This guide lists the mistakes that have repeatedly reached `main` from macOS and
Linux and broken the build or the tests on Windows or Linux. It says what to write
instead. Read it before you push C++, a Godot check or a test fixture from a
Mac or Linux machine.

Each rule comes from a real break; the commits named show the fix.

## Contents

- [Before you push](#before-you-push)
- [MSVC compiles what Clang and GCC accept](#msvc-compiles-what-clang-and-gcc-accept)
- [Linux links static libraries in order](#linux-links-static-libraries-in-order)
- [Every clone must run the pre-commit hook](#every-clone-must-run-the-pre-commit-hook)
- [Arithmetic and randomness must match everywhere](#arithmetic-and-randomness-must-match-everywhere)
- [Files, paths and line endings](#files-paths-and-line-endings)
- [Godot windows and screens](#godot-windows-and-screens)
- [Tests that hold up under load](#tests-that-hold-up-under-load)
- [Scripts and tools](#scripts-and-tools)

## Before you push

1. Go through the checklist under each heading below for the lines you changed.
2. After a change to C++ that the Windows build has not seen, either build it on
   Windows yourself or run the Windows job on GitHub Actions for your branch:
   `gh workflow run build.yml --ref <branch>` (about 40 minutes; it also builds
   the macOS and Linux packages). Ask the user before starting it: it uses
   their Actions minutes.
3. If you cannot do either, say so in your report. Don't claim the change
   builds everywhere.

## MSVC compiles what Clang and GCC accept

Every project target builds with every warning as an error: `-Wall -Wextra` on
Clang and GCC (and `-Wshadow` on both, `-Wshorten-64-to-32` on Clang),
`/W4 /permissive-` on MSVC. MSVC's `/W4` reports several things that those flags
do not, so code that builds cleanly on a Mac stops the Windows build. This has
happened after almost every busy week (01b0b207, b593ef60, 1607b5c9, e2701307,
d40a3cd4, eeff84bb). The warnings, most common first:

### Narrowing conversions (C4244)

An `int` expression stored in a `std::uint8_t`, `std::uint16_t` or `float`
(Godot's `real_t`) is an error on Windows. Remember that integer arithmetic
on narrow types is done in `int`, so `a | b` on two bytes is an `int`.

| Builds on Clang, fails on MSVC | Write instead |
| --- | --- |
| `record.flags = value \| 0x32;` (byte field) | `record.flags = static_cast<std::uint8_t>(value \| 0x32);` |
| `std::optional<std::uint8_t> b; b = raw[3] \| 1;` | `b = static_cast<std::uint8_t>(raw[3] \| 1);` |
| `for (const std::uint8_t x : {12, 27})` | `for (const std::uint8_t x : std::array<std::uint8_t, 2>{12, 27})` |
| `item.type = 8 + i;` | `item.type = static_cast<std::uint8_t>(8 + i);` |
| `bytes[n] = cond ? spell(n) : 0;` | `bytes[n] = static_cast<std::uint8_t>(cond ? spell(n) : 0);` |
| `a.stack = a.weight = 3;` (a `uint8_t` from a `uint16_t`) | two separate assignments |
| `[](unsigned v) { set_variable(addr, v); }` where the parameter is `uint16_t` | make the lambda take `std::uint16_t` |
| `const real_t gap = node.get_theme_constant(...);` | `const auto gap = static_cast<real_t>(node.get_theme_constant(...));` |

Clang reports most of these with `-Wimplicit-int-conversion`. Turning it on in
a local build shows them before you push: configure with
`-DCMAKE_CXX_FLAGS="-Wimplicit-int-conversion"` and
`--compile-no-warning-as-error`, build, then read the warnings in the files you
changed. The project does not set this flag itself because existing code has
not been cleaned for it on Clang.

### A name that hides another (C4456, C4457, C4459)

MSVC rejects a local that hides another local in an enclosing block (C4456), a
parameter (C4457), or anything at namespace scope (C4459). The project sets
`-Wshadow` for GCC and Clang, so a Linux or Mac build stops at these before they
reach Windows.

The compilers do not report exactly the same names, so a clean build with one
does not show that another is clean. GCC reports more than MSVC does: a
lambda's parameter or local that hides a name of the function around it, a
constructor parameter named after a member (`Files(Game game) : game(game)`),
and a local alias named after a type of its own class. Clang's `-Wshadow` leaves
out the lambda's names and the constructor's parameters, so those pass on a Mac
and stop the Linux build.

The trap is that the hiding can start in a file you never touched. When
`combat_session.cpp` began to include `camp_magic.h`, the header's
namespace-scope `constexpr int heal = 236, barkskin = 290, ...` made a dozen
locals with the same names in `combat_session.cpp` into errors (d40a3cd4).

- Before adding a namespace-scope constant or function to a header, search the
  files that include it (and those that will) for locals of the same name.
- Don't reuse a name in a nested block: `items` inside a loop over `items`, a
  second `id`, `member` or `count` further down the same function, or a
  lambda parameter with the name of a local.
- Name a test's function parameters apart from the file's globals; a
  `game` parameter in a file with a global `game` fails.

### Signed and unsigned compared (C4389)

`unsigned_value == (flag ? 4 : 2)` compares unsigned with `int`. Write
`(flag ? 4U : 2U)`, or make both sides the same type.

### Include what you use

libc++ (macOS) and libstdc++ (Linux) pull in many headers through others; MSVC's
library does not. A file that calls `std::ranges::none_of` without
`#include <algorithm>`, or names `std::array` without `#include <array>`,
compiles on a Mac and fails on Windows. Include the header for every
standard-library name a file uses.

### Iterators are not pointers

`std::find` on a `std::array` returns a pointer in libc++ and a class in MSVC's
library, so `const auto *it = std::find(table.begin(), table.end(), x);`
fails on Windows. Write `const auto it = ...`.

### Function-local constexpr tables must be static

MSVC gives a lambda its own copy of a plain `constexpr` local array, so
`std::ranges::find(table, x) != table.end()` inside the lambda compares
iterators into two different arrays and is wrong for every `x`. It broke
spell choice on Windows only (466645a5). Declare every function-local table
`static constexpr`. `tools/static_tables.py` finds the ones that are not, and
the `opengold_static_tables` test fails when a new one appears.

### GCC 14 and 16 report what Clang does not

The Linux packages build with GCC 14 at `-O2`, also with every warning an
error. Its `-Warray-bounds` misfires on a vector assigned from a one-element
braced list: `groups = {picked};` stopped the Linux build (538a7f3d). Write
`groups.assign(1, picked);`. A Mac or Windows build doesn't show these
warnings; the Linux job on GitHub Actions does.

GCC 14.2, the one that builds the packages, also rejects a `const` loop variable
that copies a `std::pair` or `std::tuple`, with a structured binding or without
one (`-Wrange-loop-construct`):
`for (const auto [number, name] : {std::tuple{9, "a"}, std::tuple{38, "b"}})`
stopped the automated review's build of every pull request (1dac40f69). Bind by
reference: `const auto &[number, name]`. GCC 15 and 16 accept the copy, so a
Linux contributor's build doesn't show it, and the pull request job on GitHub
Actions builds only two test targets with GCC 14. A copied aggregate or
`std::array` of plain values is accepted by all of them.

GCC 16, which Linux contributors build with (Bazzite's and Homebrew's), misfires
in three more ways, all at `-O2`. Each of these stopped the build (2b1c2357):

- `-Wdangling-pointer` on a `?:` whose branches each build an object from
  braced lists, such as
  `return readied ? Message{"{item} (readied)", {{"item", name}}} : Message{"{item}", {{"item", name}}};`.
  Write separate `if` statements that each `return` or assign their object.
- `-Wdangling-reference` on a `const` reference bound to what a
  reference-returning function gives back from a temporary argument:
  `const auto &fields = required_node<Control>(*this, "Margin/Rows");`, where
  the string becomes a temporary `NodePath`. Name the path first:
  `const NodePath fields_path{"Margin/Rows"};`. GCC 14.2 and 15 report this one
  too: it stopped their builds behind the loop above (d2d3c77e3).
- `-Wmaybe-uninitialized` inside `std::vector`'s destructor when vectors are
  built inside a temporary aggregate or a nested braced list:
  `module.create({{12, 6, std::vector<Terrain>(72)}, participants}, 5)`. Name
  the aggregate, `const Encounter encounter{...};`, and build an inner
  aggregate as its own variable before the outer one.

## Linux links static libraries in order

The game's code is split into static libraries, each linking only the ones
below it (the comments in `CMakeLists.txt` give the layers). macOS's linker
searches every library for a missing symbol, so a call that reaches up a layer
links there. GNU ld on Linux reads the libraries in command-line order and fails
with `undefined reference`: `class_facts.cpp` in `opengold_original_systems`
called `detail::saving_throw_modifier` from `combat_session.cpp` in
`opengold_rules_original`, and the class facts test linked on Macs only
(2b1c2357).

- Before calling a function from another library's source file, check that
  your file's library links that library in `CMakeLists.txt`.
- If it doesn't, move the function down into your library. Don't add the link:
  it inverts the layers, and Core, which links the lower library alone, still
  fails.

## Every clone must run the pre-commit hook

Every `if`, `else` and loop body needs braces, and only the pre-commit hook
checks this: neither the build nor ctest does. The hook lets a commit through
unchecked when it can't run clang-tidy:

- in a clone or cloud session where `core.hooksPath` isn't set,
- on a machine without LLVM 23's `clang-tidy` on `PATH` (Homebrew's LLVM, on
  macOS and Linux alike, is keg-only: add `$(brew --prefix llvm)/bin` to
  `PATH`), or with no configured build for `compile_commands.json`.
  The hook then prints `braces NOT checked` and commits anyway,
- with `git commit --no-verify`.

Twenty commits on 2026-12-10 left 86 unbraced bodies in `combat_session.cpp`,
`combatant.cpp`, `combat_session_impl.h` and `dark_queen_progression.h`. The
hook checks every line of a staged file and of the project headers it includes,
so the next commit to stage those files was refused for lines it didn't write
(328cc78a braced them).

- In every new clone or cloud session, run
  `git config core.hooksPath tools/git-hooks` before the first commit.
- Treat `braces NOT checked` as a failure: put clang-tidy on `PATH`, configure
  a build, and commit again.
- Don't commit with `--no-verify`. If the hook refuses lines you didn't write,
  brace them in a commit of their own:
  `clang-tidy -p build/<preset> --fix <file>`.

## Arithmetic and randomness must match everywhere

The campaign routes and earned endings replay the same dice on every platform,
and a single differently rounded number sends a route down another path.

- Every target compiles with `-ffp-contract=off` (d201e475). Clang on arm64
  otherwise fuses `a * b + c` into one instruction that rounds once, and an
  area-spell aim fell the other way on Macs only. Don't remove the flag, and
  don't rely on `std::fma` or `-ffast-math` in rules code.
- Don't store a standard random engine with its stream operators: libc++, MSVC
  and libstdc++ write `std::mt19937` differently, and saves failed to load
  across platforms (9cc3d58a). Use the project's `MersenneTwister`.
- Don't use the standard distributions (`std::uniform_int_distribution` and the
  rest) in anything a save, a route or a test result depends on: each standard
  library may turn the same engine output into different numbers.
- Don't let a result depend on `std::unordered_map` or `std::unordered_set`
  iteration order, or on the order `std::sort` leaves equal elements: both
  differ between standard libraries. Sort with a complete ordering, or use
  `std::stable_sort`.

## Files, paths and line endings

- **Line endings.** Windows checkouts use CRLF (`core.autocrlf=true`), whatever
  the repository stores. A test that compares a tracked file byte for byte, or
  splits it on `"\n"` without stripping each line, passes on macOS and fails on
  Windows. Give such a file `text eol=lf` in `.gitattributes`, as the save
  schemas have, or strip `\r` when reading.
- **Write fixtures in binary.** `std::ofstream` in text mode writes `\r\n` on
  Windows. A fixture another program reads (a Godot check splitting it into
  lines, a byte comparison) must be opened with `std::ios::binary`. The DOS
  transfer checks failed on Windows because `names.txt` was not (d40a3cd4).
- **Paths are not ASCII.** `std::filesystem::path::string()` throws on Windows
  for a character outside the system code page. Use `opengold::path_text()`
  (`opengold/path_text.h`). Test sources are not compiled as UTF-8 on MSVC:
  write non-ASCII literals as `u8"\uXXXX"`.
- **Case.** Windows and macOS find `Foo.h` when you write `foo.h`; Linux and an
  exported Godot game do not. Match a file's case exactly in includes,
  `res://` paths and data references.
- **No title in a file name.** Windows rejects `: ? * " < > |`, and a game's
  title can hold one: a folder named for "Buck Rogers: Countdown to Doomsday"
  could not be made (`buck_rogers_walls_tests.cpp`).
- **No POSIX-only calls or places.** `/tmp`, `HOME`, `<unistd.h>`, `popen` and
  `setenv` don't exist on Windows. Wrap them in `#ifdef _WIN32` as
  `diagnostic_log.cpp` and `save_file.cpp` do. Tests that need a home folder
  set `HOME`, `APPDATA` and `XDG_DATA_HOME` together.
- **Open files are locked on Windows.** A file that is open, or an executable
  that is running, cannot be deleted, renamed or overwritten. Close a file
  before you replace it, and don't relink a test binary while ctest is running
  it.
- **A leading dot hides a file only on macOS and Linux.** Godot's `DirAccess`
  leaves out hidden entries unless `include_hidden` is set, and on Windows
  "hidden" is a file attribute, not a name that starts with a dot. So
  `get_directories_at()` lists `.remove-…` and `.install-…` folders on
  Windows only. A check that compared the pack folder's listing right after a
  cancel failed the Windows release build while the sweeper was still
  deleting the cancelled pack (`asset_pack_tests.gd`, `pack_folders`). Filter
  dot-names yourself when they must not count.

## Godot windows and screens

- **The screen may be smaller than the game's view.** The game's view is 1920
  x 1080 units, but a player's screen, or a developer's (one Windows machine
  here has a 1600-pixel-wide screen), may be narrower. There, the window opens
  smaller than 1920 x 1080 and the canvas is scaled. A check that needs a size
  must set it (`root.size = Vector2i(1920, 1080)`). A check that reads rendered
  pixels must map canvas positions through `root.get_final_transform()`
  (d40a3cd4, `weapon_set_tests.gd`).
- **Popups clamp to the physical screen.** Godot's `Window.popup(rect)` and
  `popup_centered()` shrink a window to the screen's usable size, even a window
  embedded in the game's view. A window fitted to the view (the character
  sheets) came up short on smaller screens (d40a3cd4). Size and place such a
  window first, then call `popup()` with no rectangle, or `move_to_center()`
  and then `popup()`.
- **Don't change a theme in use item by item.** Each `set_font_size` or
  `set_constant` on the root's theme re-themes every control. Doing that for
  every size on each resize took six seconds on Windows and timed out checks.
  Build a new theme and assign it once (`display_layout.gd`).
- **A coroutine outlives its node.** `await get_tree().process_frame` in a
  node's script resumes on the next frame even if the node was freed in
  between. Godot then reports "Object was deleted while awaiting a callback",
  and it can crash. In a script whose node can be freed (scene changes, a
  closing dialog), defer with `call_deferred` or a one-shot signal connection
  to a method; Godot drops those when the node goes.
- **Give back what you hand to the engine.** A logger added with `add_logger`
  that the game never removed made the engine call into freed code at exit, an
  "Access violation" after the check had passed (4c3965e6).
- **Screenshot checks need a window.** Run them without `--headless`; on
  Windows they hang under it.

## Tests that hold up under load

The full suite runs many Godot instances at once (`ctest -j`), and Windows
machines run it more slowly than the Macs that wrote most checks.

- Wait for a condition with a frame-counted or event-driven loop and a
  generous limit, never a fixed short wall-clock time. Leave a check's
  `TEST_TIMEOUT` room for a machine three times slower than yours.
- **Limit a wait by the clock its work runs on.** Under `--fixed-fps 60` each
  frame moves the game on a sixtieth of a second, however long the frame took.
  Combat, scripts and animations run on that clock, so count frames
  (`Engine.get_process_frames()`). Only worker threads, sound and other
  processes run in real time.
- **A windowed check counts frames too, and draws only what it reads.**
  `GRAPHICAL=ON` runs without `--headless` and without its `--fixed-fps`, so
  pass `--fixed-fps 60` in `GODOT_ARGS`. Without it the game's clock follows
  the wall: the Admin Panel check read a 3-second note eight frames after its
  key, at eight times speed, and failed wherever a frame took over 47 ms.
  Turn the render loop off (`RenderingServer.render_loop_enabled = false`)
  unless the check reads every frame, and draw the one it reads
  (`tests/render_once.gd`). The automated review's container draws in software,
  with a thread for every core in each window, inside a share of twelve
  processors: two checks that drew every frame took 92 and 115 s there
  against a limit of 120, and 11 and 18 s once they stopped (e174a96b6).
- **List a windowed check for `godot_window`.** Where the display is Xvfb,
  checks started in the same moment can take the same display number. Only
  one server starts, and `xvfb-run` fails the others as they end, though
  their checks passed: `player_weapon_pose` and `fight_record` did, started
  beside `goblin_bow`. `RESOURCE_LOCK godot_window` in
  `src/OpenGoldBox/CMakeLists.txt` runs them one at a time there.
- **Ask again later, not in every frame.** A check that polls for something
  which takes seconds to change spends its time polling. The goblin room
  check asked for each unanswered hover in every frame of its fight, three
  frames each time: 8,855 times, 196 of its 243 seconds. Asking again after
  half a second of the fight, it asks 317 times.
- A failed `require()` in a check must end the run (`quit(1)` and return). A
  check that keeps going after a failure, or retries, surfaces as a timeout
  and hides the real message.
- **`quit(1)` alone does not fail a check.** The script runs on, and a later
  `quit(0)` replaces the exit code. Follow it with `assert(condition, message)`,
  whose script error `run_godot_test.cmake` looks for.
- Don't share files, saves or settings between checks that can run at the same
  time: give each its own `WORK` or `USER_HOME`. A native test takes a
  `TemporaryDirectory` (`tests/temporary_directory.h`): the system's temporary
  folder is shared with suites from other worktrees.
- **Loading a save rolls new dice**, except on Easy. A check that needs the
  save's own dice sets `game/difficulty` to `easy` in its settings, or passes
  `--fixed-seed` to keep them at any difficulty.

- **Press and release a synthetic click in the same frame.** A windowed check
  receives the real mouse as well. Windows sends a mouse move whenever a
  window opens under the cursor, as other checks' windows do under load. A
  check that sends a press with `Input.parse_input_event`, waits a frame, and
  then sends the release can have that move land in between, and the click is
  lost. Send both with `root.push_input` before awaiting anything
  (`town_sheet_view_tests.gd`, `click()`).
- **Don't let a roll decide the result.** A check that takes whatever the dice
  gave must hold for every roll. The Hard-difficulty check lowered the first
  score it could; when a fighter rolled Strength above 18/70, that step freed
  two points instead of one, and the check failed about one run in six
  (`original_creation_view_tests.gd`, `check_hard`). Choose what the check
  acts on so the roll can't change the expected outcome, or roll until the
  case you need comes up, as the Constitution check does.
- **A check that sometimes fails can be reporting a real bug.** The Slums
  audit failed now and then because a party card's tooltip kept "Poisoned"
  after the poison ended. The cards were laid out again only when their rows
  changed, and the rows don't hold conditions, so the tooltip was right only
  when the turn changed at the same moment (`combat_party_rows.gd`,
  `set_rows`). Find out why a check fails before you loosen it. A value the
  game updates when it draws needs one frame before a check reads it.
- **A node announces itself again when it moves.** `SceneTree.node_added`
  fires every time a node enters the tree, including when it's reparented. A
  handler that connects signals there must check `is_connected` first, or
  each move logs "Signal is already connected" errors (`game_lifecycle.cpp`,
  `connect_once`). A check can catch engine errors with a GDScript `Logger`
  added by `OS.add_logger` (`tests/raised_errors.gd`).
- To flush out a flaky check, run the Godot checks repeatedly under load:
  `ctest --preset game -j12 -L godot --repeat until-fail:3`, then repeat the
  one that failed alone with `--repeat until-fail:20`.

## Scripts and tools

- Write tools in Python, not shell, so they run on Windows. A tool that must
  be a shell script needs a `.cmd` twin (`build.sh` and `build-opengoldbox.cmd`).
- On Windows, `python3` and often `python` are Microsoft Store stubs. CMake
  finds Python with `find_package(Python3)`; don't hard-code `python3` in a
  command a test or a hook runs.
- Shell scripts and git hooks check out with LF (`.gitattributes`); a new
  shell script elsewhere needs the same rule, or its CRLF shebang fails on
  macOS and Linux.
- Don't put a worktree's absolute path, a home folder or a drive letter in
  anything committed.

# What paid off and what didn't

Figures are from merged pull requests on one Linux laptop. Measure again on yours.

## Paid off

| Do this | PR | Effect |
|---|---|---|
| Renew stale fight records | #1226 | `treasure_earned_ending` 7,173 to 29 s |
| Play identical fights once, copy a loaded campaign | #1225 | Treasure walk 6x faster |
| Stop drawing frames nobody reads | #1278 | Death check 38 to 7 s |
| Run headless checks with `--fixed-fps` | #1114 | `town_sheet` 26 s headless |
| Keep values that can't change during a run | #1206, #1207, #1242 | SRD 5 party tests 149 to 31 s |
| Compute per creature, not per aimed square | #1208 | `darkness_route` 99 to 51 s |
| Skip pricing steps that can't shorten a path | #1227 | Treasure walk 23% fewer instructions |
| Call recursive Godot setters on the root only | #1243 | Area events 190 to 125 s |
| Reuse a built screen between cases | #1245 | Area events 122 to 68 s |
| Keep a test's dice instead of retrying | #1244 | Weapon sets check down from up to 180 s |
| Load small copies of large pictures | #1288 | Character check 15% fewer instructions |
| Add missing glyphs as a fallback font | #1007 | No more system font searches |
| Build the Linux preset with `-g1` | #1276 | Relink 12 to 8 s |
| Ask again after a pause, not in every frame | e174a96b6 | Goblin room check 236 to 66 s |
| Give the new art only to the checks of the new art | 10148d7c2 | Original creation check 28 to 18 s |
| Make sheet thumbnails from the small copies | 10148d7c2 | Creation explorer part 117 to 78 CPU s |

Also check theme changes: each one re-themes every control, so build a theme and assign it once.

## Dropped

- Precompiled headers: 0 to 16% per file. Code generation dominates.
- Caches keyed by modification time: a rewrite can keep the time. Hash the bytes.
- Hiding work from a test (no portrait sheet): it moves the cost out of sight.
- Micro-fixes (each under 0.5%): shared movement board, returning the command list by reference,
  show/hide lookup cache, reused string stream.
- One software rasterizer thread for each window (`LP_NUM_THREADS=1`): the review container was
  throttled less, but checks that must draw took two to three times longer and one ran out of
  time.

## Traps

- A skipped game check takes half a second and reads as a huge gain.
- `TMPDIR` needs a real disk with no `.git` above it.
- A headless check can use 1.5 GB. On a shared machine run `tools/prepush_tests.py --jobs 2` or
  `ctest --parallel 2`.
- `tools/prepush_tests.py` compares with `origin/main`. From a fork, pass `--base upstream/main`.
- Moving lines in a file with translated strings requires `python3 tools/localization.py`.
- Time one compile with `CCACHE_DISABLE=1` and a real output file.
- A check counts frames and the game counts seconds: a hover that ends after four seconds ends
  sooner, in frames, on a busy machine. Begin the timed thing again before each look.
- Without `perf`, `gdb` can sample one process, but it counts waiting as work. A few lines of C
  around `perf_event_open` count a command's instructions where `kernel.perf_event_paranoid` is 2
  or less.
- Time a thing alone before acting on a sample. A sampler on a busy machine gave 75 ms to read
  the tour's scene file; alone it takes 15, and a row's template half a millisecond. Keeping the
  files read (#1466) took one check from 1,108 scene reads to 51 and under 2% off its
  instructions.
- A check's own instruction count varies: 102 to 109 G for the events of one area on one build,
  and by half for the Slums events, whose fights follow the dice. Run both builds more than once.
- The automated review's container draws windows in software, with a thread for every core in each
  window, inside a share of twelve processors. A check that draws every frame there slows every
  check beside it. Time a windowed check in that container too.

## Deeper

Official Godot is stripped. For engine or `.gd` frames, build the same version with symbols, import
the project once, and pass it to `profile --godot`. For exact call trees use callgrind on a short
run. To find the commit that slowed a test, bisect on instructions.

## Open

- Rebuild time: build only the target in use, split `campaign_party.h`, or add an `-O1` preset.
- Skip the Godot editor import when its inputs haven't changed.
- Unmerged when written: a font baked at build time and binary `.mo` catalogs.
- Every line of the game's log also goes to the system journal, some 450 lines a second while
  the suite runs.

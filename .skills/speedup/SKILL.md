---
name: speedup
description: Make the OpenGoldBox game, its tests, or its build faster. Use for slow tests, long suite runs, slow loads or screens, slow rebuilds, profiling, flame graphs, and for measuring whether a change made anything faster.
---

# Speedup

Measure before you guess. Then ask what work nothing looks at: frames nobody sees, repeated fights,
oversized images, and files read a byte at a time were the big wins. More `ctest` jobs hide that
cost without removing it.

From the repository root, with a built folder (needs Python 3):

```bash
s=.skills/speedup/scripts/speedup.py
python3 $s slowest                                    # from past runs
python3 $s measure -R '<test>$' --out build/speedup/before.json
python3 $s profile <test>                             # Linux perf; on macOS use Instruments
# change one thing and rebuild
python3 $s measure -R '<test>$' --out build/speedup/after.json
python3 $s compare build/speedup/before.json build/speedup/after.json
```

On Windows, run the script with `py -3`. Add `--build build/<preset>` unless it's `build/linux`.
Game checks need `OPENGOLD_GOLDBOX_DIR` set to the folder holding your games. In a profile, read the
inclusive list: the fix is usually in a caller.

## Trust

- Instructions (Linux only) judge CPU work. They miss system calls, so check CPU seconds too.
- Wall time depends on load and heat. Alternate before and after runs; never compare runs hours
  apart.
- A run cut off by a time limit has partial counts.
- Routes follow dice. Compare the commands played (or several seeds) before blaming a commit.
- A stale committed fight record stops its story test. Renew it with
  `OPENGOLD_FIGHT_RECORD_RENEW=1`, then copy the build's record to `tests/fight-records/`.

## Finish

Show the behavior is unchanged: compare saves, screenshots, or route summaries byte for byte. Run a
new cache beside the old path and abort on a difference. Say what coverage you dropped, if any. Run
the full suite, and quote your numbers with how you got them.

The pointers in `.claude/skills/speedup` and `.agents/skills/speedup` repeat this file's
description. Change all three together.

Before choosing a target, read [what paid off and what didn't](references/findings.md).

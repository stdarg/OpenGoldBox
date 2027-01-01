---
name: self-review
description: Review your own change before pushing it or opening a pull request. Use before every push, when addressing review comments, and when asked to self-review.
---

# Self-review

Run after the last edit, from the root of the checkout:

```
python3 -B tools/self_review.py
```

On Windows `python3` is usually the Microsoft Store's stub: run `py -3 -B tools\self_review.py`,
or use the Python 3 that CMake found for the build. The change is compared with `upstream/main`,
or with `origin/main` in a clone that has no `upstream` remote, or with the local `main` when
there is neither, which may be far behind. The last line printed says which; `--base` names
another branch.

Fix each finding, or say in the pull request why it does not apply. Then ask of the diff:

- **Cache, shortcut, or second path.** Is every input in the key? Is it bounded and locked? Does
  a test compare it with the full path (empty, zero, downed, unreached), to the last bit?
- **Preconditions and values.** Is a rule that lives only in a comment enforced by a type or an
  assert? What if `front()`, an optional, or `get_node` finds nothing? Is a constant written twice?
- **Blanket switch** (a flag, a frame rate, an inherited property). Who else depended on the old one?
- **Tests.** Is each new function tested, with every input varied? Would the test fail without
  the line it protects? A check skipped because a command is not offered proves nothing.
- **Godot checks.** Is each wait on a thread, file, or process bounded by the clock, leaving
  time to say what failed? Does the check restore what it changed, even on failure?
- **Files.** Is build output outside the source tree and also made for releases? Are fixtures
  regenerated whole and consistent? Do scripts work with relative paths and on Windows?
- **Section maps.** Does a file that opens with a map list each function you added?
- **Scope.** Do brace-only or formatting changes have their own commit?

The normal build stops at shadowed names. For narrowing (MSVC rejects it too), build as the
cross-platform guide's "Narrowing conversions" says, save the output, and pass it with
`--warnings FILE`.

## The description and review replies

- Name the platform, compiler, commit, and pass, skip, and failure counts. Say which of MSVC,
  Clang, and GCC 16 were not tried, and whether branches were tested only merged together.
- A failure is not "flaky" until it happens without the change too. Quote its message. A break
  inherited from `main` is fixed in its own pull request.
- Answer each review finding: what changed, or why nothing did.

## Keeping this current

When review finds something this missed, add a line here, or a rule in `tools/self_review.py`
with a case in `tests/self_review_tests.py` if text alone can show it.

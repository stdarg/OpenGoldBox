## Use the ./docs folder
Start with [the documentation index](README.md#documentation), then read the relevant
section of [the project reference](docs/PROJECT-REFERENCE.md) or one of the five
gameplay guides. The project reference separates current contributor instructions
from the historical implementation plan.
Do not blindly read all the documents, just search for relevant documents by name or keywords in the contents.

Before any UI work, including advice, audits, mockups, implementation and verification,
read and apply [the OpenGoldBox UI style guide](docs/UI-STYLE-GUIDE.md) and use the
`opengoldbox-ui` skill.

Read [the cross-platform guide](docs/CROSS-PLATFORM-GUIDE.md) before writing or
modifying C++ on any platform. Apply its guidelines while coding to keep Windows,
macOS, and Linux builds working, and use its checklist before pushing. Also read
the guide before pushing a Godot check or test fixture written on macOS or Linux.

## 1. Think Before Coding

**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.

## 2. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

## 3. Surgical Changes

**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

## 4. Goal-Driven Execution

**Define success criteria. Loop until verified.**

Transform tasks into verifiable goals:
- "Add validation" → "Write tests for invalid inputs, then make them pass"
- "Fix the bug" → "Write a test that reproduces it, then make it pass"
- "Refactor X" → "Ensure tests pass before and after"

For multi-step tasks, state a brief plan:
```
1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it
work") require constant clarification.

## 5. Verify Your Work Through Tests

**Do not assume your code works, verify it through tests.**

While working on a task, after each change run only the tests that are directly related to the change; we do not have the time to run every test after every single change.

Always run the full test suite for the software you are modifying (the game, the demos, a dev tool) when you complete a task. A change to the game needs the game's suite, not the demos'.

For the game, run that suite with `tools/prepush_tests.py`. It leaves out the playthrough tests (ctest label `playthrough`: the campaign routes, the walks of every map and the earned endings, which take most of a full run's time) when the change touches no campaign or rules code or data: nothing under `src/OpenGold.Core`, `src/OpenGold.Formats`, `src/OpenGold.Rules*`, `data/` or `tests/fight-records/`, and no native test source (`tests/*.cpp`, `tests/*.h`). A change that touches any of those runs every test; build files, tools, documentation and the Godot project do not. The script compares the work with `origin/main`, prints which suite it runs and why, and takes `--full` to run everything. A run without the playthrough tests counts as the full suite for such a change.

The script runs ctest only, so build first (`./build.sh`, or `build-opengoldbox.cmd` on Windows). It runs the tests in `build/<preset>` and defaults to `--preset macos-universal`: on Linux pass `--preset linux`, and on Windows pass `--preset game` (`build\game`) from a shell where `ctest` is on `PATH`, such as one set up by `VsDevCmd.bat`.

Documentation-only changes need no tests.

## 6. Do your work on a branch

Work on a new branch from origin/main. Before you send a change, run the full test
suite for the software you are modifying (for the game, `tools/prepush_tests.py`,
section 5) and ensure all tests pass.

## 7. Write readable code

- Use clear names: remaining\_hit\_points, not hp2; verbs for actions (apply\_damage), nouns for values (damage\_roll).
- Keep functions small and single-purpose. A reader should quickly see what a function promises to do.
- Prefer straightforward control flow: early returns often beat deeply nested if blocks.
- Make ownership explicit: values by default, references for non-owning required inputs, std::unique\_ptr for exclusive ownership, and avoid owning raw pointers.
- Let types communicate meaning: scoped enums, strong domain types where useful, const for immutable inputs, [[nodiscard]] on results callers must handle.
- Avoid hidden state and clever side effects. Make mutations and error handling visible at call sites.
- Use standard-library algorithms and containers when they express the operation more directly—but don’t compress logic into inscrutable one-liners.
- Keep headers lean: expose the public interface, hide implementation details, and avoid unnecessary dependencies.
- Write comments for why a choice or constraint exists, not to narrate code the reader can already see.
- Never insert a new declaration between a comment and its subject: put it above the comment or below the subject.
- The largest files open with a map of their sections; keep it true when you add, move or remove a section.
- Follow the recipe beside a catalog when you extend it, and keep it true: "To add ..." in `spell_table.h` and `magic_items.h` (SRD rules), `original_spells.h`, `ecl.h` (script commands) and `save_version.h`.
- Test behavior at meaningful boundaries. Clear tests double as executable examples of intended use.
- Use blank lines for readability before and after functions and methods, as well as any
  C++ block.

A useful rule: a capable teammate should be able to infer ownership, invariants, inputs, outputs, and side effects from the type signatures and a quick read of the function body.

Always adhere to the [C++ Core Guidelines by Stroustrup and Sutter](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#main). Good style promotes readability and correctness.

Always adhere to the rules laid out in Scott Meyers' Effective Modern C++.

## 8. Keep the Git Repository Tidy

- Do a git pull from origin / main before working.

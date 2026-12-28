#!/usr/bin/env python3
"""Run the game's test suite before a push to main (CLAUDE.md, 5).

The playthrough tests (ctest label "playthrough": the campaign routes, walks
and earned endings) depend only on the campaign and rules code and the game
data. A change that touches none of that cannot change their result, so this
leaves them out; any other change runs the full suite.

Usage: tools/prepush_tests.py [--preset NAME] [--base REF] [--full] [-- ctest args]
"""
import argparse
import os
import subprocess
import sys

# What the playthrough tests are built from and read.
PLAYTHROUGH_INPUTS = (
    "src/OpenGold.Core/",
    "src/OpenGold.Formats/",
    "src/OpenGold.Rules/",
    "src/OpenGold.Rules.Original/",
    "src/OpenGold.Rules.Srd5/",
    "data/",
    "tests/fight-records/",
)
# Native test sources: the playthrough tests' own code is among them.
NATIVE_TEST_SUFFIXES = (".cpp", ".h")


def git(*arguments):
    return subprocess.run(("git",) + arguments, check=True, capture_output=True,
                          text=True).stdout.splitlines()


def changed_files(base):
    """Every file that differs from `base`: committed, uncommitted and untracked."""
    merge_base = git("merge-base", base, "HEAD")[0]
    files = set(git("diff", "--name-only", merge_base))
    files.update(git("ls-files", "--others", "--exclude-standard"))
    return sorted(files)


def needs_playthroughs(path):
    if path.startswith(PLAYTHROUGH_INPUTS):
        return True
    return path.startswith("tests/") and path.endswith(NATIVE_TEST_SUFFIXES)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--preset", default="macos-universal",
                        help="the build preset whose tests run (build/<preset>)")
    parser.add_argument("--base", default="origin/main",
                        help="the branch the change will be pushed to")
    parser.add_argument("--full", action="store_true",
                        help="run the playthrough tests whatever changed")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 6,
                        help="tests run at once (default: one per processor)")
    parser.add_argument("ctest", nargs="*", help="more arguments for ctest, after --")
    options = parser.parse_args()

    files = changed_files(options.base)
    reasons = [path for path in files if needs_playthroughs(path)]
    command = ["ctest", "--test-dir", os.path.join("build", options.preset),
               "-j", str(options.jobs)]
    if options.full or reasons:
        why = "--full was given" if options.full else (
            f"{len(reasons)} changed file(s) are campaign or rules code or data, "
            f"such as {reasons[0]}")
        print(f"Full suite, playthrough tests included: {why}.")
    else:
        print(f"Suite without the playthrough tests: none of the {len(files)} changed "
              "file(s) is campaign or rules code or data.")
        command += ["--label-exclude", "playthrough"]
    sys.stdout.flush()
    return subprocess.run(command + options.ctest).returncode


if __name__ == "__main__":
    sys.exit(main())

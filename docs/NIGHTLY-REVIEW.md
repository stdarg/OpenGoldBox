# Automated pull request review

[Documentation index](../README.md#documentation)

Every 30 minutes a Linux machine reviews each open pull request on
`stdarg/OpenGoldBox` that is new or has new commits since its last review, posts
the review on the pull request, squash-merges it if it is clean and its author is
trusted, and pushes a one-line summary to a phone through
[ntfy](https://ntfy.sh). The tool is in `tools/nightly_review/`; it and its timer
keep the name from when it ran once a night.

## What a review does

For each open pull request that isn't a draft and has no review of its current
head commit yet:

1. **Security review.** Claude reads the diff, looking for code that runs at
   build or test time and reaches outside its build, network access, reads of
   credentials or the home folder, obfuscated payloads, changes to the review
   tool itself, and security bugs in the game. Anything but a clear "safe"
   verdict stops here: the pull request isn't built, and the comment says a
   person should read it first. The reviewers read the first 300,000 characters
   of the diff, code before catalogs. Catalog hunks that change only `#:`
   source-reference comments are left out of it: a moved source line renumbers
   thousands of them, and they are comments from which the game loads no text.
2. **Build and tests in a container.** The pull request's files are built with
   the `linux` preset and GCC 14 (AlmaLinux 8, as the Linux package is built),
   and its tests run there: the full suite when it touches campaign or rules
   code or data, else the suite without the playthrough tests, by
   `tools/prepush_tests.py`'s rule. A run stops after 4 hours.
3. **Code review.** Claude reviews the diff and the build and test result
   against `CLAUDE.md`'s readable-code rules and the
   [cross-platform guide](CROSS-PLATFORM-GUIDE.md), taken from `main`.
4. **Comment.** The three results go into one comment on the pull request, posted
   with the machine's `gh` login. A hidden marker names the commit reviewed, so a
   new push gets a new review and an unchanged pull request is left alone.
5. **Merge.** The reviewed commit is squash-merged when the build and tests
   passed, the code review ends in a clean verdict (nothing found, or only nits),
   every GitHub check passed (the run waits up to 30 minutes for them), and the
   author is in `MERGED_AUTHORS` in `nightly_review.py`. Otherwise it stays open
   and the phone message says why. The tests ran on the pull request's own
   commit, not on its merge with a `main` that has moved since. Nothing updates
   the main checkout after a merge.

After the last pull request, one ntfy message lists each one's outcome, such as
`#612 passed, squash-merged; #613 tests failed, not merged; #614 flagged by the
security review`. A run with nothing to review sends nothing. A pull request
whose review breaks is listed as `review failed` and the others go on; it is
tried again a day later, or at the next run once it has a new commit. When it is
Claude that fails, such as at a usage limit, the message gives Claude's reason
once per commit, and every run tries again until it answers. A run that fails before reaching
the pull requests sends "pull request review failed" with the error.

Runs never overlap: one that takes longer than 30 minutes is left to finish, and a
single run right after it picks up what changed meanwhile.

## Why it is safe to build strangers' code

Building a pull request runs its code: CMake scripts, compiled tests, Godot
checks and Python tools. Only step 2 does that, and only in the container:

- no network (`--network=none`), all capabilities dropped, no new privileges,
  a read-only root, rootless Podman, and limits on memory, CPUs and processes;
- it sees only the pull request's files, copies of godot-cpp and Zstandard, and,
  read-only, Godot, its export templates and the game files the tests need. No
  home folder, SSH key, `gh` token or Claude login is inside.

Everything that holds a credential runs on the host and never runs the pull
request's code. The host script runs from the main checkout, so a pull request
can't change its own reviewer before it is merged. Claude runs with no tools,
settings or MCP servers (`claude -p --tools ""`): it can only read the diff and
write text, so instructions hidden in a pull request can't make it act. The
pull request's text is fenced with a random tag as data. A comment can still be
wrong; the container, not the review, is what keeps the machine safe.

Merged code leaves the container: people build it on their own machines, and the
next pull of the main checkout can change the reviewer. So a clean verdict merges
only the pull requests of the authors in `MERGED_AUTHORS`; anyone else's waits for
a person.

The libraries CMake would download, godot-cpp and Zstandard, are fetched by the
host from their official repositories, at the commits the pull request's CMake
files name, and copied in. A new `FetchContent_Declare` needs an entry in
`DEPENDENCIES` in `nightly_review.py` and a line in `build_and_test.sh`.

## Setting it up

On the machine that runs it (Linux with Podman, `gh` logged in, Claude Code
logged in, Godot and the game files installed as for development):

```
podman build -t opengold-nightly-build tools/nightly_review
tools/nightly_review/install_timer.sh
```

The second command installs a systemd user timer that runs every 30 minutes and, after
the machine was off or suspended, once when it is back. It also makes a private
ntfy topic in `~/.config/opengold-nightly-review/ntfy_topic` and prints it:
subscribe to that topic in the ntfy app on the phone. The topic is the only
secret; anyone who knows it can read the summaries. For the timer to run while
nobody is logged in, the user needs lingering (`loginctl enable-linger`).

Rebuild the image after a change to `tools/nightly_review/Containerfile` or
`build_and_test.sh`.

## Running it by hand

```
tools/nightly_review/nightly_review.py --pr 612 --dry-run   # print, post and merge nothing
tools/nightly_review/nightly_review.py --pr 612 --force     # review again
systemctl --user start opengold-nightly-review.service      # the next run, now
journalctl --user -u opengold-nightly-review.service        # what it did
```

Each build's whole log stays in
`~/.local/state/opengold-nightly-review/logs/`; the comment quotes only its
summary. The game files default to `~/GoldBox/game_files`; set
`OPENGOLD_NIGHTLY_GAMES` to use another folder.

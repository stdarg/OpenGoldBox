"""Exercise tools/nightly_review/nightly_review.py's decisions without GitHub, Claude or Podman."""
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location(
    "nightly_review", Path(__file__).resolve().parents[1] / "tools/nightly_review/nightly_review.py")
nightly_review = importlib.util.module_from_spec(spec)
spec.loader.exec_module(nightly_review)

SHA = "b" * 40
PULL = nightly_review.PullRequest(7, "A change", "someone", "main", "")


def comments_page(*comments):
    """`gh api --paginate --slurp`'s answer: a list of pages of comments."""
    return json.dumps([[{"user": {"login": login}, "body": body} for login, body in comments]])


class ReviewLock(unittest.TestCase):
    def try_in_another_process(self, path):
        script = """
from pathlib import Path
import sys
from nightly_review import review_lock

with review_lock(Path(sys.argv[1])) as acquired:
    print("acquired" if acquired else "busy")
"""
        return subprocess.run(
            [sys.executable, "-B", "-c", script, str(path)],
            cwd=Path(nightly_review.__file__).parent, check=True, timeout=30,
            stdout=subprocess.PIPE, text=True).stdout.strip()

    def test_only_one_process_can_review_and_a_failed_review_releases_the_lock(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "lock"
            with self.assertRaisesRegex(RuntimeError, "review failed"):
                with nightly_review.review_lock(path) as acquired:
                    self.assertTrue(acquired)
                    self.assertEqual(self.try_in_another_process(path), "busy")
                    raise RuntimeError("review failed")
            self.assertEqual(self.try_in_another_process(path), "acquired")


class SecurityVerdict(unittest.TestCase):
    def verdict(self, answer):
        with mock.patch.object(nightly_review, "ask_claude", return_value=answer):
            return nightly_review.security_review("diff")[0]

    def test_a_clear_safe_verdict_allows_the_build(self):
        self.assertTrue(self.verdict("No security concerns found.\n\nVERDICT: SAFE"))

    def test_anything_else_fails_closed(self):
        for answer in ("Looks fine.\nVERDICT: SUSPICIOUS", "VERDICT: SAFE\nbut wait",
                       "No verdict at all", "", "VERDICT: SAFE!"):
            with self.subTest(answer=answer):
                self.assertFalse(self.verdict(answer))


class CodeVerdict(unittest.TestCase):
    def test_only_a_clear_clean_verdict_counts(self):
        build = nightly_review.BuildResult("passed", "ok", Path("log"))
        for answer, clean in (("No issues found.\n\nVERDICT: CLEAN", True),
                              ("**Bug** a.cpp:3\n\nVERDICT: ISSUES", False),
                              ("No issues found.", False), ("", False)):
            with self.subTest(answer=answer), \
                    mock.patch.object(nightly_review, "ask_claude", return_value=answer):
                self.assertEqual(nightly_review.code_review("diff", build), (clean, answer))


class AskingClaude(unittest.TestCase):
    def ask(self, returncode, stdout="", stderr=""):
        finished = subprocess.CompletedProcess([], returncode, stdout, stderr)
        with mock.patch.object(nightly_review.subprocess, "run", return_value=finished):
            return nightly_review.ask_claude("Review.", "diff")

    def test_an_answer_is_returned(self):
        self.assertEqual(self.ask(0, "Fine.\n", "a warning"), "Fine.")

    def test_a_failure_gives_claudes_own_reason(self):
        for stdout, stderr, reason in (("Limit, resets 7pm\n", "a warning", "^Limit, resets 7pm$"),
                                       ("", "no login\n", "^no login$"),
                                       ("", "", "^exit status 1$")):
            with self.subTest(reason=reason), \
                    self.assertRaisesRegex(nightly_review.ClaudeError, reason):
                self.ask(1, stdout, stderr)


def catalog(first_line, second_line, second_text="Dos"):
    """A catalog of two messages, far enough apart to change in separate hunks."""
    translator_notes = "# A translator's note.\n" * 8
    return (f'#: src/a.cpp:{first_line}\nmsgid "One"\nmsgstr "Uno"\n\n{translator_notes}'
            f'#: src/a.cpp:{second_line}\nmsgid "Two"\nmsgstr "{second_text}"\n')


class ReviewedDiff(unittest.TestCase):
    """What the reviewers are shown of a pull request in a throwaway repository."""

    CATALOG = "src/OpenGoldBox/godot/locale/es.po"

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        # A hook that runs the suite names its own repository in these.
        environment = mock.patch.dict(os.environ)
        environment.start()
        self.addCleanup(environment.stop)

        for name in ("GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE", "GIT_PREFIX"):
            os.environ.pop(name, None)

        checkout = mock.patch.object(nightly_review, "CHECKOUT", self.root)
        checkout.start()
        self.addCleanup(checkout.stop)
        self.git("init", "-q")
        self.commit({"src/a.cpp": "one();\n", self.CATALOG: catalog(3, 9)})
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")

    def git(self, *arguments):
        subprocess.run(("git", "-c", "user.name=Review", "-c", "user.email=review@example.invalid",
                        "-c", "commit.gpgsign=false", *arguments),
                       cwd=self.root, check=True, capture_output=True)

    def commit(self, files):
        for path, text in files.items():
            (self.root / path).parent.mkdir(parents=True, exist_ok=True)
            (self.root / path).write_text(text, encoding="utf-8", newline="\n")

        self.git("add", "--all")
        self.git("commit", "-q", "-m", "Change")

    def diff(self):
        return nightly_review.diff_text(PULL, "HEAD")

    def test_renumbered_references_are_left_out_and_counted(self):
        self.commit({"src/a.cpp": "zero();\none();\n", self.CATALOG: catalog(4, 10)})
        diff = self.diff()
        self.assertRegex(diff, r"^\[left out: \d+ characters of catalog hunks")
        self.assertIn("+zero();", diff)
        self.assertNotIn("es.po", diff)

    def test_a_changed_message_is_shown_with_its_hunk_only(self):
        self.commit({"src/a.cpp": "zero();\none();\n", self.CATALOG: catalog(4, 10, "Deux")})
        diff = self.diff()
        self.assertTrue(diff.startswith("[left out: "))
        self.assertIn('+msgstr "Deux"', diff)
        self.assertIn("+#: src/a.cpp:10", diff)
        self.assertNotIn("src/a.cpp:4", diff)

    def test_a_comment_of_another_file_is_shown(self):
        self.commit({"src/a.cpp": "#: one\n"})
        self.assertEqual(self.diff().count("+#: one"), 1)
        self.assertNotIn("left out", self.diff())

    def test_a_long_diff_is_cut_after_the_code_and_says_so(self):
        self.commit({"src/a.cpp": "zero();\none();\n", self.CATALOG: catalog(4, 10, "Deux")})

        with mock.patch.object(nightly_review, "DIFF_LIMIT_CHARACTERS",
                               self.diff().index('+msgstr "Deux"')):
            diff = self.diff()

        self.assertIn("+zero();", diff)
        self.assertNotIn("Deux", diff)
        self.assertIn("[diff truncated: ", diff)


class AlreadyReviewed(unittest.TestCase):
    def reviewed(self, *comments):
        with mock.patch.object(nightly_review, "gh", return_value=comments_page(*comments)):
            return nightly_review.already_reviewed(PULL, SHA, "reviewer")

    def test_the_reviewers_marker_for_this_commit_counts(self):
        self.assertTrue(self.reviewed(("reviewer", nightly_review.MARKER.format(sha=SHA))))

    def test_a_marker_from_anyone_else_does_not(self):
        self.assertFalse(self.reviewed(("stranger", nightly_review.MARKER.format(sha=SHA))))

    def test_a_review_of_an_earlier_commit_does_not(self):
        self.assertFalse(self.reviewed(("reviewer", nightly_review.MARKER.format(sha="c" * 40))))


class Comment(unittest.TestCase):
    def test_a_flagged_pull_request_says_it_was_not_built(self):
        body = nightly_review.comment_body(SHA, "Bad.\nVERDICT: SUSPICIOUS", False, None, None)
        self.assertIn("**Not built:**", body)
        self.assertNotIn("### Build and tests", body)
        self.assertTrue(body.rstrip().endswith(nightly_review.MARKER.format(sha=SHA)))

    def test_a_long_review_is_cut_but_keeps_its_marker(self):
        build = nightly_review.BuildResult("passed", "ok", Path("log"))
        body = nightly_review.comment_body(SHA, "fine\nVERDICT: SAFE", True, build, "x" * 100_000)
        self.assertLess(len(body), nightly_review.COMMENT_LIMIT_CHARACTERS + 200)
        self.assertIn(nightly_review.MARKER.format(sha=SHA), body)


class LogSummaries(unittest.TestCase):
    def test_failed_tests_are_listed(self):
        log = ("== test (quick)\n99% tests passed, 1 tests failed out of 400\n"
               "Total Test time (real) = 10 sec\nThe following tests FAILED:\n"
               "\t255 - opengold_localization_check (Failed)\n")
        summary = nightly_review.test_summary(log)
        self.assertIn("1 tests failed", summary)
        self.assertIn("opengold_localization_check", summary)

    def test_build_errors_are_picked_from_the_noise(self):
        log = "[1/9] Building\nFAILED: a.o\na.cpp:3:1: error: oops\n[2/9] Building\n"
        self.assertEqual(nightly_review.build_errors(log), "FAILED: a.o\na.cpp:3:1: error: oops")


class Merging(unittest.TestCase):
    TRUSTED = nightly_review.PullRequest(7, "A change", nightly_review.MERGED_AUTHORS[0],
                                         "main", "")

    def merge(self, pr=TRUSTED, outcome="passed", clean=True, failing=None):
        """Returns what was done and the `gh pr` subcommands run; `failing` is one that fails."""
        commands = []

        def gh(*arguments, **_options):
            commands.append(arguments)
            if arguments[1] == failing:
                raise subprocess.CalledProcessError(1, "gh", stderr="it has conflicts\n")
            return ""

        build = nightly_review.BuildResult(outcome, "", Path("log"))
        with mock.patch.object(nightly_review, "gh", gh), mock.patch("sys.stderr"):
            done = nightly_review.merge_if_clean(pr, SHA, build, clean)
        return done, commands

    def test_a_clean_pull_request_is_squashed_at_the_reviewed_commit(self):
        done, commands = self.merge()
        self.assertEqual(done, "squash-merged")
        self.assertEqual([command[1] for command in commands], ["checks", "merge"])
        self.assertIn("--squash", commands[1])
        self.assertEqual(commands[1][-2:], ("--match-head-commit", SHA))

    def test_anything_against_it_leaves_it_open(self):
        for reason, options in (("not merged", {"outcome": "tests failed"}),
                                ("found issues", {"clean": False}),
                                ("not a trusted author", {"pr": PULL}),
                                ("checks have not all passed", {"failing": "checks"})):
            with self.subTest(reason=reason):
                done, commands = self.merge(**options)
                self.assertIn(reason, done)
                self.assertNotIn("merge", [command[1] for command in commands])

    def test_a_refused_merge_says_why(self):
        self.assertEqual(self.merge(failing="merge")[0], "not merged: it has conflicts")


class ReviewingACommit(unittest.TestCase):
    def review(self, safe=True, dry_run=False):
        """Returns the summary line and the mocks for the comment and the merge."""
        build = nightly_review.BuildResult("passed", "ok", Path("log"))
        with mock.patch.multiple(
                nightly_review, changed_files=mock.Mock(return_value=[]),
                diff_text=mock.Mock(return_value="diff"),
                security_review=mock.Mock(return_value=(safe, "security")),
                build_and_test=mock.Mock(return_value=build),
                code_review=mock.Mock(return_value=(True, "code")),
                post_comment=mock.DEFAULT, merge_if_clean=mock.DEFAULT) as mocks, \
                mock.patch("builtins.print"):
            mocks["merge_if_clean"].return_value = "squash-merged"
            line = nightly_review.review_commit(PULL, SHA, dry_run)
        return line, mocks["post_comment"], mocks["merge_if_clean"]

    def test_the_merge_follows_the_comment_and_is_reported(self):
        line, post_comment, merge = self.review()
        self.assertEqual(line, "#7 passed, squash-merged")
        post_comment.assert_called_once()
        merge.assert_called_once()

    def test_a_dry_run_posts_and_merges_nothing(self):
        line, post_comment, merge = self.review(dry_run=True)
        self.assertEqual(line, "#7 passed")
        post_comment.assert_not_called()
        merge.assert_not_called()

    def test_a_flagged_pull_request_is_never_merged(self):
        line, post_comment, merge = self.review(safe=False)
        self.assertEqual(line, "#7 flagged by the security review")
        post_comment.assert_called_once()
        merge.assert_not_called()


class OnePullRequestFailing(unittest.TestCase):
    def test_its_failure_becomes_its_summary_line(self):
        with mock.patch.object(nightly_review, "review", side_effect=RuntimeError("tag")), \
                mock.patch("sys.stderr"):
            line = nightly_review.review_or_report(PULL, "reviewer", False, True)
        self.assertEqual(line, "#7 review failed (RuntimeError)")


class WhichCommitsAreReviewed(unittest.TestCase):
    def setUp(self):
        state = tempfile.TemporaryDirectory()
        self.addCleanup(state.cleanup)
        self.review_commit = mock.Mock(return_value="#7 passed")
        for name, value in (("STATE", Path(state.name)),
                            ("review_commit", self.review_commit)):
            patch = mock.patch.object(nightly_review, name, value)
            patch.start()
            self.addCleanup(patch.stop)

    def run_review(self, head=SHA, reviewed=None, force=False, dry_run=False):
        comments = [("reviewer", nightly_review.MARKER.format(sha=reviewed))] if reviewed else []
        with mock.patch.object(nightly_review, "fetch", return_value=head), \
                mock.patch.object(nightly_review, "gh", return_value=comments_page(*comments)):
            return nightly_review.review(PULL, "reviewer", force, dry_run)

    def fail_review(self, **options):
        self.review_commit.side_effect = RuntimeError("tag")
        with self.assertRaisesRegex(RuntimeError, "tag"):
            self.run_review(**options)
        self.review_commit.side_effect = None
        self.review_commit.reset_mock()

    def test_a_new_pull_request_and_new_commits_are_reviewed(self):
        self.assertEqual(self.run_review(), "#7 passed")
        self.assertEqual(self.run_review(reviewed="c" * 40), "#7 passed")

    def test_an_unchanged_pull_request_is_left_alone(self):
        self.assertIsNone(self.run_review(reviewed=SHA))
        self.review_commit.assert_not_called()

    def test_a_failed_review_waits_a_day(self):
        self.fail_review()
        self.assertIsNone(self.run_review())
        self.review_commit.assert_not_called()

        a_day_ago = nightly_review.time.time() - nightly_review.FAILED_REVIEW_RETRY_SECONDS - 1
        os.utime(nightly_review.failure_record(PULL, SHA), (a_day_ago, a_day_ago))
        self.assertEqual(self.run_review(), "#7 passed")

    def test_a_failed_review_does_not_hold_back_a_new_commit_or_force(self):
        self.fail_review()
        self.assertEqual(self.run_review(head="d" * 40), "#7 passed")
        self.assertEqual(self.run_review(force=True), "#7 passed")

    def test_a_claude_failure_is_retried_at_every_run_and_told_once(self):
        self.review_commit.side_effect = nightly_review.ClaudeError("Limit, resets 7pm")
        with mock.patch("sys.stderr"):
            self.assertEqual(self.run_review(),
                             "#7 not reviewed yet, Claude failed: Limit, resets 7pm")
            self.assertIsNone(self.run_review())
        self.assertEqual(self.review_commit.call_count, 2)

        self.review_commit.side_effect = None
        self.assertEqual(self.run_review(), "#7 passed")

    def test_a_failed_dry_run_leaves_no_record(self):
        self.fail_review(dry_run=True)
        self.assertEqual(self.run_review(), "#7 passed")


class Dependencies(unittest.TestCase):
    ROOT = Path(__file__).resolve().parents[1]

    def commit(self, declaration):
        dependency = nightly_review.Dependency("zstd", "CMakeLists.txt", "zstd", "")
        with tempfile.TemporaryDirectory() as source:
            (Path(source) / "CMakeLists.txt").write_text(declaration)
            return nightly_review.dependency_commit(dependency, Path(source))

    def test_each_library_gets_its_own_pinned_commit(self):
        other = f"FetchContent_Declare(other GIT_TAG {'c' * 40})\n"
        self.assertEqual(self.commit(f"{other}FetchContent_Declare(zstd\n GIT_TAG {SHA})"), SHA)

    def test_a_library_the_pull_request_does_not_use_is_skipped(self):
        self.assertIsNone(self.commit(f"FetchContent_Declare(other GIT_TAG {SHA})"))

    def test_a_tag_that_can_move_is_refused(self):
        with self.assertRaisesRegex(RuntimeError, "zstd tag is not a commit hash"):
            self.commit(f"FetchContent_Declare(zstd GIT_TAG v1.5.7)\n# GIT_TAG {SHA}")

    def test_every_library_the_game_fetches_reaches_the_container(self):
        script = (self.ROOT / "tools/nightly_review/build_and_test.sh").read_text()
        for cmake_file in ("CMakeLists.txt", "src/OpenGoldBox/CMakeLists.txt"):
            declared = nightly_review.re.findall(r"FetchContent_Declare\(\s*(\w+)",
                                                 (self.ROOT / cmake_file).read_text())
            known = {library.cmake_name: library for library in nightly_review.DEPENDENCIES
                     if library.cmake_file == cmake_file}
            for name in declared:
                with self.subTest(name=name):
                    self.assertIn(name, known)
                    self.assertTrue(nightly_review.dependency_commit(known[name], self.ROOT))
                    self.assertIn(f"-DFETCHCONTENT_SOURCE_DIR_{name.upper()}="
                                  f"/work/deps/{known[name].folder}", script)


class Suite(unittest.TestCase):
    def test_rules_changes_run_the_playthroughs_and_others_do_not(self):
        self.assertTrue(nightly_review.needs_playthroughs(["src/OpenGold.Core/src/x.cpp"]))
        self.assertFalse(nightly_review.needs_playthroughs(["docs/README.md", "tools/x.py"]))


if __name__ == "__main__":
    unittest.main()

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

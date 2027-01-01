"""Check tools/self_review.py finds what reviewers found, and leaves sound code alone."""
import contextlib
import importlib.util
import io
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("self_review", ROOT / "tools/self_review.py")
self_review = importlib.util.module_from_spec(spec)
spec.loader.exec_module(self_review)

# (path, new text, the rules it breaks)
CASES = (
    ("a.cpp", "catch (const std::exception &error)\n", ["include"]),
    # <stdexcept>'s errors derive from std::exception, and a map's entries are pairs.
    ("a.cpp", "#include <stdexcept>\ncatch (const std::exception &error)\n", []),
    ("a.cpp", "#include <map>\nstd::pair<int, int> ends;\n", []),
    ("a.cpp", "#include <string>\nstd::pair<int, int> ends;\n", ["include"]),
    # What a comment of several lines says is no code.
    ("a.cpp", "/*\n int a = 1;\n*/\n", []),
    ("a.cpp", "/* Why. */ int a = 1; /* How:\n int b = 2;\n*/ int c = 3;\n",
     ["short-name", "short-name"]),
    # Two checks see this line crowd the block above it; it is reported once.
    ("a.cpp", "    }\n    std::erase_if(kept,\n        [id](int entry)\n        {\n",
     ["blank-line"]),
    ("a.cpp", "#include <cstddef>\nstd::size_t size;\n", []),
    # <cstring> declares std::size_t too, on every library.
    ("a.cpp", "#include <cstring>\nstd::size_t size;\n", []),
    ("a.cpp", "#include <string>\nstd::size_t size;\n", ["include"]),
    ("a.cpp", "#include <string>\nstd::vector<std::string> names;\n", ["include"]),
    ("a.cpp", '// std::vector\nauto text = "std::move";\n', []),
    ("a.cpp", "    for (;;)\n    {\n    }\n    done();\n", ["blank-line"]),
    ("a.cpp", "    start();\n    // Why.\n    if (ready)\n", ["blank-line"]),
    ("a.cpp", "#ifdef ADMIN\n    if (ready)\n", []),
    ("a.cpp", "    if (a)\n    {\n    }\n    else\n    {\n    }\n", []),
    ("a.cpp", "    }\n#endif\n", []),
    ("a.cpp", "    }\n    case 2:\n", []),
    ("a.cpp", "    }\n    default:\n", []),
    ("a.h", "    }\npublic:\n", []),
    ("a.h", "    }\nprotected:\n", []),
    ("a.h", "    }\nprivate:\n", []),
    ("a.cpp", "    for (;;)\r\n    {\r\n    }\r\n    done();\r\n", ["blank-line"]),
    ("a.cpp", "const int high = digit(a), low = digit(b);\n", ["one-declaration"]),
    ("a.cpp", "double gain{}, cost{};\n", ["one-declaration"]),
    ("a.cpp", "const int high = digit(a, b);\n", []),
    ("a.cpp", "for (const auto [a, b] : pairs)\n", ["loop-copy"]),
    ("a.cpp", "for (const auto &[a, b] : pairs)\n", []),
    ("a.cpp", "fell(before, fight(srd, {member, slain(enemy)}));\n", ["gcc16-temporary"]),
    ("a.cpp", "fell(before, fight(srd, {slain(standing(9, opposition))}));\n", ["gcc16-temporary"]),
    ("a.cpp", "summed(Reach{reach.aim, {}, {id}}, {});\n", ["gcc16-temporary"]),
    ("a.cpp", "#include <utility>\nkept.emplace(key, Played{result, std::move(tally)});\n",
     ["gcc16-temporary"]),
    ("a.cpp", 'arrange({{"Mage", side, {0, 0}, mage},\n', ["gcc16-temporary"]),
    ("a.cpp", 'format(text, {{"name", name}, {"count", count}});\n', []),
    ("a.cpp", "town.place({15, 4, MapDirection::east});\n", []),
    ("a.cpp", 'kept(member, {.thrown_gear_left = {{"oil", 1}}});\n', ["gcc16-temporary"]),
    ("a.cpp", "create({.battlefield = ground, .participants = all}, 42);\n", []),
    ("src/a.cpp", "keep(member, game.value());\n", ["bare-value"]),
    ("tests/a.cpp", "keep(member, game.value());\n", []),
    ("a.cpp", "    kept = holder;\n    // Why.\n    std::erase_if(kept,\n"
                "                  [id](int entry)\n                  {\n", ["blank-line"]),
    ("a.cpp", "    kept = holder;\n\n    std::erase_if(kept,\n"
                "                  [id](int entry)\n                  {\n", []),
    ("a.h", "    bool readied{};\n    [[nodiscard]] bool operator==(const A &) const = default;\n",
     ["blank-line"]),
    ("tests/a.cpp", "namespace\n{\n} // namespace\n\nvoid loose()\n{\n}\n\nint main()\n{\n}\n",
     ["exposed-test"]),
    ("tests/a.cpp", "namespace\n{\nvoid kept()\n{\n}\n} // namespace\n\nint main()\n{\n}\n", []),
    ("tests/a.cpp", "void loose()\n{\n}\n\nint main()\n{\n}\n", ["exposed-test"]),
    ("a.cpp", "wait(1'000); say(\"it's std::move\");\n", []),
    ("a.cpp", "wait(1'000); std::move(a); say(\"it's\");\n", ["include"]),
    ("a.cpp", 'const auto &picker =\n    required_node<Button>(*this, "Rows");\n',
     ["gcc-dangling"]),
    ("a.cpp", 'return on ? Message{"a", {{"b", c}}} : none;\n', ["gcc-dangling"]),
    ("a.cpp", "static_cast<uint16_t>(value);\n", ["std-qualified"]),
    ("a.cpp", "operator const Bytes &() const;\n", ["implicit-conversion"]),
    ("a.cpp", "explicit operator bool() const;\n", []),
    ("a.cpp", "#include <map>\n    static std::map<int, int> kept;\n", ["hidden-state"]),
    ("a.cpp", "    mutable Cache kept_;\n", ["hidden-state"]),
    ("a.h", "#include <mutex>\n    mutable std::mutex lock_;\n", []),
    ("a.cpp", "    static constexpr int limit = 3;\n", []),
    ("a.cpp", "    static inline const int limit = 3;\n", []),
    ("a.cpp", "    static inline constexpr int limit = 3;\n", []),
    ("a.cpp", "    static thread_local int calls = 0;\n", ["hidden-state"]),
    ("a.cpp", "const auto *f = find(caster);\n", ["short-name"]),
    ("a.cpp", "for (int n = 0; n < count; ++n)\n", []),
    ("a.h", "bool ready(int a);\n", ["nodiscard"]),
    ("a.h", "[[nodiscard]]\nbool ready(int a);\nvoid start(int a);\n", []),
    ("tests/a.cpp", '#include "../src/a.h"\n', ["test-include"]),
    ("tests/a.cpp", "const Identity curse = identity(game);\n", ["global-init"]),
    ("tests/a.gd", "button.pressed.emit()\n", ["bypasses-ui"]),
    ("tests/a.gd", "# was: button.pressed.emit()\n", []),
    ("tests/a.gd", 'label.text = "#1"; button.pressed.emit()\n', ["bypasses-ui"]),
    ("tests/a.gd", 'var path = "res://settings.cfg"\n', ["shared-settings"]),
    ("tests/a.gd", '# var path = "res://settings.cfg"\n', []),
    ("tests/a.cpp", '// #include "../src/a.h"\n', []),
    ("tools/a.gd", "var hash = 1\n", ["shadows-builtin"]),
    # A game's own script may press a button or read its settings.
    ("src/a.gd", 'button.pressed.emit()\nvar path = "res://settings.cfg"\n', []),
    ("dev_tools/a/close_up_check.gd", "button.pressed.emit()\n", ["bypasses-ui"]),
    ("a.h", "    static void _bind_methods();\n", []),
    ("a.h", "    friend void swap(A &first, A &second);\n", []),
    ("a.h", "    virtual void update();\n", []),
    ("a.cpp", "    do\n    {\n    }\n    while (more);\n", []),
    ("a.cpp", "    }\n    while (more)\n    {\n", ["blank-line"]),
    ("a.h", "#include <shared_mutex>\n    mutable std::shared_mutex lock;\n", []),
    ("a.h", "#include <mutex>\n    mutable std::recursive_mutex lock;\n", []),
    ("a.h", "#include <mutex>\n    mutable std::shared_mutex lock;\n", ["include"]),
    ("a.h", "constexpr bool ready(int count);\n", ["nodiscard"]),
    ("a.cpp", "#include <algorithm>\nbest = std::max({first, second});\n", []),
    ("a.cpp", "#include <algorithm>\nbounds = std::minmax({first, second});\n", []),
    ("a.h", "#include <mutex>\n    mutable std::once_flag loaded;\n", []),
    # A comment that ends as a split statement does is not the statement's first half.
    ("a.cpp", "// ====\nconst int high = digit(a), low = digit(b);\n", ["one-declaration"]),
    ("a.h", "// Its result takes [[nodiscard]]\nbool ready(int count);\n", ["nodiscard"]),
    ("a.cpp", "const auto *f = // The caster.\n    find(caster);\n", ["short-name"]),
)


def rules(text, path="a.cpp", added=None, **other):
    """The rules broken by `text`, all of it new unless `added` names the lines."""
    numbers = (set(range(1, len(self_review.lines_of(text)) + 1)) if added is None
               else set(added))
    return [rule for _, rule, _ in self_review.check_file(path, text, numbers, **other)]


class SelfReview(unittest.TestCase):
    def test_lines(self):
        for path, text, broken in CASES:
            with self.subTest(text=text):
                self.assertEqual(rules(text, path), broken)

    def test_the_files_own_header_counts(self):
        self.assertEqual(rules("std::string name;\n", own_header="#include <string>\n"), [])

    def test_a_renamed_call_does_not_answer_for_the_layout(self):
        text = "    }\n    renamed();\n"
        self.assertEqual(rules(text, added=[2]), ["blank-line"])
        self.assertEqual(rules(text, added=[2], edited={2}), [])
        # A call put where the blank line was is no rename: it took the layout away.
        added, edited, _, _ = self_review.added_lines(
            "--- a/a.cpp\n+++ b/a.cpp\n@@ -2 +2 @@\n-\n+    renamed();\n")["a.cpp"]
        self.assertEqual(rules(text, added=added, edited=edited), ["blank-line"])

    def test_a_removed_blank_line_answers_for_the_layout(self):
        text = "    }\n    done();\n    more();\n"
        *_, joined = self_review.added_lines(
            "--- a/a.cpp\n+++ b/a.cpp\n@@ -2 +1,0 @@\n-\n")["a.cpp"]
        self.assertEqual(joined, {2})
        self.assertEqual(self_review.check_file("a.cpp", text, set(), joined=joined)[0][:2],
                         (2, "blank-line"))
        # Only the two lines brought together: the pair above them was not touched.
        self.assertEqual(rules(text, added=[], joined={3}), [])
        lambda_after = "    done();\n    std::erase_if(kept,\n        [id](int entry)\n        {\n"
        self.assertEqual(rules(lambda_after, added=[], joined={2}), ["blank-line"])
        self.assertEqual(rules(lambda_after, added=[]), [])

    def test_split_comments(self):
        text = "// What old_thing does.\nvoid new_thing();\nvoid old_thing();\n"
        self.assertEqual(rules(text, added=[2]), ["split-comment"])
        # A rewritten line is not an insertion, and more comment is not a new subject.
        self.assertEqual(rules(text, added=[2], replaced={2}), [])
        self.assertEqual(rules("// Why.\n// And how.\nvoid old_thing();\n", added=[2]), [])
        # Of text files only CMake's are read for comments: a note's "#" starts none.
        note = "# Heading\nA new line.\nThe old text.\n"
        self.assertEqual(rules(note, "CMakeLists.txt", added=[2]), ["split-comment"])
        self.assertEqual(rules(note, "notes.txt", added=[2]), [])

    def test_a_split_statement_is_reported_once(self):
        text = "const auto *f =\n    find(caster);\n"
        self.assertEqual(self_review.check_file("a.cpp", text, {1, 2})[0][:2], (2, "short-name"))
        self.assertEqual(rules(text), ["short-name"])
        # Its first half alone still answers when the second is not new.
        self.assertEqual(rules(text, added=[1]), ["short-name"])
        # A statement split twice is read whole: what its first line says counts.
        text = "const int first = 1, total =\n    second =\n    third;\n"
        self.assertEqual(self_review.check_file("a.cpp", text, {1, 2, 3})[0][:2],
                         (3, "one-declaration"))
        self.assertEqual(rules(text, added=[2]), [])

    def test_an_untouched_half_is_not_blamed(self):
        lines = ["    const auto *f =", "        find(caster);"]
        self.assertEqual(list(self_review.line_findings("a.cpp", lines, {2})), [])

        # What the added half completes is still reported, on that half.
        lines = ["    const auto &roots =", '        required_node<Control>(tree, "Roots");']
        self.assertEqual([found[:2] for found in self_review.line_findings("a.cpp", lines, {2})],
                         [(2, "gcc-dangling")])
        # So is what the added half begins, with the untouched half below read too.
        self.assertEqual([found[:2] for found in self_review.line_findings("a.cpp", lines, {1})],
                         [(1, "gcc-dangling")])

    def test_only_a_line_feed_ends_a_line(self):
        # git counts lines so: a form feed or a carriage return starts no new one.
        declaration = "const int high = digit(a), low = digit(b);\n"
        self.assertEqual(rules("// A page.\f\n" + declaration, added=[2]), ["one-declaration"])
        self.assertEqual(rules("// Two\rparts.\n" + declaration, added=[2]), ["one-declaration"])
        self.assertEqual(self_review.lines_of("a\r\nb\n"), ["a", "b"])

    def test_lines_the_text_lacks_are_skipped(self):
        self.assertEqual(rules("", added=[1, 2]), [])
        self.assertEqual(rules("int a = 1;\n", added=[1, 5]), ["short-name"])

    def test_hunks(self):
        diff = ("--- a/a.cpp\n+++ b/a.cpp\n@@ -1 +1 @@\n-a\n+b\n@@ -5,0 +6,2 @@\n+c\n+d\n"
                "@@ -9,2 +11 @@\n-e\n-f\n+g\n"
                # A line in a blank one's place is not an edit of it.
                "@@ -14,2 +15,2 @@\n-\n-h\n+i\n+j\n\\ No newline at end of file\n")
        self.assertEqual(self_review.added_lines(diff),
                         {"a.cpp": ({1, 6, 7, 11, 15, 16}, {1, 16}, {1, 11, 15, 16}, set())})
        # git ends a name that holds a space with a tab, and an added "++ b/b.cpp"
        # looks like the name of the next file.
        diff = ("--- a/my a.cpp\t\n+++ b/my a.cpp\t\n@@ -1,0 +2,2 @@\n+++ b/b.cpp\n+c\n"
                "@@ -7,0 +10 @@\n+d\n")
        self.assertEqual(self_review.added_lines(diff),
                         {"my a.cpp": ({2, 3, 10}, set(), set(), set())})
        # git quotes a name that holds a quote or a backslash, and escapes both.
        diff = '--- "a/a \\"b\\"\\\\c.cpp"\n+++ "b/a \\"b\\"\\\\c.cpp"\n@@ -1 +1 @@\n-a\n+b\n'
        self.assertEqual(self_review.added_lines(diff), {'a "b"\\c.cpp': ({1}, {1}, {1}, set())})
        # Only a line feed ends a row, as it ends a line: a form feed in an added
        # line must not leave the hunk a row short.
        diff = "--- a/a.cpp\n+++ b/a.cpp\n@@ -1,0 +2,2 @@\n+a\fb\n+++ b/b.cpp\n@@ -7,0 +10 @@\n+d\n"
        self.assertEqual(self_review.added_lines(diff),
                         {"a.cpp": ({2, 3, 10}, set(), set(), set())})
        # Only a/ and b/ are read, which is why changes() asks git for them by name.
        self.assertEqual(self_review.added_lines("--- i/a.cpp\n+++ w/a.cpp\n@@ -1 +1 @@\n-a\n+b\n"),
                         {})

    def test_layout_only_hunks(self):
        head = "+++ b/a.h\n@@ -3 +3 @@\n"
        found = list(self_review.layout_findings(head + "-bool on{}; // Why.\n+bool on{};    // Why.\n"))
        self.assertEqual([("a.h", 3, "layout-only")], [finding[:3] for finding in found])
        self.assertEqual([], list(self_review.layout_findings(head + "-bool on{};\n+bool off{};\n")))
        # A space inside a string is part of what the program says.
        self.assertEqual([], list(self_review.layout_findings(
            head + '-say("Not ready");\n+say("Notready");\n')))
        found = list(self_review.layout_findings(
            head + '-say( "Not ready" );\n+say("Not ready");\n'))
        self.assertEqual([("a.h", 3, "layout-only")], [finding[:3] for finding in found])

    def test_warnings_about_added_lines(self):
        log = ("/repo/src/a.h:3:9: warning: shadows a member [-Wshadow]\n" * 2
               + "../src/a.h:4:9: warning: an old line\n/repo/other_src/a.h:3:1: warning: x\n")
        changed = self_review.added_lines(
            "--- a/src/a.h\n+++ b/src/a.h\n@@ -2,0 +3 @@\n+    int count;\n")
        found = self_review.warning_findings(log, changed)
        self.assertEqual(list(found),
                         [("src/a.h", 3, "compiler", "shadows a member [-Wshadow]")])

    def test_skill_pointers_repeat_the_description(self):
        def description(path):
            return path.read_text(encoding="utf-8").split("\n")[2]

        for shared in ROOT.glob(".skills/*/SKILL.md"):
            for tool in (".agents", ".claude"):
                pointer = ROOT / tool / "skills" / shared.parent.name / "SKILL.md"
                self.assertEqual(description(pointer), description(shared), pointer)


HEADER = "src/lib/include/lib/picker.h"
SOURCE = "src/lib/src/picker.cpp"
BASE = {
    HEADER: "#include <string>\n#include <vector>\n\n"
            "[[nodiscard]] std::vector<std::string> picked();\n",
    SOURCE: '#include "lib/picker.h"\n\nstd::vector<std::string> picked()\n{\n    return {};\n}\n',
}
# The header's includes count for its source, so only std::move lacks one.
CHANGE = {
    HEADER: BASE[HEADER] + "bool ready(int count);\n",
    SOURCE: BASE[SOURCE] + "\nstd::string first(std::vector<std::string> names)\n{\n"
                           "    return std::move(names.front());\n}\n",
}
UNTRACKED = {"tests/fresh_tests.cpp": '#include "../src/lib/include/lib/picker.h"\n'}
CHANGE_FINDINGS = [(HEADER, 5, "nodiscard"), (SOURCE, 10, "include")]


@unittest.skipUnless(shutil.which("git"), "needs git")
class Checkout(unittest.TestCase):
    """Runs the tool as its user does, on a throwaway repository."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name) / "checkout"
        self.root.mkdir()
        # A contributor's settings must not change the result. The settings read
        # instead are an empty file of the test's own, which every system has.
        settings = Path(folder.name) / "gitconfig"
        settings.touch()
        environment = mock.patch.dict(os.environ, GIT_CONFIG_GLOBAL=str(settings),
                                      GIT_CONFIG_NOSYSTEM="1")
        environment.start()
        self.addCleanup(environment.stop)

        # A hook or "git rebase --exec" that runs the suite names its own repository
        # in these. The other GIT_ variables stay: an installation may need them.
        for name in ("GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE", "GIT_PREFIX",
                     "GIT_OBJECT_DIRECTORY", "GIT_COMMON_DIR"):
            os.environ.pop(name, None)

        # Leave the folder before it is removed: Windows keeps a folder in use.
        self.addCleanup(os.chdir, os.getcwd())
        self.git("init", "-q")
        self.git("symbolic-ref", "HEAD", "refs/heads/main")
        self.write(BASE)
        self.commit("Base")
        os.chdir(self.root)

    def git(self, *arguments):
        subprocess.run(("git", "-c", "user.name=Self Review",
                        "-c", "user.email=self-review@example.invalid",
                        "-c", "commit.gpgsign=false", *arguments),
                       cwd=self.root, check=True, capture_output=True)

    def write(self, files):
        for path, text in files.items():
            (self.root / path).parent.mkdir(parents=True, exist_ok=True)
            # Line feeds on every system, as the repository stores them.
            with open(self.root / path, "w", encoding="utf-8", newline="\n") as file:
                file.write(text)

    def commit(self, message):
        self.git("add", "--all")
        self.git("commit", "-q", "-m", message)

    def findings(self, *arguments):
        """The tool's exit status and what it found: (path, line, rule)."""
        output = io.StringIO()

        with contextlib.redirect_stdout(output):
            status = self_review.main(list(arguments))

        found = re.findall(r"^(.+?):(\d+): \[([\w-]+)\]", output.getvalue(), re.M)
        return status, [(path, int(line), rule) for path, line, rule in found]

    def test_a_commit(self):
        self.git("checkout", "-q", "-b", "change")
        self.write(CHANGE)
        self.commit("Change")
        # The working tree is not the commit's business.
        self.write(UNTRACKED)
        self.assertEqual(self.findings("--base", "main", "--head", "change"),
                         (1, CHANGE_FINDINGS))

    def test_the_working_tree_from_a_subfolder(self):
        # git may be set to write other prefixes than a/ and b/.
        self.git("config", "diff.mnemonicPrefix", "true")
        self.write(CHANGE)
        self.write(UNTRACKED)
        os.chdir(self.root / "src/lib")
        self.assertEqual(self.findings(),
                         (1, CHANGE_FINDINGS + [("tests/fresh_tests.cpp", 1, "test-include")]))

    def test_the_summary_names_the_base(self):
        output = io.StringIO()

        with contextlib.redirect_stdout(output):
            self_review.main(["--base", "main"])

        self.assertIn("compared with main.", output.getvalue())

    def test_no_change(self):
        self.assertEqual(self.findings("--base", "main"), (0, []))

    def test_the_default_base(self):
        self.assertEqual(self_review.default_base(), "main")
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")
        self.assertEqual(self_review.default_base(), "origin/main")
        self.git("update-ref", "refs/remotes/upstream/main", "HEAD")
        self.assertEqual(self_review.default_base(), "upstream/main")

    def test_an_unknown_base_is_reported(self):
        errors = io.StringIO()

        with contextlib.redirect_stderr(errors):
            status, found = self.findings("--base", "upstream/main")

        self.assertEqual((status, found), (2, []))
        self.assertIn("upstream/main", errors.getvalue())

    def test_a_header_reached_through_its_folder(self):
        # git does not resolve ".." as the filesystem does, so a commit and the
        # working tree must be told the same path.
        self.write({SOURCE: CHANGE[SOURCE].replace('"lib/picker.h"', '"../include/lib/picker.h"')})
        found = (1, [(SOURCE, 10, "include")])
        self.assertEqual(self.findings("--base", "main"), found)
        self.git("checkout", "-q", "-b", "change")
        self.commit("Change")
        self.assertEqual(self.findings("--base", "main", "--head", "change"), found)

    def test_a_header_outside_the_checkout_is_not_read(self):
        # Its includes do not count for the source, and git is not asked for it.
        (self.root.parent / "picker.h").write_text("#include <string>\n", encoding="utf-8")
        self.write({"picker.cpp": '#include "../picker.h"\n\nstd::string picked()\n{\n'
                                  "    return {};\n}\n"})
        found = (1, [("picker.cpp", 3, "include")])
        self.assertEqual(self.findings("--base", "main"), found)
        self.git("checkout", "-q", "-b", "change")
        self.commit("Change")
        self.assertEqual(self.findings("--base", "main", "--head", "change"), found)

    def test_a_long_diff_is_reported_unless_it_only_renumbers_catalogs(self):
        catalog = "src/OpenGoldBox/godot/locale/en.po"

        def messages(first_line, text="m"):
            return "".join(f'#: src/a.cpp:{first_line + number}\nmsgid "m{number}"\n'
                           f'msgstr "{text}{number}"\n\n' for number in range(50))

        self.write({catalog: messages(100)})
        self.commit("Catalog")

        with mock.patch.object(self_review.nightly_review(), "DIFF_LIMIT_CHARACTERS", 1_000):
            # The review leaves out hunks that change only source references.
            self.write({catalog: messages(200)})
            self.assertEqual(self.findings("--base", "main"), (0, []))
            self.write({catalog: messages(200, "n")})
            self.assertEqual(self.findings("--base", "main"),
                             (1, [("(whole diff)", 0, "diff-size")]))

    def test_an_untracked_file_counts_toward_the_diff_before_it_is_added(self):
        self.write({"notes.txt": "A line of a new file.\n" * 100})

        with mock.patch.object(self_review.nightly_review(), "DIFF_LIMIT_CHARACTERS", 1_000):
            long_diff = (1, [("(whole diff)", 0, "diff-size")])
            self.assertEqual(self.findings("--base", "main"), long_diff)
            self.git("checkout", "-q", "-b", "change")
            self.commit("Change")
            self.assertEqual(self.findings("--base", "main", "--head", "change"), long_diff)

    def test_a_source_in_a_folder_with_a_space_in_its_name(self):
        # git answers for a missing file with its name, and this one's has a space:
        # the header is looked for beside the source first, where there is none.
        header = "src/my lib/include/lib/picker.h"
        source = "src/my lib/src/picker.cpp"
        self.write({header: BASE[HEADER], source: BASE[SOURCE]})
        self.commit("Library")
        self.git("checkout", "-q", "-b", "change")
        self.write({source: CHANGE[SOURCE]})
        self.commit("Change")
        self.assertEqual(self.findings("--base", "main", "--head", "change"),
                         (1, [(source, 10, "include")]))

    def test_a_base_with_no_commit_in_common_is_reported(self):
        self.git("checkout", "-q", "--orphan", "apart")
        self.commit("Apart")
        errors = io.StringIO()

        with contextlib.redirect_stderr(errors):
            status, found = self.findings("--base", "main", "--head", "apart")

        self.assertEqual((status, found), (2, []))
        self.assertIn("merge-base main apart", errors.getvalue())

    def test_a_build_warning_about_an_added_line(self):
        self.write(CHANGE)
        log = self.root.parent / "build.log"
        log.write_text(f"{HEADER}:5:1: warning: unused parameter [-Wunused-parameter]\n"
                       f"{HEADER}:4:1: warning: about a line that was there\n", encoding="utf-8")
        status, found = self.findings("--base", "main", "--warnings", str(log))
        self.assertEqual(status, 1)
        self.assertEqual([rule for path, line, rule in found if rule == "compiler"], ["compiler"])
        self.assertIn((HEADER, 5, "compiler"), found)

    @unittest.skipIf(os.name == "nt", "Windows allows no quote in a file's name")
    def test_an_untracked_file_with_a_quote_in_its_name(self):
        # git writes such a name in quotes unless it is asked not to.
        name = 'tests/"fresh"_tests.cpp'
        self.write({name: UNTRACKED["tests/fresh_tests.cpp"]})
        self.assertEqual(self.findings("--base", "main"), (1, [(name, 1, "test-include")]))

    def test_a_missing_log_is_reported(self):
        errors = io.StringIO()

        with contextlib.redirect_stderr(errors):
            status, found = self.findings("--warnings", "no-such.log")

        self.assertEqual((status, found), (2, []))
        self.assertIn("no-such.log", errors.getvalue())


if __name__ == "__main__":
    unittest.main()

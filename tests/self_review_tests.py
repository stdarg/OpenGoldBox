"""Check tools/self_review.py finds what reviewers found, and leaves sound code alone."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("self_review", ROOT / "tools/self_review.py")
self_review = importlib.util.module_from_spec(spec)
spec.loader.exec_module(self_review)

# (path, new text, the rules it breaks)
CASES = (
    ("a.cpp", "catch (const std::exception &error)\n", ["include"]),
    ("a.cpp", "#include <cstddef>\nstd::size_t size;\n", []),
    ("a.cpp", "#include <string>\nstd::vector<std::string> names;\n", ["include"]),
    ("a.cpp", '// std::vector\nauto text = "std::move";\n', []),
    ("a.cpp", "    for (;;)\n    {\n    }\n    done();\n", ["blank-line"]),
    ("a.cpp", "    start();\n    // Why.\n    if (ready)\n", ["blank-line"]),
    ("a.cpp", "#ifdef ADMIN\n    if (ready)\n", []),
    ("a.cpp", "    if (a)\n    {\n    }\n    else\n    {\n    }\n", []),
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
    ("a.cpp", "const auto *f = find(caster);\n", ["short-name"]),
    ("a.cpp", "for (int n = 0; n < count; ++n)\n", []),
    ("a.h", "bool ready(int a);\n", ["nodiscard"]),
    ("a.h", "[[nodiscard]]\nbool ready(int a);\nvoid start(int a);\n", []),
    ("tests/a.cpp", '#include "../src/a.h"\n', ["test-include"]),
    ("tests/a.cpp", "const Identity curse = identity(game);\n", ["global-init"]),
    ("tests/a.gd", "button.pressed.emit()\n", ["bypasses-ui"]),
    ("tests/a.gd", 'var path = "res://settings.cfg"\n', ["shared-settings"]),
    ("tools/a.gd", "var hash = 1\n", ["shadows-builtin"]),
)


def rules(text, path="a.cpp", added=None, **other):
    """The rules broken by `text`, all of it new unless `added` names the lines."""
    numbers = set(range(1, len(text.splitlines()) + 1)) if added is None else set(added)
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

    def test_split_comments(self):
        text = "// What old_thing does.\nvoid new_thing();\nvoid old_thing();\n"
        self.assertEqual(rules(text, added=[2]), ["split-comment"])
        # A rewritten line is not an insertion, and more comment is not a new subject.
        self.assertEqual(rules(text, added=[2], replaced={2}), [])
        self.assertEqual(rules("// Why.\n// And how.\nvoid old_thing();\n", added=[2]), [])

    def test_hunks(self):
        diff = ("--- a/a.cpp\n+++ b/a.cpp\n@@ -1 +1 @@\n-a\n+b\n@@ -5,0 +6,2 @@\n+c\n+d\n"
                "@@ -9,2 +11 @@\n-e\n-f\n+g\n")
        self.assertEqual(self_review.added_lines(diff),
                         {"a.cpp": ({1, 6, 7, 11}, {1}, {1, 11})})

    def test_warnings_about_added_lines(self):
        log = ("/repo/src/a.h:3:9: warning: shadows a member [-Wshadow]\n" * 2
               + "../src/a.h:4:9: warning: an old line\n/repo/other_src/a.h:3:1: warning: x\n")
        found = self_review.warning_findings(log, {"src/a.h": ({3}, set(), set())})
        self.assertEqual(list(found),
                         [("src/a.h", 3, "compiler", "shadows a member [-Wshadow]")])

    def test_skill_pointers_repeat_the_description(self):
        def description(path):
            return path.read_text(encoding="utf-8").split("\n")[2]

        for shared in ROOT.glob(".skills/*/SKILL.md"):
            for tool in (".agents", ".claude"):
                pointer = ROOT / tool / "skills" / shared.parent.name / "SKILL.md"
                self.assertEqual(description(pointer), description(shared), pointer)


if __name__ == "__main__":
    unittest.main()

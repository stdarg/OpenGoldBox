"""Find what pull request review keeps finding, in the lines a change adds.

The checks read text, so they can be wrong: fix a finding, or say why it does not apply.
Without --head the working tree is checked, untracked files included.
"""
import argparse
import functools
import re
import subprocess
import sys
from pathlib import Path

# The standard header of each name. MSVC's library includes far less than libstdc++ does.
HEADERS = {
    "algorithm": "sort stable_sort find find_if find_if_not any_of all_of none_of count count_if "
                 "contains equal clamp min max min_element max_element transform copy reverse "
                 "unique remove_if lower_bound upper_bound replace fill rotate shuffle",
    "array": "array", "atomic": "atomic", "charconv": "from_chars to_chars", "chrono": "chrono",
    "cmath": "floor ceil round sqrt lround pow", "cstddef": "size_t ptrdiff_t byte nullptr_t",
    "cstdint": "int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t uintptr_t",
    "cstdlib": "getenv", "cstring": "memcpy memcmp strlen", "deque": "deque",
    "exception": "exception exception_ptr current_exception", "filesystem": "filesystem",
    "fstream": "fstream ifstream ofstream", "functional": "function ref cref less greater",
    "iostream": "cout cerr cin", "iterator": "back_inserter distance next prev",
    "limits": "numeric_limits", "map": "map multimap",
    "memory": "unique_ptr shared_ptr weak_ptr make_unique make_shared",
    "mutex": "mutex lock_guard scoped_lock unique_lock once_flag call_once",
    "numeric": "accumulate iota", "optional": "optional nullopt", "ranges": "views",
    "set": "set multiset", "span": "span", "sstream": "stringstream istringstream ostringstream",
    "stdexcept": "runtime_error logic_error invalid_argument out_of_range",
    "string": "string to_string", "string_view": "string_view", "thread": "thread jthread",
    "tuple": "tuple tie make_tuple", "type_traits": "decay_t is_same_v enable_if_t",
    "unordered_map": "unordered_map unordered_multimap", "unordered_set": "unordered_set",
    "utility": "move pair make_pair forward exchange swap as_const",
    "variant": "variant monostate visit holds_alternative", "vector": "vector",
}
HEADER_OF = {name: header for header, names in HEADERS.items() for name in names.split()}

CPP = r"\.(?:cpp|h|hpp)$"
HEADER = r"\.(?:h|hpp)$"
TEST_CPP = r"^tests/.*\.(?:cpp|h)$"
GDSCRIPT = r"\.gd$"
# One item of a braced list: a name, or a call.
ITEM = r"(?:[a-z_]\w*(?:(?:\.|->)\w+)*\([^(){}]*\)|[a-z_]\w*)"

# (paths, rule, what an added line must match, what to do about it)
LINE_RULES = (
    (CPP, "one-declaration",
     r"^\s*(?:static\s+)?(?:const\s+)?(?:auto|int|double|bool|char|unsigned|std::size_t)\s+\w+"
     r"\s*(?:=(?:[^,;(){}]|\([^()]*\))+|\{[^{}]*\})?\s*,\s*\w+\s*(?:=[^=]|\{|;|,)",
     "declare one name in each statement (ES.10)"),
    (CPP, "loop-copy", r"\bfor\s*\(\s*const\s+auto\s*\[",
     "GCC 14 rejects a copying structured binding: const auto &[...]"),
    # A temporary with a nested list, a move, a list of names or calls, or a vector.
    (CPP, "gcc16-temporary",
     r"[(,]\s*(?:\w+::)*[A-Z]\w*\{[^;]*(?:\{[^{}]*\w[^{}]*\}|std::move\()"
     rf"|[(,]\s*\{{\s*(?:{ITEM}(?:\s*,\s*{ITEM})+|\w+\([^{{}};]*\))\s*\}}"
     r"|[(,=]\s*\{[^;]*std::vector<|(?:^|[(,])\s*\{\{[^{}]*\{[^{}]*\}",
     "name a temporary that holds a vector before passing it (GCC 16)"),
    (CPP, "gcc-dangling",
     r'const auto &\w+ =\s*required_node<[\w:]+>\([^;]*"|\?\s*[A-Z]\w*\{""\s*,\s*\{\{',
     "GCC 15 and 16 reject this: name the path first, or use if statements"),
    (CPP, "std-qualified", r"(?<![\w:])u?int(?:8|16|32|64)_t\b", "write std:: before the type"),
    (CPP, "implicit-conversion",
     r"^\s*(?:constexpr\s+)?operator\s+(?:const\s+)?[\w:]+(?:<.*>)?\s*&?\s*\(\)",
     "make the conversion explicit (C.164)"),
    (CPP, "hidden-state",
     r"^\s+static\s+(?!const\b|constexpr\b)[\w:<>, ]+\s+\w+\s*(?:;|=|\{)"
     r"|^\s+mutable\s+(?!std::mutex\b)",
     "state that changes unseen: give it a visible owner, or lock it"),
    (CPP, "short-name",
     r"^(?!\s*for \(int ).*\b(?:auto|int)\s+[&*]?\s*[a-hl-wzA-Z]\s*=(?!=)",
     "say what the value is instead of one letter"),
    (HEADER, "nodiscard",
     r"^\s*(?!return\b|using\b|void\b|throw\b|delete\b)(?:(?:static|virtual|const|inline|friend)"
     r"\s+)*[\w:]+(?:<.*>)?[&*]?\s+[&*]?(?:operator==|[a-z_]\w*)\(.*\)(?:\s*const)?"
     r"(?:\s*=\s*\w+)?;", "a result callers must handle takes [[nodiscard]]"),
    (TEST_CPP, "test-include", r'^\s*#include "\.\./src/',
     "include by name and give the target the directory"),
    (TEST_CPP, "global-init", r"^(?:static\s+)?const\s+[\w:<>]+\s+\w+\s*(?:=|\{)[^;]*\w\(",
     "a global built by a call runs before main(): make it a function"),
    (GDSCRIPT, "bypasses-ui", r"\.pressed\.emit\(", "a check presses a button as a player does"),
    (GDSCRIPT, "shared-settings", r"res://settings\.cfg",
     "a check must not share or rewrite the project's settings"),
    (GDSCRIPT, "shadows-builtin", r"\bvar\s+(?:hash|seed|len|range|max|min|sign|wrap)\b",
     "the name hides a GDScript built-in"),
)
# These rules look inside strings; the others see each string as "".
STRING_RULES = {"test-include", "shared-settings"}

LITERAL_OR_COMMENT = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])+\'|//.*|/\*.*?\*/')
BLOCK_END = re.compile(r"^\s*\}\)?;?(?:\s*//.*)?$")
BLOCK_START = re.compile(r"^\s*(?:if|for|while|switch|do)\b")
CONTINUES_BLOCK = re.compile(r"^\s*(?:[})\].,;:?]|else\b|catch\b|while\b|break\b|#el)")


def code_of(line):
    """The line without what its strings and comments say."""
    return LITERAL_OR_COMMENT.sub(lambda found: "" if found[0].startswith("/") else '""', line)


def line_findings(path, lines, added):
    rules = [rule for rule in LINE_RULES if re.search(rule[0], path)]

    for number in sorted(added):
        line = lines[number - 1]
        previous = lines[number - 2].rstrip() if number > 1 else ""

        # Read a statement split after "=" or after its attribute as one.
        if previous.endswith(("=", "[[nodiscard]]")):
            line = previous + " " + line.lstrip()

        code = code_of(line)

        for _, rule, pattern, message in rules:
            if re.search(pattern, line if rule in STRING_RULES else code):
                yield number, rule, message


def missing_includes(lines, added, own_header):
    source = "\n".join(lines) + "\n" + own_header
    included = set(re.findall(r"^\s*#include <([\w.]+)>", source, re.M))

    for number in sorted(added):
        for name in re.findall(r"\bstd::(?:ranges::)?(\w+)", code_of(lines[number - 1])):
            header = HEADER_OF.get(name)

            if header and header not in included:
                included.add(header)
                yield number, "include", f"std::{name} needs #include <{header}>"


def missing_blank_lines(lines, added):
    for number in range(2, len(lines) + 1):
        line = lines[number - 1]
        previous = lines[number - 2]

        if not line.strip() or not previous.strip() or not {number, number - 1} & added:
            continue

        if BLOCK_END.match(previous) and not CONTINUES_BLOCK.match(line):
            yield number, "blank-line", "needs a blank line after the block above"
        elif BLOCK_START.match(line):
            above = number - 2

            while above >= 0 and lines[above].lstrip().startswith("//"):
                above -= 1

            before = code_of(lines[above]).strip() if above >= 0 else "{"

            if before and not before.startswith("#") and not before.endswith(
                    ("{", ":", "else", ">")):
                yield number, "blank-line", "needs a blank line before the block"


def split_comments(path, lines, added):
    marker = "//" if re.search(CPP, path) else "#"

    def is_comment(number):
        return lines[number - 1].lstrip().startswith(marker)

    for number in sorted(added):
        # The first line of an insertion, directly under a comment.
        if number - 1 in added or number < 2 or not is_comment(number - 1):
            continue

        after = number

        while after in added:
            after += 1

        # More comment is not a new subject.
        if all(map(is_comment, range(number, after))):
            continue

        following = lines[after - 1].strip() if after <= len(lines) else ""

        if following and not following.startswith(("}", ")", "#", "//", "endif", "else")):
            yield number, "split-comment", "new lines separate the comment above from its subject"


def check_file(path, text, added, own_header="", edited=frozenset(), replaced=frozenset()):
    """Every finding in the added lines of one file: (line, rule, message).

    `edited` lines took another line's place one for one, so the layout around them is not
    the change's own. `replaced` lines are in a hunk that removed lines too, so they were not
    put between a comment and its subject.
    """
    lines = text.splitlines()
    found = list(line_findings(path, lines, added))

    if re.search(CPP, path):
        found += missing_includes(lines, added, own_header)
        found += missing_blank_lines(lines, added - edited)

    if re.search(CPP + r"|\.(?:cmake|txt|gd)$", path):
        found += split_comments(path, lines, added - replaced)

    return sorted(found)


def git(*arguments):
    return subprocess.run(("git",) + arguments, check=True, capture_output=True, text=True,
                          encoding="utf-8", errors="replace").stdout


def added_lines(diff):
    """What `git diff -U0` added: {path: (added, edited, replaced)} line numbers."""
    changed = {}
    path = None

    for line in diff.splitlines():
        if line.startswith("+++ "):
            path = line[6:] if line.startswith("+++ b/") else None
        elif path and line.startswith("@@"):
            found = re.match(r"@@ -\d+(?:,(\d+))? \+(\d+)(?:,(\d+))?", line)
            removed, start, count = (int(1 if part is None else part) for part in found.groups())
            numbers = set(range(start, start + count))
            added, edited, replaced = changed.setdefault(path, (set(), set(), set()))
            added.update(numbers)

            if removed == count:
                edited.update(numbers)

            if removed:
                replaced.update(numbers)

    return changed


@functools.cache
def blobs():
    """One git process for every file read from a commit: starting one each is slow."""
    return subprocess.Popen(("git", "cat-file", "--batch"), stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE)


def read(path, head):
    """The text of a file at `head`, or in the working tree; empty if there is none."""
    if not head:
        try:
            return Path(path).read_text(encoding="utf-8", errors="replace")
        except OSError:
            return ""

    blobs().stdin.write(f"{head}:{path}\n".encode())
    blobs().stdin.flush()
    reply = blobs().stdout.readline().split()

    if reply[-1] == b"missing":
        return ""

    return blobs().stdout.read(int(reply[2]) + 1)[:-1].decode(errors="replace")


def changes(base, head):
    merge_base = git("merge-base", base, head or "HEAD").strip()
    target = [merge_base, head] if head else [merge_base]
    changed = added_lines(git("diff", "-U0", "--no-color", "--no-ext-diff", *target))

    if not head:
        for path in git("ls-files", "--others", "--exclude-standard").splitlines():
            if re.search(CPP + r"|\.(?:cmake|gd)$|CMakeLists\.txt$", path):
                numbers = set(range(1, len(read(path, None).splitlines()) + 1))
                changed[path] = (numbers, set(), set())

    return changed


def own_header_of(path, text, head):
    """The text of the header a source file implements, which counts as its own."""
    source = Path(path)

    for name in re.findall(r'^\s*#include "([^"]+)"', text, re.M):
        if Path(name).stem == source.stem:
            # Beside the source, or in its library's include/ folder.
            return (read((source.parent / name).as_posix(), head)
                    or read((source.parent.parent / "include" / name).as_posix(), head))

    return ""


def warning_findings(log, changed):
    """A build's compiler warnings (-Wshadow and the like) that are about added lines."""
    for name, line, message in dict.fromkeys(
            re.findall(r"^(.+?):(\d+):\d+: warning: (.+)", log, re.M)):
        name = Path(name).as_posix()

        for path, (added, _, _) in changed.items():
            if (name == path or name.endswith("/" + path)) and int(line) in added:
                yield path, int(line), "compiler", message


def default_base():
    for base in ("upstream/main", "origin/main"):
        if subprocess.run(("git", "rev-parse", "-q", "--verify", base),
                          capture_output=True).returncode == 0:
            return base

    return "main"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", help="the branch the change will be merged into")
    parser.add_argument("--head", help="check this commit instead of the working tree")
    parser.add_argument("--warnings", help="also report a GCC or Clang build log's warnings")
    options = parser.parse_args()

    changed = changes(options.base or default_base(), options.head)
    findings = []

    for path, (added, edited, replaced) in sorted(changed.items()):
        text = read(path, options.head)
        header = own_header_of(path, text, options.head) if path.endswith(".cpp") else ""
        findings += [(path, *found)
                     for found in check_file(path, text, added, header, edited, replaced)]

    if options.warnings:
        log = Path(options.warnings).read_text(encoding="utf-8", errors="replace")
        findings += warning_findings(log, changed)

    for path, number, rule, message in findings:
        print(f"{path}:{number}: [{rule}] {message}")

    print(f"Self-review: {len(findings)} finding(s) in {len(changed)} changed file(s).")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())

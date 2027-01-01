"""Find what pull request review keeps finding, in the lines a change adds.

The checks read text, so they can be wrong: fix a finding, or say why it does not apply.
Without --head the working tree is checked, untracked files included.
"""
import argparse
import functools
import importlib.util
import os
import posixpath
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
    "mutex": "mutex recursive_mutex timed_mutex recursive_timed_mutex lock_guard scoped_lock "
             "unique_lock once_flag call_once",
    "numeric": "accumulate iota", "optional": "optional nullopt", "ranges": "views",
    "set": "set multiset", "shared_mutex": "shared_mutex shared_timed_mutex shared_lock",
    "span": "span", "sstream": "stringstream istringstream ostringstream",
    "stdexcept": "runtime_error logic_error invalid_argument out_of_range",
    "string": "string to_string", "string_view": "string_view", "thread": "thread jthread",
    "tuple": "tuple tie make_tuple", "type_traits": "decay_t is_same_v enable_if_t",
    "unordered_map": "unordered_map unordered_multimap", "unordered_set": "unordered_set",
    "utility": "move pair make_pair forward exchange swap as_const",
    "variant": "variant monostate visit holds_alternative", "vector": "vector",
}
HEADER_OF = {name: header for header, names in HEADERS.items() for name in names.split()}
# Other standard headers that declare a name too: any one of them will do.
ALSO_IN = {"size_t": ("cstdio", "cstdlib", "cstring", "ctime"),
           # Its errors derive from std::exception, and a map's entries are pairs.
           "exception": ("stdexcept",), "pair": ("map", "unordered_map")}

CPP = r"\.(?:cpp|h|hpp)$"
HEADER = r"\.(?:h|hpp)$"
TEST_CPP = r"^tests/.*\.(?:cpp|h)$"
GAME_CPP = r"^src/.*\.(?:cpp|h|hpp)$"
GDSCRIPT = r"\.gd$"
GODOT_CHECK = r"^tests/.*\.gd$|_checks?\.gd$"
# The files read for their comments, tracked or not: of text files, only CMake's.
COMMENTED = CPP + r"|\.(?:cmake|gd)$|CMakeLists\.txt$"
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
    # std::min, std::max and std::minmax take such a list as values, not as a vector.
    (CPP, "gcc16-temporary",
     r"[(,]\s*(?:\w+::)*[A-Z]\w*\{[^;]*(?:\{[^{}]*\w[^{}]*\}|std::move\()"
     rf"|(?<!min)(?<!max)[(,]\s*\{{\s*(?:{ITEM}(?:\s*,\s*{ITEM})+|\w+\([^{{}};]*\))\s*\}}"
     r"|[(,=]\s*\{[^;]*std::vector<|(?:^|[(,])\s*\{\{[^{}]*\{[^{}]*\}"
     r"|[(,]\s*\{\s*\.\w+\s*=[^;}]*\{",
     "name a temporary that may hold a vector before passing it (GCC 16)"),
    (CPP, "gcc-dangling",
     r'const auto &\w+ =\s*required_node<[\w:]+>\([^;]*"|\?\s*[A-Z]\w*\{""\s*,\s*\{\{',
     "GCC reports this as dangling (cross-platform guide): name the path first, or use if"
     " statements"),
    (GAME_CPP, "bare-value", r"\.value\(\)",
     "an empty optional throws an error that says nothing: check it and say what is missing"),
    (CPP, "std-qualified", r"(?<![\w:])u?int(?:8|16|32|64)_t\b", "write std:: before the type"),
    (CPP, "implicit-conversion",
     r"^\s*(?:constexpr\s+)?operator\s+(?:const\s+)?[\w:]+(?:<.*>)?\s*&?\s*\(\)",
     "make the conversion explicit (C.164)"),
    (CPP, "hidden-state",
     r"^\s+static\s+(?!(?:inline\s+|thread_local\s+)*(?:const|constexpr)\b)[\w:<>, ]+\s+\w+"
     r"\s*(?:;|=|\{)"
     r"|^\s+mutable\s+(?!std::(?:(?:shared_|recursive_)?(?:timed_)?mutex|once_flag)\b)",
     "state that changes unseen: give it a visible owner, or lock it"),
    (CPP, "short-name",
     r"^(?!\s*for \(int ).*\b(?:auto|int)\s+[&*]?\s*[a-hl-wzA-Z]\s*=(?!=)",
     "say what the value is instead of one letter"),
    (HEADER, "nodiscard",
     r"^\s*(?:(?:static|virtual|const|constexpr|consteval|inline|friend)\s+)*"
     r"(?!return\b|using\b|void\b|throw\b|delete\b)[\w:]+(?:<.*>)?[&*]?\s+[&*]?(?:operator==|[a-z_]\w*)\(.*\)(?:\s*const)?"
     r"(?:\s*=\s*\w+)?;", "a result callers must handle takes [[nodiscard]]"),
    (TEST_CPP, "test-include", r'^\s*#include "\.\./src/',
     "include by name and give the target the directory"),
    (TEST_CPP, "global-init", r"^(?:static\s+)?const\s+[\w:<>]+\s+\w+\s*(?:=|\{)[^;]*\w\(",
     "a global built by a call runs before main(): make it a function"),
    (GODOT_CHECK, "bypasses-ui", r"\.pressed\.emit\(", "a check presses a button as a player does"),
    (GODOT_CHECK, "shared-settings", r"res://settings\.cfg",
     "a check must not share or rewrite the project's settings"),
    (GDSCRIPT, "shadows-builtin", r"\bvar\s+(?:hash|seed|len|range|max|min|sign|wrap)\b",
     "the name hides a GDScript built-in"),
)
# These rules look inside strings; the others see each string as "".
STRING_RULES = {"test-include", "shared-settings"}
# A line that ends so has the rest of its statement on the next line.
STATEMENT_GOES_ON = ("=", "[[nodiscard]]")

# A quote after a digit separates digits (1'000) and opens no character literal.
LITERAL_OR_COMMENT = re.compile(
    r'"(?:\\.|[^"\\])*"|(?<!\w)\'(?:\\.|[^\'\\])+\'|//.*|/\*.*?\*/')
GDSCRIPT_LITERAL_OR_COMMENT = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|#.*')
BLOCK_END = re.compile(r"^\s*\}\)?;?(?:\s*//.*)?$")
BLOCK_START = re.compile(r"^\s*(?:if|for|while|switch|do)\b")
# The last line of a do-while, which belongs to the block above it.
DO_WHILE_END = re.compile(r"^\s*while\b.*;\s*(?://.*)?$")
# A preprocessor branch or end, a case label and an access specifier belong to
# the block they follow.
CONTINUES_BLOCK = re.compile(r"^\s*(?:[})\].,;:?]|else\b|catch\b|while\b|break\b|#e(?:l|ndif)"
                             r"|case\b|default\b|public\b|protected\b|private\b)")
# The line a lambda's body opens under.
LAMBDA_HEAD = re.compile(r"\[[^\[\]]*\]\s*(?:\(.*\))?\s*(?:mutable\s*)?(?:->\s*[\w:<>&* ]+)?$")
EQUALITY = re.compile(r"^\s*(?:\[\[nodiscard\]\]\s*)?[\w:]+\s+operator==\(")


def lines_of(text):
    """The text's lines as git counts them: only a line feed ends one."""
    lines = [line.rstrip("\r") for line in text.split("\n")]

    if lines and not lines[-1]:
        lines.pop()

    return lines


def code_of(line, path="", keep_strings=False):
    """The line without its comments, and without what its strings say unless they are kept."""
    pattern = GDSCRIPT_LITERAL_OR_COMMENT if re.search(GDSCRIPT, path) else LITERAL_OR_COMMENT

    def replacement(found):
        if found[0].startswith(("/", "#")):
            return ""

        return found[0] if keep_strings else '""'

    return pattern.sub(replacement, line)


def line_findings(path, lines, added):
    rules = [rule for rule in LINE_RULES if re.search(rule[0], path)]

    def goes_on(number):
        """Whether the line has the rest of its statement on the next one. Its code
        says so: a comment can end the same way."""
        return (1 <= number < len(lines)
                and code_of(lines[number - 1], path).rstrip().endswith(STATEMENT_GOES_ON))

    def statement_of(number):
        """The lines of the statement the line is part of, however many it is split over."""
        first = number

        while goes_on(first - 1):
            first -= 1

        last = number

        while goes_on(last):
            last += 1

        return range(first, last + 1)

    for number in sorted(added):
        statement = statement_of(number)

        # Read a statement split after "=" or after its attribute as one, and only
        # once: the last of its new lines answers for the whole.
        if any(later in added for later in statement if later > number):
            continue

        for _, rule, pattern, message in rules:
            whole = ""
            # Where the code of each added line lies in the whole statement.
            new = []

            for part in statement:
                code = code_of(lines[part - 1], path, rule in STRING_RULES)
                code = code if part == statement[0] else code.lstrip()
                code = code if part == statement[-1] else code.rstrip()
                # The space between two parts is neither's.
                whole += "" if part == statement[0] else " "

                if part in added:
                    new.append((len(whole), len(whole) + len(code)))

                whole += code

            # An untouched part is read for its sense, not blamed: what is found
            # must lie at least partly in the added lines.
            if any(found.end() > first and found.start() < last
                   for found in re.finditer(pattern, whole) for first, last in new):
                yield number, rule, message


def missing_includes(lines, added, own_header):
    source = "\n".join(lines) + "\n" + own_header
    included = set(re.findall(r"^\s*#include <([\w.]+)>", source, re.M))

    for number in sorted(added):
        for name in re.findall(r"\bstd::(?:ranges::)?(\w+)", code_of(lines[number - 1])):
            header = HEADER_OF.get(name)

            if header and not included & {header, *ALSO_IN.get(name, ())}:
                included.add(header)
                yield number, "include", f"std::{name} needs #include <{header}>"


def missing_blank_lines(lines, added, joined=frozenset()):
    for number in range(2, len(lines) + 1):
        line = lines[number - 1]
        previous = lines[number - 2]
        changed = {number, number - 1} & added or number in joined

        if not line.strip() or not previous.strip() or not changed:
            continue

        if BLOCK_END.match(previous) and not CONTINUES_BLOCK.match(line):
            yield number, "blank-line", "needs a blank line after the block above"
        elif BLOCK_START.match(line) and not (BLOCK_END.match(previous)
                                              and DO_WHILE_END.match(line)):
            above = number - 2

            while above >= 0 and lines[above].lstrip().startswith("//"):
                above -= 1

            before = code_of(lines[above]).strip() if above >= 0 else "{"

            if before and not before.startswith("#") and not before.endswith(
                    ("{", ":", "else", ">")):
                yield number, "blank-line", "needs a blank line before the block"
        elif EQUALITY.match(line) and previous.rstrip().endswith(";"):
            if "operator" not in previous:
                yield number, "blank-line", "needs a blank line before the function"


def crowded_lambdas(lines, added, joined=frozenset()):
    """A statement with a lambda's body is a block, though no keyword starts it."""
    for number in range(2, len(lines) + 1):
        if lines[number - 1].strip() != "{" or not LAMBDA_HEAD.search(lines[number - 2].rstrip()):
            continue

        start = number - 2

        while start > 0:
            above = code_of(lines[start - 1]).strip()

            if not above or above.startswith("#") or above.endswith((";", "{", "}", ":")):
                break

            start -= 1

        changed = added.intersection(range(start + 1, number + 1))

        while start > 0 and lines[start - 1].lstrip().startswith("//"):
            start -= 1

        if not changed and start + 1 not in joined:
            continue

        before = code_of(lines[start - 1]).strip() if start > 0 else ""

        if before.endswith((";", "}")):
            yield start + 1, "blank-line", "needs a blank line before the block"


def exposed_test_functions(lines, added):
    """Functions of a test that come after its last unnamed namespace, if it has one."""
    closed = [number for number, line in enumerate(lines, 1) if line == "} // namespace"]
    last_closed = closed[-1] if closed else 0

    for number in sorted(added):
        if number <= last_closed:
            continue

        found = re.match(r"(?!int main\b)[A-Za-z][\w:<>,&* ]*?[\s&*](\w+)\(", lines[number - 1])
        # A definition has its body; a declaration ends first.
        rest = (line for line in lines[number - 1:] if line == "{" or line.endswith(";"))

        if found and next(rest, "") == "{":
            yield number, "exposed-test", f"put {found[1]} in the unnamed namespace (SF.22)"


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


def without_block_comments(lines):
    """The lines with what a /* */ comment of several lines says left out, each line still
    in its place: LITERAL_OR_COMMENT sees only a comment that ends on its own line."""
    kept = []
    inside = False

    for line in lines:
        if inside:
            end = line.find("*/")
            inside = end < 0
            line = "" if inside else " " * (end + 2) + line[end + 2:]

        # What is left after the literals and the comments that end on the line.
        opened = LITERAL_OR_COMMENT.sub(lambda found: " " * len(found[0]), line).find("/*")

        if opened >= 0:
            inside = True
            line = line[:opened]

        kept.append(line)

    return kept


def check_file(path, text, added, own_header="", edited=frozenset(), replaced=frozenset(),
               joined=frozenset()):
    """Every finding in the added lines of one file: (line, rule, message).

    `edited` lines took another line's place one for one, so the layout around them is not
    the change's own. `replaced` lines are in a hunk that removed lines too, so they were not
    put between a comment and its subject. `joined` lines follow lines that were removed and
    nothing put in their place, so the change brought each together with the line above it.
    """
    lines = lines_of(text)
    # A diff can name lines the text read here does not have, when the two differ.
    added = {number for number in added if number <= len(lines)}

    if re.search(CPP, path):
        lines = without_block_comments(lines)

    found = list(line_findings(path, lines, added))

    if re.search(CPP, path):
        found += missing_includes(lines, added, own_header)
        found += missing_blank_lines(lines, added - edited, joined)
        found += crowded_lambdas(lines, added - edited, joined)

    if re.search(TEST_CPP, path) and path.endswith(".cpp"):
        found += exposed_test_functions(lines, added)

    if re.search(COMMENTED, path):
        found += split_comments(path, lines, added - replaced)

    # A line needs a rule's fix once, whichever checks saw it.
    once = {}

    for number, rule, message in sorted(found):
        once.setdefault((number, rule), message)

    return [(number, rule, message) for (number, rule), message in once.items()]


def git(*arguments):
    """What git printed, with its lines as git ended them: read as text, a lone
    carriage return would become a line feed."""
    return subprocess.run(("git",) + arguments, check=True,
                          capture_output=True).stdout.decode(errors="replace")


def new_path(row):
    """The file a "+++ " row names; None for no file, or for a prefix other than b/."""
    name = row[4:].rstrip("\t")

    # git quotes a name that holds a quote, a backslash or a control character, and
    # writes each after a backslash: the character itself, its letter, or its number.
    if name.startswith('"') and name.endswith('"'):
        letters = {"a": "\a", "b": "\b", "t": "\t", "n": "\n", "v": "\v", "f": "\f", "r": "\r"}
        name = re.sub(r"\\([0-7]{3}|.)",
                      lambda found: (chr(int(found[1], 8)) if len(found[1]) == 3
                                     else letters.get(found[1], found[1])), name[1:-1])

    return name[2:] if name.startswith("b/") else None


def hunks(diff):
    """The hunks of `git diff -U0`: (path, first new line, the old lines, the new lines)."""
    path = None
    # "\ No newline at end of file" is no line of either file. The rows are split
    # as the files' lines are, or a form feed in a line would make two of it.
    rows = (row for row in lines_of(diff) if not row.startswith("\\"))

    for row in rows:
        if row.startswith("+++ "):
            # git ends a name that holds a space with a tab.
            path = new_path(row)
        elif row.startswith("@@"):
            found = re.match(r"@@ -\d+(?:,(\d+))? \+(\d+)(?:,(\d+))?", row)
            removed, start, count = (int(1 if part is None else part) for part in found.groups())
            # The hunk's own lines are read here, so none of them is taken for a
            # file's name: an added "++ x" looks like one.
            old = [next(rows, "")[1:] for _ in range(removed)]
            new = [next(rows, "")[1:] for _ in range(count)]

            if path:
                yield path, start, old, new


def added_lines(diff):
    """What `git diff -U0` added: {path: (added, edited, replaced, joined)} line numbers."""
    changed = {}

    for path, start, old, new in hunks(diff):
        numbers = range(start, start + len(new))
        added, edited, replaced, joined = changed.setdefault(path, (set(), set(), set(), set()))
        added.update(numbers)

        if not new:
            # The hunk only removed lines: the one after them now follows the one before.
            joined.add(start + 1)

        if len(old) == len(new):
            # A line put where a blank one was changed the layout itself.
            edited.update(number for number, was in zip(numbers, old) if was.strip())

        if old:
            replaced.update(numbers)

    return changed


def without_layout(lines):
    """The lines with no spacing between their tokens. A literal or a comment keeps its own:
    a space inside one is part of what it says."""
    kept = []

    for line in lines:
        position = 0

        for found in LITERAL_OR_COMMENT.finditer(line):
            kept += ["".join(line[position:found.start()].split()), found[0].rstrip()]
            position = found.end()

        kept.append("".join(line[position:].split()))

    return "".join(kept)


def layout_findings(diff):
    """Hunks that change nothing but spacing and where lines break."""
    for path, start, old, new in hunks(diff):
        squeezed = without_layout(old)

        if re.search(CPP, path) and squeezed and squeezed == without_layout(new):
            yield path, start, "layout-only", "only the layout changed: put the lines back"


@functools.cache
def blobs():
    """One git process for every file read from a commit: starting one each is slow."""
    return subprocess.Popen(("git", "cat-file", "--batch"), stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE)


def close_blobs():
    """Ends the process blobs() started, if it did."""
    if blobs.cache_info().currsize:
        blobs().stdin.close()
        blobs().stdout.close()
        blobs().wait()
        blobs.cache_clear()


def read(path, head):
    """The text of a file at `head`, or in the working tree; empty if there is none."""
    if not head:
        try:
            return Path(path).read_bytes().decode(errors="replace")
        except OSError:
            return ""

    blobs().stdin.write(f"{head}:{path}\n".encode())
    blobs().stdin.flush()
    reply = blobs().stdout.readline().split()

    # A blob answers "<id> <type> <size>". Anything else has no text after it:
    # "<name> missing" has three fields as well when the name holds a space.
    if len(reply) != 3 or not reply[2].isdigit():
        return ""

    return blobs().stdout.read(int(reply[2]) + 1)[:-1].decode(errors="replace")


def diff_of(base, head, *options, paths=()):
    merge_base = git("merge-base", base, head or "HEAD").strip()
    target = [merge_base, head] if head else [merge_base]
    return git("-c", "core.quotePath=false", "diff", "--no-color", "--no-ext-diff",
               "--src-prefix=a/", "--dst-prefix=b/", *options, *target, "--", *paths)


@functools.cache
def nightly_review():
    """The nightly review's own module. How much of a diff it reads, and which catalogs'
    "#:" comments it leaves out (its diff_text()), are said there and nowhere else."""
    path = Path(__file__).resolve().parent / "nightly_review" / "nightly_review.py"
    spec = importlib.util.spec_from_file_location("nightly_review", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def untracked():
    """The files of the working tree that git does not track and is not told to ignore."""
    # With -z git ends each name with a NUL and quotes none of them.
    names = git("ls-files", "--others", "--exclude-standard", "-z")
    return [name for name in names.split("\0") if name]


def added_size(path):
    """About what an untracked file adds to the diff once it is added: each line after a "+"."""
    try:
        data = Path(path).read_bytes()
    except OSError:
        return 0

    # git shows a file with a NUL byte near its start as one line, "Binary files differ".
    if b"\0" in data[:8000]:
        return 0

    return len(data.decode(errors="replace")) + len(data.splitlines())


def reviewed_size(base, head):
    """How many characters of the diff the nightly review reads. Without `head` the
    untracked files count too, so the size does not grow when they are added."""
    catalogs = nightly_review().CATALOGS
    code = diff_of(base, head, paths=(".", *(f":(exclude){catalog}" for catalog in catalogs)))
    renumbered = diff_of(base, head, "-I", "^#:", paths=catalogs)
    new = 0 if head else sum(added_size(path) for path in untracked())
    return len(code) + len(renumbered) + new


def changes(diff, head):
    changed = added_lines(diff)

    if not head:
        for path in untracked():
            if re.search(COMMENTED, path):
                numbers = set(range(1, len(lines_of(read(path, None))) + 1))
                changed[path] = (numbers, set(), set(), set())

    return changed


def own_header_of(path, text, head):
    """The text of the header a source file implements, which counts as its own."""
    source = Path(path)

    for name in re.findall(r'^\s*#include "([^"]+)"', text, re.M):
        if Path(name).stem == source.stem:
            # Beside the source, or in its library's include/ folder. git does not
            # resolve the ".." of an include as the filesystem does.
            beside = posixpath.normpath((source.parent / name).as_posix())
            shared = posixpath.normpath((source.parent.parent / "include" / name).as_posix())
            # A path that leaves the checkout is none of its files.
            inside = [header for header in (beside, shared)
                      if not header.startswith("../") and not posixpath.isabs(header)]
            return next(filter(None, (read(header, head) for header in inside)), "")

    return ""


def warning_findings(log, changed):
    """A build's compiler warnings (-Wshadow and the like) that are about added lines."""
    for name, line, message in dict.fromkeys(
            re.findall(r"^(.+?):(\d+):\d+: warning: (.+)", log, re.M)):
        name = Path(name).as_posix()

        for path, (added, *_) in changed.items():
            if (name == path or name.endswith("/" + path)) and int(line) in added:
                yield path, int(line), "compiler", message


def default_base():
    for base in ("upstream/main", "origin/main"):
        if subprocess.run(("git", "rev-parse", "-q", "--verify", base),
                          capture_output=True).returncode == 0:
            return base

    return "main"


def review(options):
    """Prints the findings; returns how many there are."""
    # The log's path is the caller's, so read it before leaving the caller's folder.
    log = (Path(options.warnings).read_text(encoding="utf-8", errors="replace")
           if options.warnings else "")
    # git names every path from the top of the checkout, so read them from there.
    os.chdir(git("rev-parse", "--show-toplevel").strip())
    base = options.base or default_base()
    diff = diff_of(base, options.head, "-U0")
    changed = changes(diff, options.head)
    findings = list(layout_findings(diff))
    size = reviewed_size(base, options.head)
    limit = nightly_review().DIFF_LIMIT_CHARACTERS

    if size > limit:
        findings.append(("(whole diff)", 0, "diff-size",
                         f"{size:,} characters, and review reads {limit:,}: say what is past"
                         " the cut"))

    for path, (added, edited, replaced, joined) in sorted(changed.items()):
        text = read(path, options.head)
        header = own_header_of(path, text, options.head) if path.endswith(".cpp") else ""
        findings += [(path, *found) for found in
                     check_file(path, text, added, header, edited, replaced, joined)]

    findings += warning_findings(log, changed)

    for path, number, rule, message in findings:
        print(f"{path}:{number}: [{rule}] {message}")

    print(f"Self-review: {len(findings)} finding(s) in {len(changed)} changed file(s), "
          f"compared with {base}.")
    return len(findings)


def main(arguments=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", help="the branch the change will be merged into")
    parser.add_argument("--head", help="check this commit instead of the working tree")
    parser.add_argument("--warnings", help="also report a GCC or Clang build log's warnings")
    options = parser.parse_args(arguments)

    try:
        return 1 if review(options) else 0
    except subprocess.CalledProcessError as error:
        # git says what is wrong: no such branch, or no checkout here. Only merge-base
        # fails without a word, when the base and the change share no commit, as in a
        # shallow clone.
        reason = (error.stderr.decode(errors="replace").strip()
                  or f"`{' '.join(error.cmd)}` found no commit in common: fetch more history")
        print(f"Self-review could not run: {reason}", file=sys.stderr)
        return 2
    except OSError as error:
        # No git to run, or no such log of warnings.
        print(f"Self-review could not run: {error}", file=sys.stderr)
        return 2
    finally:
        close_blobs()


if __name__ == "__main__":
    sys.exit(main())

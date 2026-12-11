"""Extract/merge OpenGoldBox gettext catalogs, or validate them with --check.

Uses only Python's standard library. C++ messages use N_("...") or
i18n::text/utf8/format/formatted/plural; scenes use normal text properties.
Known rules data tables and structured Message templates are also extracted.
Original game files and demos are never scanned or copied.
"""
import argparse
import ast
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
# The SRD module's files that carry player text: the rules, the class and
# character data, and the files carved out of srd5.cpp.
SRD_SOURCES = (
    "character_rules.cpp", "character_class.cpp", "srd5.cpp", "session.h", "session_items.cpp",
    "session_movement.cpp", "session_spells.cpp", "session_commands.cpp", "session_attacks.cpp",
    "session_zones.cpp", "session_turns.cpp", "session_monsters.cpp", "session_dispatch.cpp",
    "session_checkpoint.cpp", "session_mastery.cpp", "module.cpp",
    "spell_traits.cpp", "class_spell_lists.cpp", "equipment_rules.cpp", "equipment_rules.h",
    "combat_model.cpp", "definition.h", "actor_model.h", "resource_pools.h", "spell_costs.h",
    "conditions.h", "character_definition.h", "combat_geometry.h", "spell_costs.cpp",
    "actor_state.cpp", "character_definition.cpp",
)
LOCALE = ROOT / "src/OpenGoldBox/godot/locale"
LITERAL = r'"(?:[^"\\]|\\.)*"'


def quoted(value):
    return json.dumps(value, ensure_ascii=False)


def extract():
    messages = {}

    def add(source, path, line, plural="", context=""):
        if source and re.search(r"[A-Za-z]", source):
            key = (context, source)
            entry = messages.setdefault(key, {"plural": plural, "refs": set()})
            if plural:
                entry["plural"] = plural
            entry["refs"].add(f"{path.relative_to(ROOT).as_posix()}:{line}")

    paths = sorted((ROOT / "src/OpenGoldBox").glob("*.cpp"))
    paths += sorted((ROOT / "src/OpenGoldBox").glob("*.h"))
    paths += sorted((ROOT / "src/OpenGoldBox/godot/scenes").glob("*.tscn"))
    paths += [ROOT / "src/OpenGold.Rules.Srd5/src" / name for name in SRD_SOURCES]
    for path in paths:
        content = path.read_text(encoding="utf-8-sig")
        if path.suffix == ".tscn":
            # Each scene node can specify one context for its translatable properties.
            line = 1
            for section in re.split(r"(?m)(?=^\[node )", content):
                metadata = re.search(rf'^metadata/i18n_context = ({LITERAL})', section, re.M)
                context = ast.literal_eval(metadata[1]) if metadata else ""
                for match in re.finditer(rf'^(?:text|title|tooltip_text|placeholder_text) = ({LITERAL})', section, re.M):
                    add(ast.literal_eval(match[1]), path, line + section.count("\n", 0, match.start()), context=context)
                line += section.count("\n")
            continue
        for match in re.finditer(rf'\b(?:N_|i18n::(?:text|utf8|format|formatted))\(\s*({LITERAL})', content):
            add(ast.literal_eval(match[1]), path, content.count("\n", 0, match.start()) + 1)
        for match in re.finditer(rf'i18n::in_context\(\s*({LITERAL})\s*,\s*({LITERAL})', content):
            add(ast.literal_eval(match[1]), path, content.count("\n", 0, match.start()) + 1,
                context=ast.literal_eval(match[2]))
        for match in re.finditer(rf'i18n::plural\(\s*({LITERAL})\s*,\s*({LITERAL})', content):
            add(ast.literal_eval(match[1]), path, content.count("\n", 0, match.start()) + 1, ast.literal_eval(match[2]))
        if path.name in SRD_SOURCES:
            for match in re.finditer(LITERAL, content):
                source=ast.literal_eval(match[0])
                if re.search(r"\{\w+\}",source):
                    add(source,path,content.count("\n",0,match.start())+1)
            # Creation/advancement data labels and descriptions, never the IDs.
            for match in re.finditer(rf'\{{\s*{LITERAL},\s*({LITERAL}),\s*(?:\d+,\s*)?({LITERAL})\s*[,}}]', content):
                if not re.match(r"[A-Z]", ast.literal_eval(match[1])):
                    continue
                for group in (1, 2):
                    add(ast.literal_eval(match[group]), path, content.count("\n", 0, match.start()) + 1)
            # Class rows keyed by CharacterClass: {class, "id", "Label"} names a
            # class and {class, hit die, "description"} describes it.
            for match in re.finditer(rf'\{{\s*(?:detail::)?CharacterClass::\w+,\s*(?:{LITERAL}|\d+),\s*({LITERAL})\s*\}}', content):
                add(ast.literal_eval(match[1]), path, content.count("\n", 0, match.start()) + 1)
            # Structured presentation messages (template followed by arguments).
            for match in re.finditer(rf'\{{\s*({LITERAL}),\s*\{{', content):
                source=ast.literal_eval(match[1])
                if " " in source or "{" in source:
                    add(source, path, content.count("\n", 0, match.start()) + 1)
    # The original rules' choices: {Enum::value, "id", "Label", "Description"},
    # the description perhaps split over adjacent literals.
    original_choices = ROOT / "src/OpenGold.Rules.Original/src/character_rules.cpp"
    content = original_choices.read_text(encoding="utf-8-sig")
    for match in re.finditer(rf'\{{\s*\w+::\w+,\s*{LITERAL},\s*({LITERAL}),\s*((?:{LITERAL}\s*)+)\}}', content):
        line = content.count("\n", 0, match.start()) + 1
        add(ast.literal_eval(match[1]), original_choices, line)
        add("".join(ast.literal_eval(part) for part in re.findall(LITERAL, match[2])), original_choices, line)
    # The original rules' messages, spells and refusals: their sentences, and
    # every spell name in the spell table.
    for name in ("combat_session.cpp", "combat_session_impl.h", "ground_combat.cpp", "ground_ai.cpp",
                 "area_forecast.cpp", "combat_checkpoint.cpp", "game_specials.cpp",
                 "monster_ai.cpp", "rules_module.cpp", "history_entries.cpp", "spells.cpp"):
        source = ROOT / "src/OpenGold.Rules.Original/src" / name
        content = source.read_text(encoding="utf-8-sig")
        for match in re.finditer(LITERAL, content):
            text = ast.literal_eval(match[0])
            if re.match(r"[A-Z{]", text) and " " in text and not text.startswith("OGORIGINAL"):
                add(text, source, content.count("\n", 0, match.start()) + 1)
        for match in re.finditer(rf'\{{\s*({LITERAL}),\s*SpellClass::', content):
            add(ast.literal_eval(match[1]), source, content.count("\n", 0, match.start()) + 1)
    # Status effects' names and descriptions, by EffectKind.
    labels = ROOT / "src/OpenGold.Rules.Srd5/src/effect_labels.h"
    content = labels.read_text(encoding="utf-8")
    for match in re.finditer(rf'EffectKind::\w+,\s*({LITERAL}),\s*({LITERAL})', content):
        for group in (1, 2):
            add(ast.literal_eval(match[group]), labels, content.count("\n", 0, match.start()) + 1)
    # A message in a context, a source one language words differently in
    # different places: {.source = "...", .context = "..."} (rules::Message).
    for source in sorted((ROOT / "src").glob("OpenGold.*/src/*.cpp")):
        content = source.read_text(encoding="utf-8-sig")
        for match in re.finditer(rf'\.source\s*=\s*({LITERAL})\s*,\s*\.context\s*=\s*({LITERAL})', content):
            add(ast.literal_eval(match[1]), source, content.count("\n", 0, match.start()) + 1,
                context=ast.literal_eval(match[2]))
    manifest=ROOT / "src/OpenGoldBox/godot/locale/dynamic_sources.json"
    if manifest.exists():
        for source in json.loads(manifest.read_text(encoding="utf-8")):
            add(source,manifest,1)
    return messages


def read_po(path):
    entries = {}
    if not path.exists():
        return entries
    entry, field = {}, None

    def finish():
        if "msgid" in entry:
            key = (entry.get("msgctxt", ""), entry["msgid"])
            if key in entries:
                raise ValueError(f"Duplicate message in {path}: {key}")
            entries[key] = dict(entry)

    for line in path.read_text(encoding="utf-8-sig").splitlines() + [""]:
        if not line.strip():
            finish()
            entry, field = {}, None
        elif line.startswith("#, ") and "fuzzy" in line:
            entry["fuzzy"] = True
        elif line.startswith("#"):
            continue
        elif line.startswith('"'):
            if field is None:
                raise ValueError(f"Unexpected continuation in {path}")
            entry[field] += ast.literal_eval(line)
        else:
            field, value = line.split(" ", 1)
            entry[field] = ast.literal_eval(value)
    return entries


def catalog(messages, language, previous):
    plural_rule = "n > 1" if language == "fr" else "n != 1"
    header = ("Project-Id-Version: OpenGoldBox\n" + f"Language: {language}\n" +
              "MIME-Version: 1.0\nContent-Type: text/plain; charset=UTF-8\nContent-Transfer-Encoding: 8bit\n" +
              f"Plural-Forms: nplurals=2; plural=({plural_rule});\n")
    lines = ["# OpenGoldBox translations. See docs/PROJECT-REFERENCE.md.", 'msgid ""', "msgstr " + quoted(header), ""]
    for key, info in sorted(messages.items()):
        context, source = key
        old = previous.get(key, {})
        lines += ["#: " + " ".join(sorted(info["refs"]))]
        if "{" in source:
            lines += ["#. Preserve {named} placeholders and any [BBCode] tags; values may be reordered."]
        if old.get("fuzzy"):
            lines += ["#, fuzzy"]
        if context:
            lines += ["msgctxt " + quoted(context)]
        lines += ["msgid " + quoted(source)]
        if info["plural"]:
            lines += ["msgid_plural " + quoted(info["plural"])]
            for i, value in enumerate((source, info["plural"])):
                lines += [f"msgstr[{i}] " + quoted(value if language == "en" else old.get(f"msgstr[{i}]", ""))]
        else:
            lines += ["msgstr " + quoted(source if language == "en" else old.get("msgstr", ""))]
        lines += [""]
    return "\n".join(lines)


def validate(messages, language):
    entries = read_po(LOCALE / f"{language}.po")
    errors = []
    for key, info in messages.items():
        entry = entries.get(key, {})
        sources = (key[1], info["plural"]) if info["plural"] else (key[1],)
        for i, source in enumerate(sources):
            value = entry.get(f"msgstr[{i}]" if info["plural"] else "msgstr", "")
            if not value or entry.get("fuzzy"):
                errors.append(f"{language}: missing translation: {source}")
                continue
            if sorted(re.findall(r'\{\w+\}', source)) != sorted(re.findall(r'\{\w+\}', value)):
                errors.append(f"{language}: placeholder mismatch: {source}")
            if sorted(re.findall(r'\[/?[a-z_]+(?:=[^\]]+)?\]', source)) != sorted(re.findall(r'\[/?[a-z_]+(?:=[^\]]+)?\]', value)):
                errors.append(f"{language}: BBCode mismatch: {source}")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--allow-removals", action="store_true",
                        help="regenerate even if messages disappear from the catalogs")
    args = parser.parse_args()
    messages = extract()
    if args.check:
        expected = catalog(messages, "", {})
        errors = []
        if not (LOCALE / "messages.pot").exists() or (LOCALE / "messages.pot").read_text(encoding="utf-8") != expected:
            errors.append("messages.pot is stale; run tools/localization.py")
        for language in ("en", "es", "fr"):
            errors += validate(messages, language)
        if errors:
            raise SystemExit("\n".join(errors))
        print(f"Localization: {len(messages)} messages; English, Spanish and French complete; placeholders and BBCode valid.")
    else:
        # A reformat or a concatenated template can hide a message from the
        # extractor; regenerating would then silently delete its translations.
        removed = sorted(key[1] for key in read_po(LOCALE / "messages.pot") if key[1] and key not in messages)
        if removed and not args.allow_removals:
            raise SystemExit("These messages are no longer extracted; rerun with --allow-removals "
                             "if removing them is intended:\n" + "\n".join(removed))
        LOCALE.mkdir(parents=True, exist_ok=True)
        # Write "\n" on every platform; text mode would write "\r\n" on Windows.
        with open(LOCALE / "messages.pot", "w", encoding="utf-8", newline="\n") as out:
            out.write(catalog(messages, "", {}))
        for language in ("en", "es", "fr"):
            path = LOCALE / f"{language}.po"
            content = catalog(messages, language, read_po(path))
            with open(path, "w", encoding="utf-8", newline="\n") as out:
                out.write(content)
        print(f"Updated {len(messages)} messages in {LOCALE}")


if __name__ == "__main__":
    main()

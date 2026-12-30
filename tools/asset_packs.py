"""Build reproducible, data-only asset packs and publish the reviewed catalog."""
import argparse
import base64
import hashlib
import io
import json
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
REPO = "stdarg/OpenGoldBox-Packs"
MANIFEST = "asset-pack.json"
PORTRAITS = "portraits/portraits.json"
GAMES = set(re.findall(r'return "([^"]+)";', (
    ROOT / "src/OpenGold.Formats/include/opengold/gold_box_game.h"
).read_text().split("game_folder(GoldBoxGame")[1].split("\n}")[0]))
WALLS = {
    "far_front": (32, 64), "far_extension": (32, 64), "far_left": (32, 128),
    "far_right": (32, 128), "middle_front": (96, 128), "middle_left": (64, 256),
    "middle_right": (64, 256), "near_front": (224, 256), "near_left": (64, 352),
    "near_right": (64, 352),
}
MAX_ZIP = 2**31 - 1
MAX_FILE = 16 * 1024**2
CATALOG = "catalog-v1.json"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def encode(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode()


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def validate_metadata(meta):
    require(meta.get("format") == "opengold-asset-pack-v1", "Wrong pack format")
    for field in ("name", "author", "license", "source", "description"):
        require(isinstance(meta.get(field), str) and 0 < len(meta[field].strip()) <= 512,
                f"Missing or invalid {field}")
    require(re.fullmatch(r"[a-z0-9][a-z0-9-]{0,62}", meta["id"]), "Invalid pack ID")
    require(re.fullmatch(r"[0-9]{1,6}(\.[0-9]{1,6}){2}", meta["version"]), "Invalid version")
    games = meta["games"]
    require(isinstance(games, list) and games and set(games) <= GAMES
            and len(set(games)) == len(games), "Invalid game IDs")
    require(isinstance(meta.get("credits", {}), dict), "Invalid credits")


def collect(source):
    files = {}
    groups = {}
    dimensions = {}
    for path in sorted(source.rglob("*")):
        require(not path.is_symlink(), f"Symlink {path}")
        if not path.is_file():
            continue
        name = path.relative_to(source).as_posix()
        if name != PORTRAITS and path.suffix.lower() != ".png":
            continue
        require(len(name) <= 180 and 0 < path.stat().st_size <= MAX_FILE, name)
        files[name] = path
        if name == PORTRAITS:
            continue
        key = name.rsplit("/", 1)[0]
        if re.fullmatch(r"portraits/(?:NPCs/|shops/)[a-zA-Z0-9_-]+\.png", name):
            key = name
        elif re.fullmatch(r"portraits/[a-z0-9_-][a-z0-9_.-]{0,155}\.png", name) and ".." not in name:
            key = name
        elif name == "missiles/boulder.png":
            key = name
        elif re.fullmatch(r"walls/WALLDEF[0-9]+_DAX_[0-9]+_[0-9]+", key):
            dimensions[name] = WALLS.get(path.stem)
        elif re.fullmatch(r"monsters/mon[0-9]+cha_dax_[0-9]+/[a-z0-9_]+", key):
            dimensions[name] = (128, 128)
        elif re.fullmatch(r"closeups/pic[0-9]+_dax_[0-9]+", key):
            dimensions[name] = (352, 422)
        else:
            raise ValueError(f"Unsupported artwork {name}")
        groups.setdefault(key, []).append(name)
    require(groups and len(files) <= 10000 and len(set(n.lower() for n in files)) == len(files),
            "Empty, oversized or case-colliding inventory")
    catalog = json.loads(files[PORTRAITS].read_bytes()) if PORTRAITS in files else {}
    expected = {Path(k).name for k in groups if k.startswith("portraits/") and k.count("/") == 1}
    require(set(catalog) == expected, "Portrait files and portraits.json disagree")
    for entry in catalog.values():
        require(all(isinstance(entry.get(k), str) and entry[k].strip()
                    for k in ("Gender", "Race", "Class")), f"Bad portrait {entry}")
    for key, names in groups.items():
        kind, *parts = key.split("/")
        if kind == "walls":
            require(set(names) == {f"{key}/{view}.png" for view in WALLS}, key)
        elif kind == "monsters":
            info = ROOT / "data/monsters" / parts[0] / "monster.json"
            variants = json.loads(info.read_bytes())["variants"]
            require(parts[1] in {v["id"] for v in variants}, key)
            require(set(names) == {f"{key}/ready.png", f"{key}/action.png"}, key)
        elif kind == "closeups":
            require(set(names) == {f"{key}/frame_{i}.png" for i in range(len(names))}, key)
    return files, groups, dimensions


def inspect_png(path, dimensions, preview):
    # Imported here so that publishing, which runs beside the signing key, loads
    # no third-party code.
    from PIL import Image

    with Image.open(path, formats=["PNG"]) as image:
        require(max(image.size) <= 2048 and (not dimensions or image.size == dimensions)
                and image.n_frames == 1, f"Invalid dimensions or animation in {path}")
        image.load()
        if preview:
            sample = image.convert("RGBA")
            sample.thumbnail((192, 192))
            sample.info.clear()
            data = io.BytesIO()
            sample.save(data, format="PNG")
            return base64.b64encode(data.getvalue()).decode()


def validate_tag(tag):
    require(re.fullmatch(r"[a-z0-9][a-z0-9.-]{0,79}", tag), "Invalid release tag")


def build(source, out, tag):
    meta = json.loads((source / MANIFEST).read_bytes())
    validate_metadata(meta)
    validate_tag(tag)
    files, groups, dimensions = collect(source)
    for key, artist in meta.get("credits", {}).items():
        require(key in groups and isinstance(artist, str) and 0 < len(artist.strip()) <= 200,
                f"Invalid credit for {key}")
    previews = meta.pop("previews", [next(iter(groups))])
    require(1 <= len(previews) <= 4 and set(previews) <= groups.keys(), "Bad previews")
    samples = {}
    for key, names in groups.items():
        for name in names:
            preview = key in previews and name.endswith(("/near_front.png", "/ready.png",
                                                         "/frame_0.png", key))
            image = inspect_png(files[name], dimensions.get(name), preview)
            if image:
                samples[key] = image
    require(set(samples) == set(previews), "Missing preview")
    entry = {k: meta[k] for k in ("format", "name", "author", "license", "source", "description",
                                   "id", "version", "games")}
    entry.update(content="art", engine_api=1)
    manifest = dict(entry, credits=meta.get("credits", {}),
                    files={name: digest(path) for name, path in files.items()})
    raw = encode(manifest)
    require(len(raw) <= 2**21, "Oversized manifest")
    out.mkdir(parents=True, exist_ok=True)
    base = f"{entry['id']}-{entry['version']}"
    archive = out / (base + ".zip")
    with zipfile.ZipFile(archive, "w", allowZip64=False) as stream:
        # PNGs are compressed already. Store them so the installer can bound
        # every read before allocating and reject directory/link entries.
        for name in [MANIFEST, *sorted(files)]:
            data = raw if name == MANIFEST else files[name].read_bytes()
            if name != MANIFEST:
                require(hashlib.sha256(data).hexdigest() == manifest["files"][name], name)
            info = zipfile.ZipInfo(name)
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            stream.writestr(info, data)
    size = archive.stat().st_size
    require(size <= MAX_ZIP, "Split the pack before publishing")
    coverage = {}
    for key in groups:
        category = key.split("/")[0]
        coverage[category] = coverage.get(category, 0) + 1
    entry.update(tag=tag, sha256=digest(archive), bytes=size, coverage=coverage,
                 installed_bytes=len(raw) + sum(p.stat().st_size for p in files.values()),
                 previews=[dict(key=k, png=samples[k], artist=manifest["credits"].get(k, entry["author"]))
                           for k in previews])
    (out / (base + ".json")).write_bytes(encode(entry))
    print(archive, entry["sha256"], size, coverage)
    return entry


def sign(entries, key):
    payload = encode({"schema": 1, "packs": sorted(entries, key=lambda e: e["id"])})
    signature = subprocess.run(["openssl", "dgst", "-sha256", "-sign", key],
                               input=payload, capture_output=True, check=True).stdout
    envelope = encode({"payload": base64.b64encode(payload).decode(),
                       "signature": base64.b64encode(signature).decode()})
    require(len(envelope) <= 8 * 1024**2, "Catalog exceeds the game's size limit")
    return envelope


def gh(*args):
    return subprocess.check_output(["gh", "release", *args, "--repo", REPO])


def view_release(tag):
    return json.loads(gh("view", tag, "--json", "assets,isDraft"))


def archive_name(entry):
    return f"{entry['id']}-{entry['version']}.zip"


def require_asset(release, name, sha256, size):
    require(any(a["name"] == name and a["digest"] == "sha256:" + sha256 and a["size"] == size
                for a in release["assets"]), f"GitHub's copy of {name} is missing or different")


def upload(entries, out, tag):
    """Put new packs in a draft release, which players cannot see. Needs no key."""
    validate_tag(tag)
    archives = []
    for entry in entries:
        validate_metadata(entry)
        archive = out / archive_name(entry)
        require(entry["tag"] == tag, f"{archive.name} was built for release {entry['tag']}")
        require(archive.stat().st_size == entry["bytes"] and digest(archive) == entry["sha256"],
                f"{archive.name} does not match its catalog entry")
        archives.append(archive)
    gh("create", tag, "--draft", "--title", tag, "--notes", "Not published yet.", *archives)
    release = view_release(tag)
    for entry in entries:
        require_asset(release, archive_name(entry), entry["sha256"], entry["bytes"])


def release_notes(entries):
    notes = ["Use **Options → Interface → Manage asset packs** to download a pack, "
             "or choose **Add local pack** and open its ZIP. Priority 1 wins."]
    for entry in entries:
        notes.append(f"### {entry['name']} {entry['version']}\n\n{entry['description']}\n\n"
                     f"{entry['author']} · {entry['license']} · [Artwork source]({entry['source']})\n\n"
                     f"SHA-256 `{entry['sha256']}`")
    return "\n\n".join(notes)


def publish(entries, key, tag):
    """Sign the catalog of all current packs and make the uploaded draft public."""
    validate_tag(tag)
    require(len({e["id"] for e in entries}) == len(entries), "Duplicate catalog entry")
    draft = view_release(tag)
    require(draft["isDraft"], f"Release {tag} is already published")
    for entry in entries:
        validate_metadata(entry)
        release = draft if entry["tag"] == tag else view_release(entry["tag"])
        require_asset(release, archive_name(entry), entry["sha256"], entry["bytes"])
    listed = {archive_name(e) for e in entries if e["tag"] == tag}
    unlisted = {a["name"] for a in draft["assets"]} - listed - {CATALOG}
    require(not unlisted, f"No catalog entry for {', '.join(sorted(unlisted))}")
    with tempfile.TemporaryDirectory() as folder:
        catalog = Path(folder) / CATALOG
        catalog.write_bytes(sign(entries, key))
        # A run that failed after this step leaves its catalog in the draft.
        gh("upload", tag, catalog, "--clobber")
        require_asset(view_release(tag), CATALOG, digest(catalog), catalog.stat().st_size)
    gh("edit", tag, "--draft=false", "--latest", "--notes", release_notes(entries))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    make = commands.add_parser("build")
    make.add_argument("source", type=Path)
    draft = commands.add_parser("upload", help="Upload new packs to a draft release")
    draft.add_argument("entries", type=Path, nargs="+", help="The new packs' catalog entries")
    for cmd in (make, draft):
        cmd.add_argument("--out", required=True, type=Path)
    release = commands.add_parser("publish", help="Sign the catalog and publish the draft")
    release.add_argument("--key", required=True, type=Path)
    release.add_argument("entries", type=Path, nargs="+", help="All current catalog entries")
    for cmd in (make, draft, release):
        cmd.add_argument("--tag", required=True)
    args = parser.parse_args()
    if args.action == "build":
        build(args.source, args.out, args.tag)
        return
    entries = [json.loads(p.read_bytes()) for p in args.entries]
    if args.action == "upload":
        upload(entries, args.out, args.tag)
    else:
        publish(entries, args.key, args.tag)


if __name__ == "__main__":
    main()

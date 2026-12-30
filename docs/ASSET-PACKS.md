# Asset packs: download and installation

This document describes how the game finds, downloads, checks, installs and
uses asset packs, for contributors who work on that code. Players should read
[the configuration section of the campaign guide](CAMPAIGN-GUIDE.md#docs-configuration);
artists and release maintainers should read
[the pack guide](../dev_tools/replacement_art_creator/README.md#asset-pack-readme),
which covers a pack's contents, credits and the publishing commands.

An asset pack is a folder of files that replace parts of the original game,
plus a manifest named `asset-pack.json`. Today those files are PNGs that
replace its art; [sound effects are planned](SOUND-PACKS-PLAN.md). Until
2026-12-21 packs were called art packs and the manifest `new-art-pack.json`;
the game no longer reads that format. Packs are data only. They are never
bundled with the game: the packaging step fails if a package contains new art
([`package_common.cmake`](../src/OpenGoldBox/package_common.cmake)).

## Contents

- [Where the code is](#asset-packs-code)
- [Overview](#asset-packs-overview)
- [Files on disk](#asset-packs-files)
- [The catalog](#asset-packs-catalog)
- [The background installer](#asset-packs-jobs)
- [Downloading a pack](#asset-packs-download)
- [Installing a ZIP](#asset-packs-install)
- [Adding a local folder](#asset-packs-local-folder)
- [Uninstalling](#asset-packs-uninstall)
- [What a valid pack is](#asset-packs-validation)
- [The load order](#asset-packs-load-order)
- [How the game uses the installed packs](#asset-packs-runtime)
- [Building and publishing](#asset-packs-publishing)
- [Releasing packs without the signing key](#asset-packs-releasing)
  - [Category packs for Pool of Radiance](#category-packs-for-pool-of-radiance)
- [Tests](#asset-packs-tests)
- [Limits](#asset-packs-limits)
- [Known gaps](#asset-packs-gaps)

<a id="asset-packs-code"></a>
## Where the code is

| File | Role |
| --- | --- |
| [`godot/scenes/asset_packs.gd`](../src/OpenGoldBox/godot/scenes/asset_packs.gd), `asset_packs.tscn` | The **Manage asset packs** screen: the Browse and Load order tabs, the catalog refresh, Uninstall, and the installation's progress. |
| [`godot/scenes/asset_jobs.gd`](../src/OpenGoldBox/godot/scenes/asset_jobs.gd) | The background installer: the one installation in progress, kept across screens and restarts. A node of the `ApplicationLifecycle` autoload (`game_lifecycle.tscn`). |
| [`godot/scenes/asset_download.gd`](../src/OpenGoldBox/godot/scenes/asset_download.gd) | Downloads a file, continuing from the bytes already on disk. |
| [`godot/scenes/asset_install.gd`](../src/OpenGoldBox/godot/scenes/asset_install.gd) | The installer: reads a ZIP, checks every byte and moves the result into place. |
| [`godot/scenes/asset_library.gd`](../src/OpenGoldBox/godot/scenes/asset_library.gd) | The catalog's address, public key and signature check, and each game's load order, including uninstall. |
| [`godot/scenes/asset_pack.gd`](../src/OpenGoldBox/godot/scenes/asset_pack.gd) | The pack format: manifest rules, allowed paths, replacement groups and PNG checks. |
| [`application_settings.cpp`](../src/OpenGoldBox/application_settings.cpp) | `asset_pack_root()` and `art_directories()`, which tell the game's art loaders which folders to read. |
| [`game_menu_view.cpp`](../src/OpenGoldBox/game_menu_view.cpp) | Opens the screen from **Options → Interface** and signals the game when the load order changed. |
| [`game_menu_host.cpp`](../src/OpenGoldBox/game_menu_host.cpp), [`game_lifecycle.cpp`](../src/OpenGoldBox/game_lifecycle.cpp) | What the background installer calls: the pack folder, whether the art may change now (`may_change_art`), and the reload when a pack is enabled (`asset_pack_enabled`). |
| [`tools/asset_packs.py`](../tools/asset_packs.py) | Builds a pack's ZIP and catalog entry, uploads new packs to a draft release, and signs and publishes the catalog. |
| [`tests/asset_pack_tests.gd`](../tests/asset_pack_tests.gd), [`tests/asset_pack_fixtures.py`](../tests/asset_pack_fixtures.py) | The installer and load order checks and their ZIP fixtures. |

All paths in the first column of the table are under `src/OpenGoldBox/`
unless they start with `tools/` or `tests/`.

<a id="asset-packs-overview"></a>
## Overview

```text
tools/asset_packs.py build     ->  <id>-<version>.zip + catalog entry
tools/asset_packs.py upload    ->  draft release in stdarg/OpenGoldBox-Packs: the ZIPs
tools/asset_packs.py publish   ->  the signed catalog-v1.json, and the release made public

Manage asset packs screen
  fetch catalog-v1.json, verify its signature, keep a copy (catalog.json)
  hand the chosen entry, or the player's ZIP, to the background installer

Background installer (runs from the game's start to its end)
  1. record the installation in pending.json
  2. download the ZIP to pack.part, continuing from the bytes already there
  3. installer: check and copy each file into .install-<token>/
  4. rename .install-<token>/ to github-<token>/ (or local-<token>/)
  5. when no fight or event is running, add the folder to the game's load
     order (<game-folder>.json), delete the version it replaces, and tell
     the game to reload its art

Game
  art_directories(game, category) reads <game-folder>.json and returns the
  enabled packs' folders in priority order; each art loader uses the first
  pack that has a usable replacement, then the original art.
```

Trust comes from one place: the RSA public key compiled into `asset_library.gd`.
The key verifies the catalog, the catalog gives each ZIP's size and SHA-256,
and each ZIP's manifest gives the SHA-256 of every file in it. A ZIP that the
player adds from their own disk has no catalog entry, so only the manifest's
file hashes and the format rules protect it.

<a id="asset-packs-files"></a>
## Files on disk

Everything is kept in one folder, the pack root. `asset_pack_root()` returns
`user://asset-packs` (Godot's user folder for the project, whose custom name is
`OpenGold`). When the `OPENGOLD_SETTINGS_FILE` environment variable is set, as
the tests do, the root is the settings file's path with `.packs` added.

| Entry in the pack root | What it is |
| --- | --- |
| `catalog.json` | The last catalog whose signature was verified, kept for offline use. |
| `<game-folder>.json` | One game's load order, for example `POOLRAD.json`. See [the load order](#asset-packs-load-order). |
| `github-<token>/` | A pack installed from the catalog. `<token>` is 24 random hexadecimal digits. |
| `local-<token>/` | A pack installed from a ZIP the player chose. |
| `pending.json` | The installation in progress, so it can start again after the game closes. See [the background installer](#asset-packs-jobs). |
| `pack.part` | The bytes downloaded so far. Kept when the game closes or the connection is lost; deleted once the pack is installed, or the installation fails or is cancelled. |
| `.install-<token>/` | An installation in progress. Renamed to `github-` or `local-<token>/` on success, deleted on failure or cancel, and deleted at the next start if the game closed during it. |
| `.remove-<token>` | A folder or a download on its way out: an uninstalled pack, a replaced version, a cancelled installation or a `pack.part` no longer needed, renamed so it is out of use at once. A worker thread deletes it, at the latest after the next start. |
| `*.tmp` | A file being saved. `Pack.save` writes to `<name>.tmp` and renames it, so a reader never sees half a file. |

A folder the player adds with **Add local pack** is not copied. The load
order records its absolute path and the game reads it where it is.

<a id="asset-packs-catalog"></a>
## The catalog

The catalog lists every published pack. The game downloads it from the latest
release of the pack repository:

```text
https://github.com/stdarg/OpenGoldBox-Packs/releases/latest/download/catalog-v1.json
```

The file is a JSON envelope with two base64 strings:

```json
{"payload": "<base64 of the catalog JSON>", "signature": "<base64 of the RSA signature>"}
```

`Library.verify` accepts the envelope only if all of the following hold.
Otherwise it returns an empty dictionary and the screen keeps the catalog it
already had.

- The signature is a valid RSA signature of the payload's SHA-256, checked
  with the public key in `asset_library.gd`.
- The payload is a JSON object with `"schema": 1` and a `packs` array.
- Every entry passes the manifest rules in [What a valid pack is](#asset-packs-validation)
  for its first game, and no two entries share an `id`.
- Every entry has a release `tag`, a 64-digit lowercase `sha256`, a size in
  `bytes` between 100 and 2 GiB − 1, a `coverage` dictionary and at most four
  `previews`, each with a `key`, an `artist` and a `png` (a base64 thumbnail).

An entry therefore holds everything the Browse tab shows (name, version,
author, license, source link, description, download size, the count of
replacements per category and the preview pictures) without downloading the
pack.

### When the catalog is fetched

`open_packs` first loads and verifies `catalog.json` from the pack root, so
the Browse tab works offline. It then requests a fresh catalog if there is no
valid cached one or the cached file is more than six hours old. An automatic
request is made at most once every five minutes. **Refresh catalog** requests
one at any time.

The request has a 30-second timeout and an 8 MiB body limit. A response is
used only if the request succeeded with status 200 and the envelope verifies;
then it replaces the catalog in memory and is saved, unchanged, as
`catalog.json`. On any failure the status line reads "Could not verify the
online catalog. Local packs still work."

<a id="asset-packs-jobs"></a>
## The background installer

An installation belongs to the application, not to the screen that started
it. `asset_jobs.gd` is a node of the `ApplicationLifecycle` autoload, so it
exists from the game's start to its end, on every screen. It runs one
installation at a time; the screen offers no second one while it is busy.

### The record

`pending.json` in the pack root describes the installation:

```json
{"game": "POOLRAD", "entry": {…the catalog entry…}, "folder": "/…/asset-packs/github-0123…"}
{"game": "POOLRAD", "zip": "/home/me/my-pack.zip", "folder": "/…/asset-packs/local-0123…"}
```

`entry` is there for a download and `zip` for a ZIP the player chose.
`folder` is added when the installer starts: it is the folder the pack will
be renamed to. That rename is the installer's last step, so the folder
existing means the pack is completely installed and checked.

The installer never keeps its position anywhere else. What to do next always
follows from the record and the files on disk (`_next`):

| The record and the disk say | Next step |
| --- | --- |
| `folder` exists | Wait until the art may change, then enable the pack. |
| A download, and `pack.part` is shorter than the entry's `bytes` | Download the rest. |
| Otherwise | Run the installer on `pack.part` or the player's ZIP, from the start. |

### After a restart

The node's `_ready` calls `start` with the pack root. It:

1. Discards every `.install-<token>/` folder. No installation is running
   yet, so each is a leftover from a game that closed or crashed. Together
   with anything named `.remove-<token>` left from before, the sweeper deletes
   them ([below](#asset-packs-threads)).
2. Reads `pending.json` and checks it (`_valid`). `folder` must be a folder
   the game itself would create in the pack root. A download's `entry` must
   still be one of the entries in the cached `catalog.json`, whose signature
   is verified again, so the record cannot name a download the catalog does
   not. An entry whose pack is installed already needs no second check.
3. Carries on from the table above if the record is valid. If not, or if
   there is none, it deletes the record and any `pack.part`.

So a download continues from the byte it reached, and an installation that
was interrupted while checking files starts that phase again. It cannot
continue in the middle: the SHA-256 of the whole archive is part of the check.

### While the game runs

Nothing slow runs on the main thread. `_process` only looks at whether the
worker has ended and starts the next step.

- **The download** runs on a worker thread (`_fetch`). It moves bytes from
  the network to `pack.part` in slices of about 5 ms (`SLICE_MSEC`), looking
  at the request to stop between two slices, and sleeps as long when the
  connection has nothing for it. A connection's handshake and a write of
  what arrived each take longer than a frame now and then, which is why the
  main thread does not do this.
- **The installation** runs on the same worker thread, after the download.
  Checking a pack decodes every image in it, and one large PNG takes longer
  to decode than a whole frame lasts, so on the main thread it made the game
  stutter for as long as the check ran. `_start_worker` starts the thread on `_work`, which calls the
  installer's `advance` one file at a time until it ends, and then reads the
  game's load order and the new pack (`Library.select`, `Pack.local`) so that
  enabling the pack later costs the main thread almost nothing.
- **Deleting** a pack's files, or its download, runs on a second worker
  thread, the sweeper. Nothing deletes a pack-sized folder or file directly.
  `Library.discard` renames a folder, and `_discard_part` the download, to
  `.remove-<token>`, which takes it out of use at once, and `sweep` starts
  the sweeper, which deletes everything with that name.

Measured on the 1.5 GB Pool of Radiance pack (3,150 files, an Apple M-series
Mac, 2026-12-21, no window): through installation, enabling and the deletion
of the version it replaced, the longest frame was 10.3 ms and none exceeded
16.7 ms. With the same work on the main thread the installation ran for 38
seconds at an average of 26 ms a frame, the longest 48 ms, followed by one
frame of about 150 ms when the pack was enabled; cancelling took 274 ms and
now takes 1 ms.

Measured again the same day through the whole path, the 1.5 GB download from
GitHub included (77 seconds): with the download on the main thread and
`pack.part` deleted there, one frame of 52 ms during the download, 27 ms in
the frame that deleted the download and 18.5 ms in the frame that enabled
the pack. With both on workers the longest frame of the run was 17.4 ms, on
a machine whose frames reached 46 ms with nothing installing, and the frames
that end the installation and enable the pack took 6.4 and 6.8 ms.

<a id="asset-packs-threads"></a>
#### What keeps the threads safe

One rule: **from a worker's start until it is joined, only that worker
touches what it was given.** For the installation worker that is the
download while it downloads, and then the installer and the dictionary it
fills for enabling (`_prepared`); for the sweeper, whatever is named
`.remove-`. The main thread does not read a worker's progress or result
directly while it is alive.

- The workers get what they need as arguments (`_fetch`, `_work`, `_sweep`)
  and do not read the node's other variables.
- The threads share six values of the node: `_received`, `_files_done`,
  `_files` and `_stop` for the installation worker, `_sweeping` and
  `_sweep_again` for the sweeper. All are reached only inside `_lock`, a
  `Mutex`.
- The main thread learns that the installation worker has ended from
  `Thread.is_alive()`, joins it with `wait_to_finish()` (`_join_worker`), and
  only then reads the download's `failed` and `temporary`, the installer's
  `failure` and `installed`, and `_prepared`.
- The two workers never use the same path. The download writes only
  `pack.part` and the installer only its own `.install-<token>/` folder; the
  sweeper deletes only what is named `.remove-`, and a folder or file gets
  that name by a rename on the main thread, after the worker that used it
  was joined.
- The load order read on the worker is still right when it is used: the
  screen offers no change to it while an installation exists.
- The installer uses nothing shared: its own archive and staging folder, the
  images it decodes itself, and static functions that keep no state. It does
  not touch the scene tree, the load order, the record or the settings; all
  of those stay on the main thread.
- The installer does not translate. The translations belong to the main
  thread, where the player may be changing the language, so the worker stores
  the message as written (`N_("…")` marks it for the translators) and the
  main thread translates it in `reason()`.
- **Cancel**, a restart of the service and the game closing all go through
  `_join_worker`: it sets `_stop`, and the worker returns after the file it
  is on, or the slice of the download. A `Thread` is never dropped while it
  runs. Closing the game
  (`_exit_tree`) joins both workers and leaves the record and the staging
  folder, which the next start sweeps. The sweeper is not interrupted: the
  game waits for the folder it is deleting, under a second for a large pack.

#### What may be deleted

Deleting is the one thing here that could do harm outside the pack folder,
so two checks stand in front of it whoever calls it.

- `Library.owned` decides what the game may delete: a folder directly inside
  the pack folder whose name begins with `github-` or `local-`. A path that
  climbs out with `..`, a path in a subfolder and an empty path are not
  owned. The record (`_valid`) and the load order are only files, and a
  damaged one must not be able to name anything else.
- `Installer.remove_tree` and `Library.discard` refuse a path that is not
  absolute. Godot opens an empty path as the folder the game runs in.

The screen is only a view of the installer. **Back** and Escape close the
screen and the installation carries on. The Options screen's asset pack line
then ends with "Installing…". When the screen is open it shows the
installer's `status()` each frame and is locked, except for **Back** and
**Cancel**, until the installation ends.

**Cancel** (`cancel`) stops the installation and deletes all of it: the
record, `pack.part`, the staging folder, and the pack itself if it was
installed but not yet enabled.

### Enabling the pack

Changing the art under a fight or an event is not allowed, which is why the
Options screen disables **Manage asset packs** then. The installer keeps the
same rule. When the pack is installed it asks every node in the group
`asset_pack_hosts` (the game's main view, `CharacterCreationView`) whether
`may_change_art()`; that is the same test, `may_load()`. On the title screens
there is no such node and the answer is yes. Until then the status reads
"Installed. Finish the fight or event to use it."

When allowed, `_enable` adds the pack to the game's load order with
`Library.add`, using what the worker read, forgets the record, emits
`ended(game, folder)` for the screen, and calls `asset_pack_enabled(game)` on
the group. The game's view reloads its
art if that is the game being played.

If the game closes while a pack waits, the record still has its `folder`, and
the pack is enabled after the next start, once a worker has read the load
order again.

### How an installation ends

Every end goes through `_end`, which removes the record and leaves `message`
for the screen's status line:

| Cause | What is kept | Message |
| --- | --- | --- |
| The pack is enabled | The pack | "Installed" and its name |
| **Cancel** | Nothing | None |
| The connection is lost, the server is busy, or 60 seconds pass without data | The record and `pack.part`; the download is tried again every 30 seconds and at the next start | "Download interrupted. Retrying…" while it waits |
| The server refuses the download (for example 404) | Nothing | "Download failed. Try again." |
| A check fails in the installer | Nothing; a bad `pack.part` is deleted | The installer's reason |
| No space, or the pack root cannot be written | Nothing | "Check free space and write access." |

<a id="asset-packs-download"></a>
## Downloading a pack

**Download and install** in the Browse tab calls `jobs.download(game, entry)`.
The button is disabled when the installed pack with the same `id` already has
the catalog's version. When the versions differ it reads **Update**, and the
same steps run.

The installer then:

1. Checks the free space in the pack root: twice the ZIP's size plus 8 MiB,
   less what is already downloaded, for the ZIP and its unpacked copy. A
   platform that cannot report free space passes this check; every later
   write is checked as well.
2. Starts `asset_download.gd` on the address `Library.download_url` builds from
   the entry:
   `https://github.com/stdarg/OpenGoldBox-Packs/releases/download/<tag>/<id>-<version>.zip`.

`asset_download.gd` uses `HTTPClient` directly, because `HTTPRequest` always
starts its file again and a pack can be 2 GiB:

- It opens `pack.part` and counts the bytes already there. If the file is
  already whole it finishes without connecting.
- With bytes on disk it sends `Range: bytes=<count>-`. The answer must be
  206 with a `Content-Range` that starts at that byte; the body is appended.
  An answer of 200 means the server sent the whole file, so the file is
  emptied first.
- It follows up to five redirects, as GitHub sends a release download on to
  its file servers, and refuses one that leaves `https`.
- It refuses more bytes than the entry's `bytes`.

The bytes are not trusted because of where they came from. The installer
checks the finished file against the catalog's size and SHA-256.

<a id="asset-packs-install"></a>
## Installing a ZIP

The installer (`asset_install.gd`) handles both a downloaded ZIP and a ZIP the
player picks with **Add local pack**, which calls `jobs.install_zip(game,
path)`. The only difference is the `expected` argument: the catalog entry for
a download, empty for a local ZIP. The background installer drives it.

The installer does not use a general ZIP reader. It reads the one layout that
`tools/asset_packs.py` writes, from the first byte to the last, and rejects
anything else. That layout is: the manifest first, then every file in sorted
path order, each stored without compression, then the central directory. A
ZIP repacked by a desktop archive utility usually does not match and is
refused. Reading this way means the installer knows each file's name and size
before it reads the content, never follows a link or creates a directory
entry, and cannot disagree with another reader about what the archive holds.

### `start`

1. Open the ZIP. Refuse it if it is smaller than 100 bytes or larger than
   2 GiB − 1, or, for a download, if its length is not the catalog's `bytes`.
2. Create the pack root and check for free space: the ZIP's size plus 8 MiB.
3. Pick a random token and create the staging folder `.install-<token>/`.
4. Start a SHA-256 over the whole archive. Every later read feeds it.

### `advance`

The background installer's worker thread calls `advance(0)` in a loop. Each
call handles one file and returns `false` until the job is done, so the
worker can be stopped between two files. The status line shows "Verifying
and installing" with the count of files done.

The first call reads the manifest:

1. Read the first ZIP entry, which must be `asset-pack.json` and at most
   2 MiB.
2. Apply the manifest rules for the selected game. `files` and `credits` must
   be dictionaries.
3. For a download, `id`, `version`, `games`, `name`, `author`, `license`,
   `source` and `description` must equal the catalog entry's, or the
   installation fails with "This pack differs from the catalog."
4. Sort the manifest's file paths into replacement groups. Every path must be
   allowed and every group complete.
5. Every key in `credits` must name a group, with a credit of 1 to 200
   characters.
6. Write the manifest into the staging folder.

Each later step reads one file, in sorted path order:

1. The next ZIP entry must carry exactly the expected path, be stored without
   compression or flags, have no extra field, and be between 1 byte and
   16 MiB.
2. Its SHA-256 must equal the manifest's value for that path.
3. Its content must be valid: `portraits/portraits.json` must describe exactly
   the pack's player portraits, and every other file must be a PNG of the
   right size that Godot can decode.
4. Write it into the staging folder.

After the last file:

1. Read the central directory. It must list the same entries in the same
   order, each matching its local header, marked as a regular file with mode
   0644, at the recorded offset. The end record must give the right counts,
   size and offset, have no comment, and end exactly at the end of the file.
2. For a download, the SHA-256 of the whole archive must equal the catalog's
   `sha256`.
3. Rename the staging folder to `github-<token>/` for a download or
   `local-<token>/` for a local ZIP. The rename is the moment the pack becomes
   installed; before it, nothing refers to the staging folder.

Any failure, and **Cancel**, deletes the staging folder and leaves the load
order and every installed pack as they were. The failure text appears in the
status line.

The pack is then enabled as [the background installer](#asset-packs-jobs)
describes. A ZIP the player chose from their own disk is never deleted.

<a id="asset-packs-local-folder"></a>
## Adding a local folder

**Add local pack** opens a file dialog that accepts a `.zip` file or a
folder. A ZIP goes through the installer above. A folder goes to `add_folder`,
which calls `Pack.local` and then `Library.add`: nothing is copied or hashed.

`Pack.local` is more lenient than the installer, because it also reads the
repository's own `asset-pack` folder, whose manifest has no `files` list:

- The manifest needs only the `format` and a `name`. `games`, when present,
  must include the selected game; `id`, when present, must be well formed.
- With a `files` list, the full manifest rules apply and only listed files
  that exist are counted.
- Without one, the folder is scanned: PNG files and `portraits/portraits.json`
  under `portraits`, `monsters`, `closeups`, `walls` and `missiles`, at most
  three levels deep, ignoring links.
- Groups are formed loosely: a file with a path that is not allowed, or an
  incomplete group, is left out instead of failing the pack.

The folder is accepted if at least one complete group remains. The same
function reads every pack named in the load order each time the screen
opens, so files deleted from an installed pack simply stop counting.

<a id="asset-packs-uninstall"></a>
## Uninstalling

The Load order tab's last action removes the selected pack from the game's
load order (`Library.remove`). What else happens depends on who made the
folder, which `Library.owned` decides from its name: a `github-<token>` or
`local-<token>` folder in the pack root was made by the game.

| The pack is | The button reads | It does |
| --- | --- | --- |
| Installed by the game, from the catalog or from a ZIP | **Uninstall** | Asks first, naming the pack. Then removes it from the load order and discards its folder, which the sweeper deletes. |
| A folder the player added | **Remove** | Removes it from the load order at once. The folder is not touched, so there is nothing to confirm; **Add local pack** brings it back. |

The game never deletes a folder it did not make
([what may be deleted](#asset-packs-threads)). The load order is saved before
the folder is discarded, so a failed save deletes nothing.

The same rule removes old versions. `Library.add` replaces a pack that has
the same `id`, and then deletes the replaced folder if the game made it. An
update therefore leaves one copy on disk. This also applies when the player
adds a folder whose `id` matches an installed pack: the folder takes its
place and the installed copy is deleted.

<a id="asset-packs-validation"></a>
## What a valid pack is

These rules live in `asset_pack.gd` and are repeated in `tools/asset_packs.py`,
which applies them when a pack is built. Change both together.

### Manifest (`Pack.valid`)

| Field | Rule |
| --- | --- |
| `format` | `"opengold-asset-pack-v1"` |
| `content` | `"art"` |
| `engine_api` | `1` |
| `games` | An array that contains the selected game's folder ID, such as `POOLRAD`. |
| `name`, `description`, `license`, `source`, `author` | Non-empty strings of at most 512 characters. |
| `id` | Lowercase letters, digits and hyphens, starting with a letter or digit, at most 63 characters. |
| `version` | Three numeric components, such as `0.1.0`. |

A built pack's manifest also has `files`, which maps every path to its
SHA-256, and `credits`, which maps a group key to an artist's name. The build
tool adds `content`, `engine_api` and `files`; the source manifest in the
repository does not have them.

### Paths and groups (`Pack.group`, `Pack.groups`)

A replacement is a group of files that must all be present. The group's key
is also the key used in `credits` and `previews`.

| Path | Group key | Complete when |
| --- | --- | --- |
| `portraits/<name>.png` | The path | Present, and listed in `portraits/portraits.json`. |
| `portraits/NPCs/<name>.png`, `portraits/shops/<name>.png` | The path | Present. |
| `missiles/boulder.png` | The path | Present. |
| `walls/WALLDEF<n>_DAX_<n>_<n>/<view>.png` | The folder | All ten views are present. |
| `monsters/mon<n>cha_dax_<n>/<set>/ready.png` and `action.png` | The folder | Both poses are present. |
| `closeups/pic<n>_dax_<n>/frame_<i>.png` | The folder | The frames are numbered from 0 with no gap. |

Any other path fails a strict check. So does a path longer than 180
characters, one containing `..` or a character outside `a-z A-Z 0-9 _ . / -`,
two paths that differ only in letter case, and an inventory that is empty or
has more than 10,000 files. Player portraits and `portraits/portraits.json`
must appear together or not at all. Because only `.png` files and that one
JSON file are allowed, a pack cannot carry a script or a scene.

### File content

- A PNG (`Pack.image`) must start with the PNG signature and header, be at
  most 16 MiB and at most 2048 pixels on each side, and decode. A wall view
  must have its view's exact size (the `WALLS` table), a monster pose
  128 × 128 and a close-up frame 352 × 422.
- `portraits/portraits.json` (`Pack.valid_catalog`) must have one entry per
  player portrait, each with non-empty `Race`, `Gender` and `Class`, and no
  other entries.

<a id="asset-packs-load-order"></a>
## The load order

Each game has its own load order, saved as `<game-folder>.json` in the pack
root:

```json
{"enabled": ["/…/asset-packs/github-0123…", "/home/me/my-pack"], "disabled": []}
```

Both arrays hold absolute folder paths. `enabled` is in priority order: the
first entry is priority 1 and wins. `Library.profile` reads the file and
rejects it when a field is not an array, an item is not an absolute path, or a
path appears twice. The screen then shows "Cannot read the saved load order."
and disables downloading and adding until the file is repaired or removed.

Until a game has this file, its load order is the single legacy folder from
the `[art] directory` setting, when that is set. The first change writes the
file, and the setting is no longer used for that game.

`Library` changes the order as follows, saving the file before it changes its
own state, so a failed save changes nothing:

- **`add`**: a pack whose `id` is already in the order takes the old
  version's place, enabled or disabled as the old one was, and the old
  version's folder is deleted if the game installed it. Any other pack goes
  to the end of `enabled`.
- **`remove`**: takes a pack out of both lists and deletes its folder if the
  game installed it ([Uninstalling](#asset-packs-uninstall)).
- **`change(path, -1)` and `change(path, 1)`** (Move up, Move down): move an
  enabled pack one place.
- **`change(path, 0)`** (Disable, Enable): move a pack to the end of the
  other list.

`Library` also keeps `providers`, which maps each group key to the enabled
packs that have it, in priority order. `in_use(key)` returns the first, or
nothing when the player chose **Original** for that category in the Options
screen. The Load order tab uses it to show "n of m in use" and to compare
overlapping artwork side by side.

Changes are saved at once. When the screen closes, it tells the game whether
the player changed the active game's order; the game then redraws with the
new art. The **Manage asset packs** button is disabled during a fight or event.
A pack the background installer enables reaches the game by its own call.

<a id="asset-packs-runtime"></a>
## How the game uses the installed packs

The game's art loaders do not know about packs, catalogs or manifests. Each
asks `settings::art_directories(game, category)` for a list of folders, where
the category is `walls`, `closeups`, `monsters`, `missiles` or `portraits`:

- If `OPENGOLD_NEW_ART_DIR` is set, or the game has no load order file, the
  list is the one legacy folder's `<category>` subfolder (the environment
  variable, else the `[art] directory` setting), when that folder exists and
  holds a `asset-pack.json` of the right format.
- Otherwise the list is `<pack folder>/<category>` for each enabled pack, in
  priority order, leaving out packs that have no such subfolder. A load order
  file that cannot be parsed gives an empty list, which shows the original
  art.

Each loader walks the list and keeps the first usable replacement for each
piece of art: for example, `game_wall_art` merges whole, validated wall sets
with the first pack winning. A replacement that is missing or cannot be
loaded in one pack falls through to the next pack and finally to the original
art, and the game's log names the file. The installation checks are therefore
not the only defence: a pack edited or damaged after it was installed still
cannot break the game.

The **Original** choices for portraits, the 3D view and combat are applied by
the loaders' callers and override every pack.

<a id="asset-packs-publishing"></a>
## Building and publishing

[The pack guide](../dev_tools/replacement_art_creator/README.md#asset-pack-readme)
gives the commands. In terms of the mechanism above:

- `tools/asset_packs.py build` validates the source folder with the same rules
  as the game, writes the full manifest with every file's SHA-256, and stores
  the files in the exact ZIP layout the installer reads. The output is
  reproducible: the same source gives the same bytes. It also writes the
  pack's catalog entry, with the ZIP's size and SHA-256, its coverage and up
  to four 192-pixel preview thumbnails.
- `tools/asset_packs.py upload` checks the new ZIPs against their entries, puts
  them in a draft release and verifies GitHub's digests. It needs no key.
- `tools/asset_packs.py publish` takes every current catalog entry, checks
  GitHub's copy of each ZIP against its entry, signs the catalog with the
  private key using OpenSSL, adds it to the draft, and only then marks the
  release as the latest. That last step is what makes the new catalog visible
  to the game. It runs in the pack repository's workflow, which holds the key.

[Releasing packs without the signing key](#asset-packs-releasing) gives the steps
of a release and explains how the key is protected.

A catalog entry names its own release `tag`, so a pack that did not change
stays in its older release. Older releases must stay available, because a
game with a cached catalog downloads from the tags that catalog names.

### Category packs for Pool of Radiance

The split uses four categories. Each pack has its own ID, so players can install
and enable the categories independently in **Options → Interface → Manage asset
packs**.

| Pack | Source files | How the builder handles them |
| --- | --- | --- |
| Portraits | Player portraits, `portraits/NPCs/`, and service portraits in `portraits/shops/` | Resize player portraits to 120 × 120. Scale NPC and service portraits to 120/1254 of their original width and height, a 90.43% reduction per side. Keep the filenames and player catalog so existing characters and the portrait picker continue to use the same entries. |
| Monster Combat Sprites | `monsters/` | Keep the PNGs as supplied, with both the ready and action frame for each equipment variant. |
| First-Person Walls | `walls/` | Keep the PNGs as supplied, with all ten views for each wall set. |
| Projectiles and Misc | `missiles/` and any `closeups/` | Keep the PNGs as supplied. The current source has one boulder and no replacement close-ups. |

From the repository root, use Python 3.11 or later with Pillow. The four
scripts take the combined source folder and share the same options. Use an
unused release tag and set the version of each pack you are releasing.

```powershell
python tools/build_portrait_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
python tools/build_monster_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
python tools/build_wall_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
python tools/build_misc_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
```

Each script scans the source folder on every run, so new art in the supported
paths enters the next build automatically. Add new player portraits to
`portraits/portraits.json`, supply both frames for new monster variants, and
supply all ten views for new wall sets. The shared builder also accepts
repeated `--category` options for building several packs with one version.

The script reads the original art and stages a temporary layout for each
category. It keeps applicable credits and previews and uses
`tools/asset_packs.py build` to validate each pack and produce its ZIP and
catalog entry. The source images stay in place.

Use **Add local pack** to check the resulting ZIPs. To make them downloadable
in the game, follow [the release steps](#asset-packs-releasing) with the
four split pack entries. Leave Complete Art out of the new
catalog. Keep previous releases available for players whose games still have
cached catalogs. Installing a split pack
alongside Complete Art leaves both on disk. Once the split packs you want are
installed, uninstall Complete Art to reclaim the space used by the combined pack.

<a id="asset-packs-releasing"></a>
## Releasing packs without the signing key

How a maintainer, or an agent working for one, releases packs from any computer.

The game accepts a catalog only if it is signed with one private key. That key is
stored in GitHub, as a secret of the
[pack repository](https://github.com/stdarg/OpenGoldBox-Packs), and only its
publishing workflow uses it. **Nobody needs the key on their own computer**: you
build and upload the packs, and the workflow signs and publishes them once the
owner approves.

### Release packs

You need Python 3.11 or later with Pillow, the [GitHub CLI](https://cli.github.com)
signed in to an account that can write to the pack repository, and a clone of that
repository. Run the commands from the game repository's root. The example releases
two packs under the unused tag `packs-004`.

1. Build the packs. [Building and publishing](#asset-packs-publishing) lists
   the scripts and options.

   ```sh
   python tools/build_wall_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
   python tools/build_misc_pack.py asset-pack --out build/art-packs --tag packs-004 --version 1.0.0
   ```

   Each script writes a ZIP and its catalog entry, a JSON file of the same name.
   Try each ZIP in the game with **Add local pack**.

2. Upload the ZIPs, naming the new catalog entries. This creates a draft release,
   which players cannot see.

   ```sh
   python tools/asset_packs.py upload --tag packs-004 --out build/art-packs build/art-packs/<walls entry>.json build/art-packs/<misc entry>.json
   ```

3. Copy the new entries into `catalog/` in the pack repository, delete the entries
   they replace, and get the change onto `main`. `catalog/` must hold every pack
   players should see, with one entry per pack.

4. Start the workflow:

   ```sh
   gh workflow run publish.yml --repo stdarg/OpenGoldBox-Packs -f tag=packs-004
   ```

5. Ask the owner to approve the run. It waits on the pack repository's **Actions**
   page until they choose **Review deployments**. An agent must never approve a run,
   even if its account is able to.

The workflow checks GitHub's copy of every ZIP against the catalog, signs the
catalog, and makes the release public as the latest one. If it stops with an error,
the draft stays hidden: fix the cause and start the workflow again. To replace a ZIP
already in a draft, delete the draft and upload again.

Never delete an older release. Packs that did not change are still downloaded from
it, and so are packs listed in a catalog a game has cached.

### How the key is protected

- The key is the secret `CATALOG_SIGNING_KEY` of the `release` environment. GitHub
  does not show a stored secret again, to anyone.
- Only a workflow on the pack repository's `main` branch can use the environment,
  and each run waits for the owner's approval.
- The workflow runs this repository's `tools/asset_packs.py` at one fixed commit, so
  a change here cannot reach the key by itself. To use a newer version of the tool,
  review it and then change the commit in the workflow.
- Before publishing, the workflow checks that the key matches `catalog-v1.pub`.

Someone who can both change the pack repository's `main` branch and approve a run
could still take the key. Agents should therefore use an account or token that cannot
approve runs, change workflows or push to that branch.

Never put the key in a repository, issue, pull request, chat or log. The public key
is built into the game, so replacing a leaked key means releasing a new version of
the game.

### Set up or restore the key

The owner does this, with the private key's file, from a shell such as Bash:

```sh
gh secret set CATALOG_SIGNING_KEY --env release --repo stdarg/OpenGoldBox-Packs < path/to/private-key.pem
```

GitHub cannot give the key back, so the owner also keeps a backup in a password
manager.

<a id="asset-packs-tests"></a>
## Tests

`opengold_asset_pack_release_tests` runs
[`tests/asset_pack_release_tests.py`](../tests/asset_pack_release_tests.py), which
checks uploading and publishing against a stand-in for GitHub.

`opengold_godot_asset_packs` runs [`tests/asset_pack_tests.gd`](../tests/asset_pack_tests.gd)
against ZIPs that `opengold_asset_pack_fixtures` builds with
[`tests/asset_pack_fixtures.py`](../tests/asset_pack_fixtures.py). The test needs
no network: for downloads it runs its own small server on the loopback
address and signs its own catalog. It covers:

- A complete ZIP installs, and a per-image credit overrides the default
  author.
- The load order: priority 1 wins, move up and down, disable, an update keeps
  its disabled state, a re-enabled pack goes last, **Original** hides a
  category, and the twelve games' orders are separate and persist.
- The installer refuses a ZIP with a symbolic link, a path that leaves the
  folder, a script, two paths differing only in case, a broken PNG, half a
  monster pose pair, a truncated archive, corrupted content, the wrong game
  and a wrong archive SHA-256. None of these changes the load order.
- Cancel removes the staging folder.
- A catalog with a bad signature is refused.
- Uninstall deletes a pack the game installed and leaves a folder the player
  added; an update deletes the version it replaces.
- Deleting: which folders the game owns, and that an empty path, a relative
  one and one that climbs out of the pack folder are refused; discarded
  folders are deleted in the background, also after a restart.
- The background installer: a worker thread downloads and checks the pack;
  Cancel ends a download at any moment of the connection, and the download
  is deleted in the background; closing the
  game during it keeps the record and the pack installs after a restart;
  Cancel leaves nothing whether it finds the worker before, in or after its
  work; a ZIP installs and is enabled; a record and a
  half-made staging folder left by a closed game lead to a complete
  installation; Cancel leaves nothing; a bad ZIP is reported; a record that
  names a folder the game did not make is dropped; a pack installed during a
  fight is enabled only afterwards, also across a restart, and the game is
  told.
- Downloads: a connection lost after 1,000 bytes keeps those bytes; after a
  restart only the missing bytes are asked for, through a redirect, and the
  pack installs; a record the signed catalog does not name is dropped; a
  damaged download is deleted and reported.
- The screen: moving and disabling in the Load order tab, switching game,
  Uninstall and its question, Back leaving an installation running, and
  Cancel ending it.

Run it alone with `ctest --test-dir build/<preset> -R asset_pack`.

<a id="asset-packs-limits"></a>
## Limits

| Limit | Value | Where |
| --- | --- | --- |
| Catalog size | 8 MiB | `Library.MAX_CATALOG` |
| ZIP size | 100 bytes to 2 GiB − 1 | `Pack.MAX_ZIP` |
| Manifest size | 2 MiB | `asset_install.gd`, `Pack.read_dict` |
| One file | 16 MiB | `Pack.MAX_FILE` |
| Files in a pack | 10,000 | `Pack.groups` |
| Path length | 180 characters | `Pack.group` |
| Image side | 2048 pixels | `Pack.image` |
| Previews per catalog entry | 4 | `Library.verify` |
| Credit length | 200 characters | `asset_install.gd` |
| Catalog request timeout | 30 seconds | `asset_packs.gd` |
| Catalog age before an automatic refresh | 6 hours | `asset_packs.gd` |
| Minimum time between automatic refreshes | 5 minutes | `asset_packs.gd` |
| Free space margin | 8 MiB | `Installer.space` |
| One slice of the download on the worker | 5 ms | `asset_jobs.gd` `SLICE_MSEC` |
| Wait before a lost download is tried again | 30 seconds | `asset_jobs.gd` `RETRY_MSEC` |
| Silence before a download counts as lost | 60 seconds | `asset_download.gd` `SILENCE_MSEC` |
| Redirects followed | 5 | `asset_download.gd` `REDIRECTS` |

<a id="asset-packs-gaps"></a>
## Known gaps

These follow from the code as it is on 2026-12-21 and are recorded here so
nobody takes them for intended guarantees.

- **Two running games share one record.** A second copy of the game, or a
  developer tool that runs the game's project with the same settings, starts
  the same pending installation. Both then write `pack.part`, the checksum
  fails and the download starts again. A second copy's start also sweeps the
  first one's staging folder.
- **The screen reads every pack when it opens.** Opening **Manage art
  packs** reads each pack of the load order on the main thread, about 75 ms
  for the large pack. It is a menu, so nothing was moved to a worker.
- **A pack shared by two games is installed twice.** Installing adds the pack
  to the selected game's load order only, and `find_id` looks only in that
  game's order.
- **There is no pause.** An installation runs until it ends or the player
  cancels it. A lost connection is retried for as long as the game runs.
- **Signature age is not checked.** A valid older catalog is accepted, so the
  catalog cannot revoke a pack; removing a pack from the catalog only stops
  new installations.

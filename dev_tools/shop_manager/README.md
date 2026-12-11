# Shop & Temple Manager

For the shared local installation layout, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`
in the shell before launching. The tool uses the game's folder finder; an explicit
Pool of Radiance folder can also be supplied as documented below. See
[local game locations](../../docs/CAMPAIGN-GUIDE.md#docs-games-where-the-developers-copies-live).

This standalone Godot 4 tool edits the merchandise shops and service temples.
It does not move, create, or delete locations, and it does not alter the game
application. Its compact overhead map is a selector; the larger panel
edits one location's offerings, prices, quantities or service availability,
type and shopkeeper's name (shops only), and portrait.

Choose **New Phlan** or **Podol Plaza** in the map dropdown. Click a colored
marker or use the location list. The map contains twelve original New Phlan
shops, OpenGoldBox's Rogue's Shop at (4,13), three New Phlan temples, and the
hidden Temple of Ilmater in Podol Plaza. Multiple
entrances to one temple select the same record. Green markers are shops and
violet crosses are temples. The Rogue's Shop's secret door is the red line
south of its marker, and the map shows the wall that closes the shop from the
inn at (4,12), as the game changes them
([SECRET-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)). The walls and doors come from locally decoded
`GEO*.DAX` files; the fixed locations are recorded in
[`data/shops/locations.json`](../../data/shops/locations.json). There are no
position controls.

The twelve original shops start with stock decoded from `ITEM3.DAX` records 52–55. The
general shops also start with the current game's added gear: ten Torches, Acid,
Alchemist's Fire, and eight levels of Magic Ink priced at 1,000 gp per level.
Every shop has an independent
JSON record, even if it shares an original stock list with other shops. Use
**Find an original item to add**, **Add item**, **Remove**, **Price (gp)**, and
**Stock** to change it. Stock `-1` means unlimited, matching the original shop
behavior; `0` means out of stock. The item picker can search decoded item lists
from `ITEM1.DAX` through `ITEM8.DAX` and keeps each added item's source identity.
It also offers the game's added gear: the Poisoner's Kit (50 gp), Basic Poison
(100 gp), Thieves' Tools (25 gp), Magic Lock Picks (50 gp), Boots and a Cloak
of Elvenkind, a Stone of Good Luck and a Wand of Secrets with 3 charges (400 gp
each), which a new Rogue's Shop record starts with, and Leather Armor +1
(4,000 gp), the armory's Leather Armor sold with `magic_bonus` 1
([#271](https://github.com/stdarg/OpenGoldBox/issues/271)).

The four temples each have the nine original curative services and
OpenGoldBox's Resurrection, which the game offers only on Easy and Normal, with
independent editable prices and **Offered** switches. Their type is fixed to Temple. Shops
can change among Arms & Armor, General Items, Silver Items, Jewelry, Rogue's
Shop, and Magic User's Shop, but cannot become temples. The game sells what a
shop's record lists, whatever its type. Changing a shop type preserves its independently edited
offerings so the user can adjust its stock deliberately.

Each shop's **Shopkeeper's name** saves as it is typed; a shop cannot be left
without one. **Random name** picks a new given and family name. The game shows
the name and the shop's type over the shopkeeper's portrait, "Bettrin
Ashforge - Arms & Armor". A new shop record starts with a random name.

Portraits can be selected from `new-art-pack/portraits/NPCs/` or
[`portraits/`](portraits/). Add a new PNG to the latter folder and press
**Refresh portraits**. `new-art-pack/portraits/` is the new art download's own. A
portrait from [`portraits/`](portraits/) is exported to
[`new-art-pack/portraits/shops/`](../combat_sprite_catalog/README.md#new-art-pack-portraits-shops-readme), in the
new art download, as soon as it is chosen; **Export portraits to game** exports
again after a PNG is redrawn. Unused copies are removed. A record names its
portrait as the game finds it, never by this folder: `new-art-pack/portraits/NPCs/x.png`
is saved as `NPCs/x.png`, and `portraits/x.png` as `shops/x.png`, its exported
copy.
The default Tyr record uses Bishop Braccio's existing portrait. Sune, Tempus,
and Ilmater use the new portraits in [`portraits/`](portraits/).

Changes save immediately to one file per location under
[`data/shops/`](../../data/shops/). Each file has a stable ID, a fixed map and
marker list, a shop or temple kind, the editable type and portrait, and its
offerings. The tool validates the fixed location and the shop/temple boundary
before replacing a file. The game reads the temples' services, prices and
**Offered** switches, each shop's stock and prices, and every shopkeeper's and
priest's portrait ([#275](https://github.com/stdarg/OpenGoldBox/issues/275)). It keeps no stock
limits yet: Stock `0` hides an item and any other value sells it without limit.

## Run

From the repository root:

```bash
./dev_tools/shop_manager/run.sh
```

It finds Pool of Radiance's files as the game does; a folder passed as its
argument, or `OPENGOLD_GAME_DIR`, is looked in first. Set `GODOT_BIN` if
Godot is not on `PATH` or at `/Applications/Godot_mono.app/Contents/MacOS/Godot`.
On Windows, run the launcher from Git Bash.
The launcher builds the existing native tile/map decoder, copies its extension
into this separate Godot project, and starts the editor. CMake, Ninja, and
Godot 4.5+ are required. The tool reads the user's original game files locally
and does not commit or edit them.

For a data and source check after launching once:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD godot --headless \
  --path dev_tools/shop_manager/godot -- --shop-check
```

The check also fails when an exported portrait is missing or out of date. The
optional `--export-portraits` mode exports the portraits without opening the
window. The optional `--seed` mode creates any missing default location JSON
files; it leaves existing edits intact. The optional `--select=podol-temple-ilmater`
opens the Podol Plaza temple directly. A visible Godot run can append
`--capture=/tmp/shop-manager.png` to save a review screenshot.

## Sources and limits

The original Cluebook (user-supplied, not in this repository) identifies the New Phlan
shop types, three temples, and Podol Plaza's hidden Temple of Ilmater. The
installed game scripts and map records establish the fixed locations. The
decoded item lists and gold values provide shop defaults. The complete temple
menu and starting gold prices follow the [Pool of Radiance walkthrough's Temple
Spells table](https://easydamus.s3.us-east-1.amazonaws.com/PoR.pdf), section
8.5: Cure Blindness 1000, Cure Disease 1000, Cure Light Wounds 100, Cure Serious
Wounds 350, Cure Critical Wounds 600, Neutralize Poison 1000, Raise Dead 5500,
Remove Curse 3500, and Stone to Flesh 2000 gp. Resurrection, at 11000 gp, is
OpenGoldBox's. These prices are editable. Under SRD rules the game casts each
service as an SRD 5.2.1 spell; Original-rule campaigns use the original service implementation
([original rules](../../docs/CAMPAIGN-GUIDE.md#docs-original-rules)). The SRD adaptation is recorded in
[TEMPLE-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services).

<a id="shop-manager"></a>
## Shop and temple data

Shop and temple stock, service prices and location data are described in [the data reference](README.md#data-shops-readme).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/docs/DOCUMENTATION-HISTORY.md#shop-manager).

## Consolidated topics

- [Shop data format](#data-shops-readme)
- [Temple portrait generation prompts](#dev_tools-shop_manager-portraits-prompts)
- [Temple portraits](#dev_tools-shop_manager-portraits-readme)


<a id="data-shops-readme"></a>
## Shop data format

Each JSON file is an independent shop or temple record. Every location but
one is the original's; `phlan-rogue-04-13`, the Rogue's Shop, is
OpenGoldBox's, and its entry in `locations.json` has an `entrance`: the side
of its square with the secret, locked door (`secret_door`), the map's wall
that draws that door once found (`door_wall`), and the walls that close its
other open sides (`walls`, by side). The game changes the map to match and
opens the shop itself on its square
([SECRET-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door)).
`fixed_location`,
`kind`, and `id` identify an existing place and are immutable in the editor.
Retail `type`, `shopkeeper`, `portrait`, and `offerings` are editable. A
shop's `shopkeeper` is its keeper's name, which the game shows with the shop's
`type` over the portrait; each shop started with a random one. Temple `type` is always
`Temple`; service price and `offered` are editable. Stock quantity `-1` means
unlimited, `0` means unavailable, and positive values set a limit. An original
item may carry a `magic_bonus`, added to its own enchantment: the Rogue's Shop
sells the armory's Leather Armor with `magic_bonus` 1 as Leather Armor +1. Prices use
integer gold pieces. New portraits live in
[`dev_tools/shop_manager/portraits/`](portraits).

The [Shop & Temple Manager](README.md) edits these
files. The game reads the temples' services, prices and `offered` switches
([TEMPLE-1](../../docs/SRD-CONTENT-REFERENCE.md#docs-srd-decisions-temple-1-2026-10-22-temple-services)),
each shop's stock and prices, and every shopkeeper's and priest's portrait
([#275](https://github.com/stdarg/OpenGoldBox/issues/275)). It does not keep stock
limits yet: an item with quantity `0` is not sold and every other item is
unlimited. A `portrait` is named as the game finds it in its portraits folder,
such as `NPCs/bishop-braccio.png` from `new-art-pack/portraits/`, or
`shops/temple-sune.png`, a copy the manager exports to
[`new-art-pack/portraits/shops/`](../combat_sprite_catalog/README.md#new-art-pack-portraits-shops-readme). The game reads
nothing from `dev_tools/`. Each temple lists the
original's nine services and OpenGoldBox's Resurrection, which the game offers
only on Easy and Normal. `opengold_shop_data_tests` reads these files as the
game does.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/data/shops/README.md).

<a id="dev_tools-shop_manager-portraits-prompts"></a>
## Temple portrait generation prompts

These three original attendant portraits were generated with the built-in image
generation tool on 2026-10-21. Each used an opaque background. The symbols and
deity roles follow the [D&D Basic Rules deity table](https://www.dndbeyond.com/sources/dnd/basic-rules-2014/appendix-b-gods-of-the-multiverse).

<a id="dev_tools-shop_manager-portraits-prompts-sune--temple-sunepng"></a>
### Sune — `temple-sune.png`

> Create one finished portrait asset for a classic fantasy RPG shop-and-temple manager. Temple attendant of Sune, goddess of love and beauty: a dignified Black woman with deep brown skin, warm expressive face, and dark coiled hair with subtle copper-red highlights, wearing a richly tailored rose-red and ivory priestly gown, elegant but modest gold jewelry, a single red rose and a small stylized red-haired woman's face emblem embroidered on her stole. She conveys kindness, artistic taste, and confidence, not a goddess or a modern fashion model. Bust to waist portrait centered, hands optionally visible, direct welcoming gaze. Rich warm candlelit temple interior with floral motifs in the background, but the face and costume dominate. Match a late-1990s hand-painted RPG NPC portrait rendered as crisp detailed pixel art: intentional chunky pixels, controlled palette, expressive eyes, textured cloth and skin, clean edges, no photorealism, no smooth digital illustration, no 3D. Vertical 5:6 composition, full-bleed opaque background, no frame border, no writing, no logo, no watermark, exactly one character.

<a id="dev_tools-shop_manager-portraits-prompts-tempus--temple-tempuspng"></a>
### Tempus — `temple-tempus.png`

> Create one finished portrait asset for the same classic fantasy RPG shop-and-temple manager portrait collection: a temple attendant of Tempus, neutral god of war and battles. A middle-aged East Asian man with unmistakably East Asian facial features and warm tan skin, short dark hair with some gray, a small healed scar, upright calm commanding posture and attentive gaze. He is a disciplined battle-priest, not a king or deity. Weathered steel mail under a plain crimson and charcoal temple tabard; on the tabard a clear small emblem of an UPRIGHT FLAMING SWORD, the established symbol of Tempus. A practical sword hilt and battered shield nearby; quiet torchlit stone armory-temple in background. Convey courage, respect for battle and care for wounded soldiers, no gore or combat action. Bust to waist portrait centered; head and shoulders at similar scale to a traditional NPC portrait, full-bleed vertical 5:6 opaque background. Late-1990s hand-painted fantasy RPG pixel art: deliberately crisp chunky pixels, controlled palette, nuanced expression, textured mail and cloth, no photorealism, no smooth digital illustration, no 3D, no border, no letters, no watermark, exactly one character.

<a id="dev_tools-shop_manager-portraits-prompts-ilmater--temple-ilmaterpng"></a>
### Ilmater — `temple-ilmater.png`

> Create one finished portrait asset for the same classic fantasy RPG shop-and-temple manager portrait collection: the attendant of the hidden Temple of Ilmater, lawful good god of endurance and relief from suffering. An older South Asian woman with rich medium-brown skin, lined compassionate face, dark eyes, and silver-streaked black hair tied back. She is a humble healer-priest, practical and resilient rather than regal or divine. Plain soft gray and undyed linen robes with a faded red cord at the wrists; her hands are gently held together in front, and a small clear emblem of TWO HANDS BOUND AT THE WRISTS WITH RED CORD is stitched on her stole, the established symbol of Ilmater. Simple bandage rolls and healing herbs on a nearby shelf in a quiet hidden sanctuary, muted natural light. Convey empathy, perseverance, healing, and safety; no gore, no shackles, no torture. Bust to waist centered portrait with direct gentle gaze; traditional NPC portrait head and shoulders scale, full-bleed vertical 5:6 opaque background. Late-1990s hand-painted fantasy RPG pixel art: intentionally crisp chunky pixels, controlled muted palette, expressive eyes and textured fabric, no photorealism, no smooth digital illustration, no 3D, no frame border, no letters, no watermark, exactly one character.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/dev_tools/shop_manager/portraits/PROMPTS.md).

<a id="dev_tools-shop_manager-portraits-readme"></a>
## Temple portraits

Paths in this section are relative to `dev_tools/shop_manager/portraits/`.

Place newly generated PNG portraits here. The Shop Manager lists these files and
the existing portraits in `new-art-pack/portraits/NPCs/`. It exports a chosen portrait
from here to `new-art-pack/portraits/shops/` and saves it in the location's JSON
record as `shops/<name>.png`.

The three temple portraits are default selections for their JSON records:

- `temple-sune.png`: Black woman, rose-red Sunite vestments and Sune's
  red-haired face symbol. Prompt theme: a warm, welcoming priest of love and
  beauty in a flower-filled temple.
- `temple-tempus.png`: East Asian man, mail and crimson tabard bearing Tempus's
  upright flaming sword. Prompt theme: a steady veteran battle-priest in a
  torchlit armory-temple.
- `temple-ilmater.png`: older South Asian woman, humble gray robes and hands
  bound with red cord emblem. Prompt theme: a compassionate healer in a quiet
  hidden sanctuary.

Each was generated as an opaque 1145 × 1374, late-1990s fantasy RPG pixel-art
portrait, with one attendant, no text or border. The deity themes and symbols
follow the [D&D Basic Rules deity table](https://www.dndbeyond.com/sources/dnd/basic-rules-2014/appendix-b-gods-of-the-multiverse).
The exact generation prompts are in [`README.md`](README.md#dev_tools-shop_manager-portraits-prompts).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/4821caa349e37b1f0c1231f1fe2b5b170ec2ea63/dev_tools/shop_manager/portraits/README.md).

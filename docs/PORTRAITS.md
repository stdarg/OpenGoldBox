# Portraits in the view window

The view window is the 3D scene panel in the exploration screen
(`RolfTourView`). Beside the corridor view it shows three kinds of picture:

- complete NPC portraits, such as Rolf's;
- the original game's head-and-body portraits;
- the animated monster close-ups shown before an encounter's combat.

This document gives the window's size for anyone making portrait art, and
describes how each kind of picture reaches the screen.

Character portraits in creation, the party panel and the pool are a separate
system. They are square 1254x1254 PNGs in `new-art-pack/portraits/`, described in
[CHARACTER-CREATION.md](CHARACTER-CREATION.md) and
`new-art-pack/portraits/README.md`.

## Player portrait representation audit (2026-10-08)

The player catalog had 324 portraits when this audit was made; it now has 972,
after a second set (2026-10-12) and an action set (2026-10-13), which the audit
does not cover. It covers the 288 first-set portraits other than Dragonborn: 96 each with Female, Male, and Nonbinary catalog metadata.
The figures describe **intended real-world ancestry inspiration**, based on the
recorded generation briefs and a visual review of contact sheets. They do not
assign an actual ethnicity to a fictional character. The percentages in each
gender column use 96 as the denominator; the overall column uses 288.

| Ancestry inspiration | Female | Male | Nonbinary | Overall |
| --- | ---: | ---: | ---: | ---: |
| African / Black | 16 (16.7%) | 14 (14.6%) | 13 (13.5%) | 43 (14.9%) |
| East Asian | 15 (15.6%) | 13 (13.5%) | 12 (12.5%) | 40 (13.9%) |
| South Asian | 11 (11.5%) | 12 (12.5%) | 14 (14.6%) | 37 (12.8%) |
| European / White | 13 (13.5%) | 11 (11.5%) | 10 (10.4%) | 34 (11.8%) |
| Indigenous American | 11 (11.5%) | 10 (10.4%) | 10 (10.4%) | 31 (10.8%) |
| Southeast Asian | 11 (11.5%) | 9 (9.4%) | 10 (10.4%) | 30 (10.4%) |
| Middle Eastern / North African | 8 (8.3%) | 10 (10.4%) | 10 (10.4%) | 28 (9.7%) |
| Latin American | 8 (8.3%) | 10 (10.4%) | 9 (9.4%) | 27 (9.4%) |
| Unspecified or unclear | 3 (3.1%) | 7 (7.3%) | 8 (8.3%) | 18 (6.2%) |

The briefs are in `new-art-pack/portraits/prompts.json`, `roster-prompts.json`,
`class-expansion-prompts.json`, and `full-coverage-prompts.json`; catalog
gender and fantasy race are in `new-art-pack/portraits/portraits.json`. The 18 portraits
without a clear ancestry cue remain unspecified rather than being classified
from skin tone or facial features alone. Orc, Goliath, and Tiefling colors make
such visual judgments especially unreliable. NPC portraits are outside this
player catalog and are not counted in the table.

## Size of the view window

The original view is **88x88 EGA pixels**. DOS displayed those pixels 6/5 as
tall as wide, so the window keeps that shape on screen: **88 wide by 105.6
tall, a 5:6 (width:height) rectangle**.

The exploration scene (`rolf_tour.tscn`) gives the view its frame,
`SceneBounds`: as tall as the row it shares with the party's cards, and 5 wide
to 6 tall (its `aspect` rule, see [UI_GODOT_THEMES.md](UI_GODOT_THEMES.md)). In
a shop the dialogue box grows and the view gets shorter.
`tour_visuals.gd` then fits the 88x88 view into that frame with a continuous
scale and nearest filtering. At 1920x1080 the window is about 575x690 screen
pixels.

**Make view-window portraits 5:6.** The standard size is **1045x1254**. It is
the full height of a 1254x1254 generated square, with 104 px trimmed from the
left and 105 px from the right. It also gives about twice the resolution the
window needs at 1080p. Any other 5:6 size also works; the picture is stretched
to exactly fill the window.

A square image does not fit. Scaled to the window's width, a square leaves
strips of the corridor view visible above and below it. That is why Rolf's
portrait was cropped.

Image generators usually produce squares. When you generate one:

- Compose the subject in the middle five-sixths of the width.
- Crop it to 1045x1254.
- Record the crop next to the prompt, as `new-art-pack/portraits/NPCs/prompts.json`
  does, so that regenerating the image does not bring the square back.

## Complete NPC portraits

Rolf, Norris the Gray, each of New Phlan's twelve mapped shopkeepers, and 39
distinct cluebook NPCs have a complete portrait.

| Item | Location |
| --- | --- |
| Sources | `new-art-pack/portraits/NPCs/*.png`; the 39 cluebook portraits are 1145x1374 RGB |
| Name-to-file map | `new-art-pack/portraits/NPCs/portraits.json` (no code reads it yet) |
| Cluebook source locations and art direction | `new-art-pack/portraits/NPCs/cluebook-portraits.json`; earlier `prompts.json` and `shopkeeper-prompts.json` |
| Install rule | None: they are part of the new art download, read from its `portraits/NPCs/` |
| When each shows | `speaking_npc_portrait()` in `npc_portraits.h` |
| Loaded by | `RolfTourView::npc_portrait()`, from the new art's `portraits/`, on first use; without it the view shows the original's picture |

`_draw_scene()` (`tour_visuals.gd`) draws the portrait over the whole view rectangle. It is not
stretched 1.2 again, because the art is already made in the window's on-screen
shape.

A portrait appears when its NPC has walked up to the party and speaks, that is
at `sprite_frame == 0` (the encounter sprite's nearest pose) with dialogue
showing. At every other moment the small encounter sprite is drawn instead.
New Phlan shopkeepers are the exception: their static portraits fill the view
for the shop's greeting and entire shopping phase, regardless of the encounter
sprite.
The record in [`data/shops`](../data/shops/README.md) for the shop's map cell
names its portrait, one of twelve original character designs unless the Shop &
Temple Manager chose another; repeated merchandise lists do not make two shops
share a portrait. Shop controls continue
to operate normally, and leaving the shop restores the exploration view. See
the [New Phlan shop map](CAMPAIGN-GUIDE.md#phlan-original-merchandise-and-artwork) for the full
location-to-file mapping.
Temple priests are shown the same way while their temple speaks on its square:
its greeting and its Heal list. Each temple's record names its priest: Bishop
Braccio at Tyr's, and portraits drawn for the manager at Sune's, Tempus's and
Ilmater's, which the manager exports to
[`new-art-pack/portraits/shops/`](../new-art-pack/portraits/shops/README.md).

- **Rolf:** during his opening tour.
- **Norris the Gray:** in Kuto's Well (`ECL8:29`) when sprite 16 is up, which
  the script shows only for his "Surrender or die" ambush in the catacombs.

### Cluebook NPC roster

`GameDocs/Cluebook.pdf` was read without using the existing portrait art as a
reference. `cluebook-portraits.json` lists the 39 individually described
speaking characters, their PDF pages, files, and area availability. Clothing,
appearance, and other unspecified details are original designs. Generic guards,
patrols, crowds, hirelings, and combat monsters are not distinct cluebook NPCs;
the twelve shopkeepers were already created for the mapped stores.

The game loads every area of the campaign. Ten new portraits are selected by
scripts in New Phlan (`ECL3:0,8,11`), the Slums (`ECL2:20`) and Kuto's Well
(`ECL8:29`):
the council clerk, Bishop Braccio, Councilman Cadorna, Mayor Eberhard, Dirten,
the harbor master, Ohlo, the Slums fortune teller, Ohlo's potion keeper, and
the Kuto's Well seer. The script-specific dialogue opening selects the portrait
only when no approach sprite is active or the encounter has reached its nearest
sprite pose. Other scenes keep their original artwork. Some of those
lines are gated by later quests and are not yet reachable in normal play.

The other 29 portraits are cataloged and installed, but no script cue selects
them yet. Identify each one's exact script cue and connect the portrait before
marking that scene covered. `cluebook-portraits.json` keeps this distinction explicit.

To add one, put the 5:6 PNG in `new-art-pack/portraits/NPCs/`, catalog it, and add its
condition to `speaking_npc_portrait()`.

## Heads and bodies (legacy)

The original game builds portraits from two parts stacked vertically:

- a **head**, 88x40 pixels, from `HEAD1..8.DAX`;
- a **body**, 88x48 pixels, from `BODY1..8.DAX`.

The head's 40 rows sit directly on top of the body's 48 rows, with no overlap,
to make one 88x88 picture. That picture is the full view window and gets the
same 1.2 vertical stretch as the corridor view. Each part is a 16-color EGA
picture record, described in [graphics-format.md](graphics-format.md).

These parts are **being retired**. New art for the view window should be
complete 5:6 portraits, like Rolf's. The parts are still used in two places.

### Original story portraits in the view window

The original scripts show a picture in the view with ECL host op 14
(`phlan_session.cpp`).

- If variable `0x6DE1` is 255, the op shows a complete `PIC` picture from the
  area.
- Otherwise `0x6DE1` names the head and the op's argument names the body. The
  session stacks them into one 88x88 image.

Each area loads its own archives (`rolf_tour.cpp`). The town uses
`HEAD3`/`BODY3`/`PIC3`, and the Slums use `HEAD2`/`BODY2`/`PIC2`.

When a character from the original story gets a complete portrait, draw it in
place of that head-and-body picture, as Rolf's replaces his sprite.

### Player character appearance

`CharacterAppearance` (`character_art.h`) still stores `portrait_head` and
`portrait_body`. Ids 0-255 are original parts. Ids 256-265 are the extra
OpenGoldBox heads for Gnome, Orc, Goliath, Tiefling and Dragonborn:

- Their source PNGs are in `data/art/portraits/`.
- `prepare_portrait_head()` shrinks each one to 88x40.
- `fit_neck()` shifts and resizes its bottom rows to meet the neck of an
  original body.

Character creation no longer offers these parts. Characters use the complete
`appearance.portrait` PNG instead. `CharacterArt::portrait()` still stacks the
parts into an 88x88 image. That image is only a fallback in the combat roster,
used when a character has no loadable complete portrait.

The fields are still saved. Remove them from the current save format once
nothing reads them.

The small combat icons use their own parts: `CHEAD`/`CBODY`, 24 pixels wide,
with the head drawn over the body. They are not portraits and are not being
retired.

## Monster encounter close-ups

An encounter shows the monster in two stages.

**1. Approach sprite.** The script's `SETUP MONSTER sprite, distance, picture`
(ECL host op 12) loads three `SPRIT` sprites. They are separate near, middle
and far drawings, not animation frames. The session shows the one for the
given distance. `_draw_scene()` draws it centered and resting on the bottom of
the view, at the view's pixel scale. Palette index 0 is transparent.

**2. Close-up.** The op's third operand names a `PIC` animation record. When
the encounter reaches COMBAT and that record exists, the session raises
`showing_monster_picture` and holds combat back (`pending_encounter()` is
empty). The view:

- builds one texture per frame (`sync_monster_picture()`);
- draws the current frame over the whole 88x88 view, with the same 1.2
  stretch, and draws nothing else on top;
- starts combat when the player presses any key.

A `PIC` animation record holds a frame count, then for each frame a 32-bit
delay and one EGA picture. All frames are 88x88 and opaque:

- Frame 0 is a complete picture.
- Every later frame is an XOR delta against **frame 0**, not against the
  previous frame.

`decode_ega_animation()` in `formats.cpp` reads the record.

Delays count ticks of the PC timer, 18.2 per second. `current_monster_frame()`
loops through the frames by their delays and skips frames with zero delay. The
Slums orc, `PIC2` record 4, has four frames with delays 15, 0, 7 and 0. It
holds its ready pose for about 0.82 s and its strike for about 0.38 s, over and
over.

Every area loads the animations in its own `PIC` archive (`PIC2.DAX` for the
Slums). No table maps monsters to
pictures: the script's operand is the only link. Records 1 (treasure chest)
and 29 (campfire) appear in every `PIC` archive.

New close-up art is drawn in the view window's 5:6 shape, at 352 × 422, one
frame for each frame the original holds on screen; it keeps the original's
timing. `sync_monster_picture()` plays it from `new-art-pack/closeups` in place of
the original unless 3D view art is Original. It is drawn only from the written
description in the Combat Sprite Catalog's
[Close-ups](../dev_tools/combat_sprite_catalog/README.md#close-ups) tab.

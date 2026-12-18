# Gold Box Easter eggs

**Spoilers for the DOS games**, including two optional endgame challenges.

The best places to look are the stocks in Cerberus, the Three Rivers Festhall
in Yartar and the walls of a Venusian base. In *Pool of Radiance* you also
need luck. A potted flower can turn up in the middle of a fight.

The executable code determines how events run. The shipped ECL scripts, GEO
maps and artwork supply the individual encounters, locations and pictures.
Online reports provided leads. Where they disagree with the game, the DOS
code and data take precedence.

Coordinates are zero-based **(x, y)** from the northwest corner. Record IDs
are decimal. Hexadecimal offsets count from the start of the decompressed
record, including its two-byte header where present. Text offsets point to
the packed string operand (`80` hex). The preceding byte is usually the
instruction that displays it.

## Pool of Radiance — the flowerpot

Look for a yellow flower growing out of a red pot on the battlefield.
[Players spotted it in Phlan](https://www.reddit.com/r/goldbox/comments/1wdmywc/whats_the_flowerpot_doing_here/).
One comment estimates a 1 in 1,000 chance. The DOS 1.3 code gives the pot
**1 chance in 25,000 per eligible square**. Both dungeon and wilderness
battles use the same routine. The graveyard (ECL 10) skips the rare pair.

The game checks every cell whose terrain displays tile 22. A roll of 98 or
99 on a hundred-sided die places one of two rock patterns. A 100 requires
another roll of 1 on a second hundred-sided die. Only then does a ten-sided
die choose the decoration.

| Final roll | Terrain | Graphic | What the art shows | Chance per eligible square outside ECL 10 |
| --- | --- | --- | --- | --- |
| 1–6 | 28 | 36 | A small yellow object resembling a banana peel | 6 in 100,000 |
| 7–10 | 29 | 37 | A potted flower | 4 in 100,000 |

The peel identification is visual. The code assigns numbers to both objects.
Both have movement cost 1 and blocking value 0, just like the plain floor.

**Evidence.** `combatst.pas` lines 17–41, 301 and 534–544 cover
`SprinkleRareFeatures`, its callers and the tile load. `fxengine.pas`
lines 525–535 give the dice bounds. `gdconsts.pas` lines 1181–1210 map
terrain to graphics. `maptiles.pas` loads `RANDCOM.DAX` record 1 starting
at tile 34, so the third and fourth 24×24 images are tiles 36 and 37.
`POOLRAD/ECL4.DAX` record 10 identifies the graveyard at `0x348`.

## Death Knights of Krynn — Dave in the stocks

After the Lord Soth sequence, visit **Cerberus (6, 3) or (8, 3)**. Dave
explains that he is being punished for sending adventurers into the
northwest mountains, chuckles and vanishes. Both squares share the same
flag, so you only get the conversation once per visit.

Follow the top edge of the wilderness map west to **(0, 0)**. The route
through the mountains opens with the same story flag. You can go straight
there without meeting Dave. The game calls the encounter **Dave's Challenge**
and sends you to a ruined temple of Takhisis.

[One report puts the prisoner in Dulcimer](https://crpgaddict.blogspot.com/2015/08/death-knights-of-krynn-won.html?m=0).
The map and event table put him in Cerberus. [The northwest route in the PC walkthrough](https://gamefaqs.gamespot.com/pc/564801-death-knights-of-krynn/faqs/80510)
agrees with the script. [The game's credits](https://wiki.goldbox.games/index.php/Death_Knights_of_Krynn)
name designer Dave Shelley. [The CRPG Addict suggests he is the prisoner](https://crpgaddict.blogspot.com/2015/08/death-knights-of-krynn-final-rating.html).
The dialogue gives only his first name.

**Evidence.** The following records are in `DKK/`.

| Record | What the game does |
| --- | --- |
| `ECL3.DAX` 98 | Sets `$4CD0` to 1 at `0xCAD`, just before Soth speaks at `0xCC0`. This happens during the confrontation. |
| `GEO3.DAX` 80 and `ECL3.DAX` 80 | The town names itself at `0x9B`. Both cells have event 18. The jump table at `0x353` sends 18 to `0x157F`. |
| `ECL3.DAX` 80 | Requires `$4CD0 = 1` and `$4C07 = 0`. Otherwise the stocks are empty. At `0x15DC` it sets `$4C07` to 1. Dave speaks at `0x15E3` and disappears at `0x166B`. |
| `ECL1.DAX` 17 | The north row starts at `0x1967` before the flag and `0x1BA1` afterward. The first square changes from event 20 to 19. Event 19 checks the completion bit `$4CDF & 4`, prints the challenge name at `0x9E7` and offers entry. Accepting loads script 99 at `0xA06`. |
| `ECL3.DAX` 99 | The temple script sets that completion bit at `0x1244` and congratulates the party at `0x12D4`. |

See `view3d.pas` (`GetMapEvent`), `eclmenu.pas` (`LoadEclScript` and `EclInit`) and
`eclvm.pas` (`EclCompareAnd`, `EclOnGoto`, `EclAndOr`, `EclPrint` and
`EclNewEcl`). The loader skips two bytes, so a script address of `$8000`
corresponds to record offset `0x02`. On a fresh area load, `EclInit` clears
`$4C00` through `$4C1F`, including the flag for meeting Dave. Restoring a
save skips that reset.

## Pools of Darkness — the other challenge

In peaceful Phlan at the end of the game, choose **Challenge Ship** at the
docks. The captain warns that the trip is one-way and offers a chance to prepare:
the camp opens, where the party may memorize and cast spells and rest as
long as it chooses, or leave at once. His question comes when the party
leaves the camp. On the island a disembodied host tests the party. Look for the
runic R and pay attention to the clue about breaking four bonds.

[Players call this Dave's Challenge too](https://crpgaddict.blogspot.com/2016/10/pools-of-darkness-won.html).
The voyage and dungeon are confirmed. The captain calls the host a man who
enjoys deadly games, and the introduction leaves him unnamed. The explicit
Dave title in *Death Knights* is stronger evidence for the name.

**Evidence.** In `DARKNESS/ECL1.DAX` record 24, the ship menu at `0x4D8`
leads to the captain at `0x552`. PROGRAM 9 at `0x6A0` opens the camp, and
the script goes on with the invitation at `0x6A4` once the camp closes. It
leads to the voyage at `0x6FD`. At `0x757`, bytes `20 00 27` load record 39 (hex 27).
That record contains the host's greeting at `0x8A`, the clues at `0x81B`
and `0x866`, and the success message at `0x53D`. See `eclvm.pas`,
`EclHMenu`, `EclProgram`, `EnterCamp`, `EclNewEcl` and `EclPrint`.

## Savage Frontier — the Kraken souvenir business

Visit **Yartar (13, 2)** and step east to **(14, 2)** in both games.
In *Gateway to the Savage Frontier* the banner identifies the Three Rivers
Festhall. The room includes a Kraken spy ambush. In *Treasures of the
Savage Frontier* the same sign advertises the **All New Three Rivers
Festhall**. Inside, the proprietor offers authentic souvenirs from the
Kraken's old base, complete with squid emblems. The choices now include
**Eat** and **Buy** alongside **Fight** and **Leave**.

| Game and records | Sign at (13, 2) | Interior at (14, 2) |
| --- | --- | --- |
| `GATEWAY/GEO2.DAX` and `ECL2.DAX` 1 | Event 29, name at `0x1167` | Event 30, conditional attack at `0x1193` |
| `TREASURE/GEO1.DAX` and `ECL1.DAX` 23 | Event 32, new sign at `0x11FB`–`0x123A` | Event 33, sales pitch at `0x1267`, choices at `0x12F6`–`0x1306` |

There is another shop joke in *Treasures*. At **Neverwinter (14, 8)**,
Villig's Arms Supply and Armor Emporium advertises a **Plate-a-Week** armor
purchase plan. The sign is the joke. The next prompt asks about weaponry.
See `TREASURE/GEO1.DAX` and `ECL1.DAX` record 28, event 12,
`0xCB5`–`0xD1E`.

**Evidence.** Both games read the event plane in `view3d.pas`
(`GetMapEvent`) and dispatch through `eclvm.pas` (`EclOnGoto` and
`EclPrint`). The event tables start at `0x2C4` in *Gateway* and
`0x2CA` and `0x8AC` in *Treasures* records 23 and 28 respectively.

## Buck Rogers: Countdown to Doomsday — Kilroy went digital

Explore **the second floor of the RAM base on Venus**, the barracks.
One message describes graffiti reading **KILROY.DOS WAS HERE.**
It gives the [wartime Kilroy graffiti](https://www.nps.gov/rori/learn/historyculture/kilroy-was-here.htm)
the same naming convention as the game's SCOT.DOS. Keep moving if you
miss it. The message belongs to a rotating set of events.

**Evidence.** In `buck-rogers-countdown-to-doomsday/ECL5.DAX` record 82,
the elevator directory identifies the barracks at `0xC46`. Floor 2
(`$4CB8 = 2`) selects the routine at `0x459`. It increments `$4C0B`,
wrapping after 5. The six-way call at `0x46F` sends index 2 to `$874E`
(record offset `0x750`). The graffiti introduction at `0x751` and punchline
at `0x76A` use consecutive display instructions. See `eclvm.pas`,
`EclRandom`, `EclOnGoto` and `EclPrint`.

## Hidden commands and development leftovers

These are separate from the jokes. A test script in an archive establishes
what shipped. It does not by itself establish a way to open it in normal play.

- **Pool of Radiance.** In DOS, launch `START STING` and press **J** at the
  main menu. The game replies “I Understand, master...” and enables free
  training. With the same argument, **Alt+X** during combat invokes the
  victory cheat independently of J. [The PC guide describes STING](https://www.easydamus.com/PoR.pdf#page=14).
  See `gdconsts.pas:149`, `chargen.pas:219–222`, the training checks from
  line 919, `combat.pas:242` and `cbtacts.pas:1824` (`VictoryCheat`).
  OpenGoldBox offers both under the original rules when launched with
  `--sting`: **J** at a training hall's menu, where the remake's Train
  lives, and **Alt+X** on a member's turn in combat. A normal launch, and
  `--game=POOLRAD` alone, have neither, and no save keeps the mode
  ([First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)).
- **Pools of Darkness and Buck Rogers: Matrix Cubed.** Both ship a
  **Jumper** in `ECL1.DAX` record 1. It asks for a destination script and
  can set coordinates. *Matrix Cubed* even lists **ADDBUCK** and
  **DROPBUCK**. See `DARKNESS` at `0x3C`, `0x1C9` and `0x23B`, and
  `buck-rogers-matrix-cubed` at `0x29`, `0x15D`, `0x165`, `0x1E0` and
  `0x272`. Both games normally start a new non-demo game in script 16
  (`eclvm.pas:1597–1604` and `eclvm.pas:42,1816–1824`, respectively).
- **The Dark Queen of Krynn.** `DQK/DISK3/ECL.GLB` record 1 contains
  combat setup prompts for starting range (`0x66`), morale (`0x122`) and
  monster selection (`0x197`). The direction guide at `0xE4` amusingly
  lists east twice. See `c/eclrun.c:657–658` and `c/eclcmds.c:991`
  (`cmd_print`). No normal-play route to these test menus was verified.

## Scope and source revisions

This was a static review of reconstructed DOS code and original game records.
The locations and conditions above were traced in the files. They have not
been playtested here. The review is selective, and says nothing about other
ports. Apart from the STING note above, it does not say which details
OpenGoldBox reproduces.

Source paths above are relative to `~/GoldBox/original_src/<directory>/src/`.
The following revisions identify the reconstructions used for the findings.

| Directory | Revision |
| --- | --- |
| `pool-of-radiance` | `74f95299c6e7` |
| `death-knights-of-krynn` | `0ae5c4a3c29e` |
| `pools-of-darkness` | `f24a100dc00a` |
| `gateway-to-the-savage-frontier` | `b30db5e7aa04` |
| `treasures-of-the-savage-frontier` | `100cc5861d7c` |
| `buck-rogers-countdown-to-doomsday` | `b5ce3f8332f0` |
| `buck-rogers-matrix-cubed` | `d8f62f6fd26d` |
| `dark-queen-of-krynn` | `8a25186357a8` |

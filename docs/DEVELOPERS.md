# Developer guide

[Documentation index](OpenGoldBox-Guide.md)

Installation, architecture, formats, assets, tools and art production. Each linked document is the authoritative topic page.

Start here: [installation](INSTALL.md), [builds](BUILD.md), [architecture](TECH.md), and [tools and reference demos](DEVELOPER-REFERENCE.md).

## Consolidated implementation references

- [Campaign, party and encounter integration](CAMPAIGN-GUIDE.md)
- [Spellcasting](SPELLCASTING-GUIDE.md)
- [Recovery and combat resources](RECOVERY-GUIDE.md)
- [Feats and class-feature integration](FEATS-GUIDE.md)
- [Historical decisions and test evidence](DOCUMENTATION-HISTORY.md)

## Installation, builds and architecture

- [Development installation](INSTALL.md)
- [Building OpenGoldBox and the demos](BUILD.md)
- [OpenGoldBox Technical Design Document](TECH.md)
- [Alert feat delivery packet — engineering details](FEATS-GUIDE.md#alert)
- [Architecture review — 2026-11-25](ARCHITECTURE-REVIEW.md)
- [C++ antipatterns](CPP_ANTIPATTERNS.md)
- [C++ coding style](CODING_STYLE.md)
- [Character creation — engineering details](CHARACTER-CREATION.md)
- [Combat AI](AI.md)
- [Complexity review — 2026-09-18](COMPLEXITY-REVIEW.md)
- [OpenGoldBox game source](../src/OpenGoldBox/README.md)
- [Tools and reference demos](DEVELOPER-REFERENCE.md)
- [OpenGoldBox UI themes](UI_GODOT_THEMES.md)
- [Wizard Scholar — #100 frozen batch — engineering details](FEATS-GUIDE.md#scholar)
- [Wizard spell choices — frozen delivery batch — engineering details](SPELLCASTING-GUIDE.md#wizard-spell-choices)

## Data formats, assets and localization

- [Original game artwork](ART.md)
- [Additional portrait heads](../data/art/portraits/README.md)
- [Asset identification: external source audit](asset-source-audit.md)
- [Campaign saves](SAVES.md)
- [Character portraits](../new-art-pack/portraits/README.md)
- [Combat artwork assignments](COMBAT-BODY-ASSIGNMENTS.md)
- [Companions](../data/companions/README.md)
- [ECL command coverage](ECL-COVERAGE.md)
- [ECL decoding and execution](SCRIPTS.md)
- [Encounter data](../data/encounters/README.md)
- [Ending films](ENDING-FILMS.md)
- [Exported monsters](../data/monsters/README.md)
- [Failure Cinematic Prompt](../movies/FR_party_has_died.md)
- [FRENCH-TERMINOLOGY.txt](../data/rules/srd-5.2.1/FRENCH-TERMINOLOGY.txt)
- [Maps, wall artwork, and movement](MAPS.md)
- [Monster-to-art mapping investigation](monster-art-mapping.md)
- [New close-up animations](../new-art-pack/closeups/README.md)
- [New wall art](../new-art-pack/walls/README.md)
- [Notice](../data/rules/srd-5.2.1/NOTICE.md)
- [NPC art identification](npc-art-identification.md)
- [OpenGoldBox new art](../new-art-pack/README.md)
- [OpenGoldBox Opening](../movies/FR_OpenGoldBox_Opening.md)
- [Original dungeon combat geometry](combat-geometry.md)
- [Phlan wall artwork](phlan-wall-art.md)
- [Pool of Radiance creature statistics](creature-catalog.md)
- [Pool of Radiance EGA encounter and combat images](graphics-format.md)
- [Pool of Radiance PC sound data](sound-format.md)
- [PoR script execution source audit](script-source-audit.md)
- [Portraits in the view window](PORTRAITS.md)
- [Readme](../data/shops/README.md)
- [README.txt](../src/OpenGoldBox/godot/endings/README.txt)
- [Historical save schema v56](save-schema/v56.txt)
- [Historical save schema v57](save-schema/v57.txt)
- [Historical save schema v58](save-schema/v58.txt)
- [Save schema v59](save-schema/v59.txt)
- [Save schema v60](save-schema/v60.txt)
- [Save schema v61](save-schema/v61.txt)
- [Save schema v62](save-schema/v62.txt)
- [Current writer schema v63](save-schema/v63.txt)

The loader supports campaign formats 59–63; schemas 56–58 are historical
references. See [migration policy](SAVES.md#save-versions-and-migration).

- [Shop and temple portraits](../new-art-pack/portraits/shops/README.md)
- [SRD 5.2.1 demonstration content](../data/rules/srd-5.2.1/README.md)
- [Translation and language support](LOCALIZATION.md)

## Developer tools and art production

- [Developer tools documentation](DEVELOPERS.md#readme)
- [action.txt](../dev_tools/combat_sprite_catalog/generation/action.txt)
- [Additional combat heads](../art/heads/README.md)
- [AI lab](../dev_tools/ai_lab/README.md)
- [Bipedal pose guide](../dev_tools/combat_sprite_catalog/art/pose-guide/README.md)
- [Claude handoff: combat sprite work outside `dev_tools/`](../dev_tools/CLAUDE_COMBAT_SPRITE_WORK.md)
- [Codex: combat sprite work](CODEX_COMBAT_SPRITE_WORK.md)
- [Combat demo](COMBAT-DEMO.md)
- [Combat Sprite Catalog (dev_tools/combat_sprite_catalog)](../dev_tools/combat_sprite_catalog/README.md)
- [Combat Sprite Catalog (dev_tools/docs)](../dev_tools/combat_sprite_catalog/README.md#combat-sprite-catalog)
- [Combat sprite scale demo](SPRITE-DEMO.md)
- [Combat tester](../dev_tools/combat_tester/README.md)
- [Creature edits: from the editor to the game](../dev_tools/docs/creature-edits-import.md)
- [Creature Stats Editor](../dev_tools/docs/creature-stats-editor.md)
- [Creature Stats Editor: interface with the game](../dev_tools/docs/creature-stats-editor-interface.md)
- [Creature Stats Editor: requirements](../dev_tools/docs/creature-stats-editor-requirements.md)
- [DOS probe (dev_tools/docs)](../dev_tools/dos_probe/README.md#dos-probe)
- [DOS probe (dev_tools/dos_probe)](../dev_tools/dos_probe/README.md)
- [Full HD splash generation prompts](../art/OpenGoldBoxScreens.fullhd-prompts.md)
- [HQ4x shader](../demos/godot/shaders/hqx/README.md)
- [Humanoid combat sprite height audit](../dev_tools/docs/humanoid-height-audit.md)
- [Level-up review app](LEVEL-UP-LAB.md)
- [Measuring the computer's play](../dev_tools/ai_lab/README.md#ai-lab)
- [MON4CHA.DAX:22/default both-arm reach candidate](../dev_tools/combat_sprite_catalog/review_candidates/mon4cha_dax_22/default/README.md)
- [MON4CHA.DAX:23 female vampire natural-attack pair](../dev_tools/combat_sprite_catalog/art/mon4cha_dax_23/default/README.md)
- [Monster combat sprite generation and review](../dev_tools/combat_sprite_catalog/generation/README.md)
- [OpenGold screen review assets](../art/OpenGoldScreens.provenance.md)
- [Tools and reference demos](DEVELOPER-REFERENCE.md)
- [OpenGoldBox splash artwork provenance](../art/OpenGoldBoxScreens.provenance.md)
- [Party tester](../dev_tools/party_tester/README.md)
- [prompt.txt](../dev_tools/combat_sprite_catalog/art/pose-guide/prompt.txt)
- [Readme](../dev_tools/shop_manager/portraits/README.md)
- [ready.txt](../dev_tools/combat_sprite_catalog/generation/ready.txt)
- [Reference demos](../demos/README.md)
- [Reference-style splash lettering](../art/OpenGoldBoxScreens.lettering-prompts.md)
- [Replacement Art Creator (dev_tools/docs)](../dev_tools/replacement_art_creator/README.md#replacement-art-creator)
- [Replacement Art Creator (dev_tools/replacement_art_creator)](../dev_tools/replacement_art_creator/README.md)
- [Replacement Art Creator: user guide](../dev_tools/replacement_art_creator/README.md#replacement-art-creator)
- [Replacement monster combat sprites](../dev_tools/combat_sprite_catalog/art/README.md)
- [rules.txt](../dev_tools/combat_sprite_catalog/generation/rules.txt)
- [Shop & Temple Manager (dev_tools/docs)](../dev_tools/shop_manager/README.md#shop-manager)
- [Shop & Temple Manager (dev_tools/shop_manager)](../dev_tools/shop_manager/README.md)
- [Spanish splash lettering](../art/OpenGoldBoxScreens.spanish-prompts.md)
- [Temple portrait generation prompts](../dev_tools/shop_manager/portraits/PROMPTS.md)
- [Tile Art Viewer](../dev_tools/tile_art_viewer/README.md#tile-art-viewer)
- [Tile Art Viewer and Map Browser](../dev_tools/tile_art_viewer/README.md)


<a id="readme"></a>
## Standalone tools

Tool instructions are maintained with each tool: [AI lab](../dev_tools/ai_lab/README.md), [Combat Sprite Catalog](../dev_tools/combat_sprite_catalog/README.md), [DOS probe](../dev_tools/dos_probe/README.md), [Replacement Art Creator](../dev_tools/replacement_art_creator/README.md), [Shop and Temple Manager](../dev_tools/shop_manager/README.md), and [Tile Art Viewer](../dev_tools/tile_art_viewer/README.md).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#readme).

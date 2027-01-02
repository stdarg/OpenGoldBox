# OpenGoldBox UI style guide

[Documentation index](../README.md#documentation)

1. [What good means for PC software](#1-what-good-means-for-pc-software)
2. [What PC games add](#2-what-pc-games-add)
3. [Screen worksheet](#3-screen-worksheet)
4. [Screen examples](#4-screen-examples)
5. [Choose the control](#5-choose-the-control)
6. [Scores and their effects](#6-scores-and-their-effects)
7. [Layout patterns](#7-layout-patterns)
8. [Visual standards](#8-visual-standards)
9. [Color scheme and consistency](#9-color-scheme-and-consistency)
10. [Interaction and feedback](#10-interaction-and-feedback)
11. [Lessons from existing interfaces](#11-lessons-from-existing-interfaces)
12. [Evaluate a change](#12-evaluate-a-change)
13. [Review at playing size](#13-review-at-playing-size)
14. [OpenGoldBox review](#14-opengoldbox-review)

**The player should be able to identify the choice, see what matters, act on the right target and recognize the result.** Give equal attention to the information and the way it reads on screen.

Start with the [screen worksheet](#3-screen-worksheet). Name the game, ruleset, actor and decision. List every legal action, including movement, shortcuts, cancellation and recovery. For each one, identify the target, facts needed together, cost and result. Then choose a pattern below.

Apply two tests to **every** element, including inherited ones.

1. **Relevance.** Describe a plausible decision or error that changes if this element disappears. Move occasional detail to inspection. Remove repetition that serves no purpose.
2. **Presentation.** Point to the target, action and consequence in the rendered screen. If another target looks equally plausible, or the consequence requires a tooltip, revise the grouping.

**Design standard for review.** Start with what people do. List the actions on each screen, then the information people need to choose and carry out each action. Only then consider the layout. A review can conclude that the existing screen works well.

This guide is usable on its own. Contributors using Codex can invoke the [repository skill](../.agents/skills/opengoldbox-ui/SKILL.md) with `$opengoldbox-ui`. If another copy has the same name, specify the repository path. [Codex skill discovery](https://developers.openai.com/codex/skills/) explains the search locations. Follow the [project review boundaries](../AGENTS.md#scope-and-review-boundaries) for design and implementation.

## 1. What good means for PC software

A useful interface lets someone understand the situation, make an informed choice, carry it out accurately and recognize the result. Test a first visit and a repeated task. Experienced users often know exactly what they want to do but still need current values, warnings and feedback.

| Goal | What to look for |
|---|---|
| Completeness and discoverability | Every supported task has a reachable path. A new user can distinguish commands, editable values, selections and read-only text. |
| Decision support | The user can see which object will change, compare relevant values in consistent units and understand consequences before committing. |
| Useful information density | Related facts fit together at a readable size. Space separates groups, keeps controls stable or accommodates changing content. Repetition earns its place by preventing a mistake or a trip to another screen. |
| Clarity and visual quality | Headings, alignment, spacing, typography and contrast make the most important change easy to spot. Keep labels with values and line up comparable numbers. |
| Efficiency | A frequent task has a short, repeatable path. Check keystrokes, pointer travel, scrolling, forced switches between devices and repeated data entry. |
| Consistency and predictability | The same command behaves consistently. When a mode changes what a key or click does, the new meaning is apparent before use. |
| Feedback and recovery | Distinguish focus, selection, preview, progress and completion. Explain failures and retain valid input. Make cancel safe, offer undo when possible and protect costly commitments. |
| Accessibility | Text scales without losing essential content. Keyboard focus stays visible and follows reading order. Pointer targets remain distinct. Color and hover have alternatives. |

These goals draw on [Nielsen Norman Group's usability heuristics](https://media.nngroup.com/media/articles/attachments/Heuristic_Summary_Letter_compressed.pdf) and [Microsoft's desktop layout guidance](https://learn.microsoft.com/en-us/windows/win32/uxguide/vis-layout). Use the goals to identify tradeoffs. For example, a confirmation costs an extra action but can prevent losing an afternoon's work.

## 2. What PC games add

- **Mechanical fidelity.** Establish what the current game and rules permit the player to know. Show known costs, valid targets and applicable restrictions. Preserve fog of war, unidentified items and uncertain outcomes where intended. Distinguish an estimate from a guarantee.
- **Flow.** Give attention to the decision currently in play. A player moving through town needs a stable view and quick input. When a scripted choice pauses movement, the passage and responses become central. Preserve orientation and the route back.
- **Mastery.** Make unfamiliar actions discoverable while keeping common sequences efficient. A player should be able to repeat a legal keyboard action without returning to the mouse to dismiss routine feedback.
- **Immersion and visual identity.** Use the game's art, scale and vocabulary consistently. An image can communicate identity, location, threat or atmosphere. Estimate how many assets the design needs across the whole campaign and how the screen works when an image is absent.

Check whether a player can understand the current interaction and still read it at their chosen settings. See [UI context](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/114) and [text display](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101) in Microsoft's game accessibility guidance.

## 3. Screen worksheet

For a whole-product review, first index the screens by entry point, purpose, states, exits and evidence. Mark each state as observed, inspected in source or unverified. Split states whenever the decision, available actions or meaning of an input changes. A single scene can contain exploration, a passage, a choice, a shop and a treasure pile.

### 3.1 Enumerate actions

Record the screen, state, task, user, rules or permissions, entry point and expected outcome. Walk the task from the previous screen through its result. Include actions on the scene itself, shortcuts, implicit actions, selections, mode changes, alternate paths, cancel, recovery and return. Record an unavailable action when the user has reason to expect it.

Copy one row per action. Give related actions stable IDs so the information list below can refer back to them.

| ID and state | Action and purpose | Keyboard path | Pointer path | Preconditions and unavailable reason | Commit, result, cancel and return |
|---|---|---|---|---|---|
| E1 · Town | Step through an ordinary doorway | Up | Step button | Movement available, passage traversable | A step advances time and may trigger an event. Turning back is another action. |
| E2 · Passage | Read the event and advance | Enter | Continue | Passage waiting for acknowledgement | The script advances. No previous-page command is assumed. |
| E3 · Response list | Select an offered reply | Move focus in the list with arrow keys | Select a row | More than one response offered | The highlight can change before commitment. |
| E4 · Response list | Submit the selected reply | Enter | Choose | A response is selected | The script receives the choice. Record the resulting state and any actual exit option. |

These rows illustrate one part of the [exploration flow](CAMPAIGN-GUIDE.md#docs-keyboard-exploration). Check each route against the actual event. A locked door, a typed answer or a timed transition needs different rows.

### 3.2 Map information to decisions

For each action ask what could cause someone to choose differently, hesitate or make a mistake. Include information they must **monitor** even when they take no action. Identify the source of each fact and when it changes.

| Action | Decision | Facts needed together before acting | Feedback to inspect afterward |
|---|---|---|---|
| E1 | Proceed or investigate first | Visible path, facing, active Search mode, known time cost and any obstruction | New position, blocked path or event |
| E2 | Ready to continue | Readable passage, any remaining text and the active Continue command | Next passage, prompt or return to movement |
| E3–E4 | Which response to give | Relevant question, offered replies, current selection and any cost the rules disclose | Chosen response acknowledged, state change or refusal |

### 3.3 Set priorities and relationships

Record how often the action occurs, the cost of a mistake and the urgency of the information. Label estimates as such. A rare warning about permanent loss can outrank a common command.

| When the user needs it | Treatment to consider |
|---|---|
| Continuously monitored or needed across several actions | Keep visible and in a stable place. |
| Needed for the current choice | Show beside the action or subject while relevant. Keep alternatives and their consequences visible together. |
| Occasionally needed to explain or inspect | Offer details through keyboard focus and pointer access, or a separate view that preserves the selection. |
| Already clear, unrelated or intentionally unknown | Omit unless repeating it prevents a specific error. Never expose hidden state to fill space. |

Cross-check both ways. Every action should have the information it needs. Every visible element should support a decision, orientation, monitoring, learning or atmosphere. Identify competing demands before moving anything. For instance, replacing exact HP with a bar helps a quick scan but a healing decision may require the exact deficit.

## 4. Screen examples

These are observations from captures at **1120 × 800** taken when the table was written (commit `3d237ed44`, 2026-12-12); they describe the screens as they were then. Links lead to the corresponding project files. The recommendations describe how to reuse or improve a pattern. The illustrations below are design examples. They do not establish shipped behavior.

| Screen and decision | Keep | Avoid and why |
|---|---|---|
| [Game picker](../src/OpenGoldBox/godot/scenes/control_templates/game_picker_button.tscn) · Spanish, 200% · choose a game | Gold series headings distinguish groups from the full-width game buttons. The outline makes keyboard focus visible on **Atrás**. | The title meets the first button at the top edge. Reserve title space using the scaled line height and scroll the choices inside it. |
| [Slums exploration](../src/OpenGoldBox/godot/scenes/rolf_tour.tscn) · English · orient the party | The map marker shows direction. Portraits tie character identity to HP and AC. | “Slums” appears in several regions while a class ends at “Figh”. Keep one reliable location reference and give essential roster text enough width. |
| [Slums encounter](../src/OpenGoldBox/godot/scenes/tour_dialogue_box.gd) · Spanish, 200% · read and continue | Movement is visibly paused. **Continue** has an explicit Enter shortcut. A small encounter image supplies context. | The visible passage ends after “SOME HOBGOBLINS ARE”. Give the passage room to convey the situation before the player advances. |
| [Original Attributes](../tests/original_creation_view_tests.gd) · English · adjust or reroll | All six scores and **Roll again** are available together. | Avoid a thin strip of staggered values beside an empty panel. Align the scores and use adjacent space for verified effects. Since rebuilt (`dd686554b`, `6fa407d29`): a point budget row and a table of each score's effects. |
| [SRD Class](../src/OpenGoldBox/godot/scenes/character_creation.tscn) · English · select a starting class | Eligible choices stand out. The explanation identifies **Back** as the way to change earlier choices. | A general explanation below a deep list leaves the reason for a particular class unclear. Show the unmet requirement by the choice when the rules provide it. |
| [Campaign combat](../src/OpenGoldBox/godot/scenes/combat_demo.tscn) · Spanish, 200% · choose the next move | The battlefield remains prominent. The selected square is outlined and the instruction identifies the current mode. | A party description splits “Femenino” across lines. Separators occupy whole lines and the next command row is partly visible. Prioritize tactical facts and scroll complete, reachable controls into view. |
| [Empty party](../src/OpenGoldBox/godot/scenes/party_panel.tscn) · English · get started | The text explains creation and adding a character as separate steps. | An empty roster separates the guidance from the start of the task. Put the first available action with the guidance where the first row would appear. |

## 5. Choose the control

Use familiar PC controls. Preserve their recognizable shape, target, focus and behavior when applying the game theme. The Godot types below are starting points for the interaction.

| Player intent | Pattern and anatomy | Common mistake |
|---|---|---|
| Execute one command | `Button` with a centered action label, such as **Cast**. Hover reveals its shortcut, `Key: M`. The padded face is one target. | Plain text that looks like a heading, or an icon whose action requires guessing. |
| Enter a name | Persistent label beside `LineEdit`. Keep the entered value visible through validation. | Placeholder as the only label, or a failed submission clearing other fields. |
| Adjust one number | `SpinBox` with the value and stacked arrows inside one boundary. See [score controls](#6-scores-and-their-effects). | Arrows floating near several numbers or a read-only score drawn as an input. |
| Choose one setting | `OptionButton` showing the current value. Use an exposed single-selection list when comparison matters. | Independent checkboxes for mutually exclusive choices. |
| Toggle an independent setting | `CheckBox` with a clickable label. Show a check mark and preserve it when focus moves. | Color alone to indicate on or off. |
| Select one of many objects | `ItemList` or selectable rows with a persistent selection. Put the item's commands and status beside or below the list. | Choosing a row immediately consumes or drops the item. |
| Choose a command recipient | A named target field or a `MenuButton` such as **Trade** with recipient choices. Keep the source and object visible. | A generic confirmation that leaves the recipient implicit. |
| Monitor a quantity | A labeled bar for proportion, aligned numbers for exact comparisons. Give text equivalents for important states. | Using bar length alone when a player needs the exact cost or remaining amount. |
| Read or inspect | `Label` for a fact, `RichTextLabel` for a passage, tooltip for supplementary detail accessible on focus too. | Disabled buttons as labels or hover-only explanations of essential rules. |

See [Options](../src/OpenGoldBox/godot/scenes/game_menu.tscn) for the distinction between **Difficulty** (`OptionButton`) and **Combat speed** (`SpinBox`), and [Inventory](../src/OpenGoldBox/godot/scenes/tour_inventory_panel.tscn) for a list with contextual commands.

## 6. Scores and their effects

### 6.1 Put the stepper on the value it changes

For an adjustable score, **attach ▲ above ▼ to the right edge of the final value**. Keep the rolled value visibly read-only. Size the field for its widest legal representation. Give each arrow a separate, comfortably clickable half of the field height. Enlarge the field if the targets are too small.

![Detached arrows leave two plausible targets. The preferred row attaches the stacked arrows directly to Final.](ui-examples/score-control.svg)

This illustrates the **point-spending interaction** for a male human Fighter in Pool of Radiance. One step adds 20 percentile points to 18/76, producing 18/96. The next reaches 18/00. Keep exceptional Strength together as one formatted value. A standard decimal input cannot express that rule. Use the familiar stepper appearance while leaving legal changes and formatting to the game.

- **Local change.** Clicking an arrow or using Up/Down on the focused control takes one legal step. Keep the row and focus steady. Disable unavailable directions. A stepper does not imply unrestricted typing.
- **Shared budget.** Put the budget row directly under the scores table, as wide as it. Put the attribute total, points left and, where the roll sets them, hit points first, followed by **Roll again**. Under the Original rules, where **Store** and **Restore** keep and bring back a whole roll, start the row with **Roll again**, **Store** and **Restore**, then the facts. Put a short note on the next line saying what a reroll replaces and resets. When a step costs more than one point, say so in a muted line under that score's name and in the comparison of outcomes. When the tables stack, the row follows the last score. On a stacked page that scrolls, while a score is being adjusted, pin the budget row and that score's effects to the bottom of the window, with the score kept in view above them, until the page is scrolled to where they are. Distinguish points available to spend from points still required to deduct. Update the score, budget and affected results together.
- **Scope.** The [Original flow](../src/OpenGold.Core/src/character_creator.cpp) rolls in place, then spends the budget on the rolled scores. The [SRD flow](../src/OpenGoldBox/character_creation_view.cpp) supports assigning and swapping rolled totals. Preserve each flow and its own limits. The illustration adds no controls to Buck Rogers.

### 6.2 Make the effect legible

A player deciding whether to keep a human thief's Dexterity roll needs to see **which skills change and by how much**. Put the source over a column of signed adjustments. Label the unit. If final chances are also shown, give them a separate heading.

![Dexterity 18 adds 10 points to Pick Pockets, 15 to Open Locks, 5 to Find/Remove Traps, 10 to Move Silently and 10 to Hide in Shadows.](ui-examples/dexterity-effects.svg)

Design the comparison for **five** affected skills, then check one and zero. In OpenGoldBox's Pool of Radiance Original rules, Dexterity 16 gives only Open Locks +5 percentage points. At 15 there is no Dexterity adjustment. Keep the same type size and column positions. Collapse unused detail without moving the repeat action. A dwarf's starting Dexterity stops at 17, so use a human for the 18 example.

**Color a modifier by what it does to the character.** In character creation, show every ability modifier or effect in `score_positive` when it helps the character and in `score_negative` when it hurts. This covers a score's points, a bonus or penalty a score gives and a skill adjustment. Judge by the game effect, not the arithmetic sign. Armor Class is better lower in the Original rules, so Armor Class −1 is a bonus and shows in `score_positive`. In a comparison of outcomes, color a value better than the current one `score_positive` and a worse one `score_negative`, and leave the current row plain. Always show the + or − sign so color is never the only cue. Show 0, and a value equal to the current one, in plain text.

Check the [adjustment table](../src/OpenGold.Rules.Original/src/original_rules.cpp), [skill order](../src/OpenGold.Rules.Original/include/opengold/original_rules.h) and [documented correction at 16](POOL-OF-RADIANCE-DEVIATIONS.md#corrections-to-dos-behavior). Isolate one input when checking causation. Omit age and starting gold from the attribute comparison. Grouping them with bonuses suggests a relationship the scores do not establish.

## 7. Layout patterns

Use proximity to show ownership, alignment to support comparison and space to separate tasks. A local control belongs inside its row. A command for the entire selection belongs beside that selection. Navigation belongs at a stable edge of the step.

| Situation | Arrangement | Failure to watch for |
|---|---|---|
| Form or Options page | Label column, control column, short explanation directly below the relevant setting. Stack label over control when width runs out. | A wide gutter makes a control appear closer to the next label. |
| Comparison table or character sheet | Left-align labels, right-align comparable numbers, use consistent units and reserve room for signs. Separate permanent facts, adjustments and resulting totals. | A run of unrelated numbers wraps mid-pair. The reader must count across to match columns. |
| List with details | Keep the selection visible in the list. Put its description, applicable commands and result together. At narrow widths place detail below and retain the selected row in view. | A modal for every inspection forces repeated closing and loss of position. |
| Creation wizard | Give the current choice the main area. Keep progress subordinate and Back/Next together. Explain any loss before a reset. | **Start over** looks like ordinary navigation, or the entire step list pushes the current choice out of view. |
| Command bar | Group commands by target and frequency. Keep related controls together when wrapping. Separate irreversible actions from repeated ones. | Changing a selection moves a destructive command under the pointer. |
| Dialog | Reserve interruption for a decision that must be resolved before returning. Show the object, consequence, explicit action and safe exit. Place the dialog over the current screen and keep its actions reachable. | Opening a dialog moves or resizes the screen behind it. |

**Keep navigation visible.** Place navigation controls outside dropdown menus and scrollable lists. In dialogues, put **Back**, **Close**, **Cancel**, and **Leave** in a fixed footer so players can reach them at any scroll position. The temple dialogue keeps **Choose** at the lower left and **Leave** at the lower right. A training hall's list keeps **Cancel**, and **Back** on the screens it opens, in the same place. In appraisal, put **Close** below the list of valuables.

**Keep modal layouts stable.** Draw the modal over the existing screen. Keep the underlying panes and controls in their original positions and sizes while it is open. Set the modal bounds from the window and display settings. Keep those bounds fixed as the contents change, and scroll lists within them. In Loot, a short pile and a long pile use the same dialog and item-list space.

**Space has a job.** A gap can separate groups, hold a wider translated label or keep a button steady as data changes. A panel should enclose its contents. If an edge crosses a line of text or a vast unused region sits beside clipped values, inspect the parent bounds and column allocation before changing the font.

**Frame an independent scrollable region when nearby text could be mistaken for part of it.** Use a thin neutral border from the shared theme around the viewport and its scrollbar, with padding between the border and the content. Keep separate prompts and status outside the frame. In combat, place the action prompt and turn status above the framed history.

### 7.1 Exploration and encounters

Keep the scene, map, roster and commands in predictable regions. Show direction on the map while it is readable. Preserve orientation when the map is hidden or a position preference calls for it. Provide a complete keyboard movement path. A partial set of mouse arrows can falsely suggest that other directions are unavailable.

When play switches to reading, prioritize the passage and responses. Reclaim room from inactive movement controls and repeated headings. Keep the relevant text visible with the decision. Distinguish advancing the passage from choosing a response. Respect the game's available history and journal behavior.

### 7.2 Party and combat

- Use the [portrait row](../src/OpenGoldBox/godot/scenes/party_member_row.gd) to group identity, health and relevant conditions. Keep portraits visible while managing the party. It is the only party card: exploration, services, combat and the party screen's roster all show it. The red health bar beside the portrait supports scanning, and the [member tooltip](../src/OpenGoldBox/godot/scenes/member_tooltip.gd), gives exact HP. On the exploration roster, it also gives status names hidden by the ellipsis and extra details such as effect duration or source. AC stands in the upper right corner. The last line is for status: **Downed** or **Dead** first, then the names of the effects at work, whole, with an ellipsis for those that do not fit. It stays blank when there is nothing to tell. The character record lists the same effects under **Status effects**, below the summary, each with its source and the time left, and in a fight both tell the fight's state. Leave out class levels and gender, which the character sheet shows.
- Mark every portrait of a player character with a level to gain with the [level-up badge](../src/OpenGoldBox/godot/scenes/level_up_badge.gd): a yellow plus on a dark plate inside the picture's upper left corner, one size on every portrait (`level_up_badge_size`, `level_up_badge_inset` and `level_up_badge_stroke` in `OpenGoldMetrics`). It is drawn on the picture, which keeps its size, its clicks and its keyboard focus. The badge stays through fights and rests, and goes when no class has the experience for another level or the character dies.
- Distinguish the leader, selected member, active combatant and recipient. An outline that moves with keyboard focus cannot carry all four meanings. Match the acting member to the battlefield marker.
- Walk through a turn with two adjacent enemies. In a move-to-attack mode, the chosen direction or square identifies the target. An undirected **Attack** leaves the choice unresolved. Make legal spell choices, targets and cancellation discoverable in the appropriate casting mode. Show the outcome in the log.
- Keep map zoom independent of text scale and roster length. Follow the [combat layout](../src/OpenGoldBox/godot/scenes/combat_layout.gd) and [display baseline](PROJECT-REFERENCE.md#docs-tech-display-baseline) when evaluating available space.

### 7.3 Inventory, training and art

Use the [inventory list](../src/OpenGoldBox/godot/scenes/tour_inventory_panel.tscn) for repeated item decisions. Keep the owner, selected item, usable actions and any recipient identifiable together. Preserve identification limits. Never reveal a hidden property to make a comparison look complete.

Show the advancement choices the current title and rules actually offer. A level eligibility check needs the character, requirements, cost and resulting change where known. A lesson list belongs only to a flow with selectable lessons. Let long lists use the available height and scroll.

Use approved portraits, map tiles and encounter images at their intended proportions. Keep the screen usable with no illustration. Avoid designs that need a unique painting for every event, item or level. The [ship combat scene](../src/OpenGoldBox/godot/scenes/ship_combat.tscn) is a useful example of grouping an image with the ship identity, maneuver and range.

## 8. Visual standards

Use the [shared Godot theme](../src/OpenGoldBox/godot/themes/opengold.tres) and [project theme guidance](PROJECT-REFERENCE.md#docs-ui_godot_themes). These values describe existing resources at base scale. Reuse the named variations so preferences and theme changes propagate.

| Element | Reference | Application |
|---|---|---|
| Surface | Background `#121A20`, panel `#1C272E`, separator `#415058` | Use a panel to contain a group. Prefer alignment and space to a border around every fact. |
| Hierarchy | Gold `#D7B479`, `LabelGoldText19` or `LabelGoldText27` | Reserve emphasis for meaningful groups and the current task. A heading earns space when it distinguishes adjacent content. |
| Body | `LabelText16`, `LabelText18`, `RichTextLabelDialogueText18` | Use the same font, weight and size for peer facts. Allow a second line for long labels. Never shrink one outlier to fit. |
| Spacing | `HBoxContainerGap6`, `VBoxContainerGap8`, `HBoxContainerGap16` and `HBoxContainerGap24` | Use the smaller gaps within groups and larger gaps between groups. Keep a stepper joined to its field. |
| Button | Normal face `#293D48`, text `#EEF4F7`, 2 px border, 4 px corner radius, 6 px horizontal and 4 px vertical content margins | Measure the translated label with the scaled font and include the margins. Preserve a distinct clickable boundary. |

![Theme examples of a normal, hovered, pressed, keyboard-focused and disabled button.](ui-examples/button-states.svg)

### 8.1 Colors

Every color below is defined in [`opengold.tres`](../src/OpenGoldBox/godot/themes/opengold.tres). Refer to a color by its theme name, never by its hex value. Use each color only for the job listed. Do not add a color, change one or give one a new job without the project owner's approval. Hex values are sRGB. "@" gives the alpha when it is below 1.

Check contrast over the actual background, including the busiest artwork. Use a solid backing where text loses definition. Pair color with a sign, label, icon or shape. Reserve muted text for secondary information. A disabled action can be muted while its explanation stays readable.

The exploration minimap uses seven dedicated landmark accents. Shops use green,
temples violet, civic sites blue, inns amber, taverns rose, training halls
yellow, and travel sites cyan. Each category has a letter in its map tile and
in the key. Walls, doors and the party marker keep their existing colors.

#### Surfaces

| Color | Theme name | Used for |
|---|---|---|
| `#121A20` | `OpenGoldPalette/background`, `DialogSurface`, `StartupDialogSurface`, `ScenePrompt` | Screen and dialog background; the plate under a line shown on the 3D view and under the level-up badge. |
| `#1C272E` | `OpenGoldPalette/panel` | Panel that contains a group. |
| `#1C262E`, border `#D7B479` 1 px | `PanelInventory` | Inventory, spell casting, game menu and ship combat panels. |
| `#202D34`, border `#405058` | `CreationChoices` | Character creation choice lists. |
| `#10171C`, border `#687D88` | `TargetPanel` | The `Targets` list in `character_creation.tscn`. |
| `#0C1217` | `LabBackdrop` | Level-up lab backdrop. |
| `#000000` | `BlackSurface` | Startup background and title screen, ship combat picture backing. |
| `#0F171F@0.97`, border `#7AA8AD` | `CombatHover` | Hover information on the combat screen. |
| `#0F171F@0.80`, border `#7AA8AD` | `MemberTooltip` | Hit points and conditions over a member's portrait or card; its text stays opaque. |
| `#0A0D14@0.96`, border `#B29966` | `ScreenshotNotice` | Screenshot notice. |
| `#000000@0.55` | `game_menu.tscn` (scene override) | Dimming behind the game menu. |
| `#415058` | `OpenGoldPalette/line` | Separator lines. |
| `#405058` | `OpenGoldPalette/creation_panel_border` | Creation panel borders. |
| `#10171C` | `OpenGoldPalette/creation_field` | Creation field background. Portrait backing in combat party rows. |
| `#687D88` | `OpenGoldPalette/creation_border` | Creation field border. |

#### Text

| Color | Theme name | Used for |
|---|---|---|
| `#FFFFFF` | Godot default `Label` and `RichTextLabel` color (the theme sets none) | Body text: `LabelText16`, `LabelText18` and other plain labels. |
| `#E7E6DA` | `RichTextLabelDialogueText18` | Dialogue and narration text. |
| `#EEF4F7` | `Button`, `OptionButton`, `MenuButton`, `LineEdit` font color | Control text. |
| `#FFFFFF` | `Button` hover, pressed and focus font colors | Control text while hovered, pressed or focused. |
| `#8C9DA6` | `Button`, `OptionButton`, `MenuButton` disabled font color | Disabled control text. |
| `#A1B4C0` | `LineEdit` placeholder color | Placeholder text in a field. |
| `#E2ECF1` | `ItemList` font color | List item text. |
| `#B0BDC3` | `LabelMuted`, `LabelMutedText14` | Secondary text. |
| `#D7B479` | `OpenGoldPalette/gold`, `LabelGoldText16`, `LabelGoldText19`, `LabelGoldText27`, `LabelText28Gold` | Headings and emphasized values. The party leader's name in party rows. |
| `#E7C477` | `LabelHighlightText24`, `PickerWorldHeading` | Language and New game dialog titles on the startup screen. World headings in the game picker. |
| `#79D6D4` | `OpenGoldPalette/party`, `LabelTealText18` | The party: its map arrow and combat markers. Map coordinates in exploration, the turn line in combat. |
| `#FFFF55` | `OpenGoldPalette/hostile` | Name of a party member who will fight for the monsters. |

#### Controls

Center the action label on game buttons. For a button with a keyboard binding, show the active binding in its hover tooltip using `Key: <binding>`. For example, the exploration button reads **Cast**, and its hover tooltip reads `Key: M`. If a bound button has useful explanatory text, such as why its action is unavailable, keep that explanation and give the binding its own line. A button without a key binding has no hover tooltip.

All buttons, option buttons and menu buttons share one set of states. Corner radius is 4 px.

| State | Background | Border | Theme name |
|---|---|---|---|
| Normal | `#293D48` | `#718C99`, 2 px | `normal` |
| Hover | `#365563` | `#B9DCE8`, 2 px | `hover` |
| Pressed | `#18313D` | `#E7C477`, 2 px | `pressed` |
| Disabled | `#1C2930` | `#42545F`, 1 px | `disabled` |
| Keyboard focus | none (drawn over the state) | `#F3D58B`, 2 px | `focus` |
| Selected (list row, `SelectedMemberRow`) | `#355363` | `#E7C477`, 2 px | `selected` |
| Field (`LineEdit`, `ItemList`, `PopupMenu`, `AttributeField`, scroll track) | `#14242C` | `#718C99`, 1 px | `field` |
| List row hover | `#2B424F` | `#8CADBD`, 1 px | `list_hover` |

`ItemList` guide lines are `#435965`. `LineEdit` read-only uses `disabled`. Scroll bar grabbers use `normal`, `hover` and `pressed`.

Level-up choices (`LevelUpChoice`) have their own states. Corner radius is 3 px.

| State | Background | Border |
|---|---|---|
| Normal | `#19262E` | `#506570`, 1 px |
| Hover | `#19262E` | `#B0C5CC`, 1 px |
| Pressed | `#304851` | `#506570`, 1 px |
| Disabled | `#141C21` | `#3C4A50`, 1 px |
| Keyboard focus | none | `#EBCB80`, 2 px |

#### Scores and hit points

| Color | Theme name | Used for |
|---|---|---|
| `#F3D55B` | `OpenGoldPalette/score_positive` | A positive score change. In character creation, a modifier or effect that helps the character ([§6.2](#62-make-the-effect-legible)). Hit points below maximum and above one fifth, in the combat status line and on the character sheet. |
| `#F08080` | `OpenGoldPalette/score_negative` | A negative score change. In character creation, a modifier or effect that hurts the character ([§6.2](#62-make-the-effect-legible)). Hit points at or below one fifth of maximum, or at 0 or below, in the combat status line and on the character sheet. |
| `#E0E0E0` | `OpenGoldPalette/score_neutral` | A score change of 0. |
| `#80D99A` | `OpenGoldPalette/hp_full` | Hit points at maximum. |
| `#10171C`, border `#687D88` | `ScoreNormal` | A score field that meets its requirement. |
| `#10171C`, border `#E6C28A` | `ScoreNormal` hover and pressed | The active score field. |
| `#651F27`, border `#687D88` | `ScoreUnmet`, `OpenGoldPalette/score_unmet_bg` | A score below the class requirement. |
| `#651F27`, border `#E6C28A` | `ScoreUnmet` hover and pressed | The active score below the class requirement. |
| `#E6C28A` | `OpenGoldPalette/score_active_border` | Active border on swatches and portraits. |

#### Shops

| Color | Theme name | Used for |
|---|---|---|
| `#C73838` | `OpenGoldPalette/shop_item_unusable` | An item the chosen member cannot use fully. |
| `#FFDB4C` | `OpenGoldPalette/shop_item_unaffordable` | An item the party cannot afford. |
| `#8C8C8C` | `OpenGoldPalette/shop_item_no_gain` | Armor or a shield that would not improve the member's Armor Class. |

#### Map

| Color | Theme name | Used for |
|---|---|---|
| `#000000` | `OpenGoldPalette/map_black` | Cells not yet seen. Backing behind the map and the solar map. |
| `#253038` | `OpenGoldPalette/map_seen` | Seen cells. |
| `#304747` | `OpenGoldPalette/map_visited` | Visited cells. |
| `#1B252B` | `OpenGoldPalette/map_grid` | Grid lines. |
| `#9CA8A7` | `OpenGoldPalette/map_wall` | Walls. |
| `#3D9CFF` | `OpenGoldPalette/map_portal` | Portal end marks separated by a clear gap. |
| `#DF7564` | `OpenGoldPalette/map_rubble` | Solid marker for passable rubble. |
| `#D7B479` | `OpenGoldPalette/gold` | Doors on the area map. The course and planet names on the solar map. |
| `#79D6D4` | `OpenGoldPalette/party` | The party arrow, on a `background` disc. |

#### Combat

| Color | Theme name | Used for |
|---|---|---|
| `#555555` | `OpenGoldPalette/combat_board` | Uniform floor behind the battlefield and transparent wall art. |
| `#AAAAAA` | `OpenGoldPalette/combat_acting` | Raised square behind the acting party member. |
| `#FFFFFF`, `#000000` | `OpenGoldPalette/combat_highlight`, `map_black` | White top and left edges, black bottom and right edges. White also outlines movement dots. |
| `#0AC344`, `#FFDA00` | `OpenGoldPalette/combat_move_attack`, `combat_move_only` | Move and attack, move only. |
| `#64716D` | `OpenGoldPalette/terrain_obstacle` | Obstacles without art. |
| `#665238` | `OpenGoldPalette/terrain_difficult` | Difficult ground. |
| `#38662E` | `OpenGoldPalette/terrain_overgrown` | Overgrown ground. |
| `#79D6D4` | `OpenGoldPalette/combat_party` | Number marker of a party figure without a sprite. |
| `#DD9874` | `OpenGoldPalette/combat_enemy` | Number marker of an enemy figure without a sprite. |
| `#E7C484` | `OpenGoldPalette/combat_selected` | A different party member selected for inspection. |
| `#FFFFFF` | `OpenGoldPalette/combat_reachable` | Sprite tint of a conscious figure (no change). |
| `#A6A6A6` | `OpenGoldPalette/combat_unconscious` | Sprite tint of an unconscious figure. |
| `#1B282E`, `#344950` | `OpenGoldPalette/combat_row`, `combat_row_selected` | Party rows, normal and selected. |
| `#C73838` | `OpenGoldPalette/combat_hp_fill` | The filled part of a party row's HP bar: the hit points left. |
| `#37191D` | `OpenGoldPalette/combat_hp_track` | The empty part of a party row's HP bar. |
| `#E2EDF0` | `OpenGoldPalette/combat_name` | Names in party rows. |
| `#A8C1C7` | `OpenGoldPalette/combat_detail` | Details in party rows. |

Battlefield overlays are drawn over cells:

| Color | Theme name |
|---|---|
| `#66CCBF@0.23` | `combat_target_overlay` |
| `#66CCBF@0.60` | `combat_target_focus_overlay` |
| `#66CCBF@0.65` | `combat_effect_focus_overlay` |
| `#7380D9@0.25` | `combat_silence_overlay` |
| `#99BFFF@0.25` | `combat_circle_overlay` |
| `#8CD98C@0.30` | `combat_spirits_overlay` |
| `#D9F2FF@0.40` | `combat_wall_overlay` |
| `#409933@0.35` | `combat_overgrowth_overlay` |
| `#F2D966@0.70` | `combat_spiritual_overlay` |
| `#FF731A@0.80` | `combat_flame_overlay` |
| `#FFFAD9@0.75` | `combat_guardian_overlay` |
| `#D9E6FF@0.30` | `combat_moonbeam_overlay` |
| `#C7CCD1@0.35` | `combat_obscured_overlay` |
| `#8CCC59@0.38` | `combat_area_overlay` |

The palette also defines `combat_target` `#66CCBF`, `combat_silence` `#7380D9`, `combat_spiritual` `#F2D966`, `combat_flame` `#FF731A`, `combat_moonbeam` `#D9E6FF`, `combat_obscured` `#C7CCD1`, `combat_area` `#8CCC59`, `combat_quick_bg` `#3A2F12`, `combat_quick_border` `#D8B24A` and `combat_quick_text` `#F0CF6A`. No scene or script reads them by name.

#### Character creation swatches

The 16 `OpenGoldPalette/character_palette_0` to `_15` entries are the EGA palette, in order: `#000000`, `#0000AA`, `#00AA00`, `#00AAAA`, `#AA0000`, `#AA00AA`, `#AA5500`, `#AAAAAA`, `#555555`, `#5555FF`, `#55FF55`, `#55FFFF`, `#FF5555`, `#FF55FF`, `#FFFF55`, `#FFFFFF`. They are for appearance swatches only.

| Color | Theme name | Used for |
|---|---|---|
| `#667680` | `OpenGoldPalette/swatch_border` | Swatch border. |
| `#F1D29C` | `OpenGoldPalette/swatch_selected` | Selected swatch border. |
| `#FFFFFF` | `OpenGoldPalette/swatch_hover` | Hovered swatch border. |
| `#000000@0` | `OpenGoldPalette/swatch_focus_bg` | Focused swatch background (transparent). |
| `#253038`, border `#405058` | `OpenGoldPalette/swatch_disabled_bg`, `swatch_disabled_border` | Disabled swatch. |
| `#101820`, `#FFFFFF` | `OpenGoldPalette/swatch_dark_text`, `swatch_light_text` | Text on light and dark swatches. |

#### Other

| Color | Theme name | Used for |
|---|---|---|
| `#FFDA00` | `OpenGoldPalette/level_up_badge` | The plus on the portrait of a character with a level to gain, on a `background` plate. |
| `#FFFFFF@0.80` | `OpenGoldPalette/drag_preview` | Tint of a dragged portrait. |
| `#FFFFFF` | `OpenGoldPalette/startup_fade_tint` | Startup fade. |

#### Colors set outside the theme

These do not follow the rule above. Leave them until the owner decides otherwise.

| Color | Where | Used for |
|---|---|---|
| `#FF5555` | `ship_combat.tscn`: `Maneuver`, `Range`, `SensorsOut` | Buck Rogers ship combat status text (EGA light red). |
| `#FFFF55` | `ship_combat.tscn`: `ShipName`, `Name` | Buck Rogers ship names (EGA yellow). |
| `#000000` | `rolf_tour_ending.cpp` | Ending screen backing. |
| Various | `spell_effects.gd` | Spell animation drawing. |

### 8.2 Text sizes

**Use the size the neighbouring screens use for the same role.** Sizes are in pixels at the 1920 × 1080 reference. Use the theme name, never a size override.

| Role | Size | Theme name | Example |
|---|---|---|---|
| Step or screen title | 25 | `LabelText25` | "Alignment", "Attributes" |
| Instruction under the title | 16 | `LabelText16` | "Choose an alignment." |
| Body text, table cells, values and buttons | 18 | Theme default, `LabelText18` | Ability names, scores, **Back** |
| Table column headings | 18 bold | `AttributeColumn` | "Attribute", "Final score" |
| Choices in a list | 20 | `CreationChoices` | Alignment names |
| Aside after a value | 14, muted | `LabelMutedText14` | "(lower is better)" |
| Credit line | 14 | `LabelText14` | "Game art from the original…" |

**Never shrink text or rows to make content fit.** Small text is hard to read for players with poor eyesight. When content is taller than its area, let the area scroll.

**Use the reference canvas.** Every game screen and its dialogs share a
1920 × 1080 logical canvas. Godot scales it uniformly to fit the window and
centers it with unused space on the sides or above and below as needed.
Set type sizes in logical pixels once. A smaller window scales the text with
the rest of the screen. The player's **Text size** setting enlarges text
independently and can make content wrap or scroll. Use the same distance-field
font at every scale so letter spacing and line breaks stay consistent.
[Project display baseline](PROJECT-REFERENCE.md#docs-tech-display-baseline).

## 9. Color scheme and consistency

**Keep the same color for the same job across screens.** Players learn what they can click, where focus is and which choice is active. Moving to the next step should preserve those cues.

Use the [shared Godot theme](../src/OpenGoldBox/godot/themes/opengold.tres) and the [color list](#81-colors). Reuse the control style and its states together. Even an existing theme color can mislead when used for a different purpose. For example, filling a read-only heading with the normal button face makes it look clickable.

| Compare | What should stay consistent |
|---|---|
| Backgrounds and panels | Use the same base surface, panel contrast and separators as adjacent screens. Keep large areas neutral so a small accent still stands out. |
| Text and emphasis | Match the heading, body and secondary text styles used for equivalent information. Reserve gold for the established hierarchy. |
| Controls | Preserve the normal, hover, pressed, disabled and keyboard focus treatments. A selection must remain identifiable when focus moves away. |
| Game feedback | Use the established colors for gains, losses and warnings. Pair them with a sign, label or symbol so the meaning survives without color. |

**Review the transition.** Capture the previous, changed and following screens at the same size, text scale and theme. Compare them side by side, then move through them in the game. In character creation, compare Alignment, Attributes and Combat icon. Check whether the background changes brightness, a new accent dominates the screen or **Back** and **Next** appear to change state without a reason. Check text contrast on the actual surfaces.

Treat an unexplained difference as a regression. If a new distinction is necessary, document what the player needs to recognize and define it in the shared theme for every equivalent use.

## 10. Interaction and feedback

Use tooltips for supplementary information or metadata the player cannot already see on the current screen. For a party card, exact HP adds detail to a health bar, and an effect duration adds detail to a visible status name. Omit bare status names that are already readable.

1. **Navigate.** Follow reading order with the keyboard. Keep focus visible, scroll it into view and restore it on return. A hover highlight follows the pointer. A persistent selection stays on the chosen object when focus moves to its command. Escape always returns to the previous screen. It closes the topmost dialog or overlay, or cancels the pending choice. Focus then returns to the control that opened it.
2. **Act.** Give each visible command a predictable target. Use the same outcome for mouse and keyboard. Show a button’s shortcut tooltip only in contexts where its binding works. Provide an alternative to dragging. Prevent movement keys from leaking into the map while editing or choosing a target.
3. **Respond.** Show the pressed state on activation. Update the affected value and dependent information in place. Preserve scroll position, selection and input when recovery is possible. If a command is unavailable, explain the blocking condition near it.
4. **Recover.** Distinguish leaving a page, canceling a pending choice and undoing a completed action. Check the handler before promising any of them. The [Original combat view tests](../tests/original_combat_view_tests.gd) cover both Escape and **Undo move** in a specific restored movement state. That behavior is state-dependent.

## 11. Lessons from existing interfaces

**Civilization V** is a useful example of density. To decide whether to move a citizen from one tile to another, the player can examine worked tiles, population growth and current production on the [city screen](https://downloads.2kgames.com/civ5/site13/community/feature_manual/Civ_V_Manual_English_v1.0.pdf#page=67). Showing these together lets the player weigh growth against completing a project. Splitting them across tidy tabs would force the player to remember one value while inspecting another. A comparable OpenGoldBox decision is whether a particular party member should buy an item given current equipment, carrying capacity and the shared purse.

The examples below suggest checks to run. They do not establish that a particular layout will improve another product.

| Reference and observed technique | Transferable question |
|---|---|
| [Excel](https://support.microsoft.com/en-us/excel/get-started/freeze-panes-to-lock-rows-and-columns) keeps chosen headings visible during scrolling. [VS Code](https://code.visualstudio.com/docs/editing/editingevolved#_peek) embeds a definition in context. | Can someone inspect details without losing the row, subject or location they were working on? |
| [Europa Universalis IV](https://forumcontent.paradoxplaza.com/public/79250/EuropaUniversalisIV_Manual.pdf#page=60) provides a ledger for comparisons across nations. | Which comparisons justify a dedicated view, and which belong beside the immediate decision? |
| [Factorio](https://wiki.factorio.com/Production_statistics) filters production and consumption over different periods. [RimWorld](https://rimworldwiki.com/wiki/Work) lets players assign priorities by colonist and job. | Can the user identify what a number measures, who it belongs to and which settings affect it? |
| [Pool of Radiance](https://mocagh.org/ssi/addlecollectors-alt-manual.pdf#page=6) changes encounter commands with distance. [Baldur's Gate](https://mocagh.org/bioware/baldur-manual.pdf#page=9) and [Icewind Dale](https://www.mogelpower.de/manuals/Icwind_Dale_Manual_Englisch.pdf) provide several dialogue-window sizes. | When the task switches from moving to reading, which commands remain useful and how much text fits? |
| A [Pathfinder player discussion](https://steamcommunity.com/app/1184370/discussions/0/3044985412488398174/) illustrates confusion about which companion makes a dialogue check. [Baldur's Gate 3](https://forums.larian.com/ubbthreads.php?Number=792863&ubb=showflat) added dialogue font size and background options. | Can players tell who acts and read the consequences beside the choice? Does the game allow this information to be known? |
| [XCOM 2](https://www.feralinteractive.com/en/manuals/xcom2/latest/linux/) shows movement ranges by action cost. [Jagged Alliance 2](https://cdn.akamai.steamstatic.com/steam/apps/545210/manuals/JA2_Manual_English.pdf?t=1502453641#page=35) shows costs at the cursor. | Can players see the cost of a destination before committing by pointer or keyboard? |

## 12. Evaluate a change

State the problem and the smallest **useful outcome** before drawing a proposal. Identify what must stay intact. Try one change at a time where practical. Compare against keeping the current screen.

| Measure | Record for the current screen and the candidate |
|---|---|
| Task success and safety | Correct subject, intended action, resulting state, errors, unintended commitments and recovery. |
| Information available | Which required facts are simultaneously readable, which require navigation or recall, which are duplicated and which are missing. |
| Effort | Count keys and clicks separately for equivalent routes. Note device switches, pointer travel, dialogs, scrolling and time to completion where measured. |
| Readability and orientation | Lost digits, clipped or overlapping text, visible choices, legible focus and selection, contrast, preserved artwork and context on return. |
| Coverage and cost | Affected modes, languages, window sizes, shared controls, new artwork, translations, implementation and maintenance. |

Record the baseline, proposed target, observed result, tradeoffs and evidence gaps. Keep predictions distinct from measurements. A reduction in clicks cannot compensate for an incorrect recipient or an unreadable price. Choose **keep**, **revise**, **defer** or **recommend for approval** and explain why. Approval of a sketch alone does not authorize code.

For example, in a desktop editor, try switching records with unsaved changes. Trace Save, Discard and Cancel from both input devices. Check that Cancel restores the draft, selection and focus. Try a failed save. A faster record switch that silently discards edits fails the task.

## 13. Review at playing size

Use the [project review procedure](#14-opengoldbox-review). Compare the same save or fixture, ruleset, selection and content before and after. Record the player task, observed problem, proposed change and what would count as a regression.

- **Fit.** Inspect the 1920 × 1080 logical canvas. A window of another size shows the same canvas scaled, so check scaled pointer and keyboard input on a larger window and on a wide one. Check 100% and 200% text and the intermediate 25-point steps where wrapping changes. Test English, Spanish and French. Distinguish supplied game text from interface strings when checking translation.
- **Extremes.** Start with the densest legal state and widest values. Check long names, empty and full lists, and sparse states separately. Reflow groups first, then scroll the region that grows. Protect the active choice and exit.
- **Transitions.** Repeat a command, switch selection, hit a limit, cancel and return. Check pointer and keyboard paths separately. Watch for moving targets, hidden focus and stale details.
- **Comprehension.** Ask a reviewer to identify the actor, target, cost and expected result from the screen alone. Record any plausible wrong reading. If the explanation supplies a fact missing from the screen, revise the screen.

A static illustration can establish proximity and hierarchy. Verify input, scrolling, text scaling and actual rules outcomes in a running build before accepting an implementation.
## 14. OpenGoldBox review

1. **Identify the ruleset and the task.** Check the relevant campaign, [Original rules](CAMPAIGN-GUIDE.md#docs-original-rules), [training services](RECOVERY-GUIDE.md#docs-training-hall) and actual handlers. A New Phlan SRD skill lesson, Original class advancement and Buck Rogers career advancement are different decisions. Keep leader, selected character, acting character and transaction recipient distinct.
2. **Compare equivalent states.** Record revision, save or fixture, rules, party, art, event, selection, client size, language, text scaling and input path. Match these across versions. A test scene may use a different surrounding layout. A generated concept can convey appearance but cannot prove text fit or input behavior.
3. **Stress the layout.** Follow the [display baseline](PROJECT-REFERENCE.md#docs-tech-display-baseline) and [localization guidance](PROJECT-REFERENCE.md#docs-localization). Inspect the reference canvas at 100% and 200% text, then check scaled input at larger and wide window sizes. Check English, Spanish and French, intermediate wrap points, empty and full lists, long names and the largest relevant party. For a developer tool use its own supported sizes and data.
4. **Check the interaction.** Trace entry focus, selection, commitment, cancellation and return with each supported device. Verify enabled, disabled, hovered, pressed, selected and keyboard focus states. Inspect actual renders. A test that emits a button signal can bypass an unreachable control. See [Godot checks](../.agents/skills/opengoldbox-ui/references/godot.md) and the [theme guide](PROJECT-REFERENCE.md#docs-ui_godot_themes).
5. **Compare colors across screens.** Follow the [color consistency review](#9-color-scheme-and-consistency) and record any intentional differences.
6. **Check tooltips against the current screen.** Hover with sparse and crowded content. Check that each line adds information and that details hidden by clipping or an ellipsis are still available.

### 14.1 Worked evaluation · Slums encounter

At revision `89d224fde`, the [campaign screen audit](../tests/ui_audit.gd) used a six-member SRD test save at (0, 1) in the Slums. One step south triggered a short hobgoblin passage. At 1120 × 800 with Spanish controls the same English passage fit at 100% text. At 200% only its opening three words were visible before scrolling. Removing the repeated district heading in a concept still left the first sentence incomplete. The concept also differed in resolution from the capture.

**Verdict — revise.** Counting a reclaimed line overstated the benefit. A more useful proposed test for this particular passage is whether the whole message and Continue fit together at 200% without reducing type. Then check the next list of responses, a named speaker, a concealed map and the ordinary walking view. Long narratives can still require scrolling. The proposed improvement remains unverified.

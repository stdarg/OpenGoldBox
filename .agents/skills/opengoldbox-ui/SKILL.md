---
name: opengoldbox-ui
description: Design, critique, implement, or visually verify OpenGoldBox Godot interfaces. Use for screen mockups, dialogs, menus, selectable rows, themes, responsive layout, keyboard navigation, localization fit, and UI regressions in the game, demos, or Godot developer tools.
---

# OpenGoldBox UI

**Required reading for every UI task.** Read the [OpenGoldBox UI style guide](../../../docs/UI-STYLE-GUIDE.md) in the active checkout before starting. Once you establish the task and information needs, apply the relevant patterns and check the result against the guide’s anti-patterns.

**Gameplay correctness → Decision support → Readability → Visual quality.**
Reject a gain that compromises a higher priority. An unreadable fact cannot support a decision.

Work from the active checkout. Follow [contributor guidance](../../../AGENTS.md), the screen requirements, approved decisions and applicable [SRD workflow](../../../docs/PROJECT-REFERENCE.md#docs-srd-workflow). Keep private materials local and use approved art.

## Respect the requested stage

- **Question or audit** — Answer or report findings only. Separate visible evidence, assumptions and recommendations.
- **Design for review** — Give a written proposal and labeled static sketch with realistic content, reflow notes and interaction details. For the game, show 1920 × 1080 and describe the compact view. Stop for comments. No scripts, prototypes, launchers or project edits.
- **Construction or repair** — Require explicit implementation authorization. Review new designs first. Restore specified behavior from its approved reference. Read [Godot construction and verification](references/godot.md) before editing or testing.

Reuse decisions within their approved scope. Before choosing unresolved layout or control behavior, ask visible numbered questions, keeping the numbers increasing across the session; never restart at 1. Give a recommendation and tradeoff, retain stable decision ledger IDs and wait for answers.

## Derive the design in order

Use the [screen worksheet](../../../docs/UI-STYLE-GUIDE.md#3-screen-worksheet). Complete the first two stages before using any layout as a reference. If a screenshot is already in view, set its contents aside. Keep the rationale brief and inspectable.

### 1. Establish the task

State the player's or operator's objective and decision in one sentence without naming widgets. Identify the campaign, ruleset, actor and state. Trace legal actions through their handlers, including shortcuts, implicit actions, cancellation and return. Check each action’s target, cost, result and what it replaces or preserves.

Verify gameplay claims against the rules source and current implementation. For [Original rules](../../../docs/CAMPAIGN-GUIDE.md#docs-original-rules), compare the title’s source under `~/GoldBox/original_src` with OpenGoldBox and check approved differences. Flag discrepancies. Omit unverified effects from mockups.

### 2. Establish information requirements

For each decision, record the facts needed together and the specific choice, error check or feedback lost if each fact disappears. Distinguish what must be visible now, what can wait and what serves no current purpose. Test whether two valid cases differing in that fact could reasonably change the decision. Include orientation, monitoring and recovery where needed.

Separate relevance from causation. A reroll may replace an independent result. Decide whether losing it matters to this choice. Trace each claimed effect to its inputs, vary one input at a time and distinguish modifiers, totals and thresholds. For example, a Pool of Radiance dwarf's Fighter limit stays at 7 from Strength 15 to 16 and rises to 8 at 17.

### 3. Compare and design

Now compare the current screen with those requirements. Look for missing facts. Apply the same removal test to inherited fields, repeated labels and new additions. Omit anything justified only by its prior presence, available space or symmetry. If the screen reveals a missed action, revisit the requirements. Report the main inclusion or omission and its tradeoff.

Use tooltips to disclose information the player cannot already see. Compare their text with the rendered screen in the same state, including clipped or shortened values. Apply the [tooltip review check](../../../docs/UI-STYLE-GUIDE.md#14-opengoldbox-review).

Verify sample numbers and relationships implied by grouping. Connect a bonus to its source, signed contribution and affected value. Label hypothetical comparisons. Only call rolls consecutive when the session history confirms it.

**Design for the most demanding valid states first.** Identify the most facts needed together, the widest values and the longest labels. Verify which combinations can actually occur. Check separate cases when the extremes cannot coexist.

In Pool of Radiance under Original rules, a human thief with Dexterity 18 gets bonuses to five thief skills. At 16 only Open Locks gets a bonus. At 15 none do. Plan for all five, then check the simpler rolls. A dwarf’s starting Dexterity is capped at 17.

## Challenge the proposal

Compare dense, typical and sparse states, including empty states where possible. Walk transitions such as rerolls. Can the player compare values in place and repeat an action without chasing a moving button? Keep labels, columns, actions and focus stable when their purpose stays the same. Check that simpler states still look balanced, without empty panels or oversized content.

Look for a plausible wrong reading. Try a case where the input changes but the result stays fixed. Compare against a matched baseline for lost information, misleading emphasis, clutter, clipping and extra work. Trace mouse and keyboard separately through focus, scrolling, selection, confirmation, cancellation and return. Apply the [display and interaction checks](../../../docs/UI-STYLE-GUIDE.md#14-opengoldbox-review), including long translations and 200% text at 1120 × 800.

**Verify the outcome.** Hide the explanation. Read the actual screen or sketch at playing size. State the answer the player needs and point to the visible evidence for each part. Can they tell what changed, why, and what the next action does? If the answer depends on the designer’s explanation, revise or withhold the proposal. For implementation, verify fit with matched renders and behavior with direct input. Report which states were checked and any remaining gaps.

## Judge the composition

Check the focal point, grouping and path to the next action. Preserve the game’s visual language. Give comparable facts consistent type size, weight, alignment and spacing across groups. Reserve emphasis for what matters most to the decision. A longer calculation may need more room without deserving a larger font.

- **Summary** — Align scores in a readable column. Dim button shapes make read-only values look disabled.
- **Wizard** — Emphasize the current choice. Keep Back and Next predictable and reset away from routine navigation.
- **List and details** — Keep the selection visible and identify the item beside its effect and price.

Make controls recognizable at rest with boundaries, contrast and padding. Distinguish focus from selection without relying on color. Explain unavailable actions without requiring hover.

[Compare with keeping the current screen](../../../docs/UI-STYLE-GUIDE.md#12-evaluate-a-change). Name what works, the most consequential failure, the smallest useful correction and a concrete test. Keep the current design when no gain is evident.

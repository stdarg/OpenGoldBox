# Godot construction and verification

Read the relevant sections on [architecture](../../../../docs/PROJECT-REFERENCE.md#docs-tech), [display](../../../../docs/PROJECT-REFERENCE.md#docs-tech-display-baseline), [Godot themes](../../../../docs/PROJECT-REFERENCE.md#docs-ui_godot_themes) and the [native boundary](../../../../docs/PROJECT-REFERENCE.md#docs-cpp_antipatterns-godot-boundary). Resolve project paths from the active worktree. Inspect the affected scene, its attached scripts, native callers, localization, and the test that exercises the interaction.

## Find the owner

- The playable game uses `src/OpenGoldBox/godot/project.godot` and `themes/opengold.tres` relative to that project. Review scenes under `demos/godot` have their own theme. Trace the launcher's actual project and scene, since some demos open game scenes. For a developer tool, check its own project, build command and launch conventions.
- Inspect the active scene's container hierarchy, minimum sizes, expand flags, stretch ratios, margins and inherited variations. Check runtime scripts and layout resources before changing an offset. Preserve unrelated legacy layout. Reuse `scenes/control_templates/` for repeated rows and the screen's existing panel scenes for overlays. Preserve signal connections, paths, focus neighbors and scene ownership when moving nodes. Keep `unique_name_in_owner` for controls accessed by `%Name`.
- Choose shared variations by role. Examples include `DialogSurface`, `LabelGoldText27`, `VBoxContainerGap8` and `SelectedMemberRow`. Use `OpenGoldPalette` and `OpenGoldMetrics` for custom drawing. Check the consumers of a shared change. For a distinct role add a narrowly scoped theme variation inheriting the appropriate base. Avoid local overrides that mask future theme changes.
- Keep responsive geometry in Godot. Check `scenes/display_layout.gd` for text scaling, `scenes/large_text_form.gd` for scrolling and `scenes/rule_box.gd` for aspect or bounded proportions when ordinary containers are insufficient. Preserve noncombat art proportions. Keep tactical zoom independent of text and party size. Let long command rows and party lists scroll.
- Keep presentation data and native handlers in the existing C++20 GDExtension boundary. Use the project's guarded handlers, RAII helpers in `src/OpenGoldBox/godot_nodes.h` for detached nodes and `godot::Ref<T>` for resources. Parent-owned nodes are borrowed. Core owns transactions and orchestration. Rules modules decide legality and outcomes. Render those results and reasons directly.
- Follow the [localization guide](../../../../docs/PROJECT-REFERENCE.md#docs-localization) for player-facing strings. Translate whole messages with named values, keep identifiers stable, and check English, Spanish and French. A translated label must still fit after runtime refresh.

**Example — exploration choices.** Trace `scenes/rolf_tour.tscn` from DialogueBounds through Choices and Continue, then inspect `scenes/tour_dialogue_box.gd` and `tests/tour_layout_scene_tests.gd`. A menu places its list beside Continue, while a shop puts the list above the actions. A correction to one state should preserve the other. Check both with the same window and text settings.

## Verify the result

Capture a baseline before authorized changes when comparison is useful. Finish edits before building. Rebuild affected native targets before testing, and restart Godot to reload scenes and themes. Follow the checkout's build and delivery rules. Use current test registrations in `src/OpenGoldBox/CMakeLists.txt` and the configured build tree, which may differ by machine.

From the repository root with `build_dir` set to the actual configured game build, first list tests. Select the affected cases, adding screen-specific behavior checks. These Bash examples cover exploration layout and the game audit. Use the equivalent commands in the contributor's shell.

```bash
ctest --test-dir "${build_dir:?}" -N -R '^opengold_godot_.*(layout|ui_audit)'
ctest --test-dir "${build_dir:?}" --output-on-failure --no-tests=error -R '^opengold_godot_(tour_layout|ui_audit)$'
```

- Check `tests/ui_audit.gd` for exactly which screens and states run. It exercises 1120 × 800, 1600 × 1000 and 1920 × 1080 in English, Spanish and French plus Spanish at 200% in the smallest window. Its game picker check follows Tab to Back and activates it. Verify changed controls separately. Check intermediate text settings when a wrap threshold is relevant.
- For installed-data routes, check `$HOME/GoldBox/game_files`, set `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"` in the test environment and inspect per-test overrides and fixture requirements. Some tests clear data paths. Check the separate Slums audit for campaign coverage. Report omitted states.
- For rendered comparisons use `tools/ui_snapshots.py` with a window and current build fixtures. Choose fresh, simple, claim-specific names for `before` and `after`. Verify neither name nor the combined comparison directory exists under `user-data/ui-snapshots/` because the tool deletes matching output directories. Record each with the session board, keep captures local, and never commit them. Run the captures on either side of the change, using the same fixtures and game data.

```bash
python3 tools/ui_snapshots.py capture "${before:?}" --build "${build_dir:?}"
# After the change and any required rebuild
python3 tools/ui_snapshots.py capture "${after:?}" --build "${build_dir:?}"
python3 tools/ui_snapshots.py compare "${before:?}" "${after:?}"
```

Inspect the actual rendered images at display size as well as differences. Check clipping, unwanted overlaps, spacing, contrast, readable text, visible focus, and preserved artwork. If the audit omits a state, navigate to it in an isolated test session and capture it directly. Exercise keyboard and pointer behavior including empty, disabled, longest-content and return paths where relevant. Report the tested revision, conditions, commands, visual evidence and any gaps separately. A successful capture alone proves neither a clean audit nor correct interaction.

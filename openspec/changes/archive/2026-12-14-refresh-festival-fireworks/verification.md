# Implementation Verification

- Change: refresh-festival-fireworks
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-14T22:39:09+08:00
- Implementation roots: /Users/watuji/MyGitDev/ball_sort_puzzle
- Verified revision: d51124a4262aea06f637955b9d3d432ba9a19018 with modified tracked files and untracked change artifacts and PNG assets

## Summary

The synchronized main specs match the verified deltas, and strict validation passed for the change and all five main specs. The prior passing CTest and render evidence remains applicable. V-001 is resolved. Manual outside-click dismissal on a physical high-DPI display remains unverified.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Repo-local planning and implementation root | 105 files in the generated [verification-state.json](verification-state.json), including both delta specs, the proposal, design, tasks, source, tests, build configuration and assets |
| Apply handoff | [implementation-notes.md](implementation-notes.md) was read separately. The snapshot script automatically excludes the handoff, verification report and verification state. |

Snapshot SHA-256 is `f25cd7dd93dd53c810c3d39817d8c02205cdae5a260280c6dd8bc07e6d66014e`. The saved baseline matched the prior report's SHA-256 `b5702e8ae55c061a68e9ed644e04192860b0dde9ea31ec12b5134bfd509cf878`. Incremental comparison identified only `openspec/specs/cosmetic-shop/spec.md` and `openspec/specs/order-delivery/spec.md` as modified. The three changed requirement blocks match the already verified deltas in full. The merge preserves the other requirements. Source, tests, assets, build configuration, and change artifacts were identical, so the prior independent executable and visual evidence was retained.

Both captures used `python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "$PWD" --output /tmp/refresh-festival-archive-synced.json`, with `/tmp/refresh-festival-archive-verified.json` as the after-check output. No extra exclusions were applied. The Git inventory excludes ignored untracked build outputs and screenshots. The script's `compare /tmp/refresh-festival-archive-synced.json /tmp/refresh-festival-archive-verified.json` returned exit 0 with `changed: false`.

## Apply Handoff Review

The handoff identifies this change and project and cites the current base commit with a dirty worktree. Its implementation map still matches current paths. Its check results predate the repair.

- Native popup and high DPI. Prior focused Cocoa tests produced a 2160 × 1480 capture for a 1080 × 740 window. A prior independent offscreen Qt key event confirmed Escape dismisses without applying changes. Manual outside-click dismissal on a physical display remains unverified.
- Six-character readability and reflection. V-001 was rechecked. Current independent renders preserve strokes and glyph openings. The lakeside test checks background pixels after delivery and replay.
- Batch persistence and undo. Prior independent level-56 evidence confirmed all eight shuffled choices and completion order survive reopening. Undo removed only the last tube's configuration.

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate refresh-festival-fireworks --type change --strict --json --no-interactive` | Pass | Valid, zero issues |
| `openspec validate --specs --strict --json --no-interactive` and complete requirement-block comparison | Pass | All five main specs valid. One synchronized block in cosmetic-shop and two in order-delivery, with no remaining delta. |
| `cmake --build build -j 8` | Pass, retained | App and all test targets built |
| `QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=2 FIREWORKS_SCREENSHOTS=/tmp/refresh-festival-reverify build/tests/test_ui festivalSchedule showClearsCanvasAfterDeliveryAndReplay -silent` | Pass, retained | 6/6 including Qt setup and cleanup. Includes lakeside purchase, assignment, delivery and replay of the six-character phrase and inspection of the `letter-lake.png` capture. |
| `ctest --test-dir build --output-on-failure` | Pass, retained | `core_rules`, `progress_save` and `ui_walkthrough`, 3/3 in 103.87 s |
| Independent Qt render probe | Pass, retained | Rendered both lettering styles from an eight-shot seed-42 arrangement at 606 × 590. Compared winding and odd-even glyph masks, and inspected burst and reflection frames at ages 320, 700 and 1220 ms. |
| `git diff --check` | Pass | No whitespace issues |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| 六类夏祭商品 / 分类与换装 | `ShopPage::buildUi` mounts sales cards by two per tab. `purchaseSaveFailureRetriesOnce` checks all six category counts and retention of the text tab and scroll position. Core equipment tests and the flower-letter purchase probe confirm same-category replacement, retained ownership, coexistence, and equip/unequip behavior. | Pass |
| 六类夏祭商品 / 工作台新品 | Qt resource declarations in `CMakeLists.txt`, `MainWindow::applyLoadout`, and `SortingBoardWidget::paintEvent` wire the three packaged PNGs to the board. Inspected the unoccupied festival imagery and the minimum-window 2× capture. `tenTubeEightColorShowAndShapeControls` checks the eight ball colors and tube centers. Legal targets retain the existing overlay above the background. | Pass |
| 六类夏祭商品 / 演出新品 | `festivalSchedule` and the captured festival frame show the mountain, torii and stall-light backdrop with sakura. `buildTargets` and `paintBurst` supply the five-lobed burst, falling petals and flower-letter particles. The current independent render confirms intact flower-letter strokes and visible petals. | Pass |
| 六类夏祭商品 / 两份定制 | `customTextValidationAndCrossRunUse`, `upgradeFestival`, and the prior independent flower-letter purchase probe cover valid and invalid input, confirmation/cancel, immutable separate phrases and restart. `MainWindow::applyLoadout` and `SortingPage::openPalette` put the equipped text SKU first among text choices while the equipped Shape SKU determines the normal default. Previews use the verified shared glyph path. | Pass |
| 六类夏祭商品 / 旧档升级 | `upgradeFestival` loads a v3 fixture with the legacy star alias, balance, original phrase, equipment and a live run. It forces an initial backup failure, verifies the old state remains intact, then verifies backup creation and v4 reload after retry. Earlier-format migration tests also pass. | Pass |
| 逐筒编排与重看 / 成品上方直接预选形状, 更换装备后继续分拣 | `sixTubeShapeSelectorsKeepBoardGeometry` and `tenTubeEightColorShowAndShapeControls` check layout and opening from the firework. `perTubeShapesAreUsedByTheShow` exercises default versus override. The palette generates one entry per available SKU and marks the badge's effective shape selected. | Pass |
| 逐筒编排与重看 / 混合燃放, 燃放结束后消散 | `perTubeShapesAreUsedByTheShow` covers circle, star, text, order and replay. `showClearsCanvasAfterDeliveryAndReplay` compares post-show pixels with independently drawn backgrounds for night sky and lake, including a flower letter, and verifies replay balance. Prior independent evidence confirmed cleanup after eight mixed shots. | Pass |
| 逐筒编排与重看 / 试放与应用 | The level-56 walkthrough exercises hover and explicit selection/restore. `SortingPage::openPalette` passes the current tube color into the shared painter and changes the session only on selection. Escape closed the popup without editing in the independent probe. | Pass |
| 逐筒编排与重看 / 批量配置 | `tenTubeEightColorShowAndShapeControls` checks application to all eight and the shuffle choice domain. The independent reopen/undo probe confirmed all records and order survive, and undo prunes one record. | Pass |
| 随机重叠燃放 / 普通烟花连续绽放 | `festivalSchedule` verifies varied overlapping lifetimes across eight shots. `planShow` applies regular, paired and finale intervals and selects staggered positions for active shots. `fireworksGeometryStaysInBounds` checks sampled positions across canvas sizes. `FireworksWidget::tick` and `paintEvent` use the same launch schedule and duration. | Pass |
| 随机重叠燃放 / 文字与重看 | `festivalSchedule` checks text-adjacent spacing. Replay uses the original arrangement and the tests confirm no additional payment. At shot ages 320, 700 and 1220 ms the independent renders show intact six-character glyphs. The lettering fill stays fully opaque between those endpoints. The lakeside delivery and replay regression verifies both burst and reflection. | Pass |

The proposal's unchanged sorting, challenge, progression and reward rules are exercised by the broader core and UI suites. The README describes the new UI and testing workflow. Visual checks used bundled PNGs through Qt resources and a seeded schedule, with no network dependency.

## Findings

### V-001: Overlapping glyph outlines erase strokes during text fireworks

- Category: implementation
- Severity: medium
- Requirement: `随机重叠燃放 / 文字与重看` requires at least 900 ms of clearly readable text. The shared renderer also drives previews and the flower-letter effect.
- Repair status: verified-resolved
- Repair notes: src/ui/FireworksPainter.cpp uses Qt::WindingFill for the shared glyph path. tests/test_ui.cpp adds a lakeside purchase and assignment of 夏夜烟花寄语, compares burst and reflection renders against winding fill at 320, 700 and 1220 ms for delivery and replay, and checks both final backgrounds. The new case failed before repair. `cmake --build build -j 8` succeeded. `QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=2 FIREWORKS_SCREENSHOTS=/tmp/fireworks-check build/tests/test_ui festivalSchedule -silent` passed 3/3 and inspection of letter-lake.png showed intact strokes, openings, petals and reflection. `QT_QPA_PLATFORM=offscreen build/tests/test_ui showClearsCanvasAfterDeliveryAndReplay -silent` passed 5/5.
- Reverification notes: `src/ui/FireworksPainter.cpp:41` sets winding fill on the shared path. The independent 606 × 590 render recovered the 521 festival and 533 lakeside flower-letter stroke-mask pixels previously lost to odd-even fill. The six-character original style recovered 507 and 502 pixels under the same conditions. Frames retained intentional openings, petals and clear strokes across the sampled 900 ms interval. The focused run exercised the new `showClearsCanvasAfterDeliveryAndReplay:letter` row at `tests/test_ui.cpp:1888`. The test compares the burst and reflection at the three sampled ages on both playbacks and compares each post-show canvas with the lake background.

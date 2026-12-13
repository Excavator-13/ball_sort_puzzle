# Implementation Verification

- Change: `complete-fireworks-workbench`
- Schema: `spec-driven`
- Verdict: PASS
- Verified at: 2026-12-13T18:09:29+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `f74b25cf7b04d8f6cfbb972d3c75d87bc358eeba` with a dirty worktree, including uncommitted implementation and test files

## Summary

Strict OpenSpec validation, a clean Release build, and all three CTest suites passed. Independent evidence resolves V-001 through V-005 and covers all 21 delta scenarios. No actionable findings remain.

The independent three-level walkthrough and mixed show used Qt offscreen. Native Cocoa interaction and first-time human timing remain unverified. Reference-route timings establish mechanical headroom for the documented limits. The environment was macOS 27.2.1 on Apple Silicon with Qt 6.12.1 and CMake 4.4.4.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Shared planning and implementation root | Repo-local OpenSpec root. The 73-file inventory includes the current contents of tracked and unignored untracked files. |
| Change artifacts | `proposal.md`, `design.md`, `tasks.md`, all three delta specs, and the baseline specs in `openspec/specs/`. OpenSpec reported 10 of 10 checked tasks. |
| Implementation and checks | `src/`, `tests/`, CMake manifests, README, and relevant configuration in the same snapshot. |

Incremental re-verification started from the prior state, whose SHA-256 `a56863573a15a2357944fc3e59894a4ea71195fd5ef94434c6b482c44a91ad81` matched the report. The comparison identified 12 modified implementation and test files across progress, persistence, painting, navigation, and UI. Planning and dependencies were identical. Rechecked all five findings and reran the full suites because the repairs affect shared save and navigation paths. Reused the prior exact-boundary clock probe and real-time timer observation for the unchanged clock, rules, and timer display logic. Reused the prior visual frame observations for the unchanged paint paths, with fresh rendering and pixel tests passing. The script reported SHA-256 `4042f3cbe4cfd7ed527b37124246baadc0974ca2fff32aefa199da4f1f352eb4` for the updated `verification-state.json`.

```sh
python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "$PWD" --output /private/tmp/fireworks-reverify-before-1213.json
python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py compare openspec/changes/complete-fireworks-workbench/verification-state.json /private/tmp/fireworks-reverify-before-1213.json
python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "$PWD" --output /private/tmp/fireworks-reverify-after-1213.json
python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py compare /private/tmp/fireworks-reverify-before-1213.json /private/tmp/fireworks-reverify-after-1213.json
```

The saved-state comparison returned exit 1 for the identified modifications. The before/after comparison returned exit 0 with zero changed paths. Git ignore rules excluded local build products, caches, and logs. The script excludes `.git` and the handoff, report, and state files. No additional exclusion globs were used. The independent build, probes, and images used `/private/tmp`.

## Apply Handoff Review

`implementation-notes.md` identifies the selected change, project, and current HEAD. The handoff predates the repairs and its descriptions of text validation, progress persistence, backup handling, and transaction navigation are partly stale. The repair notes below preserve the separate repair handoff. Dispositions use current inspection and independent evidence.

| Reminder | Disposition |
| --- | --- |
| Automated calibration and README numbers | Confirmed route and limit mappings. This run measured 133, 466, 793, and 868 ms for 30, 60, 90, and 120 s respectively. README values are the earlier run's measurements. Human timing remains unverified. |
| Heuristic pixel assertions | Widget checks passed. Prior independent captures 17, 18, and 24 showed the grain, wrapper, main color bands, and their reversion. Capture 25 showed the star and its lake reflection. |
| Real-time timer refresh | The prior independent offscreen probe observed `计时 0 / 90 秒` advance to `计时 2 / 90 秒` after 1.45 s of event-loop time. The timer interval in `SortingPage.cpp:108` is 200 ms. Exact refresh latency was outside the probe. |
| Settlement balance snapshot | `showResult` sets the delivery-time balance and shop uses the live `progress_` balance. The settlement return path retains its page and result. This matches the original-page-state requirement. |
| Unequipped purchased shapes | Confirmed in `SortingPage.cpp:742` and `MainWindow.cpp:342`. Ownership enables explicit shape selection. Star equipment controls the default. The mixed-show probe selected an owned unequipped star and an owned unequipped text. |
| Order challenge on both level 3 order types | Confirmed by core configuration and the widget tests. The preference order preselects the challenge and the shared board supports independent selection. |
| Manual v1 rollback | Byte-for-byte backup, preservation on obstruction, and retry passed. See resolved V-004. |
| Automatic-save frequency and shared directory | Event connections in `SortingPage.cpp` and `MainWindow.cpp` confirm the synchronous full-save behavior. Verification used isolated save files. Concurrent application instances sharing a save directory were outside the single-run scope. |
| Closing with pending transactions | `MainWindow.cpp:599` skips autosave when a purchase, equip, or delivery awaits retry. Forced-failure tests confirmed the previous committed file stays intact. The focused test and a fresh probe confirmed that pending delivery survives navigation attempts. See resolved V-001. |
| Unused `Theme::paintBurst` | Confirmed by call-site search. `FireworksWidget` and reflection use the separate overload from `FireworksPainter`. |
| Displayability and font coverage | The handoff's outline coverage limitation is stale. Offscreen checks confirmed the purchase gate rejects blank outlines and missing glyphs, and visible text still produces an outline. See resolved V-003. |
| Minimum-size shop layout | The offscreen window opened at 1080 × 740. The content and viewport both measured 1016 px wide with horizontal range 0. The vertical scroll range was 74 px. Native Cocoa layout remains unverified. |

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate complete-fireworks-workbench --type change --strict --json --no-interactive` | Pass | One valid change, zero issues. |
| `cmake -S . -B /private/tmp/fireworks-reverify-build-1213 -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt -DCMAKE_BUILD_TYPE=Release` and `cmake --build /private/tmp/fireworks-reverify-build-1213 -j 8` | Pass | Built the app and all three test executables from a fresh build directory. |
| `/private/tmp/fireworks-reverify-build-1213/tests/test_persistence failedLegacyBackupPreservesOriginalUntilRetry legacyV1IsBackedUpBeforeV2Save legacyV1IsMigrated earlierV2SaveDoesNotAssumeFinalLevelCompleted saveAndLoadRoundTrip` | Pass | Five focused persistence cases. |
| `QT_QPA_PLATFORM=offscreen /private/tmp/fireworks-reverify-build-1213/tests/test_ui deliverySaveFailureRetriesOnce walksThroughAllThreeLevels customTextValidationAndCrossRunUse switchOrderNeedsConfirmation` | Pass | Four focused widget cases. |
| `ctest --test-dir /private/tmp/fireworks-reverify-build-1213 --output-on-failure` | Pass | 3 of 3 suites in 53.24 s, with Qt totals of 37 core, 15 persistence, and 27 UI passes including fixtures. |
| `git diff --check` | Pass | No whitespace errors in tracked changes. |
| Prior independent core probe with both challenges enabled | Pass, reused | At 120,000 ms and 120,001 ms, the ordered route paid 50 and 40, and the conflicting route paid 40 and 30. See `Board.cpp:352` and `Board.cpp:390`. |
| Fresh independent offscreen widget probe | Pass | Injected both navigation signals during the first level 3 delivery failure. Retry committed a single 40-unit payout, completion, and run removal. Confirmed immediate history status, a four-shot mixed lakeside arrangement with a rendered outline, blank and missing-glyph validation, and no horizontal shop overflow at 1080 × 740. |
| Offscreen appearance checks | Pass | Current pixel and shape assertions passed. Prior independent frame review established equipped and unequipped appearance, wrapped color bands, and a visible star reflection. The same captures regenerate through `ui_walkthrough`. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| `ball-sorting` 恢复局内进度 / 撤销刚做成的烟花 | `Board.cpp` restores the prior `BoardState`. `undoRestoresBoardAndCompletion` checks the restored tubes and completion order. | Pass |
| `ball-sorting` 恢复局内进度 / 重开或撤销空历史 | `undoWithEmptyHistoryDoesNothing`, `restartRestoresInitialAndKeepsOrderType`, `restartResetsClockAndUnlocksChallenges`, and `restartUnlocksChallengeSelection` cover the empty history, original board, retained challenge settings, and reopened UI controls. `Board.cpp:289` also clears per-tube shapes. | Pass |
| `ball-sorting` 恢复局内进度 / 交货前撤销 | `perTubeShapesArePrunedByUndo` and `undoingAFireworkRemovesOnlyItsShapeConfig` verify retained and deleted overrides and disabled delivery. `SortingPage.cpp:775` binds eligibility to the session. | Pass |
| `ball-sorting` 自动续玩 / 重启续玩 | `SaveStore.cpp` and `Board.cpp:463` serialize and replay moves. `resumeAfterRestartRestoresRun` exercises active-run restore and undo. The prior independent solved-run probe restores the ready phase, time, and shapes and confirms that offline time does not advance the timer. | Pass for normal exit |
| `cosmetic-shop` 查看并购买两类外观 / 首单后作一次购买选择 | `Progress.cpp:38` sets both prices to 30. `shopEconomyLampAndPersistence` verifies the first payout and lamp purchase. `progressDefaultsAndPurchases` and `allSixItemsCanBePurchasedEquippedAndRemoved` establish the star price and affordability. | Pass |
| `cosmetic-shop` 查看并购买两类外观 / 重复购买或余额不足 | Core purchase tests check unchanged progress. `shopEconomyLampAndPersistence` checks the visible shortfall after purchase. `ShopPage.cpp:631` sets the already-owned state. | Pass, including shop return with an existing switch confirmation (V-005). |
| `cosmetic-shop` 在后续订单应用外观 / 下一单看见灯牌 | `shopEconomyLampAndPersistence` verifies the next board and restored lamp. `equipmentChangesApplyAndRevert` checks the legal-target highlight on wood and switches all six items. `MainWindow.cpp:450` and `SortingBoardWidget.cpp` apply appearance. | Pass |
| `cosmetic-shop` 在后续订单应用外观 / 下一次交货看见星形燃放 | `shopPreviewsAreFreeAndTrialsDoNotEquip` verifies the purchase-triggered trial. `lakesideShowUsesDefaultStarAndWrappedColour` and `perTubeShapesAreUsedByTheShow` verify per-shot shapes and order. `MainWindow.cpp:335` resolves the equipped default. | Pass |
| `cosmetic-shop` 下次启动恢复局外进度 / 消费后关闭再打开 | `shopEconomyLampAndPersistence`, `resumeAfterRestartRestoresRun`, and `saveAndLoadRoundTrip` establish persisted balance, unlocks, ownership, equipment, and text. `legacyV1SaveMigratesToWorkbench` confirms legacy automatic equipment. | Pass, including protected retry on migration backup failure (V-004). |
| `cosmetic-shop` 四件新品及预览 / 三种场景换装 | `SortingBoardWidget.cpp`, `FireworksWidget.cpp`, and `FireworksPainter.cpp` implement the render changes. Equipment tests and captures 17, 18, 24, and 25 cover grain, wrapping, color readability, reversion, and reflection. `shopPreviewsAreFreeAndTrialsDoNotEquip` covers static and free dynamic previews. | Pass |
| `cosmetic-shop` 四件新品及预览 / 一次定制 | `customTextValidationAndCrossRunUse` rejected all three invisible inputs and a missing glyph while preserving balance and ownership. A valid phrase previewed, purchased, rendered, and remained reusable. | Pass, V-003 |
| `order-delivery` 从订单台接单并推进关卡 / 完成第一关后出现第二关 | `MainWindow.cpp:100` and `MainWindow.cpp:371` implement startup and next order. `startupOpensWorkbenchWithLevelOne`, `historyListsThreeFixedLevels`, and `walksThroughAllThreeLevels` check fresh start and sequential entry and unlocking. | Pass |
| `order-delivery` 从订单台接单并推进关卡 / 第三关选择订单类型 | `levelThreeOrdersShareTheSameBoard` checks identical tubes. `OrderDeskPage.cpp:217` gives the red-first/blue-last goal and preference option. `SortingPage.cpp:522` displays the goal when selected. `levelThreeDoubleChallengePaysTips` exercises preference. | Pass |
| `order-delivery` 从订单台接单并推进关卡 / 放弃未交货的订单 | `abandonNeedsConfirmation` and `switchOrderNeedsConfirmation` cover cancellation and reset. `MainWindow.cpp:412` clears the run while retaining progress. | Pass for the normal flow |
| `order-delivery` 从订单台接单并推进关卡 / 完成第三关或重玩 | `walksThroughAllThreeLevels` and `thirdLevelNeverOpensAFourth` verify sequential payouts and replay affordance. `applyDelivery` keeps the highest unlock and `openWorkbench` returns to it. Level 3 appears newly unlocked before delivery, completed after its first delivery, and completed after restart. | Pass, V-002 |
| `order-delivery` 交货时燃放并结算一次 / 完成分拣后手动交货 | `perTubeShapesAreUsedByTheShow` and mixed-show probe confirm original colors, completion order, and amount. `SettlementPage.cpp` shows breakdown and navigation. The fresh independent probe verified that level 3 completion and payout commit together on the first successful delivery. | Pass, V-002 |
| `order-delivery` 交货时燃放并结算一次 / 完成盘面后先撤销 | `undoingAFireworkRemovesOnlyItsShapeConfig` and `deliveryRequiresSolvedAndPaysOnce` verify loss of eligibility and no payout. | Pass |
| `order-delivery` 交货时燃放并结算一次 / 交货后重复操作 | `deliveryRequiresSolvedAndPaysOnce`, `perTubeShapesAreUsedByTheShow`, and `deliverySaveFailureRetriesOnce` verify one commit under repeated attempts and retry with pending history/shop requests. The direct-signal probe independently confirmed both navigation handlers preserve the pending delivery. | Pass, V-001 |
| `order-delivery` 独立挑战 / 双挑战分别判定 | `fourChallengeCombinationsPaySeparately`, `levelThreeDoubleChallengePaysTips`, and the exact-boundary probe verify independent 10-unit tips and 50/40/40/30 outcomes under both enabled. `Levels.cpp` and `Challenge.cpp` define availability and limits. | Pass |
| `order-delivery` 独立挑战 / 计时边界 | First-pick tests, `timedChallengeCountsPausesAndStops`, `timedOutKeepsBaseReward`, `completionStopsClockAndUndoResumes`, and real-time refresh probe cover the lock, pause, resume, stop, and timeout. | Pass |
| `order-delivery` 逐筒编排与重看 / 混合燃放 | Mixed-show probe verifies all three explicit shapes in one settlement and an unconfigured default. `perTubeShapesAreUsedByTheShow` verifies replay and unchanged balance. `fireworksGeometryStaysInBounds` covers three canvases, five seeds for the regular venue, adjacent staggering, and a lakeside example. `SettlementPage.cpp` reuses the complete arrangement. | Pass |
| Unchanged baseline sorting and completion-order requirements | `sameColorTargetMovesOneBall`, `invalidTargetsKeepSelection`, `legalTargetsAreListed`, `completedTubeLocksAndTracksOrder`, and `rapidMovesKeepCompletionFeedback` cover the move and transformation scenarios. `referenceLevelThreePreference`, `referenceLevelThreeNormalConflicts`, and `orderStatusRecoversAfterUndo` cover the order predicate, the nonblocking conflict, and undo. The linked UI reads that predicate in `SortingPage.cpp`. | Pass |
| Proposal, design, and tasks beyond individual scenarios | Three fixed levels and one open run are wired through `Levels.cpp`, `MainWindow.cpp`, and the save slot. The same painter drives static, trial, and settlement rendering. Task 3.4's README, automated full walkthrough, timed routes, and mixed show were checked. The backup obstruction and pending delivery navigation exercise the design's retry and migration constraints. | Pass |

## Findings

### V-001: Failed delivery remains retryable

- Category: implementation
- Severity: high
- Requirement: Retryable single-commit delivery, `design.md` and task 2.3.
- Repair status: verified-resolved
- Repair notes: `src/ui/MainWindow.cpp` and `src/ui/SortingPage.cpp` defer history and shop navigation while delivery awaits retry. The offscreen `test_ui deliverySaveFailureRetriesOnce` check in `tests/test_ui.cpp` passed. Both navigation attempts leave the solved board and retry visible. The old save retains the run, and retry commits one payout, one unlock, and clears the run.
- Reverification notes: The expanded widget test disabled history and shop, retained the solved run in memory and on disk, then committed one payout and unlock and cleared the run. The independent level 3 probe invoked both navigation signals directly and verified one payout and completion on retry.

### V-002: Level 3 completion persists

- Category: implementation
- Severity: medium
- Requirement: `order-delivery` 交货时燃放并结算一次 / 完成分拣后手动交货.
- Repair status: verified-resolved
- Repair notes: `src/core/Progress.{h,cpp}`, `src/persistence/SaveStore.cpp`, and `src/ui/OrderDeskPage.cpp` persist and display final-level completion through the delivery transaction. The offscreen `test_ui walksThroughAllThreeLevels` check passed, including the history status before delivery, after replay, and after restart. The replay earned the same reward and history had no fourth level. `test_persistence earlierV2SaveDoesNotAssumeFinalLevelCompleted legacyV1IsMigrated saveAndLoadRoundTrip` passed with coverage in `tests/test_persistence.cpp`.
- Reverification notes: The three-level walkthrough checked the unlock label, equal reward on replay, restored completion, and the three-level cap. A fresh probe verified the completed history label immediately after the first successful delivery. Persistence tests checked old v2 and v1 compatibility and the new field's round trip.

### V-003: Undisplayable custom text is rejected

- Category: implementation
- Severity: medium
- Requirement: `cosmetic-shop` 四件新品及预览 / 一次定制.
- Repair status: verified-resolved
- Repair notes: `src/core/Progress.cpp`, `src/ui/FireworksPainter.{h,cpp}`, `src/ui/ShopPage.cpp`, and `src/ui/MainWindow.cpp` reject standalone blank input and check for a usable glyph outline before confirmation and purchase. The offscreen `test_ui customTextValidationAndCrossRunUse` check in `tests/test_ui.cpp` passed for all three reported characters, a missing glyph, and the valid phrase preview, purchase, delivery outline, and cross-run use.
- Reverification notes: The widget test blocked U+2060, U+2800, U+3164, and U+FFFF before confirmation and kept the balance at 100. It confirmed purchase and a later rendered outline for `新年`. The independent probe also rejected a missing glyph appended to a valid phrase.

### V-004: Failed legacy backup preserves the original

- Category: implementation
- Severity: medium
- Requirement: The migration plan in `design.md` and task 1.3.
- Repair status: verified-resolved
- Repair notes: `src/persistence/SaveStore.{h,cpp}` propagate backup failures before the primary write. `test_persistence failedLegacyBackupPreservesOriginalUntilRetry legacyV1IsBackedUpBeforeV2Save legacyV1IsMigrated` passed. The new case in `tests/test_persistence.cpp` reproduced the dangling symlink obstruction, checked byte-identical v1 contents after failure, and verified a byte-identical backup and a readable v2 save after retry.
- Reverification notes: The persistence test reproduced the original symlink obstruction, observed a save error and byte-identical v1 contents, then removed the obstruction and verified the v1 backup bytes and readable v2 save on retry. Ordinary migration also passed.

### V-005: Shop return preserves the pending order switch

- Category: implementation
- Severity: low
- Requirement: `cosmetic-shop` 查看并购买两类外观 and the shop return behavior in `design.md`.
- Repair status: verified-resolved
- Repair notes: `src/ui/MainWindow.cpp` refreshes history progress when returning from the shop and retains the targeted switch prompt. The offscreen `test_ui switchOrderNeedsConfirmation` check in `tests/test_ui.cpp` passed. The balance reflected a purchase, cancellation preserved the existing move, and confirmation after a second shop trip opened the same targeted order.
- Reverification notes: The widget test kept the target prompt after a purchase and refreshed the displayed balance. Cancelling retained the original move. A second shop round trip preserved the same target and confirmation switched to it.

# Implementation Verification

- Change: simplify-workbench-flow
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-13T20:55:03+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `37c9ca3d2718b047f47201d3502ffe16e4a77c3b` plus dirty worktree, as recorded in the input snapshot

## Summary

All 22 scenarios in the change deltas have sufficient evidence. Incremental verification after the main spec sync confirmed that both merged specs match the verified deltas and pass strict OpenSpec validation. The fresh Release build, three CTest groups, and independent save lifecycle results from the original verification still apply.

The Qt UI checks ran offscreen on arm64 macOS. Native Cocoa appearance remains unreviewed. Default-path exclusivity was verified by source inspection and an isolated macOS bundle. No actual user-data save was used.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Implementation and planning | One shared repo root at the revision above. The snapshot covers 79 tracked or unignored files, including the current code, tests, CMake configuration, README, and OpenSpec artifacts. |
| Acceptance inputs | Read [proposal](proposal.md), [design](design.md), [tasks](tasks.md), both [order-delivery](specs/order-delivery/spec.md) and [cosmetic-shop](specs/cosmetic-shop/spec.md) deltas, and the corresponding base specs. Reviewed all ten checked tasks against current evidence. |
| Final input snapshot | [verification-state.json](verification-state.json) SHA-256 `4799a5725d0cab5cb56238d8bb5568acb98559fc091e4283126c0f550b1753b5`. Before and after captures were identical. |

Incremental verification compared the prior PASS state (SHA-256 `097f9b713f658973812be3280dc983dfc0898a01ef09a761269a4e55020f6e76`) with the current inputs. The only differences were the two synced main specs. The merge comparison confirmed that each added or modified block matches the verified deltas, the removed order requirement is absent, and the unrelated requirements and the two Purpose sections are unchanged. With the effective acceptance behavior and the code, tests, and build configuration unchanged, this round reused the original executable evidence. The original save lifecycle run linked the inspected handoff probe against fresh libraries and executed it in an isolated macOS bundle.

From the repo root, capture inputs with `python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "$PWD" --exclude 'build/**' --output "$scratch/before.json"` and repeat with `"$scratch/after.json"`. Compare with `python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py compare "$scratch/before.json" "$scratch/after.json"`. The explicit exclusion is `build/**`. The script also excludes Git-ignored untracked files, Git metadata, and workflow handoff/report/state files. All verification build outputs and generated screenshots were outside the repo.

## Apply Handoff Review

- [implementation-notes.md](implementation-notes.md) identifies the selected change, schema, project root, and current HEAD with uncommitted implementation. The mapped behavior was checked against the code, delta specs, and rerun results. The handoff records no input fingerprint for its dirty worktree.
- **Offscreen and Cocoa reminder.** Confirmed six-tube selector anchors and stable board geometry at 1080 × 740 and 1180 × 820. Reviewed the generated minimum-size selector screenshot. The settlement pixel comparison verified sky-only and lake-background final frames after both delivery and replay. Reviewed the opacity and painter path for the reflection fade. Native Cocoa appearance is outside this run's evidence.
- **Default save path reminder.** Rebuilt and linked the handoff probe into a fresh macOS bundle and exercised both rebuild paths and v1 migration. `SaveStore::load` reads only the resolved file, and backup and atomic writes use that same location. The check left the real user-data directory untouched.

## Checks

The OpenSpec commands, merge comparison, whitespace check, and input comparison ran this round. The build, Qt tests, and save lifecycle results are from the original verification.

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec status --change simplify-workbench-flow --json` and `openspec instructions apply --change simplify-workbench-flow --json` | Passed | Repo-local `spec-driven` change with all acceptance artifacts present. |
| `openspec validate simplify-workbench-flow --type change --strict --json --no-interactive` | Passed | One valid change, zero issues. |
| `openspec validate --specs --strict --json --no-interactive` and main spec comparison | Passed | Three valid main specs, zero issues. Both delta specs were applied in full, with unrelated requirements preserved. |
| `cmake -S . -B "$scratch/build" -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt -DCMAKE_BUILD_TYPE=Release` and `cmake --build "$scratch/build" -j 8` | Passed | Fresh Qt 6.12.1 Release build, including the macOS app and all tests. |
| `QT_QPA_PLATFORM=offscreen "$scratch/build/tests/test_ui" showClearsCanvasAfterDeliveryAndReplay shopPreviewsAreFreeAndTrialsDoNotEquip perTubeShapesAreUsedByTheShow sixTubeShapeSelectorsKeepBoardGeometry legacyV2HistoryResumesSavedChallenges historyReturnsToOriginalPage levelThreeConflictAndTimeoutUpdateBeforeDelivery purchaseSaveFailureRetriesOnce` | Passed | 11 scenario cases plus setup and cleanup. The offscreen plugin emitted popup capability warnings while the selector activation assertions passed. |
| `ctest --test-dir "$scratch/build" --output-on-failure` | Passed | `core_rules`, `progress_save`, and `ui_walkthrough` all passed in 75.92 s. |
| Isolated default `SaveStore` lifecycle through `MainWindow` | Passed | Using the compile and run recipe in the [apply handoff](implementation-notes.md#isolated-default-save-check), configured a separate Release build and ran `fresh`, `save`, `--clean-first` rebuild, and `resume`. Moved that isolated build aside, rebuilt at the same path, and ran `fresh`, `legacy-fixture`, and `legacy`. Verified the same-directory v1 backup byte-for-byte with `cmp` and inspected the resulting v2 progress with `jq`. |
| `git diff --check` and verification snapshot comparison | Passed | Clean whitespace check and no input drift. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| 按关卡接单并推进 · 完成第一关后出现第二关 / 从历史接第三关 | `MainWindow::startOrderInternal` and `OrderDeskPage::refresh`. `startupOpensWorkbenchWithLevelOne`, `historyListsThreeFixedLevels`, and `walksThroughAllThreeLevels` verify the fixed catalog, sequential unlocks, one card action per level, and an unchecked, editable third-level setup. | Pass |
| 按关卡接单并推进 · 续玩以旧订单类型进入的第三关 | `SaveStore` and `MainWindow::restoreRun` preserve the legacy puzzle type and stored challenge options. `legacyV2HistoryResumesSavedChallenges` uses literal v2 fixtures for both types and verifies board, moves, lock, elapsed time, undo, same-level navigation without a prompt, and settlement tips of ¥50 and ¥40. | Pass |
| 按关卡接单并推进 · 放弃未交货的订单 | `MainWindow::handleAccept` and `handleAbandon`. `switchOrderNeedsConfirmation` and `abandonNeedsConfirmation` verify cancel preserves the run, confirm switches or clears it, and restart after abandonment preserves balance and unlocks. | Pass |
| 按关卡接单并推进 · 完成第三关或重玩 / 查看历史后返回同一场结算 | `MainWindow::showHistory`, `handleNextOrder`, and `SettlementPage::hideEvent` and `replay`. `walksThroughAllThreeLevels` and `thirdLevelNeverOpensAFourth` verify replay reward parity, unchecked replay challenges, and the three-level cap. `historyReturnsToOriginalPage` verifies workbench resume and, after delivering level 1 with level 3 already open, settlement return via history and shop. It asserts retained result, ¥230 balance, replay from shot zero, all shot fields, and absence of a new saved run. | Pass |
| 判定可选的完成顺序 · 指定顺序可解 / 顺序冲突后仍可交货 / 撤销造成冲突的移动 | `SortingSession::orderChallengeStatus`, `SortingSession::deliver`, and `SortingPage::refreshOrderPanel`. `referenceLevelThreePreference`, `referenceLevelThreeNormalConflicts`, `levelThreeDoubleChallengePaysTips`, and `levelThreeConflictAndTimeoutUpdateBeforeDelivery` verify completion order, red-first and blue-last checks, immediate conflict, undo restoring pending status, and successful delivery after conflict. | Pass |
| 独立挑战 · 双挑战分别判定 / 计时边界 / 交货前查看小费 | `Board.cpp`, `Challenge.cpp`, and `SortingPage::refreshTiming` and `refreshOrderPanel`. Mock-clock tests `timedChallengeCountsPausesAndStops`, `timedOutKeepsBaseReward`, `levelThreeDoubleChallengePaysTips`, and `levelThreeConflictAndTimeoutUpdateBeforeDelivery` verify shop pause, cumulative undo time, stop and resume, shared status and per-tip labels, and no payment before delivery. `timedOutStillDeliversBaseReward`, `thirdLevelNeverOpensAFourth`, and `fourChallengeCombinationsPaySeparately` cover payouts of ¥50, ¥40 for either single success, and ¥30. `firstPickLocksChallengesAndStartsClock` and `restartUnlocksChallengeSelection` cover locking and reopening. | Pass |
| 逐筒编排与重看 · 成品上方直接预选形状 / 更换装备后继续分拣 | `SortingPage::rebuildShapeSelectors` and `SortingBoardWidget::shapeSelectorRect`. `perTubeShapesAreUsedByTheShow` checks exactly circle, star, and text when owned, star preselection, and explicit activation of the already selected star. Unequipping star changes the untouched selector to circle and preserves the override. `sixTubeShapeSelectorsKeepBoardGeometry` verifies anchors and no layout movement as controls are added and removed. `undoingAFireworkRemovesOnlyItsShapeConfig` and `resumeAfterRestartRestoresRun` verify that other overrides survive undo and reload. | Pass |
| 逐筒编排与重看 · 混合燃放 / 燃放结束后消散 | `MainWindow::buildArrangement`, `planShow`, `SettlementPage::replay`, and `FireworksWidget::paintEvent`. `perTubeShapesAreUsedByTheShow` verifies user-selected shapes, colors, order, and replay payment behavior. `customTextValidationAndCrossRunUse` verifies text paired with a default circle, and `fireworksGeometryStaysInBounds` checks a circle/star/text arrangement and adjacent position separation. Code inspection traces the same per-tube mapping for all three shapes in one show. `historyReturnsToOriginalPage` compares every replay shot field. `showClearsCanvasAfterDeliveryAndReplay` compares the canvas interior to the rendered sky or lake background in both playback modes. | Pass |
| 查看并购买两类外观 · 首单后作一次购买选择 / 重复购买或余额不足 | `Progress.cpp`, `ShopPage::refreshCard`, and `MainWindow::handlePurchase`. `shopEconomyLampAndPersistence` buys the ¥30 lamp with first-delivery income and confirms the star is then unaffordable. The catalog prices both at ¥30. `progressDefaultsAndPurchases` and the UI assertions verify duplicate and insufficient-funds guards and visible ownership or funds status. | Pass |
| 查看并购买两类外观 · 购买反馈保持商品位置 | `ShopPage` overlays and `MainWindow::attemptPurchaseSave`. `purchaseSaveFailureRetriesOnce` compares six card rectangles and scrollbar position through confirmation, failed write, failed retry, and committed retry, with a single debit and equipment update. | Pass |
| 下次启动恢复局外进度 · 消费后关闭再打开 | `SaveStore`, `MainWindow::loadAndStart`, and `applyLoadout`. `saveAndLoadRoundTrip`, `shopEconomyLampAndPersistence`, and `legacyV1SaveMigratesToWorkbench` verify restored progress, ownership, equipment, custom text, and v1 default equipment. The isolated bundle verified the application default path used for the same load code. | Pass |
| 下次启动恢复局外进度 · 仅重编译或清空构建目录 / 旧版存档的默认位置 | `SaveStore::defaultFilePath`, `load`, and `backupLegacyIfNeeded`. The isolated build kept its move and undo history after recompilation, started fresh after directory replacement, and backed up the colocated v1 data on first v2 write. `defaultPathIsBesideExecutable` covers a non-bundle executable and code inspection confirms no user-data lookup or fallback. | Pass |
| Proposal, design and tasks · Adjacent behavior and demo | `shopPreviewsAreFreeAndTrialsDoNotEquip` confirms both preview cards return to their static samples after trials with no debit. `deliverySaveFailureRetriesOnce` confirms once-only settlement. Reviewed the README demo against the current buttons, reference routes, shape menu, rewards, and replay workflow. | Pass |

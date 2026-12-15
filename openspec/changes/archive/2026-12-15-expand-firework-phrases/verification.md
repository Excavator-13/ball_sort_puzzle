# Implementation Verification

- Change: expand-firework-phrases
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-15T13:32:49+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `4cab804cefc35b73678b831713047cf6edbee23c` with uncommitted implementation, tests, README, and task changes

## Summary

Strict validation passed for the change and all five main specs. The two synced main specs match the verified delta requirements and preserve the existing purposes and other requirements. The prior independent build, three CTest suites, both repair checks, and native macOS appearance and Simplified Pinyin checks remain applicable.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Implementation and planning root | The same repository serves both roles. The inventory covers 73 tracked or non-ignored files, including production code, tests, CMake and CI configuration, assets, README, canonical specs, and the active change artifacts. |
| [verification-state.json](verification-state.json) | SHA-256 `622541803e8d59877a697162d829050b99638523289225bbbee8d567c26d00a6` captures the active change immediately before archive. The script reported identical inventories before and after the post-sync verification checks. |
| Execution environment | macOS arm64 and Qt 6.12.1 Release build. Qt offscreen for CTest and Cocoa for desktop appearance and IME. |

Incremental verification started from saved SHA-256 `aea273bb631f9b0634c8b312bdb5f297bd31c1ff3d2d19f1c330a7555ecb6277`, which matched the prior PASS report. The comparison found exactly two changed inputs, `openspec/specs/cosmetic-shop/spec.md` and `openspec/specs/order-delivery/spec.md`. The synchronized requirements and scenarios were checked against the active change deltas and the original main specs. The implementation, tests, configuration, proposal, design, tasks, and delta specs were identical. The prior independent executable and native desktop evidence is reused in full because the merge carries the already verified behavior into the main specs.

```sh
snapshot=.agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py
firework_verification_dir=/tmp/firework-archive.ge9ZZmZA
python3 "$snapshot" capture --root "$PWD" --exclude 'build' --exclude 'build/*' --exclude 'openspec/changes/archive/*' --output "$firework_verification_dir/post-sync.json"
python3 "$snapshot" compare openspec/changes/expand-firework-phrases/verification-state.json "$firework_verification_dir/post-sync.json"
python3 "$snapshot" capture --root "$PWD" --exclude 'build' --exclude 'build/*' --exclude 'openspec/changes/archive/*' --output "$firework_verification_dir/post-verify.json"
python3 "$snapshot" compare "$firework_verification_dir/post-sync.json" "$firework_verification_dir/post-verify.json"
```

Exclusions cover generated build outputs and historical archive files. The script also excludes Git metadata and workflow handoff, report, and state files. The saved state was compared to the before capture before replacing it with the after capture.

## Apply Handoff Review

[Implementation notes](implementation-notes.md) identify the correct change, repo, and HEAD. They predate the repairs. Their description of shop message handling is superseded by separate ordinary feedback and retry rows, and the updated save parser handles malformed text fields on text tubes. The repair notes under V-001 and V-002 record the handoff for those changes.

| Reminder | Disposition |
| --- | --- |
| Chinese input method candidate window | Confirmed in a native Qt window at the shop's text tab. The user typed with macOS Simplified Pinyin in both inputs and observed an unobstructed candidate list in each. The probe recorded two preedits and one commit per field with no application tooltip. |
| Light and dark system appearance | Confirmed with Cocoa effective appearance set to Aqua and then Dark Aqua for the native app window. Each mode kept all six tabs dark, including hover and selected states. The captures show light labels and a visible selected underline. |
| Random style and phrase selection | Confirmed through code inspection of the separate uniform bounded draws in `SortingPage::openPalette` and UI assertions that random results use eligible shapes and same-style phrases. The check did not sample statistical frequencies. |
| Synthetic v4 fixture | Confirmed both old phrases, original assets and run, and byte-for-byte backup through `version4PhrasesAndRunMigrateWithBackup`. No user v4 save was used. |
| Owned text style with an empty collection | Prior independent UI probe still applies. Its one style button opens the empty-collection label. The shuffle filters the style out before drawing, and the observed shuffle produced no empty-style selections. |
| Screenshot output and dirty revision | Confirmed `FIREWORKS_SCREENSHOTS` is set in CTest. Inspected screenshots from this run. The snapshot fingerprints the dirty files used for verification. |

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate expand-firework-phrases --type change --strict --json --no-interactive` | Passed | One valid change and zero issues. |
| `openspec validate --specs --strict --json --no-interactive` | Passed | All five main specs valid. |
| Compare both synced main specs with the deltas and original main specs | Passed | All five modified and two added requirements match the deltas. No existing scenarios were dropped. Both purposes and all six unrelated requirements are intact. |

### Reused executable and desktop checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `cmake --build build -j 4` | Passed | App and all three test executables built. |
| `build/tests/test_persistence invalidRunTextReferenceOnlyResetsThatTube version4PhrasesAndRunMigrateWithBackup textPhraseSaveFailureRetriesOnce` | Passed | Both reference cases, v4 migration and backup, and retry passed. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui shopDraftErrorDuringRetry shopTransientErrorsAndPrompts purchaseSaveFailureRetriesOnce textDraftsCollectionsAndRetry sixCategoryTabsStayDarkInBothThemes generatedRunRestoresAfterRestart` | Passed | Nine QtTest entries passed, including both draft-error cases. |
| `ctest --test-dir build --output-on-failure` | Passed | Three suites in 129.16 s. QtTest reported 44 core, 26 persistence, and 54 UI entries passed. See `build/Testing/Temporary/LastTest.log`. |
| Native macOS shop tab rendering | Passed | In the Cocoa Qt window, changed native effective appearance to Aqua and Dark Aqua, cycled selected and hovered tabs, and inspected both captures. The window used native appearance settings without switching the system-wide preference. |
| Native macOS Simplified Pinyin | Passed | Opened the shop text category with a temporary save. The first probe selected Pinyin but injected events produced no composition. In the hands-on check the user saw both candidate lists unobstructed, and Qt recorded two preedits and one commit per field with no tooltip. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| Cosmetic shop · 查看并购买两类外观 · 首单后作一次购买选择, 重复购买或余额不足 | `Progress::evaluatePurchase` and `MainWindow::showShop`. `progressDefaultsAndPurchases`, `customTextCollectionsChargePerPhrase`, and `shopEconomyLampAndPersistence` establish first payout, single non-text purchase, insufficient balance, and ownership and price feedback. Workbench and settlement return routes and balance handling were traced in `MainWindow`. | Passed |
| Cosmetic shop · 查看并购买两类外观 · 购买反馈保持商品位置 | `ShopPage` places the confirmation and message overlays outside the grid. `purchaseSaveFailureRetriesOnce` and `textDraftsCollectionsAndRetry` check layout and progress across confirmation, failure, retry, and success. | Passed |
| Cosmetic shop · 四件新品及预览 · 三种场景换装, 一次定制 | `ShopPage::refreshCard`, `MainWindow::applyLoadout`, and `FireworksPainter`. `equipmentChangesApplyAndRevert`, `lakesideShowUsesDefaultStarAndWrappedColour`, `shopPreviewsAreFreeAndTrialsDoNotEquip`, and `customTextValidationAndCrossRunUse` exercise rendering and reversion, free previews, and cancellation and invalid input. The ordered collections in `Progress` have no business limit. | Passed |
| Cosmetic shop · 六类夏祭商品 · 分类与换装, 工作台新品, 演出新品 | `ShopPage` filters by current tab and `Progress::equipItem` replaces within the corresponding category. `allItemsCanBePurchasedEquippedAndRemoved`, `tenTubeEightColorShowAndShapeControls`, and `festivalSchedule` exercise gear, assets, and effects. Inspected the Qt render captures and the `MainWindow::buildArrangement` → `FireworksWidget` path that combines festival background with per-shot text and shape. | Passed |
| Cosmetic shop · 六类夏祭商品 · 两份定制, 旧档升级 | `textDraftsCollectionsAndRetry`, `deliveryFreezesPerTubePhrasesAndReplay`, and `version4PhrasesAndRunMigrateWithBackup` cover both collections, cancel, restart, equipped-style priority, ordinary default shape, and migrated progress and configuration. `SaveStore::load` preserves ownership of items recorded in the save and does not grant new items. | Passed for valid saves |
| Cosmetic shop · 六类夏祭商品 · 系统主题切换 | Local stylesheet in `ShopPage::buildUi`, `sixCategoryTabsStayDarkInBothThemes`, and native Cocoa Aqua and Dark Aqua captures. All six tabs retain dark backgrounds, clear labels, and a distinct selected underline. | Passed |
| Cosmetic shop · 分款收藏短句 · 连续定制和跨款同文, 失败重试和旧档 | `Progress::evaluatePurchase`, `MainWindow::attemptPurchaseSave`, and `SaveStore::load`/ `save`. `customTextCollectionsChargePerPhrase`, `textDraftsCollectionsAndRetry`, `version4PhrasesAndRunMigrateWithBackup`, and `textPhraseSaveFailureRetriesOnce` verify ¥45 per new phrase, same-style deduplication at zero, cross-style purchases, preservation on failure, a single committed deduction, and persistence. `failedLegacyBackupPreservesOriginalUntilRetry` verifies the shared backup failure path. | Passed for valid saves and transaction state |
| Cosmetic shop · 输入与错误提示 · 输入和更正, 新消息覆盖旧错误 | `ShopPage::setMessageFor`, `clearOrdinaryMessage`, and `setSaveError`. `shopTransientErrorsAndPrompts` and both `shopDraftErrorDuringRetry` rows cover error lifetime, prompt persistence, retry, and preview of the confirmed phrase. Native Simplified Pinyin composition and candidate selection worked in both fields with no app tooltip. | Passed |
| Order delivery · 按关卡接单并推进 · 完成第一关后出现第二关, 从历史接第三关, 续玩以旧订单类型进入的第三关, 完成第三关或重玩, 升级旧档 | `MainWindow` workbench, accept and delivery flows, `Levels`, and `SaveStore::load`. `walksThroughAllThreeLevels`, `thirdLevelOpensFourthGeneratedOrder`, `legacyV2HistoryResumesSavedChallenges`, and `legacyV2CompletionMarkerOpensFourth` cover next order, fixed board and challenge defaults, preserved legacy challenge state and moves, replay gating and rewards, and both legacy progression branches. | Passed |
| Order delivery · 按关卡接单并推进 · 放弃未交货的订单, 查看历史后返回同一场结算, 历史定位 | `MainWindow::handleAbandon`, history routing, and `OrderDeskPage` pagination. `abandonNeedsConfirmation`, `abandonKeepsHistoryLayoutAndRetry`, `historyReturnsToOriginalPage`, and `historyPaginationJumpAndSwitchCancel` verify cancellation, fresh board on new accept, no success notice or reserved space, retry, original settlement, and page jump. | Passed |
| Order delivery · 逐筒编排与重看 · 成品上方直接预选形状, 更换装备后继续分拣, 试放与应用 | `SortingPage::refreshBadges` and `openPalette`. `perTubeShapesAreUsedByTheShow`, `sixTubeShapeSelectorsKeepBoardGeometry`, and `palettePhraseListAndBatchActions` cover unique choices, current preselection, stable geometry, inherited and explicit shapes, previews in the tube color, and cancel. | Passed |
| Order delivery · 逐筒编排与重看 · 批量配置, 同款不同句, 批量选句与撤销 | `SortingPage::openPalette`, `SortingSession::setTubeShape`, and snapshot/restore. `palettePhraseListAndBatchActions`, `perTubeTextPhrasesSurviveSnapshotAndUndo`, `generatedRunRestoresAfterRestart`, and `deliveryFreezesPerTubePhrasesAndReplay` cover the scroll list, batch copy, eligible random selection, configuration isolation, undo, following defaults, additions to collections, restart and cancel. The reopened long picker shows the selected phrase in the style caption. `invalidRunTextReferenceOnlyResetsThatTube` verified recovery for unowned and numeric phrase references. | Passed |
| Order delivery · 逐筒编排与重看 · 混合燃放, 燃放结束后消散 | `MainWindow::buildArrangement`, `planShowWithTexts`, and `SettlementPage`. `perTubeShapesAreUsedByTheShow`, `fireworksGeometryStaysInBounds`, `deliveryFreezesPerTubePhrasesAndReplay`, and `showClearsCanvasAfterDeliveryAndReplay` verify contents and order, positioning, original arrangement reuse, no duplicate reward, and clean canvas with lake background preserved. | Passed |
| Proposal, design, and tasks · scope and README | The twelve-item catalog and six equipment categories are preserved. Current diff adds no runtime dependency and keeps show scheduling logic. README covers billing, selection, migration, and rollback. Backup, save retry, and the native desktop checks were exercised. | Passed |

## Findings

### V-001: Draft validation error persists while purchase retry is visible

- Category: implementation
- Severity: medium
- Requirement: Cosmetic shop, 输入与错误提示, 输入和更正 and 新消息覆盖旧错误. Design, Decisions on independent ordinary error timing and retry.
- Evidence: `shopDraftErrorDuringRetry(clears-on-edit)` and `shopDraftErrorDuringRetry(expires-without-edit)` both passed in the focused and full Qt runs. See `src/ui/ShopPage.cpp:731`.
- Expected: Editing the affected input clears its validation error immediately. Otherwise the error expires three seconds after it appears. The pending save retry remains available.
- Repair status: verified-resolved
- Repair notes: Updated `src/ui/ShopPage.cpp`, `src/ui/ShopPage.h`, and `src/ui/Theme.cpp` to display ordinary feedback and the save retry independently. `src/ui/MainWindow.cpp` previews the confirmed phrase after saving. The new `shopDraftErrorDuringRetry` cases in `tests/test_ui.cpp` reproduced both failures before the repair and passed after it. They check immediate clearance on editing, three-second expiry without editing, a persistent retry explanation and button, one ¥45 deduction, one persisted `新年` entry, and a preview of the confirmed phrase without a validation error. The offscreen Qt run also passed `shopTransientErrorsAndPrompts`, `purchaseSaveFailureRetriesOnce`, and `textDraftsCollectionsAndRetry`. `cmake --build build -j 4` and all three suites in `ctest --test-dir build --output-on-failure` passed.
- Reverification notes: The two test cases drove real shop controls and asserted clearance after Backspace or timeout, the visible retry throughout, a single ¥45 deduction, the persisted `新年`, and a preview of the confirmed phrase after retry with the draft still invalid.

### V-002: Malformed phrase field discards the entire resumable run

- Category: implementation
- Severity: medium
- Requirement: Design, Risks / Trade-offs on resetting only the affected tube. Task 1.3 and the v5 recovery description in `README.md:259`.
- Evidence: `invalidRunTextReferenceOnlyResetsThatTube(numeric-phrase)` and `invalidRunTextReferenceOnlyResetsThatTube(unowned-phrase)` passed in the focused and full persistence runs. See `src/persistence/SaveStore.cpp:286`.
- Expected: The malformed phrase reference clears only the affected tube configuration. The moves and other valid configurations remain resumable.
- Repair status: verified-resolved
- Repair notes: Updated `src/persistence/SaveStore.cpp` to skip a text tube with a malformed phrase value. In `tests/test_persistence.cpp`, the numeric-phrase row of `invalidRunTextReferenceOnlyResetsThatTube` reproduced the run discard before the repair. After the repair, it loaded with `runDiscarded=false` and restored the solved session, moves, challenge options, lock, elapsed time, and valid tube. The malformed tube followed the default. The existing unowned-phrase row also passed. `ctest --test-dir build --output-on-failure -R '^progress_save$'`, the offscreen `generatedRunRestoresAfterRestart` check, and the full CTest run passed.
- Reverification notes: The numeric fixture stored `42` in a text tube's `text` field, then loaded and reconstructed the session. The run, moves, challenge options, lock and time were retained, the valid text tube kept its phrase and the malformed tube followed the default. The focused UI restart test passed.

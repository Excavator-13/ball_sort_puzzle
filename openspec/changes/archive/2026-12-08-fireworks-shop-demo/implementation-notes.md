# Implementation Notes

- Change: `fireworks-shop-demo`
- Schema: `spec-driven`
- Store: local (repo root `/Users/watuji/MyGitDev/ball_sort_puzzle`)
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Updated: 2026-12-08T18:41:33+08:00
- Implementation revision: `530cdea` plus a dirty worktree. All implementation files are new/untracked; `requirements/PRD.md` was already modified before this apply session and was not touched by it. No commit was created.
- Progress: 8/8 tasks complete (apply work finished; independent e13 verification still required)

This is an apply-owned handoff, not an acceptance verdict. `verification.md` was not created or edited by this session.

## Implementation Map

| Task / requirement / scenario | Code and tests | Decisions / context |
| --- | --- | --- |
| 1.1 C++17/CMake/Qt Widgets project separated from rules; macOS build opens order desk | `CMakeLists.txt`, `src/core/*`, `src/persistence/*`, `src/ui/*`, `src/app/main.cpp`; app bundle at `build/fireworks_shop.app` | Static libs `fireworks_core` (no Qt), `fireworks_persistence` (Qt Core), `fireworks_ui` (Qt Widgets), app target `fireworks_shop`. Qt 6.12.1 / CMake 4.4.4 verified. |
| 2.1 Single-ball moves, legal targets, completed-tube lock, completion order, undo, restart | `src/core/Board.h/.cpp`, `src/core/Levels.cpp`; `tests/test_core.cpp` (`selectingAndDeselecting`, `emptyTubeIsLegalTarget`, `sameColorTargetMovesOneBall`, `invalidTargetsKeepSelection`, `legalTargetsAreListed`, `completedTubeLocksAndTracksOrder`, `undoRestoresBoardAndCompletion`, `undoWithEmptyHistoryDoesNothing`, `restartRestoresInitialAndKeepsOrderType`, all four reference-route tests) | Completed state is derived from “4 balls, all same colour”; completion order is stored and snapshotted. Every legal move pushes the full `BoardState`; invalid clicks never write history. `deliver()` marks the session delivered before returning payment. |
| 2.1 Fixed levels and reference routes | `src/core/Levels.h/.cpp` (`levelDefinitions`, `makePuzzle`, `replayRoute`, `referenceRoute`) | Level 1 `RRR/BBBR/B`; level 2 `RRGB/BBRR/GGGB/-`; level 3 `RRGB/GRBR/YGBY/YYGB/-/-`. Level 3 normal and preference share the exact same tubes. |
| 2.2 Self-painted tubes/balls, selection, highlights, move animation, in-place completion, illegal-click retention | `src/ui/SortingBoardWidget.h/.cpp`, `src/ui/SortingPage.h/.cpp`, `src/ui/Theme.h/.cpp`; `tests/test_ui.cpp` (`selectionAndIllegalTargetFeedback`, `undoAndRestartRefreshPreferenceUi`) | Selected tube gets a gold outline and the selected top ball gets a gold ring/halo; legal targets get mint outlines, glow and a pointer. Move animation is a painted flying-ball overlay derived from `MoveResult`; completion flash starts after the move finishes. Undo/restart/abandon call `clearAnimations()` and repaint from rule state. |
| 3.1 Three fixed orders, desk lock states, normal/preference/reconnect/abandon | `src/ui/OrderDeskPage.h/.cpp`, `src/ui/MainWindow.h/.cpp`; `tests/test_ui.cpp` (`newSaveOnlyOpensFirstLevel`, `levelThreeNormalAndPreferenceShareBoard`, `abandonClearsRunButKeepsProgress`) | New save starts at level 1 (`newProgress()`), `applyDelivery()` opens the next level capped at 3. Reconnect = accepting an already open level again; abandon returns to desk without touching saved progress. Level 3 normal hides the preference panel; preference shows it. |
| 3.2 Real-time preference status, manual delivery, ordered fireworks, settlement, undo recalculation, single settlement | `src/ui/SortingPage.cpp`, `src/ui/SettlementPage.h/.cpp`, `src/ui/FireworksWidget.h/.cpp`, `src/core/Board.cpp` (`preferenceStatus`, `deliver`); `tests/test_core.cpp` (`referenceLevelThreePreference`, `referenceLevelThreeNormalConflicts`, `preferenceStatusRecoversAfterUndo`, `deliveryRequiresSolvedAndPaysOnce`), `tests/test_ui.cpp` (`starAndPreferencePath`, `doubleDeliveryClickPaysOnce`) | Preference is Met only when red is first and blue last; blue completing before all four is an immediate Conflict. Settlement replays `session.completionOrder()` as bursts with labels and shows base/tip/new balance. Three clicks in the same event loop pay once; verified against saved balance. |
| 4.1 Shop prices/ownership/purchase rules, lamp, star trial, star delivery | `src/core/Progress.h/.cpp` (`evaluatePurchase`), `src/ui/ShopPage.h/.cpp`, `src/ui/Theme.cpp` (`paintLampSign`), `src/ui/FireworksWidget.cpp`; `tests/test_core.cpp` (`progressDefaultsAndPurchases`, `deliveryUnlocksLevelsAndCaps`), `tests/test_ui.cpp` (`lampPurchasePathAndPersistence`, `starAndPreferencePath`, `purchaseSaveFailureRetriesOnce`) | Both items cost 30; first delivery pays 30, so one purchase is affordable and the other card immediately shows “余额不足 · 还差 ¥30”. Buying star auto-plays a star preview. Lamp is painted in reserved space above the tubes so it cannot cover balls/highlights. |
| 4.2 Versioned local save of balance/ownership/unlocked levels; restart restore; failure retry | `src/persistence/SaveStore.h/.cpp`, `src/ui/MainWindow.cpp`; `tests/test_persistence.cpp` (all 10 cases), `tests/test_ui.cpp` (`lampPurchasePathAndPersistence` restart block, `deliverySaveFailureRetriesOnce`, `purchaseSaveFailureRetriesOnce`) | JSON version 1 under `QStandardPaths::AppDataLocation/progress.json` (`~/Library/Application Support/FireworksShop/FireworksShopDemo/progress.json`). `QSaveFile` commits atomically. Candidate progress is saved before replacing in-memory state; failed writes keep a retry entry and do not deduct/pay twice. `setWriteFailureForTesting` is the only test seam. |
| 5.1 Clean macOS build, CTest, full interaction, lamp/star paths, level 3 met/conflict delivery, reproducible demo steps | `README.md` (build/run/test/reset/economics/demo scripts); `tests/test_ui.cpp`; screenshots under `build/screenshots` and `build/cocoa-screenshots` | Clean Release build was run. UI test was run both offscreen via CTest and on `QT_QPA_PLATFORM=cocoa` for real Cocoa windows. README includes exact reference routes and expected balances. A first-time-student playtest was not actually conducted; the script is ready for one. |

## Checks Run

| Command | Working directory / setup | Result / evidence | Run time or revision |
| --- | --- | --- | --- |
| `cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" -DCMAKE_BUILD_TYPE=Release` | `/Users/watuji/MyGitDev/ball_sort_puzzle`; Homebrew Qt 6.12.1, Apple clang 21, CMake 4.4.4 | Configured successfully; app bundle `build/fireworks_shop.app` produced. | 2026-12-08, revision `530cdea` + dirty |
| `cmake --build build -j 8` | repo root | Clean build succeeded for `fireworks_shop`, `test_core`, `test_persistence`, `test_ui`. | 2026-12-08 |
| `ctest --test-dir build --output-on-failure` | repo root; CTest sets `QT_QPA_PLATFORM=offscreen` for UI | 3/3 suites passed, 27.97 s. `core_rules` 21/21 test functions, `progress_save` 10/10, `ui_walkthrough` 12/12. | 2026-12-08 18:41 +08:00 |
| `QT_QPA_PLATFORM=cocoa FIREWORKS_SCREENSHOTS="$PWD/build/cocoa-screenshots" ./build/tests/test_ui` | repo root; real Cocoa window server | 12/12 test functions passed, 28.96 s. Screenshots captured from actual windows in `build/cocoa-screenshots/`. | 2026-12-08 18:41 +08:00 |
| `HOME=/tmp/fireworks-demo-home ./build/fireworks_shop.app/Contents/MacOS/fireworks_shop` | repo root; isolated HOME | Process stayed alive with no stderr output for 3 s, then terminated. Confirms bundle startup/order desk path does not crash. | 2026-12-08 |
| `cmake -S . -B build-warn ... -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic"` + build | separate temporary build dir (removed afterwards) | No project warnings after cleanup; only a QtTest variadic-macro C++20-extension note from `QTEST_APPLESS_MAIN` remained. | 2026-12-08 |
| Screenshot inspection | `build/screenshots/01…24*.png`, `build/cocoa-screenshots/01…24*.png` | Visually checked desk, selection/highlight, illegal-target retention, move/completion, settlement, shop purchase/insufficient, lamp on level 2, star preview/settlement, level 3 preference met/conflict, undo, save-error retry. | 2026-12-08 |

Decisive screenshots for quick verification:

- `build/cocoa-screenshots/20-selected-tube-and-legal-target.png` and `21-illegal-target-keeps-selection.png` (identical state after the illegal click)
- `build/cocoa-screenshots/14-preference-met.png` and `16-preference-conflict.png`
- `build/cocoa-screenshots/11-shop-star-preview.png`
- `build/cocoa-screenshots/18-delivery-save-error.png`
- `build/cocoa-screenshots/19-undo-fixes-conflict.png`

## Verification Reminders

- Independent e13 verification has not run yet. Run `/openspec-e13-verify-change fireworks-shop-demo`; do not treat these notes or the apply tests as a verdict.
- A real first-time-student playtest was not performed. `README.md` contains the prepared script; the verifier may want to follow it once as a human, especially for text clarity and animation feel.
- Save-write failure is simulated through `SaveStore::setWriteFailureForTesting(true)`, not by filling the disk or revoking permissions. Atomicity is implemented with `QSaveFile`, but OS-level commit failure was not fault-injected.
- The bundle links Homebrew Qt dynamically (`/opt/homebrew/opt/qtbase/...`). Running on another Mac requires matching Qt/CMake (or future deployment work); Windows packaging is an explicit non-goal.
- Animation screenshots are timing samples. Tests wait 700–1000 ms for completion/delivery transitions; if a future change alters durations, assertions/timing may need adjustment (the logic assertions are independent of the visuals).
- The UI test drives real widgets via `QTest` mouse clicks/buttons; manual mouse testing was only visual via screenshots, not a separate human session.
- Delivery while a save fails leaves the session marked delivered in memory. Retry saves the same candidate; closing the app instead loses that unsaved delivery (next launch reopens the order desk). This is intentional and covered by `deliverySaveFailureRetriesOnce`.
- Shop preview now stops on page hide so it cannot keep animating while another page is visible.
- `SaveStore` accepts unknown IDs in `ownedItems` on load (forward-compatible) but only known IDs affect rendering. Version mismatch/corrupt JSON is rejected and the desk shows a warning with a fresh state.
- Replaying an already delivered level intentionally pays again (design: “每次接单是独立的一局”); `maxUnlockedLevel` is capped at 3.
- Build outputs are ignored by Git. Re-run the documented build/CTest commands to regenerate `build/` and screenshots; no generated binaries are required as deliverables.

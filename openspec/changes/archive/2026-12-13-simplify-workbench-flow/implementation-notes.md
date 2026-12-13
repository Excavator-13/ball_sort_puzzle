# Implementation Notes

- Change `simplify-workbench-flow`, schema `spec-driven`, local OpenSpec.
- Implementation root `/Users/watuji/MyGitDev/ball_sort_puzzle`.
- Updated 2026-12-13, Asia/Shanghai.
- Implementation revision `37c9ca3d2718b047f47201d3502ffe16e4a77c3b` plus dirty worktree. No implementation commit was created during apply.
- Progress 10/10 tasks complete.

## Implementation Map

| Tasks and scenarios | Code and tests | Decisions |
| --- | --- | --- |
| 1.1, final fade and shop previews | `src/ui/FireworksWidget.cpp`, `FireworksPainter.cpp`, `ShopPage.cpp`. `tests/test_ui.cpp` cases `showClearsCanvasAfterDeliveryAndReplay` and `shopPreviewsAreFreeAndTrialsDoNotEquip`. | The canvas retains the scene after playback. Star and text cards restore a static sample when each trial finishes. |
| 1.2–1.3, concrete defaults, overrides, mixed show and stable selectors | `src/ui/SortingPage.cpp`, existing `SortingBoardWidget.cpp` anchors and `MainWindow.cpp` show planning. UI cases `perTubeShapesAreUsedByTheShow`, `undoingAFireworkRemovesOnlyItsShapeConfig`, `resumeAfterRestartRestoresRun` and `sixTubeShapeSelectorsKeepBoardGeometry`. | A combo activation records an override even when the user activates the current selection. Refresh resolves unset overrides from equipment. |
| 2.1–2.2, one entry per level and legacy runs | `src/ui/OrderDeskPage.cpp`, `MainWindow.cpp`, `SortingPage.cpp`, existing `src/persistence/SaveStore.cpp` reader. UI cases `historyListsThreeFixedLevels`, `switchOrderNeedsConfirmation`, `walksThroughAllThreeLevels`, `thirdLevelNeverOpensAFourth` and `legacyV2HistoryResumesSavedChallenges`. | One card action handles accept, replay and resume. New sessions use unchecked challenges. The legacy type still reconstructs the saved session and the saved challenge flags control tips. |
| 2.3, challenge previews and undo | Existing `src/core/Board.cpp` and `src/ui/SortingPage.cpp`. UI cases `timedChallengeCountsPausesAndStops`, `timedOutKeepsBaseReward`, `levelThreeDoubleChallengePaysTips` and `levelThreeConflictAndTimeoutUpdateBeforeDelivery`. | Fake-clock checks cover both level-three routes and the conflict introduced by move 10, CE. |
| 2.4, history return destination | `src/ui/MainWindow.cpp`, `OrderDeskPage.cpp` and `SettlementPage.cpp`. UI case `historyReturnsToOriginalPage`. | The history page records its source. Hiding settlement stops animation and retains the frozen scene. The test visits the shop from history before returning to the same level-one settlement. |
| 3.1–3.3, default save lifecycle, shop overlays, demo | Existing `src/persistence/SaveStore.cpp`, `src/ui/ShopPage.cpp`, `tests/test_persistence.cpp`, UI cases `purchaseSaveFailureRetriesOnce`, `shopEconomyLampAndPersistence`, `customTextValidationAndCrossRunUse`, and `README.md`. | The overlay test caps the viewport at 450 px to force scrolling, then compares all six card rectangles and the scrollbar position through confirmation, failure and retry. |

## Checks Run

Commands ran from the implementation root unless specified. The local build used Qt 6.12.1 on arm64 macOS. CTest sets `QT_QPA_PLATFORM=offscreen` for the UI tests.

| Command | Result |
| --- | --- |
| `cmake --build build -j 8` | Incremental builds succeeded. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui showClearsCanvasAfterDeliveryAndReplay shopPreviewsAreFreeAndTrialsDoNotEquip perTubeShapesAreUsedByTheShow undoingAFireworkRemovesOnlyItsShapeConfig resumeAfterRestartRestoresRun` | Passed. Earlier pixel comparisons failed due to the screenshot format and rounded canvas corners. The passing check compares the opaque canvas interior against the background painters. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui sixTubeShapeSelectorsKeepBoardGeometry` | Both window sizes passed. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui historyListsThreeFixedLevels switchOrderNeedsConfirmation walksThroughAllThreeLevels thirdLevelNeverOpensAFourth` | Passed. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui legacyV2HistoryResumesSavedChallenges` | Both literal v2 fixtures passed. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui timedChallengeCountsPausesAndStops timedOutKeepsBaseReward levelThreeDoubleChallengePaysTips levelThreeConflictAndTimeoutUpdateBeforeDelivery` | The first three passed. The new conflict test initially stopped before the conflicting move. Corrected and passed with `QT_QPA_PLATFORM=offscreen build/tests/test_ui levelThreeConflictAndTimeoutUpdateBeforeDelivery`. All ran again in CTest. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui historyReturnsToOriginalPage switchOrderNeedsConfirmation abandonNeedsConfirmation` | Passed. |
| `QT_QPA_PLATFORM=offscreen build/tests/test_ui purchaseSaveFailureRetriesOnce shopEconomyLampAndPersistence customTextValidationAndCrossRunUse` | Passed. |
| `ctest --test-dir build --output-on-failure` | 3/3 groups passed in 77.77 s. Output is in `build/Testing/Temporary/LastTest.log`. |
| `openspec validate simplify-workbench-flow --strict` and `git diff --check` | Passed. |

### Isolated default-save check

Configured with `cmake -S . -B /private/tmp/fireworks-save-check.YR0DZ8/build -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF`, then ran `cmake --build /private/tmp/fireworks-save-check.YR0DZ8/build -j 8`.

A temporary probe used the default `MainWindow` from the built libraries and ran next to the app binary under `fireworks_shop.app/Contents/MacOS/`. The first standalone compile needed Qt include paths. The compile and launch commands below reproduce the passing probe using its retained source in the temporary directory.

```sh
probe_root=/private/tmp/fireworks-save-check.YR0DZ8
probe_build="$probe_root/build"
probe="$probe_build/fireworks_shop.app/Contents/MacOS/save-lifecycle-probe"
/usr/bin/c++ -std=c++17 -I src \
  -isystem /opt/homebrew/opt/qt/include/QtCore \
  -isystem /opt/homebrew/opt/qt/include/QtGui \
  -isystem /opt/homebrew/opt/qt/include/QtWidgets \
  -idirafter /opt/homebrew/opt/qt/include \
  -F/opt/homebrew/opt/qt/lib -Wl,-rpath,/opt/homebrew/opt/qt/lib \
  "$probe_root/save-lifecycle-probe.cpp" \
  "$probe_build/libfireworks_ui.a" "$probe_build/libfireworks_persistence.a" \
  "$probe_build/libfireworks_core.a" -framework QtWidgets -framework QtGui \
  -framework QtCore -o "$probe"
QT_QPA_PLATFORM=offscreen "$probe" fresh "$probe_build"
QT_QPA_PLATFORM=offscreen "$probe" save "$probe_build"
cmake --build "$probe_build" --clean-first -j 8
# Relink the probe with the compile command above.
QT_QPA_PLATFORM=offscreen "$probe" resume "$probe_build"
mv "$probe_build" "$probe_root/previous-build"
cmake -S . -B "$probe_build" -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build "$probe_build" -j 8
# Relink the probe with the compile command above.
QT_QPA_PLATFORM=offscreen "$probe" fresh "$probe_build"
QT_QPA_PLATFORM=offscreen "$probe" legacy-fixture "$probe_build"
QT_QPA_PLATFORM=offscreen "$probe" legacy "$probe_build"
```

All phases returned zero. The original temporary directory already contains the output of this sequence. Use a new temporary root for reruns. The two builds used the same absolute build path before and after moving the first directory aside. Evidence includes `previous-build/fireworks-save/progress.json`, `build/fireworks-save/progress.json`, and the byte-for-byte v1 copy at `build/fireworks-save/progress.v1.backup.json`.

## Verification Reminders

- Qt UI checks used offscreen. Native Cocoa appearance was not checked during apply. Compare the selectors at both window sizes and check the lake and its fading reflection in the native window if reviewing appearance.
- The save lifecycle probe used the real default resolution from an isolated macOS bundle path. No actual legacy file in the system user-data directory was used.

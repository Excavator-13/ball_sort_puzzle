# Implementation Notes

- Change refresh-festival-fireworks, spec-driven, local store
- Project /Users/watuji/MyGitDev/ball_sort_puzzle
- Updated 2026-12-14T22:09:25+08:00
- Revision d51124a4262aea06f637955b9d3d432ba9a19018 with uncommitted changes
- 9/9 tasks complete this session

## Implementation Map

- 1.1 and 1.2. src/core/Progress.*, Board.*, src/persistence/SaveStore.cpp and tests/test_{core,persistence}.cpp cover category replacement, two immutable phrases, v4 product IDs, legacy aliases and v3 backup failure/retry.
- 2.1 and 2.2. assets/*.png generated offline with Qt, packaged by CMakeLists.txt. src/ui/SortingBoardWidget.cpp draws the workshop and packaging. FireworksPainter.cpp shares petal and lettering effects across previews and shows.
- 2.3. src/ui/MainWindow.cpp, FireworksPainter.cpp and FireworksWidget.cpp freeze launch times, positions and seeds. Crowded bursts shrink or wait for text clearance. tests/test_ui.cpp covers seeded timing, bounds, replay and settlement.
- 3.1 through 3.3. src/ui/ShopPage.cpp keeps cards mounted across category changes. SortingPage.cpp uses a popup per active badge and commits batch edits through the session. tests/test_ui.cpp exercises category counts, purchase retry, hover, batch changes, undo and resume.
- 3.4. README.md and screenshots below.

## Checks Run

All commands ran from the project root this session with the existing Qt build.

- `cmake --build build -j 8` passed after fixing item aliases and signal connections.
- `ctest --test-dir build --output-on-failure` initially failed on card count and spacing. After corrections all 3 suites passed before the final thumbnail brightness edit.
- `QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=2 FIREWORKS_SCREENSHOTS=build/screenshots build/tests/test_ui festivalSchedule fireworksGeometryStaysInBounds purchaseSaveFailureRetriesOnce tenTubeEightColorShowAndShapeControls -silent` passed 6/6 after correcting hover simulation and geometry, including after the thumbnail edit.
- `git diff --check` clean.
- Reviewed build/screenshots/{workshop,trial,festival,letter-lake,30-ten-tube-eight-color-show}.png.

## Verification Reminders

Check native popup dismissal and physical high-DPI displays. Tests use offscreen Qt and simulated scale. Inspect six-character readability across the full 900 ms window and the final reflected fade. Screenshots sample individual frames. Recheck random batch persistence after restarting and undoing a finished tube. Independent verification remains pending.

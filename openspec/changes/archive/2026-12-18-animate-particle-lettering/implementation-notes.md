# Implementation Notes

animate-particle-lettering | spec-driven | local | 8/8 tasks complete

Updated 2026-12-18 02:56:28 UTC in /Users/watuji/MyGitDev/ball_sort_puzzle at d0e22dfaa6e93857513242758444fec4897b14b5 with uncommitted changes.

## Implementation Map

- 1.1–1.3. src/ui/FireworksPainter.{h,cpp} samples winding masks by cell, caches a transparent glow sprite and computes seeded motion from age. tests/test_ui.cpp covers single and six-character strokes, both styles, empty particle frames and replay.
- 2.1–2.2. FireworksPainter reserves the sky during reading. src/ui/FireworksWidget.{h,cpp} caches per arrangement, canvas and DPR, mirrors deterministic frames and waits for every shot. See particleLettering, festivalSchedule and settlement replay tests.
- 2.3. src/ui/SortingPage.cpp thumbnails and shared FireworksWidget static views use 1175 ms. Existing shop and tube flows reuse the renderer. UI walkthrough covers trial, purchase, cancellation and replay.
- 3.1–3.2. README.md and tests/test_ui.cpp include timing, regression coverage and optional screenshots.

## Checks Run

From project root on this working tree, `cmake --build build` succeeded, `git diff --check` was clean and `ctest --test-dir build --output-on-failure` passed 3/3 in 134.91 seconds.

From build/ with Qt 6.12.1, both commands passed after clearing the sprite to fix speckling in an earlier capture.

- `QT_SCALE_FACTOR=1 QT_QPA_PLATFORM=offscreen CAPTURE_LETTERS=1 ./tests/test_ui particleLettering`
- `QT_SCALE_FACTOR=2 QT_QPA_PLATFORM=offscreen CAPTURE_LETTERS=1 ./tests/test_ui particleLettering`

See build/mixed-*.png for the 360x220 eight-shot lake show and build/lake-*.png for isolated frames. At 2x, 26 offscreen hold frames averaged 1.17 ms for blossoms and 1.21 ms for custom text including sky and reflection.

## Verification Reminders

Check counters and decorations with local fonts, including small badges. Timings exclude layout creation and window compositing. Compare replay within one environment. The earlier-ending final shot case uses a manually timed arrangement because the planner protects the full reading interval.

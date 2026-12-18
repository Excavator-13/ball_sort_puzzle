# Implementation Verification

- Change: animate-particle-lettering
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-18 03:06:53 UTC
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `d0e22dfaa6e93857513242758444fec4897b14b5` (dirty worktree, including the current user edits)

## Summary

The current implementation satisfies the particle lettering, scheduling, preview and replay requirements in the local Qt 6.12.1 environment. The launch-axis change and geometry cache were included in the current checks. All three CTest suites passed. Visual checks used the minimum 360x220 show canvas at 1x and 2x. Font rendering and performance on other platforms remain environment-dependent.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Repository and planning root | Same absolute path as above, 117 files in the snapshot |
| Planning artifacts | proposal.md, design.md, tasks.md, both delta specs, included in snapshot |
| Implementation and tests | FireworksPainter, FireworksWidget, SortingPage, ShopPage, SettlementPage, test_ui.cpp, README and relevant dependencies included in snapshot |
| verification-state.json | SHA-256 `d78d1be16174e7ea9af9014295b45ed37ec58631cf4e4a50ef03ca4ee760d9c4` |

Full verification. The previous attempt was interrupted before a report or baseline was saved. Comparing its temporary snapshot identified changes to FireworksPainter.cpp, FireworksWidget.cpp/.h and test_ui.cpp. All checks were repeated on the current inputs.

Capture from repository root: `python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "$PWD" --exclude 'build/**' --output /tmp/animate-reverify-before.json` (repeated to `/tmp/animate-reverify-after.json` after checks). Excluded build outputs, plus the script's automatic exclusions for workflow files and ignored inputs. `python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py compare /tmp/animate-reverify-before.json /tmp/animate-reverify-after.json` returned exit 0, no changes. The final generated snapshot is saved as verification-state.json. No earlier test result was reused.

## Apply Handoff Review

implementation-notes.md identifies the correct change, repository and base revision. Its implementation map remains applicable, with later edits adding launch-axis-aware geometry and caching that geometry in FireworksWidget. Its test results were superseded by current runs.

- Counters and decorations: current local-font six-character captures show discernible counters, connected stroke coverage and separate decoration clusters. `letteringStaysAtLaunch` checks left/right placement for two and six characters; `particleLettering` checks one-character and six-character mask coverage. The workbench screenshot `build/screenshots/27-shape-selectors.png` shows a formed two-character blue badge at its actual small display size; badge detail is necessarily limited by its dimensions.
- Timing: current isolated lake frame timings include sky and reflection, exclude target construction and window compositing. At 2x the measured averages are 1.19 ms for Letter and 1.21 ms for Text in the second focused run.
- Replay: pixel equality is checked within the same environment for independently rebuilt layouts at ages 550, 1175, 1800 and 2200 ms. Settlement replay retains the arrangement.
- Earlier-ending final shot: the manually timed two-shot test independently exercises the final-duration rule, remaining active after 2100 ms and emitting sequenceFinished after the lettering finishes.

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate animate-particle-lettering --type change --strict --json --no-interactive` | PASS | 1 valid, zero issues |
| `cmake --build build` | PASS | All targets built |
| `ctest --test-dir build --output-on-failure` | PASS | core_rules, progress_save, ui_walkthrough, 3/3 in 135.51 s |
| From build/: `QT_SCALE_FACTOR=1 QT_QPA_PLATFORM=offscreen CAPTURE_LETTERS=1 ./tests/test_ui letteringStaysAtLaunch particleLettering` | PASS | 4 QtTest passes including setup/cleanup, 9.666 s |
| Same command with `QT_SCALE_FACTOR=2` | PASS | 4 QtTest passes including setup/cleanup, 9.677 s |
| Visual inspection of build/mixed-*.png and lake-*.png | PASS | Both styles at 360x220 logical pixels, 1x/2x; hold frames at 550/570, 1175, 1770/1800 ms and falling frame at 2200 ms |
| `git diff --check` | PASS | No whitespace errors |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| cosmetic-shop / 文字烟花粒子预览 / 对比款式 | ShopPage::updateTextPreview constructs both styles; playTextTrial validates input and invokes the common playSingle renderer. Both sequenceFinished connections restore static previews. FireworksWidget samples static age 1175 ms, normal product and input text remain widgets. shopPreviewsAreFreeAndTrialsDoNotEquip asserts trial completion, restored phrase, ownership and balance; purchase and collection walkthroughs pass. Same-colour captures show distinct pink blossom and gold ember decorations. | PASS |
| order-delivery / 随机重叠燃放 / 普通烟花连续绽放 | planShowWithTexts preserves iteration order, original ordinary randomized gaps and clearance-based scaling; ordinary duration 1450 ms unchanged. festivalSchedule tests eight ordinary shots and gap variation, captures overlapping bursts. FireworksWidget::tick waits for all start+duration values. | PASS |
| order-delivery / 随机重叠燃放 / 文字与重看 | FireworksPainter::paintBurst reaches targets by 550 ms, positions stay fixed until 1800 ms with independent seeded brightness. particleLettering compares deterministic frames, visual hold captures show all six characters readable. SettlementPage::replay uses the original arrangement; deliveryFreezesPerTubePhrasesAndReplay and showClearsCanvasAfterDeliveryAndReplay verify replay and settlement. | PASS |
| order-delivery / 随机重叠燃放 / 前发余烬晚于末发消散 | Planner delays consecutive lettering until previous duration and following ordinary shots until after reading interval; test asserts timing. The manually timed early-final-shot case verifies play continues after the final ordinary shot ends. Background and settlement control regression tests pass. | PASS |
| order-delivery / 粒子组成文字 / 六字短句完整绽放 | FireworkShot defines 200/550/1800/2600 ms boundaries. Widget moves the rising tail along the burst axis and uses relative time for spread and falling. Painter samples WindingFill mask by cell, uses seeded per-particle phase/speed/lifetime and a colour-dependent glow sprite. Visible text uses only drawn images; empty points produce no glyph, tested by showClearsCanvasAfterDeliveryAndReplay. Both visual styles show complete phrases at 1x and 2x with counters and peripheral decorations; 2200 ms shows dispersed particles. `letteringStaysAtLaunch` verifies actual layout centre and in-bounds geometry. | PASS |
| order-delivery / 粒子组成文字 / 逐筒预览与重看 | SortingPage::thumbnail samples age 1175, per-tube badge and ChoiceButton previews preserve tube colour, phrase and style. palettePhraseListAndBatchActions verifies hover phrase/colour and cancellation; deliveryFreezesPerTubePhrasesAndReplay verifies distinct frozen phrases and colours. paintReflection calls the same paintBurst using the identical targets/progress and a water transform. Pixel replay comparisons include reflection. | PASS |
| Proposal/design/tasks additional scope | FireworksWidget clears caches on arrangement/radius changes, caches geometry by canvas size and rebuilds targets on geometry/DPR change. The layout test covers changed sizes, seeded simulation is independent of frame count, and cached glow avoids per-particle gradient construction. README documents 2.6-second timing and preview behaviour. Full tests cover purchases, save/load, replay and ordinary shapes; no persistence migration changes. | PASS |

## Findings

No actionable findings. The scope of this verdict is the recorded local environment and snapshot. The timings are offscreen rendering measurements, without a requirement for a specific frame-rate threshold. The smallest badges provide a compact formed-phase depiction; their tooltips retain the phrase.

# Implementation Verification

- Change: `fireworks-shop-demo`
- Schema: `spec-driven`
- Verdict: **PASS**
- Verified at: 2026-12-08T19:57:50+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `530cdea6b10314e3c2a0eea779aed493b7e038b1` plus dirty worktree. The app, tests, and change artifacts were untracked. The pre-existing PRD edit was present in the snapshot.

## Summary

The clean macOS build, all three CTest suites and the native Cocoa walkthrough passed. Delivery plays every completed color in order with both firework shapes. Fast consecutive moves show both completion effects, and the Cocoa capture shows upright, unlit products on the board before delivery.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Implementation and planning root | Same repository root. 61 input files inventoried in `verification-state.json`. |
| Acceptance artifacts | Current proposal, design, eight checked tasks, three delta specs, and their equivalent main specs. |
| Test environment | macOS 27.2.1 arm64, AppleClang 21.0.0, CMake 4.4.4, Qt 6.12.1. |

The pre-archive incremental review compared against the 19:53:58 verification state. It found only the three added main specs and the README archive path. Each main spec matches its verified delta after accounting for the main-spec title and section header. Reversing the README path line reproduced its previous SHA-256. The clean build, CTest, native Cocoa and targeted playback evidence below were collected at 19:53:58 and remain applicable to the identical implementation and scenario texts. A first-time participant session and disk-level commit fault injection have not been performed.

The bundled snapshot script captured before and after states with `capture --root "$PWD" --exclude 'build/**' --exclude 'build-*/**' --output <snapshot>` from the repo root. The prior state matched its recorded SHA-256 `4df5198674963e581f5d68d5bad5fdf93c35ea2c4bd574c04b973d228a84cdf5`. The prior-to-current comparison returned exit 1 for the four documentation paths described above. The current before-to-after comparison returned exit 0 and `changed: false`. The script also excludes workflow handoff, report and state files. The SHA-256 of the generated `verification-state.json` is `76767e47097875d28cbfc429f471b999c2af8ae745740828189c4c833e8abc1b`.

## Apply Handoff Review

`implementation-notes.md` identifies the current change, repo and base revision. Its checks precede the revised spec and animation repairs. The repair notes below record those changes.

| Reminder | Disposition |
| --- | --- |
| Independent verification required | Completed this round. Existing handoff claims were used to locate checks. |
| First-time participant has not played | Still unverified. The README walkthrough is actionable and the scenarios were exercised with scripted inputs. A participant's experience remains to be evaluated. |
| Simulated save failure, QSaveFile atomic commit | Confirmed with the save tests, both UI retry cases and inspection of `SaveStore.cpp:139`. The tests cover injected failures before writing. |
| Dependence on Homebrew Qt, Windows out of scope | Confirmed with `otool -L` and the current build. |
| Animation captures are timing samples | Confirmed. Current tests also observe entire burst sequences and sample both tubes during fast completion. The native end-of-level capture establishes the unlit product appearance. |
| UI actions driven by QTest | Confirmed on Cocoa with independently regenerated captures. |
| Save failure parks the session and retry persists the pending delivery once | Confirmed by `deliverySaveFailureRetriesOnce` and `MainWindow.cpp:119`. There is no persisted run or payment before a successful retry. |
| Shop preview stops when hidden | Confirmed by the targeted purchase probe and `ShopPage.cpp` hide handler. The preview emits one burst per purchase and stops. |
| Unknown owned IDs and invalid save handling | Confirmed by inspection of the ID lookup and parsing paths in `Progress.cpp`, `SaveStore.cpp`, and `MainWindow.cpp`. Existing persistence cases exercised invalid JSON and unsupported versions. |
| Replayed levels pay again, unlock capped at three | Confirmed by the focused walkthrough, `deliveryUnlocksLevelsAndCaps`, and the per-accept session lifecycle. |
| Build outputs can be regenerated | Confirmed in a new temporary Release build plus Cocoa capture directory. |

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate fireworks-shop-demo --type change --strict --json --no-interactive` | Pass | One valid change, zero issues. |
| `openspec validate --specs --strict --json --no-interactive` and main-to-delta content comparison | Pass | Three valid main specs and identical Purpose, requirement and scenario text. |
| `cmake -S . -B <build> -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt -DCMAKE_BUILD_TYPE=Release`, then `cmake --build <build> -j 8` | Pass | Clean build produced the app bundle and all tests. |
| `ctest --test-dir <build> --output-on-failure` | Pass | `core_rules`, `progress_save`, and `ui_walkthrough` passed in 42.17 s. |
| `QT_QPA_PLATFORM=cocoa FIREWORKS_SCREENSHOTS=<temporary-captures> <build>/tests/test_ui` | Pass | 14 Qt Test cases passed, including setup and cleanup. Native capture `03-level-one-complete.png` showed two upright, unlit products with the third container empty. |
| Bundle startup | Pass | The prior offscreen launch observation applies to the unchanged entry point. This clean build produced the bundle and the Cocoa walkthrough opened the fresh order desk. |
| Targeted Qt mouse playback and `burstStarted` observation | Pass | A separate probe relinked against the clean build recorded `RB` and one finish signal for both default and purchased star level-one shows. It also recorded one preview burst and zero additional bursts after leaving the shop. |
| Fast Qt mouse playback with rendered frame checks | Pass | Both Cocoa and offscreen `rapidMovesKeepCompletionFeedback` observed red and blue completion rings and verified their cleanup on undo and restart. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| Ball sorting / 选择并移动一颗球, 点击不合法的落点 | `Board.cpp:103` and `:147`. Core tests exercise empty, same-color, mismatched and full tubes. Cocoa `selectionAndIllegalTargetFeedback` and rendered frames 20–22 showed the selected top ball, legal target, and unchanged highlights after the illegal click. | Pass |
| Ball sorting / 一次移球完成一种颜色 | `completedTubeLocksAndTracksOrder` confirms lock and order. Native capture 03 shows the upright, unlit red and blue products before handoff. `rapidMovesKeepCompletionFeedback` observes both completion effects. | Pass, V-002 resolved |
| Ball sorting / 撤销刚做成的烟花, 重开或撤销空历史 | `Board.cpp:194`, `SortingPage.cpp:457`, the core undo, restart, empty-history cases and Cocoa `undoAndRestartRefreshPreferenceUi`. The restored state includes tubes and completion order. | Pass |
| Orders / 完成第一关后出现第二关, 第三关选择订单类型, 放弃未交货的订单 | `Levels.cpp:8`, `MainWindow.cpp:82` and `:170`, `Progress.cpp:71`. Cocoa cases `newSaveOnlyOpensFirstLevel`, `starAndPreferencePath`, `levelThreeNormalAndPreferenceShareBoard` and `abandonClearsRunButKeepsProgress`. Core reference routes cover all fixed boards. | Pass |
| Orders / 指定顺序可解, 顺序冲突后仍可交货, 撤销造成冲突的移动 | `Board.cpp:228` and `SortingPage.cpp:363`. Core and Cocoa routes recorded red-green-yellow-blue with an extra 10, and red-blue-green-yellow with base 30. Cocoa undo restored the pending state. | Pass |
| Orders / 完成分拣后手动交货 | `MainWindow.cpp:119` and Cocoa settlement cases establish delivery, payout, labels, navigation and persisted unlock. The probe and full sequence checks establish red then blue on level one and red, green, yellow then blue on the preferred level-three route, each ending once. | Pass, V-001 resolved |
| Orders / 完成盘面后先撤销, 交货后重复操作 | Core `deliveryRequiresSolvedAndPaysOnce` and Cocoa `doubleDeliveryClickPaysOnce`, with disabled/enabled delivery gating in `SortingPage.cpp:425`. The loaded save shows one payout and one unlock. | Pass |
| Shop / 首单后作一次购买选择, 重复购买或余额不足 | `Progress.cpp:21` and `:46`, `ShopPage.cpp:235`. Both Cocoa purchase paths start at a balance of 30, deduct 30, and expose purchase status. Core checks reject duplicate and insufficient purchases. | Pass |
| Shop / 下一单看见灯牌 | `MainWindow.cpp:115`, `SortingBoardWidget.cpp:149` and `:405`, Cocoa lamp purchase/reopen case and rendered frame 09. The light sits above the tubes. | Pass |
| Shop / 下一次交货看见星形燃放 | `ShopPage.cpp:286` and Cocoa frames 11–12 show the single preview and star appearance. The probe and walkthrough verify that every burst in the tested purchased-star shows uses the star shape. | Pass, V-001 resolved |
| Shop / 消费后关闭再打开 | `SaveStore.cpp:42` and `:139`, passing save reload and Cocoa lamp restart cases. Both item IDs use the same ownership round-trip. `MainWindow.cpp:115` and `:149` apply the restored IDs to the relevant scene. | Pass |
| Design and tasks / save failure retry and demonstration instructions | Independently ran both Cocoa retry cases and persistence checks. `README.md` records build, controls, routes and expected rewards. | Pass |

## Findings

### V-001: Settlement only launches the first firework

- Category: implementation
- Severity: high
- Requirement: Order delivery / 完成分拣后手动交货. Cosmetic shop / 下一次交货看见星形燃放.
- Evidence: `src/ui/SettlementPage.cpp:216` passes the complete colors to `playSequence`. `src/ui/FireworksWidget.cpp:59` starts index 0. The non-looping branch of `tick` at line 150 waits for the end but never starts another index. The actual Qt widget emitted one `burstStarted` event with red in each probe, then emitted `sequenceFinished`. The label still showed “第 1 / 2 发 · 红色烟花” after 3.1 seconds. The existing suite checks `isPlaying()` and `starShape()` at early frames and does not count emitted bursts.
- Expected: All completed colors launch once in completion order. Every launched firework uses the selected shape.
- Actual: Both default and star deliveries launch only the first color, even when the settlement lists more.
- Repair guidance: Advance through the supplied colors during playback. Let completion follow the last actual burst.
- Acceptance checks: Complete the first order with `BA CB`, click delivery, and wait without leaving the page. Verify two launches, red then blue, and the finished state. Repeat after buying stars. Verify all four event colors for the third-order preference route. Assert the sequence of emitted `burstStarted` colors and the completion event in a Qt test.
- Repair status: verified-resolved
- Repair notes: `FireworksWidget` advances and times each burst from its actual start. `SettlementPage` displays the ending on the real completion signal. `tests/test_ui.cpp` now asserts full color and shape sequences and one finish event for default and star level-one runs and the level-three preference run. Reproduced the original missing blue and passed the updated assertions and all three CTest suites after rebuilding.
- Reverification notes: Clean-build standalone probe recorded `RB`, one completion and the proper ending label for both level-one modes. Native and offscreen walkthroughs also observed all four events for the third-order preference route.

### V-002: Rapid consecutive moves can skip a product animation

- Category: implementation
- Severity: medium
- Requirement: Ball sorting / 一次移球完成一种颜色.
- Evidence: `src/ui/SortingBoardWidget.cpp:44` begins the in-place effect only when the 270 ms move animation finishes. `animateMove` at line 108 calls `clearAnimations`, which erases the preceding pending completion. The Qt probe performed first-order `BA` then `CB` 92 ms apart using actual board mouse clicks. It confirmed the board solved and sampled 18 consecutive frames around tube A. The paced control had 934 visible red ring pixels in the same crop during the first completion, and the settled control and rapid replay both had 0.
- Expected: Each accepted move that completes a tube displays its in-place transformation animation. Undo and restart can cancel obsolete effects.
- Actual: The first tube becomes a static completed product with no in-place completion animation when the next valid move arrives before its landing.
- Repair guidance: Preserve completion feedback for every accepted completing move when another valid move follows quickly.
- Acceptance checks: On the first order, replay `BA CB` with the second move about 90 ms after the first. Verify both accepted completions receive visible in-place effects. Recheck undo and restart during the animation to ensure there are no stale effects.
- Repair status: verified-resolved
- Repair notes: `SortingBoardWidget` finishes the previous landing when input moves another ball and keeps each tube's short completion effect independently until it expires. Undo and restart clear all pending and active effects. `rapidMovesKeepCompletionFeedback` failed on the old first-tube rendering, then passed with both colors visible and no stale effects after undo and restart. `ctest --test-dir build --output-on-failure` passed 3/3 suites.
- Reverification notes: The clean-build Qt mouse replay exercised the two completing moves about 90 ms apart. The native and offscreen runs both saw the two colored effects and confirmed their removal on undo and restart. The native pre-delivery capture confirmed the clarified unlit product shape.

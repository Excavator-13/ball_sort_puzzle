# Implementation Verification

- Change: add-endless-orders
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-14T21:13:39+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `b6e558ed4f7675202f3408c2b36df5cf2717525c` with uncommitted implementation, tests, documentation, and task updates

## Summary

Strict OpenSpec validation and all three macOS CTest groups passed. All six earlier findings are resolved. The two reported eight-color layout issues were corrected and checked at the minimum window size.

Task 3.2's timing calibration is covered by the measured walkthroughs across all generated color tiers and the player's qualitative acceptance of the limits. The measurements replay known reference routes. The player's feedback supplies the separate first-hand assessment of how the limits feel. macOS is the acceptance platform for this change.

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| --- | --- |
| Implementation and planning root | Same repo-local root. All proposal, design, tasks, and both delta specs reviewed along with the existing order-delivery, ball-sorting, and cosmetic-shop specs. |
| `verification-state.json` | SHA-256 `190f130b2e6d3344d5b2ff49a5f05bd1f1a448c1cb7d4d84e03a66cd4e41659a`. The pre-archive inventory contains 94 Git-tracked or unignored files after main-spec sync. |
| Execution conditions | macOS arm64, Apple Clang 21, Qt 6.12.1, Release CMake build. The repository runs UI tests with `QT_QPA_PLATFORM=offscreen`. |

Incremental verification compared the prior verified snapshot (`9851784c1c94da89ae732d391c2c116af981383a6268e03dcfdcdf54e4a40182`) with current inputs. The implementation, tests, and planning artifacts matched. The full build, CTest results, minimum-window layouts, and independent generator, save, and progression probes remain applicable. Strict validation and the timing walkthrough were repeated to close the remaining acceptance item.

From the repository root, the capture and comparison were:

```sh
snapshot=.agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py
python3 "$snapshot" capture --root "$PWD" --exclude 'build/**' --exclude '.DS_Store' --output "$temporary_snapshot_path"
python3 "$snapshot" compare openspec/changes/add-endless-orders/verification-state.json "$before_snapshot_path"
python3 "$snapshot" compare "$before_snapshot_path" "$after_snapshot_path"
```

The captures used the same root and exclusions. The script also excludes Git metadata and workflow handoff, report, and state files. The comparison before main-spec sync found identical inputs. After sync, the only changes were the added main `level-generation` spec and the updated main `order-delivery` spec. Independently confirmed all five synced requirements match the accepted deltas and both unrelated order-delivery requirements were preserved. The synced snapshot is the final basis. The archive move relocates the change artifacts after that capture.

## Apply Handoff Review

`implementation-notes.md` identifies this change, repository, and dirty base revision. It predates the repaired level range, backup handling, and 64-bit balance. Current source and tests were checked independently.

| Reminder | Disposition |
| --- | --- |
| Frozen generator v1 and nine signatures | All nine fixtures matched again on macOS, the acceptance platform. Retained fresh-process and eviction evidence for the unchanged generator. A mapping change needs a versioned path that preserves v1 reconstruction. |
| Fallback and duplicate-rate results are revision-specific | Reran 4–1,003 with zero normal fallbacks and zero recent permutation duplicates. Reran the forced-budget fixtures at 4, 56, and 1,003 and retained the prior extended sample across all five color counts. |
| Fallback template transformations and duplicate avoidance | The current forced fallback fixtures replayed the transformed routes with the generated first and last colors. Inspected the bounded same-color dependency lookup and verified V-001 resolved. |
| Stage-first mixing is statistical | Existing tests passed with the first board below the rest-of-stage average. A separate check found 86 ties in comparisons between a stage opener and an individual later order through level 1,000. The artifact does not specify a per-pair mixing threshold. The explicit late-game color transition is covered by V-002. |
| Automated timing calibration and platform scope | The player reported acceptable limits. Current measured reference-route walkthroughs on 4, 11, 21, 31, and 56 covered four through eight colors. Each finished within the configured limit. The prior Windows runtime reminder is outside the acceptance scope. |
| v1 and v2 migration boundary | Confirmed v1 keeps level 3 unlocked and v2 opens level 4 only with its completion marker. Both v2 order types restored their in-progress states. Repeated-upgrade rollback is verified in V-004. |
| Safety cap and bounds | UI delivery, startup, restore, and history jumps passed at the prior cap and current signed-int boundary. Balance and README repairs are verified in V-005 and V-006. |
| Screenshots | The current run generated `31-eight-color-completion.png` and `30-ten-tube-eight-color-show.png` in `build/screenshots`. Visual inspection confirmed the completion turn, both visible tip labels, and complete arrangement labels. |

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec status --change add-endless-orders --json` and `openspec instructions apply --change add-endless-orders --json` | Complete | Repo-local `spec-driven` change. All required artifacts present and 8/8 tasks checked. |
| `openspec validate add-endless-orders --type change --strict --json --no-interactive` | PASS | One valid change and zero issues. |
| `openspec validate --specs --strict --json --no-interactive` and main/delta comparison | PASS | All four main specs are valid. The two synced capabilities match the accepted requirements. |
| `git diff --check` | PASS | No whitespace errors. |
| `cmake --build build -j 4` and `ctest --test-dir build --output-on-failure -j 3` | PASS (reused) | Built successfully and passed 3/3 groups in 92.21 seconds. QtTest reported 43 core, 21 persistence, and 44 UI passes. |
| `tenTubeEightColorShowAndShapeControls` and screenshot review | PASS (reused) | At 1,080 × 740, the sixth chip is below the fifth and the seventh and eighth extend left. Both tip labels fit fully in the sidebar and its horizontal scroll range is zero. All eight two-column settlement labels fit their text. |
| `QT_QPA_PLATFORM=offscreen ./build/tests/test_ui timeLimitsLeaveHeadroomForReferenceRoutes` | PASS | Generated-tier reference routes took 724–991 ms against limits of 90–120 seconds. Fixed tutorials also passed. |
| Fresh-process C++ lookup probe linked to `fireworks_core` | PASS (reused) | Cold lookups at 1,003, 10,000, 20,000, and the last two signed-int levels took 0.33–0.95 ms. Layouts, targets, and routes matched after cache eviction. |
| Offscreen Qt high-balance delivery and Clang UBSan | PASS (reused) | The former failure earned the full reward and reloaded. Values beyond double precision and the exact 64-bit maximum round-tripped. Attempting to exceed that maximum preserved the save. UBSan passed. |
| Offscreen Qt late-game transition | PASS (reused) | All levels from 41 to 115 follow the five-order tier cycle. Delivered and opened the next order at 65→66 and 90→91. Both relief orders showed six colors, independent challenge controls, and six shape selectors after completion. |
| Offscreen Qt generated-conflict probe from prior verification | PASS (reused) | At level 4, both wrong-first and early-last routes showed immediate conflict, recovered on undo, and paid ¥40 with the timing tip. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| 按编号生成可解订单 · 验证顺序 | `LevelGenerator.cpp:146,264` validates shape, counts, and replays with `SortingSession`. `generatedLevelsSolveNormallyAndOrdered` replayed 4–1,003 via the production puzzle and route APIs. Each was deliverable and earned the ordered tip when selected. | Passed for sampled boards. |
| 按编号生成可解订单 · 候选耗尽 | `LevelGenerator.cpp:435,522,570` selects and transforms deterministic same-tier templates and revalidates them. `generatedFallbackAndSignatureSamples` and the forced-budget probe exercised 15 levels across all five color counts. | Passed for sampled exhaustion cases. |
| 按编号生成可解订单 · stable layout, requirements, and time | Nine fixed signature samples and `generatedRunRestoresAfterRestart` checked the current mapping, challenge state, moves, shapes, undo, and restart on macOS. The generator uses explicit fixed-width unsigned arithmetic and ordered traversal with no OS inputs. `Levels.cpp:54` and `MainWindow.cpp:143,163` use the same lookup for new and restored orders. | Passed for the revised acceptance scope. |
| 渐进难度 · 后期缓和 and eight-color display | The focused core check and offscreen probe established the five-order tier cadence and six-color transitions at 65→66 and 90→91, with both challenges and six selectors. Prior `tenTubeEightColorShowAndShapeControls` checked eight ball colors, ten tubes, eight selectors, and eight shots. `SortingBoardWidget.cpp:432` and `FireworksPainter.cpp:357` use the shared palette. | Passed. V-002 resolved. |
| 按关卡接单并推进 · 完成第一关后出现第二关 | `startupOpensWorkbenchWithLevelOne`, `walksThroughAllThreeLevels`, and fixed-route core tests checked startup, balance, the first two boards, and sequential unlocking. | Passed. |
| 按关卡接单并推进 · 从历史接第三关 | `historyListsThreeFixedLevels` checked the single card entry and fixed board. `walksThroughAllThreeLevels` and `MainWindow.cpp:187` checked new orders and editable, unchecked challenges. | Passed. |
| 按关卡接单并推进 · 续玩以旧订单类型进入的第三关 | `legacyV2HistoryResumesSavedChallenges` used normal and preference saves. `SaveStore.cpp:130` and `MainWindow.cpp:143,271` restore the saved move and challenge state and route the current history card to the existing session. | Passed. |
| 按关卡接单并推进 · 放弃未交货的订单 | `abandonNeedsConfirmation` checked confirm and cancel, state and balance, and accepting a fresh board afterwards. `switchOrderNeedsConfirmation` checked the adjacent switching workflow. | Passed. |
| 按关卡接单并推进 · 完成第三关或重玩 | `thirdLevelOpensFourthGeneratedOrder`, `walksThroughAllThreeLevels`, `generatedHighLevelDeliveryUnlocksNext`, and `deliveryContinuesBeyondFixedLevels` exercised fourth-order unlock, historical reward, non-decreasing progress, duplicate delivery, 1,000,000 to 1,000,001, and replay at the integer boundary. The high-balance case verified credit, next-level unlock, and restart. | Passed. V-003 and V-005 resolved. |
| 按关卡接单并推进 · 查看历史后返回同一场结算 | `historyReturnsToOriginalPage` and `generatedHighLevelDeliveryUnlocksNext` checked same settlement, arrangement, balance, and replay after returning. | Passed. |
| 按关卡接单并推进 · 历史定位 | `historyPaginationJumpAndSwitchCancel` checked six cards, page controls, valid and invalid numbers, overflow, locked levels, and unchanged moves after a cancelled switch. `generatedHighLevelDeliveryUnlocksNext` exercises high-number jumps and the last representable page. | Passed. Cold and warm lookup cost verified in V-001. |
| 按关卡接单并推进 · 升级旧档 | `version2MigrationDependsOnFinalMarker`, `legacyV2CompletionMarkerOpensFourth`, `legacyV2HistoryResumesSavedChallenges`, and `legacyV1SaveMigratesToWorkbench` checked assets, in-progress moves, and unlock boundaries without payment. First-write and repeated-upgrade backup tests passed. | Passed. V-004 resolved. |
| 判定可选的完成顺序 · 指定顺序可解, 顺序冲突后仍可交货, 撤销造成冲突的移动 | `referenceLevelThreePreference`, `referenceLevelThreeNormalConflicts`, `orderStatusRecoversAfterUndo`, `levelThreeDoubleChallengePaysTips`, and `levelThreeConflictAndTimeoutUpdateBeforeDelivery` exercised fixed red-first and blue-last behavior, conflict, undo, and delivery. | Passed. |
| 判定可选的完成顺序 · 动态首尾 | `generatedOrderUsesDynamicEnds` covers both branches in current core. The retained independent Qt probe used actual level 4 targets and alternate legal routes, with immediate conflict, undo, and ¥40 delivery in both cases. `SortingPage.cpp:405,447` renders the current target and status. | Passed. |
| 独立挑战 · 双挑战分别判定 | `fourChallengeCombinationsPaySeparately` and `levelThreeDoubleChallengePaysTips` checked ¥50, both forms of ¥40, and ¥30. `generatedDifficultyStatsAndTimeLimits` checked the generated limit formula and 30-second bonus across 1,000 levels. | Passed. |
| 独立挑战 · 计时边界 | `firstPickLocksChallengesAndStartsClock`, `timedChallengeCountsPausesAndStops`, `timedOutKeepsBaseReward`, and `restartUnlocksChallengeSelection` exercised first pick, pause and resume, accumulated time, completion and undo, timeout, and restart. | Passed. |
| 独立挑战 · 交货前查看小费 | `levelThreeDoubleChallengePaysTips` and `levelThreeConflictAndTimeoutUpdateBeforeDelivery` checked previewed rewards, shared styles, undo, and unchanged balance before delivery. `tenTubeEightColorShowAndShapeControls` checked both displayed tips and the wrapping completion order in the minimum-width layout. | Passed. |
| Proposal, design, and task scope | Fixed tutorials, shop behavior, single-ball rules, post-delivery replay, and save retries were exercised across the suites. The README describes the verified progression and representation boundary. Task 3.2's per-tier timed walkthroughs and the player's feedback were recorded. | All findings resolved. |

## Findings

### V-001: High-number lookup generated all previous orders

- Category: implementation
- Severity: high
- Requirement: `design.md:7,15` requires direct reconstruction from any open number at a cost independent of history length and on-demand history loading.
- Evidence: The prior implementation repeatedly scanned the prefix. `LevelGenerator.cpp:656,708` now generates only the same-color dependencies connected by the eight-order duplicate window. The longest chain covers the 20 seven-color orders between 31 and 55, including the requested order.
- Expected: Startup, history jumps, and order lookup do bounded generation work independent of the number of earlier levels.
- Actual: A fresh lookup at 20,000 took 0.49 ms. The lookup at 2,147,483,647 took 0.48 ms. High-number startup and history navigation passed.
- Repair guidance: Make numbered reconstruction independent of the visited or unlocked prefix. Preserve deterministic saved layouts through versioned reconstruction if generation outputs change.
- Acceptance checks: From separate processes, call `makePuzzle(n, OrderType::Normal)` through a timer for `n = 1003, 10000, 20000` and near the supported numeric limit. Verify the generator does bounded work per lookup, repeat with the cache warm, and exercise startup from a high-number save and a high-number history jump.
- Repair status: verified-resolved
- Repair notes: `src/core/LevelGenerator.cpp` reconstructs at most 20 orders per cold lookup using the existing same-color duplicate window and a bounded cache. Retained the version-1 seeds and mapping. Fresh-process `makePuzzle` cold/warm timings in ms were 1.301/0.002 at 1,003, 0.683/0.001 at 10,000, 0.522/0.001 at 20,000, 0.274/0.001 at 2,147,483,646, and 0.461/0.003 at 2,147,483,647. The first three signatures matched the baseline. The core suite passed the existing signature, fallback, and ordered replay checks plus new high-number replays in `tests/test_core.cpp`. The UI suite passed seeded startup and history jumps at high numbers in `tests/test_ui.cpp`. Built with `cmake --build build -j 4` and passed all three groups with `ctest --test-dir build --output-on-failure -j 3`.
- Reverification notes: Independently reproduced the bounded timings, compared three old signatures, and verified legal ordered routes and deterministic output after cache eviction on all five samples.

### V-002: The late-game relief cadence was ambiguous

- Category: planning
- Severity: medium
- Requirement: `specs/level-generation/spec.md:21`, 后期缓和, and the schedule in `design.md:14`.
- Evidence: The prior spec required relief after two orders and the former design admitted multiple readings. The revised design and spec now specify five orders per entry in the six, seven, seven, eight, eight cycle. `LevelGenerator.cpp:77`, the existing core tests, and `README.md:136` use this schedule.
- Expected: Planning defines a single cadence, with the first few levels after 40 listed explicitly and a matching relief scenario that retains both challenges and per-tube shape selection.
- Actual: Offscreen delivery at 65 and 90 opened six-color levels 66 and 91. Both challenges could be selected independently, and each completed tube exposed its shape selector.
- Repair guidance: The planning update specifies five orders per tier and keeps the version-1 generated layouts.
- Acceptance checks: Confirm the planning artifacts state the same cadence. Deliver the final orders of the chosen eight-color sequence through settlement and verify the next order has six colors, independently selectable challenges, and per-tube shape selection.
- Repair status: verified-resolved
- Repair notes: Reproduced eight colors on levels 56, 57, and 58. The five-order blocks in `design.md:14` require ten consecutive eight-color orders, while `specs/level-generation/spec.md:21` requires six colors immediately after two. The repair workflow requires that planning reconcile the schedule before this finding can be repaired.
- Reverification notes: The user confirmed the design schedule. The revised spec, design, and implementation match. Strict validation and direct tests of two separate cycles passed.

### V-003: Delivery at the hard-coded level cap stopped progression

- Category: implementation
- Severity: medium
- Requirement: `specs/order-delivery/spec.md:3` requires every highest-open delivery to unlock the next number.
- Evidence: `Levels.h:26` now uses the signed-int representation. `Progress.cpp:236`, `OrderDeskPage.cpp:326,379`, and `MainWindow.cpp:380` guard next-number and last-page arithmetic.
- Expected: Delivery opens the next representable order number under the published progression rule.
- Actual: The UI test delivered at 1,000,000, jumped to 1,000,001 in history, entered it from settlement, and restored it on startup. The same test verified replay and the last history page at the maximum representable number.
- Repair guidance: Remove the unsupported terminal boundary from the progression contract while preserving safe arithmetic and parsing. Route any intended product cap through planning for explicit acceptance criteria.
- Acceptance checks: Seed level 1,000,000 as highest open. Deliver it and verify the next-order action, history, and reload can reach 1,000,001. Exercise arithmetic at the documented representation boundary.
- Repair status: verified-resolved
- Repair notes: `src/core/Levels.h` and `src/core/Levels.cpp` use the signed integer range. `src/core/LevelGenerator.cpp`, `src/persistence/SaveStore.cpp`, `src/ui/MainWindow.cpp`, and `src/ui/OrderDeskPage.cpp` handle reconstruction, parsing, next-order selection, and the last history page at that range. New cases in `tests/test_core.cpp` and `tests/test_ui.cpp` passed delivery from 1,000,000 to 1,000,001, next-order navigation, history jumps, reload, and progression or replay at the integer boundary. A standalone Clang UBSan core probe also passed boundary generation and delivery. Built with `cmake --build build -j 4` and passed all three groups with `ctest --test-dir build --output-on-failure -j 3`. The README still lists the old cap and is outside this repair workflow's edit scope.
- Reverification notes: Rechecked the original cap through current core and UI tests. The higher-range balance failure and stale README are tracked separately in V-005 and V-006.

### V-004: A stale v2 backup survived a successful re-upgrade

- Category: implementation
- Severity: medium
- Requirement: `design.md:24` requires the source legacy save to be backed up before the atomic upgrade so rollback restores the old progress.
- Evidence: `SaveStore.cpp:348,363` copies the exact active bytes through `QSaveFile` before replacing the active save. `test_persistence.cpp:249` seeds a stale version-matching backup and compares all bytes after re-upgrade and a later v3 write.
- Expected: A successful v2-to-v3 migration preserves the active v2 save so rollback reproduces its current assets and any unfinished order.
- Actual: The current backup contains the ¥90 balance and unfinished run exactly. The blocked-backup test preserved the active legacy file and migrated it on retry.
- Repair guidance: Preserve the active legacy snapshot before replacing it, including when a previous migration left a backup at that path. Preserve the active legacy file if its backup fails.
- Acceptance checks: Create `progress.json` and `progress.v2.backup.json` as valid v2 documents with different balances or runs. Load and save via `SaveStore`. Verify the rollback artifact reproduces the exact active v2 snapshot and that later v3 writes preserve it.
- Repair status: verified-resolved
- Repair notes: `src/persistence/SaveStore.cpp` atomically writes the active legacy bytes to the rollback path before upgrading. The regression in `tests/test_persistence.cpp` starts with a ¥30 backup and an active ¥90 save with an unfinished run. The rollback file matched the active v2 bytes after migration and a subsequent v3 write. The existing failed-backup and retry check also passed. Built with `cmake --build build -j 4` and passed all three groups with `ctest --test-dir build --output-on-failure -j 3`.
- Reverification notes: The two focused persistence cases and the full persistence suite passed independently.

### V-005: High-balance delivery wrote an unreadable save

- Category: implementation
- Severity: critical
- Requirement: `specs/order-delivery/spec.md:3,62` requires progression and the full delivery reward. The existing cosmetic-shop spec also requires successful delivery to persist the entire progress state.
- Evidence: `Progress.h:37` now stores a signed 64-bit balance. `Progress.cpp:234` checks the sum before `MainWindow.cpp:307` marks the order delivered. `SaveStore.cpp:65,278` reads and writes exact 64-bit JSON integers.
- Expected: A successful order credits the entire reward, advances the level, and leaves a readable save.
- Actual: Settlement, the save, and the restarted workbench each showed ¥2,147,483,670 and level 71,582,790 was restored. An exact 64-bit maximum balance was persisted. The next delivery at that balance left the order undelivered and the saved balance and level intact.
- Repair guidance: Represent, serialize, and display balances across the supported progression range. Preserve readable legacy saves and guard successful commits against invalid arithmetic.
- Acceptance checks: Seed a valid save with `maxUnlockedLevel=71582789` and `balance=2147483640`. Complete the order with both challenges unchecked, click delivery, and restart. Verify level 71,582,790 and balance ¥2,147,483,670 in both the save and workbench. Exercise the same reward addition under UBSan.
- Repair status: verified-resolved
- Repair notes: `src/core/Progress.{h,cpp}` uses signed 64-bit balances and checks that a full reward fits before advancing progress. `src/core/Board.{h,cpp}` exposes the delivery result before marking the order delivered, and `src/ui/MainWindow.cpp` uses it to validate the credit first. `src/persistence/SaveStore.cpp` reads and writes exact JSON integers. `src/ui/{Theme,SortingPage,SettlementPage}.{h,cpp}` carries the full balance through formatting and display. New cases in `tests/test_core.cpp` and `tests/test_ui.cpp` passed the reported reward, level advance, save, restart, and workbench display. The focused UI cases, standalone Clang UBSan reward probe, and all three groups in `ctest --test-dir build --output-on-failure -j 3` passed.
- Reverification notes: The UI high-balance test and independent offscreen reproduction passed. Exact round trips at 9,007,199,254,741,023 and 9,223,372,036,854,775,807 passed. UBSan found no overflow in the former failure or the 64-bit boundary cases.

### V-006: The README described the retired level cap

- Category: implementation
- Severity: low
- Requirement: `tasks.md` task 3.2 requires updating the README for the changed progression.
- Evidence: `README.md:7,118,268` now documents progression from 1,000,000 to 1,000,001 and replay at the maximum representable level of 2,147,483,647.
- Expected: The feature overview and usage instructions describe the current progression.
- Actual: The README matches the former-cap and representation-limit results from the current UI suite.
- Repair guidance: Update the related descriptions to reflect the supported level range and verified settlement behavior.
- Acceptance checks: Review all three locations against the former-cap and representation-limit cases in `generatedHighLevelDeliveryUnlocksNext`.
- Repair status: verified-resolved
- Repair notes: Updated `README.md:7,118,268` to document the signed 32-bit level range, advancement from 1,000,000 to 1,000,001, and replay at 2,147,483,647. Reviewed all three passages against the passing `previous-cap` and `representation-limit` cases of `QT_QPA_PLATFORM=offscreen ./build/tests/test_ui generatedHighLevelDeliveryUnlocksNext`.
- Reverification notes: Read all three passages against the independently rerun UI cases.

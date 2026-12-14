# Implementation Verification

- Change: add-windows-build-support
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-14T21:30:06+08:00
- Implementation roots: `/Users/watuji/MyGitDev/ball_sort_puzzle`
- Verified revision: `5607bb7d8920386df55daa0ef86147c5027dd3c1` with the README installation self-check restored

## Summary

Both CI jobs on PR #4 completed configuration, build, and tests for `5607bb7`. An independent macOS build from an empty directory produced `fireworks_shop.app` and all three test executables. CTest passed 3/3. The Windows font fallback and runtime deployment checks from the original independent report remain applicable to the unchanged fallback lists, platform build branches, and documented deployment steps. The README installation self-check was restored after reviewing the documentation.

The current Windows CI result establishes that the build and test suite run on Windows. Visual inspection on Windows is historical. The current visual layout was checked from the macOS test screenshots.

## Verification Basis

| Path or scope | Evidence |
| --- | --- |
| Prior Windows worktree | Original independent PASS at `7c60b0b`, retained in Git at `1687254`. Historical snapshot SHA-256 `0ac373d13d50bd1d44de0b1ef0554cf7d369481ae732521db3f1a3e9a48fb5cc` matched the report. |
| Current worktree | macOS arm64, Apple Clang 21, CMake 4.4.4, Qt 6.12.1, Release. Snapshot SHA-256 `12598cfaa1f39a1ec6919271bbce5997e683d1fd628257fdba9c8bf6aa145bcd`, 95 files before the archive move. |
| Current Windows CI | [PR #4 Windows build](https://github.com/Excavator-13/ball_sort_puzzle/actions/runs/49296521785) for `5607bb7`. Job `151677278418`: MSYS2 UCRT64, Configure, Build, and Test all succeeded. |
| Current macOS CI | [PR #4 macOS build](https://github.com/Excavator-13/ball_sort_puzzle/actions/runs/49296521150) for `5607bb7`. Job `151677275706`: Configure, Build, and Test all succeeded. |
| Post-merge Windows CI | [Windows build](https://github.com/Excavator-13/ball_sort_puzzle/actions/runs/49115597470) for original merge `928f8dd` succeeded. |

The snapshot script treats a different absolute root as a different inventory. Git differences and current checks were used to assess impact. Since the reported Windows PASS, workflow diagnostics, CMake sources, UI and test code, and README changed. The font-family construction, test registration, and platform branches remain equivalent. The local verification added the README self-check. After sync, the only additional input change was the new main spec, which matched the tested delta. No executable inputs changed during verification or sync.

```sh
snapshot=.agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py
python3 "$snapshot" capture --root "$PWD" --exclude 'build/**' --exclude '.DS_Store' --output "$snapshot_path"
python3 "$snapshot" compare "$before_path" "$after_path"
```

The script excludes Git metadata, ignored outputs, and workflow reports. The saved state is the final supported basis.

## Apply Handoff Review

The handoff is historical at `1f22ea4`. The current workflow installs GCC and uses `macos-latest`, and the Windows job ran all configured test groups. The revised design about the rolling MSYS2 distribution remains aligned with the workflow. The original 24 screenshots and font probe apply to the original Windows UI. The current macOS suite produced 31 screenshots after later feature changes. The README still documents the UCRT64 PATH and `windeployqt` options.

## Checks

| Command or inspection | Result | Notes |
| --- | --- | --- |
| `openspec validate add-windows-build-support --type change --strict --json --no-interactive` | PASS | All artifacts present and 17/17 tasks checked. |
| Clean macOS configure and build using the README command with a fresh temporary build directory | PASS | Qt configured, the application bundle and all three test executables exist. `tests/test_ui` matches the macOS README path. |
| `ctest --test-dir <clean-build> --output-on-failure -j 3` | PASS | 3/3 in 93.36 s. QtTest reported 43 core, 21 persistence, and 44 UI passes. The eight-color minimum-window layout and 64-bit balance UI tests passed. |
| Windows Actions API for PR #4 and original merge | PASS | Current Windows job and its Configure, Build, and Test steps all succeeded. The pull request's base is an ancestor of the tested source commit. |
| macOS Actions API for PR #4 | PASS | The macOS job's Configure, Build, and Test steps succeeded. |
| `openspec validate --specs --strict --json --no-interactive` and delta comparison | PASS | All five main specs are valid. The new `build-portability` spec matches the purpose and all three requirements in the accepted delta. |
| README and platform structure inspection | PASS | Verified MSYS2 packages and commands, `cmake --version` diagnosis, PATH and deployment steps, and platform-specific screenshot paths. The clean macOS output confirmed its screenshot command. The Windows executable paths and deployment command retain historical runtime evidence. |
| `git diff --check` | PASS | No whitespace errors. |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| --- | --- | --- |
| 双平台构建与验证 · 在 Windows 上配置并构建 | PR #4 Configure and Build steps succeeded with MSYS2 UCRT64 and Ninja. `CMakeLists.txt` still uses the application bundle only under `if(APPLE)`. | PASS |
| 双平台构建与验证 · 在 Windows 上运行测试 | PR #4 Test step completed successfully using the same three CTest groups registered on macOS. | PASS |
| 双平台构建与验证 · 在 macOS 上构建不受影响 | Clean local build produced `fireworks_shop.app` and all three test targets. CTest passed 3/3. | PASS |
| 缺少首选字体时的文字呈现 · 在未安装首选字体的平台启动界面 | Original Windows screenshots and font database observations at `7c60b0b`; CJK and Latin fallback lists and their use through `QFont::setFamilies` are unchanged. Current Windows UI walkthrough passed. | PASS |
| 缺少首选字体时的文字呈现 · 长标题与数值混排 | Original Windows screenshot review of long labels and currency. Current macOS walkthrough verifies that both tip labels, arrangement entries, and high-balance text remain complete in their current feature paths. | PASS |
| 构建与运行说明可独立复现 · Windows 协作者按文档首次构建 | GitHub Windows runner set up the documented UCRT64 packages, configured, built and tested. Restored the documented installation self-check. | PASS |
| 构建与运行说明可独立复现 · 运行时依赖库的解析方式有说明 | README explains UCRT64 bin on PATH and deployment with `windeployqt`. Original Windows report exercised the documented command. | PASS |

## Findings

### V-001: README 把测试可执行文件位置差异归因于生成器，且 macOS 截图命令路径存疑

- Category: implementation
- Severity: low
- Repair status: verified-resolved
- Repair notes: 修复方改 `README.md` 两处（纯文档）：第 121 行改为归因 `qt_standard_project_setup()`，第 115 行 macOS 截图命令由 `./build/tests/test_ui` 改为 `./build/test_ui`
- Reverification notes: Current README lists each platform's command explicitly. The clean macOS build produced `tests/test_ui` under the build directory, matching the current README. The Windows command retains the executable location established by the historical Windows run. The README makes no general claim that the generator sets the output directory.

### V-002: Windows 工作流未按设计固定 MSYS2 快照版本

- Category: planning
- Severity: low
- Repair status: verified-resolved
- Repair notes: 修复方先试 `release: "2026-11-20"`，run 5/run 6 因输入类型错误失败（提交 `4ca94d6` 的 CI 运行结论为 `failure`），随后以 `ea263a1` 回滚并改走规划修订
- Reverification notes: The design explicitly accepts the rolling MSYS2 version. The current workflow still uses caching and passes configure, build, and the complete test suite on the rolling environment.

## Residual Risks

- Current Windows CI evidence is at job and step level. The latest Windows run uploads screenshots on failure. Its success supplies no new Windows screenshots for visual comparison.
- The macOS workflow also permits manual dispatch, as documented in the original verification. Its ordinary push and pull request triggers remain in place.

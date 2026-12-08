# Implementation Notes

- Change: add-windows-build-support
- Schema: spec-driven
- Store: local (repo-local，未使用 --store)
- Implementation roots: `D:\AI_Projects\VScode\C++\ball_sort_puzzle`
- Updated: 2026-12-08 22:46 +0800
- Implementation revision: `93e42a1`，工作区有未提交改动（`CMakeLists.txt`、`README.md`、`src/ui/Theme.cpp` 已修改；`.github/`、`openspec/changes/add-windows-build-support/` 未跟踪）
- Progress: 17/17 任务完成

## Implementation Map

| Task / requirement / scenario | Code and tests | Decisions / context |
| --- | --- | --- |
| 1.1 / 1.2 `MACOSX_BUNDLE` 条件化 | `CMakeLists.txt:43-61` | `if(APPLE)` 分支内保留原 `qt_add_executable(... MACOSX_BUNDLE ...)` 与四个属性；`else()` 分支使用不带 bundle 的同一目标名，macOS 侧行为与原文件逐字等价 |
| 1.3 从空目录构建 | `build/` | 删除 `build` 后重新配置，`Configuring done` / `Generating done`，构建 `38/38` 成功 |
| 2.1 字体族回退 | `src/ui/Theme.cpp:120-162` | 新增 `cjkFamilies` / `latinFamilies` 两个 `const QStringList`；三个字体函数改用 `setFamilies()` 并统一设置 `setStyleHint(QFont::SansSerif)`；补 `#include <QStringList>` |
| 2.2 回退链覆盖 | `src/ui/Theme.cpp:120-135` | 中文链为 PingFang SC → Hiragino Sans GB → Microsoft YaHei → Noto Sans CJK SC → Source Han Sans SC → `sans-serif`；数值链为 Avenir Next → Helvetica Neue → Segoe UI → Arial → `sans-serif` |
| 2.3 截图文字完整性 | `build/shots/`（24 张）、`build/shots2/`（重复运行） | 两次运行文件名完全一致，确定性成立；目视核对 `02-level-one-start.png`、`04-level-one-settlement.png`、`24-level-three-preference.png`，标题、长文案、`¥` 数值、按钮状态均完整 |
| 3.1-3.4 README 双平台文档 | `README.md` | 环境要求与构建运行拆为 `### macOS` / `### Windows` 小节；补 `pacman -Syu` 前置说明、`cmake --version` 自查法、三种运行方式、测试可执行文件位置差异、双方存档路径、常见问题增两条 Windows 条目 |
| 4.1-4.3 CI 工作流 | `.github/workflows/windows-build.yml`、`.github/workflows/macos-build.yml` | Windows 用 `msys2/setup-msys2@v2`（`msystem: UCRT64`、`update: true`、`cache: true`）+ `msys2 {0}` shell；macOS 用 `macos-14` + `brew install cmake qt` + Homebrew 下载缓存；两者均在 `push`(main) 与 `pull_request` 触发 |
| `build-portability` 双平台构建与验证 | `CMakeLists.txt`、两个工作流 | 本机证据见 Checks Run；macOS 侧证据待 CI 或协作者补齐 |
| `build-portability` 缺字体时文字呈现 | `src/ui/Theme.cpp` + 截图 | 见 2.3 |
| `build-portability` 构建说明可独立复现 | `README.md` | 见 3.1-3.4 |

## Checks Run

| Command | Working directory / setup | Result / evidence | Run time or revision |
| --- | --- | --- | --- |
| `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` | `D:\AI_Projects\VScode\C++\ball_sort_puzzle`，MSYS2 UCRT64 | 成功，`Configuring done (3.1s)`、`Generating done (0.5s)`，`build/CMakeCache.txt` 存在 | 2026-12-08 22:44，rev `93e42a1` + 未提交改动 |
| `cmake --build build` | 同上 | 成功，`[38/38] Linking CXX executable test_ui.exe`，无 bundle 相关警告 | 同上 |
| `ls build/*.exe` | 同上 | 四个目标齐全：`fireworks_shop.exe`(455754) / `test_core.exe`(161041) / `test_persistence.exe`(140947) / `test_ui.exe`(544193) | 同上 |
| `ctest --test-dir build --output-on-failure` | 同上 | **3/3 通过**：`core_rules` 0.16s、`progress_save` 0.20s、`ui_walkthrough` 41.96s | 同上 |
| `FIREWORKS_SCREENSHOTS=build/shots QT_QPA_PLATFORM=offscreen ./build/test_ui.exe` | 同上 | 生成 24 张 PNG；重复一次到 `build/shots2`，`diff <(ls shots) <(ls shots2)` 结果一致 | 同上 |
| 目视核对界面截图 | `build/shots/02-level-one-start.png`、`04-level-one-settlement.png`、`24-level-three-preference.png` | 中文、`¥` 数值、长文案、按钮禁用态均完整，无裁切或重叠 | 同上 |
| 工作流 YAML 解析校验 | — | 本机解析命令被执行策略拦截（`import yaml` 不可用）。后由 GitHub 实际解析并执行了工作流，语法与触发条件成立（见下两行） | — |
| GitHub Actions 第 1 次运行（Windows build） | PR 分支 `change/add-windows-build-support`，run 1 | **失败**：`Configure` 步骤报 `No CMAKE_CXX_COMPILER could be found`。63 个已装包中只有 `cc-libs`/`libgcc`/`libstdc++`，缺 `mingw-w64-ucrt-x86_64-gcc`。已修：工作流与 README 均补装 `gcc` | 2026-12-08 15:05Z（本地 23:05），rev `c4dd74c` |
| GitHub Actions 第 2 次运行（Windows build） | PR 分支，run 2 | **成功**：38/38 构建，`ctest` 3/3 通过（`core_rules` 0.02s、`progress_save` 0.03s、`ui_walkthrough` 43.78s）。运行器 `GitHub Actions 1000000003`，9 步，耗时约 3 分钟 | 2026-12-08 15:12Z，rev `324634b` |
| GitHub Actions 第 3 次运行（Windows build） | PR 分支，run 3 | **成功**（推送 `1292f7e` 后自动重跑） | 2026-12-08 15:20Z，rev `1292f7e` |
| GitHub Actions 第 3 次运行（macOS build） | 同上，run 3，运行器 `macos-latest` | **成功**：构建 100%，`ctest` 3/3 通过（`core_rules` 0.15s、`progress_save` 0.05s、`ui_walkthrough` 47.20s）。日志显示产物为 `fireworks_shop.app/Contents/MacOS/fireworks_shop`，确认 `if(APPLE)` 分支仍产出应用包，macOS 打包行为未变 | 同上 |

## Verification Reminders

- **4.4 与 5.3 已具备证据**：run 3 中 Windows 与 macOS 两个工作流均 `success`，macOS 侧构建产出 `fireworks_shop.app`，据此回填两条任务。判断依据是 CI 日志与 GitHub API 的运行结论，独立复核时请以日志为准。
- **工作流已由 GitHub 解析通过**：run 1 表明 YAML 语法、`on` 触发条件、`msystem`/`update`/`cache`/`install` 输入均被 `setup-msys2@v2` 正常接受（缓存键已生成并命中），此前对输入名的疑虑可以排除。
- **已修复的缺口**：首次 CI 暴露 `gcc` 未安装导致 `No CMAKE_CXX_COMPILER`。本机因系统早已存在 g++ 而未能发现此缺口。工作流与 README 均已补上 `mingw-w64-ucrt-x86_64-gcc`，并注明 `qt6-base` 只带运行时库；run 2 与 run 3 已确认修复有效。
- **macOS 运行器标签曾是取消原因**：run 1 与 run 2 均在创建后 1 秒内被取消，`runner_name` 与 `steps` 均为空，说明任务从未分配到运行器；GitHub 状态页当时为 All Systems Operational，排除平台事故。判断为 `macos-14` 标签无可匹配机器，改为 `macos-latest` 后 run 3 正常启动并成功。结论基于对照实验，未取得 GitHub 官方对标签状态的说明。
- **CI 未固定 MSYS2 快照日期**：design 中提到「固定安装版本而非始终取最新」，实际保留了默认最新快照，因为无法在本机确认可用的快照标识。若 CI 出现依赖漂移导致失败，改为 `release: <YYYY-MM-DD>` 固定。
- **截图基线曾被误判**：首次统计得到 17 张，实为运行被提前中断的不完整结果；完整运行稳定产出 24 张。比较截图数量时请以 24 为基线。
- **macOS 侧只验证了构建与测试，未做观感比对**：CI 的 `ui_walkthrough` 检查行为，不断言像素；Font 回退在 macOS 上的实际排版未取得截图对比。`cjkFamilies` 首项仍为 `PingFang SC`，预期观感不变。
- **`sans-serif` 作为字体族名的行为未单独验证**：Qt 对通用族名的解析依赖平台字体数据库，实际生效的兜底是 `setStyleHint(QFont::SansSerif)`。
- **`ucrt64\bin` 位于系统 PATH 是本机能直接双击运行的隐式条件**，README 已显式写出，但 CI 与协作者机器状态未验证。
- 无阻塞性环境问题遗留。

# Implementation Verification

- Change: add-windows-build-support
- Schema: spec-driven
- Verdict: PASS
- Verified at: 2026-12-13 10:30 +0800
- Implementation roots: `D:\AI_Projects\VScode\C++\ball_sort_puzzle`
- Verified revision: `7c60b0b`（工作区干净，`git status --porcelain` 无输出；代码自 `1f22ea4` 起未变，仅交接记录与本次报告变更）

## Summary

独立复核通过。三条规格需求、七个场景全部取得本轮新采的可执行证据：在 MSYS2 UCRT64 下从**仓库外空目录**独立完成配置（`Configuring done` / `Generating done`，退出码 0）与构建（`38/38`，退出码 0，四个可执行文件齐全且在构建根目录，`build.ninja` 中 bundle/Info.plist 条目为 0），`ctest` **3/3 通过**（`core_rules` 0.20s、`progress_save` 0.26s、`ui_walkthrough` 44.09s），两轮离屏渲染各出 24 张截图且文件名集合一致；本机未安装 `PingFang SC` / `Hiragino Sans GB` / `Avenir Next` / `Helvetica Neue`，截图真实走过备选链，中文与 `¥` 数值完整、无缺字、无裁切、无重叠。HEAD `7c60b0b` 上 Windows 与 macOS 两个工作流均为 `success`。

上一轮两条 finding 均已按本轮独立证据确认闭合：V-001 的文档成因与路径表述已纠正，且「与生成器无关」经 Ninja / Unix Makefiles 双生成器对照实验证实；V-002 按其验收标准中的**备选路径**（规划侧改为「不固定快照并给出理由」）闭合，理由经 `msys2/setup-msys2@v2` 的 `action.yml` 独立核对成立。

残余风险（非 finding）：macOS 侧 `.app` 产物与字体观感未直接观测（GitHub 日志端点仍返回 403，只能到步骤级；依据是 `if(APPLE)` 分支与基线逐字等价 + macOS CI Build/Test 均 success）；`offscreen` 平台插件下 Qt 字体库不含 `Microsoft YaHei`，截图由通用族 + 逐字形回退完成渲染（正是「缺首选字体」场景的有效证据）；macOS 工作流额外带 `workflow_dispatch` 手动触发，与 tasks 4.3「只在推送与拉取请求时触发」的字面表述不一致，但不影响任何规格行为。

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| ------------- | ---------------------------------------------- |
| `D:\AI_Projects\VScode\C++\ball_sort_puzzle`（实现与规划同一根） | `7c60b0b`，`git ls-files --cached --others --exclude-standard` 共 68 个文件，工作区干净 |
| `CMakeLists.txt` | `4f775ad` 版本：`MACOSX_BUNDLE` 与四个属性分别收进两个 `if(APPLE)`，`else()` 使用同一目标名的无 bundle 版本 |
| `src/ui/Theme.cpp` | `a492b4e` 版本：`cjkFamilies`（PingFang SC → Hiragino Sans GB → Microsoft YaHei → Noto Sans CJK SC → Source Han Sans SC → sans-serif）、`latinFamilies`（Avenir Next → Helvetica Neue → Segoe UI → Arial → sans-serif），三个字体函数统一 `setFamilies()` + `setStyleHint(QFont::SansSerif)` |
| `README.md` | `a3a9a94` 版本（本轮唯一代码外改动）：双平台小节；第 115 行 macOS 截图命令 `./build/test_ui`；第 121 行成因改为 `qt_standard_project_setup()` |
| `.github/workflows/windows-build.yml` / `macos-build.yml` | 与 `ad62794` 内容一致（`git diff ad62794..HEAD -- .github/` 为空，`release:` 输入已回滚）；1070 B / 1083 B |
| CI 运行记录 | 仓库 `Excavator-13/ball_sort_puzzle`，HEAD `7c60b0b`：Windows run `49055668458`、macOS run `49055668446`，均 `completed/success`（`pull_request`，2026-12-13T02:18Z） |

- `verification-state.json` SHA-256：`0ac373d13d50bd1d44de0b1ef0554cf7d369481ae732521db3f1a3e9a48fb5cc`（68 文件）
- 采集命令：`python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "D:/AI_Projects/VScode/C++/ball_sort_puzzle" --output <临时文件>`（取证前、取证后各一次，两次 SHA 相同）
- 对比命令：`... compare /tmp/vfy/before.json /tmp/vfy/after.json` → `{"changed": false, "roots": []}`，退出码 0；`... compare <上一轮 verification-state.json> /tmp/vfy/before.json` → `changed: true`，`modified: ["README.md", "openspec/changes/add-windows-build-support/design.md"]`（即本轮增量范围）
- 排除项：未额外指定 `--exclude`；脚本按 `.gitignore` 自动排除 `build/` 等构建产物，并自动排除 `implementation-notes.md` / `verification.md` / `verification-state.json`
- 范围：**增量 + 关键路径全量复跑**。增量部分为 README（文档）与 design（规划）两处，其余代码自 `ad62794` 未变；鉴于变更本体是构建可移植性，仍从空目录重跑配置、构建、完整 `ctest`、离屏截图与字体/工具链核对，未复用上一轮的构建/测试结论
- 不可用输入：GitHub Actions 运行日志（`/logs` 端点返回 403 "Must have admin rights"），CI 只到步骤级；本机无 macOS 环境

## Apply Handoff Review

`openspec/changes/add-windows-build-support/implementation-notes.md`（Updated 2026-12-13 10:20，记 `1f22ea4` 且工作区干净）。freshness：**新鲜** —— 当前 HEAD 为 `7c60b0b`，其父提交即 `1f22ea4`，唯一后续提交只改了交接记录本身，文件定位与当前代码一致。其结论仍只作线索，全部重新取证。

| Reminder | Disposition | Evidence |
| --- | --- | --- |
| 4.4 / 5.3 已具备 CI 证据（两平台 success） | **已确认** | API 复核 HEAD 上 Windows `49055668458`、macOS `49055668446`：`conclusion=success`，`Configure`/`Build`/`Test` 步骤全 `success` |
| 工作流已被 GitHub 解析通过 | **已确认** | 仓库共 11 次运行记录，`setup-msys2` 步骤 success（缓存与 `install` 列表被接受） |
| 已修复 gcc 缺失（run 1 `No CMAKE_CXX_COMPILER`） | **已确认** | `windows-build.yml:24-28` 安装 `mingw-w64-ucrt-x86_64-gcc`；README:31 说明 `qt6-base` 只带运行时库；HEAD 运行 success |
| macOS 运行器标签改为 `macos-latest` | **已确认** | `macos-build.yml:11` 为 `macos-latest`，HEAD 运行已分配到运行器（`GitHub Actions 1000000016`） |
| CI 不固定 MSYS2 快照、design 已修订 | **已确认**（V-002 闭合依据） | 独立取 `https://raw.githubusercontent.com/msys2/setup-msys2/v2/action.yml`：`release` 为布尔（"Retrieve and extract base installation from upstream GitHub Releases"，default true），10 个输入中无快照/包版本项，与 `design.md:51` 的枚举逐项一致 |
| 截图基线为 24 张 | **已确认** | 本轮两次离屏运行各 24 张，`diff <(ls shots) <(ls shots2)` 无差异 |
| macOS 侧只验证构建与测试，未做观感比对 | **确认为证据缺口**（残余风险，未升为 finding） | design 已接受该风险；CI `ui_walkthrough` 断言行为不断言像素 |
| `sans-serif` 通用族名的行为未单独验证 | **已确认并可细化**（残余风险） | 探针：默认 `windows` 平台下 `cjkFamilies` 命中 `Microsoft YaHei`（exact=1）；`offscreen` 平台字体库 195 族且无 YaHei，链退到通用族（解析为 `Agency FB`），字形由 Qt 逐字回退补齐，截图无缺字 |
| `ucrt64\bin` 在 PATH 是本机可双击运行的隐式条件 | **已确认并在文档显式化** | README:84、:91、:247 写出该条件与 `windeployqt` 替代做法；`windeployqt` 实测可用 |
| 无阻塞性环境问题遗留 | **已确认** | 无阻断；仅 CI 日志权限受限，不影响结论 |

## Checks

| Command or inspection | Result | Notes |
| --------------------- | ------ | ----- |
| `openspec status --change add-windows-build-support --json` | 通过 | 4 个产物 `done`，`isPlanningComplete=true`，`isComplete=true`，17/17 任务勾选 |
| `openspec instructions apply --change ... --json` | 通过 | `state=all_done`，`progress 17/17` |
| `openspec validate add-windows-build-support --type change --strict --json --no-interactive` | 通过 | `valid: true`，`issues: []`，`failed: 0` |
| `cmake -S . -B /c/msys64/tmp/vb/build -G Ninja -DCMAKE_BUILD_TYPE=Release`（仓库外空目录） | 通过 | `Configuring done (7.5s)` / `Generating done (1.1s)`，退出码 0；`CMakeCache.txt` 存在；编译器 `GNU 16.2.0` |
| `cmake --build /c/msys64/tmp/vb/build` | 通过 | `[38/38] Linking CXX executable test_ui.exe`，退出码 0 |
| `ls build/*.exe` | 通过 | `fireworks_shop.exe`(458554) / `test_core.exe`(161041) / `test_persistence.exe`(140947) / `test_ui.exe`(546481)，全部位于构建根目录 |
| `grep -ciE "Info\.plist\|MACOSX_BUNDLE\|bundle" build.ninja` | 通过 | 计数 0，非 Apple 平台无应用包残留 |
| `ctest --output-on-failure`（构建目录内） | 通过 | 3/3：`core_rules` 0.20s、`progress_save` 0.26s、`ui_walkthrough` 44.09s，总 44.60s，退出码 0 |
| `ctest` 自动截图 | 通过 | `build/screenshots/` 生成 24 张 PNG，文件名 01…24 齐全 |
| `FIREWORKS_SCREENSHOTS=shots QT_QPA_PLATFORM=offscreen ./test_ui.exe`（两次） | 通过 | 两次退出码 0，各 24 张，文件名集合完全一致 |
| 截图目视核对（`13`、`24`、`07`、`04`） | 通过 | `第 3 关 · 节庆橱窗` + `基础报酬 ¥30` / `偏好小费 +¥10` / `当前余额 ¥30`、`余额不足 · 还差 ¥30`、结算页 `¥30`/`¥0` 全部完整，无方块、无裁切、无重叠 |
| 字体验证：`ls /c/Windows/Fonts`、`QFontInfo`/`QFontDatabase` 探针 | 通过（并用于判定场景有效性） | 无 `PingFang`/`Hiragino`/`Avenir`/`Helvetica`；默认 `windows` 平台 `cjkFamilies` → `Microsoft YaHei`(exact=1)、`latinFamilies` → `Segoe UI`(exact=1)；`offscreen` 平台无 YaHei，退到通用族后由 Qt 逐字回退，文字仍完整 |
| `cmake -S . -B /c/msys64/tmp/vb/mk -G "Unix Makefiles"` + `cmake --build .` | 通过 | 四个 exe 同样落在构建根（`../test_ui.exe` 链接路径），证实输出目录与生成器无关（V-001 修复依据） |
| `grep -n CMAKE_RUNTIME_OUTPUT_DIRECTORY /c/msys64/ucrt64/lib/cmake/Qt6Core/Qt6CoreMacros.cmake` | 通过 | `:3750-3751` `if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY) set(... ${CMAKE_CURRENT_BINARY_DIR})`，与 README:121 归因一致 |
| `grep -n "build/tests/test_ui" README.md` | 通过 | 无匹配（退出码 1）；`grep -n qt_standard_project_setup README.md` 命中第 121 行 |
| `QT_QPA_PLATFORM=offscreen timeout 6 ./fireworks_shop.exe` | 通过 | 退出码 124（存活至超时）→ Qt 平台插件与依赖库解析正常 |
| `windeployqt --release fireworks_shop.exe` | 通过 | 退出码 0，生成 `platforms/qwindows.dll` 与依赖 DLL；仅告警 translations `catalogs.json` 缺失，不影响运行 |
| `gcc/cmake/ninja/pacman -Q` 版本与 README 核对 | 通过 | gcc 16.2.0-7、cmake 4.5.1-2、ninja 1.13.2-1、qt6-base 6.12.1-2、msys2-keyring 1~20261203-1；`/ucrt64/lib/cmake/Qt6/Qt6Config.cmake` 存在 |
| `grep -rnE "QSKIP\|QEXPECT_FAIL\|__APPLE__\|_WIN32" tests/` | 通过 | 无平台条件跳过，两平台跑同一套 3 组测试 |
| `git diff --stat 93e42a1..HEAD -- src/core src/persistence tests` | 通过 | 空输出：规则、存档与测试零改动 |
| `git diff 93e42a1..HEAD -- CMakeLists.txt` | 通过 | `if(APPLE)` 分支内内容与基线逐字等价，仅外层包裹与缩进变化 |
| GitHub API `/actions/runs`、`/runs/{id}/jobs` | 通过 | HEAD `7c60b0b`：Windows `49055668458`、macOS `49055668446` 均 success，Build/Test 步骤 success |
| `curl https://raw.githubusercontent.com/msys2/setup-msys2/v2/action.yml` | 通过 | `release` 为布尔输入，无快照固定能力（V-002 备选路径依据） |
| `git status --porcelain`（取证前后）+ snapshot compare | 通过 | 两次均无输出；before/after 快照 SHA 相同、`changed: false` |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| ---------------------- | -------- | ------ |
| R1 双平台构建与验证（总体） | 本机 Windows 从空目录配置→构建→`ctest` 3/3；macOS 由 CI `49055668446` 的 Configure/Build/Test success 覆盖；`tests/CMakeLists.txt` 平台无关且无 `QSKIP`，两平台跑同一套用例 | 通过 |
| R1-S1 在 Windows 上配置并构建 | 仓库外空目录配置退出码 0（`Configuring done`/`Generating done`）；`38/38` 构建成功；四个可执行文件齐全；`build.ninja` 无 bundle 条目 | 通过 |
| R1-S2 在 Windows 上运行测试 | `ctest` 3/3 通过：规则（`core_rules`）、存档（`progress_save`）、界面流程（`ui_walkthrough` 44.09s 全流程 + 24 张截图） | 通过 |
| R1-S3 在 macOS 上构建不受影响 | `if(APPLE)` 分支与基线 `93e42a1` 逐字等价；macOS CI（`macos-latest`）Build/Test 步骤 success | 通过（`.app` 产物未直接观测，见残余风险） |
| R2 缺少首选字体时的文字呈现（总体） | 本机无首选字体，实际走备选链；两轮 24 张截图中文与数值完整 | 通过 |
| R2-S4 未安装首选字体的平台启动界面 | `02`、`13`、`24`、`07`、`04` 截图：中文标题/按钮/说明/数值无缺字乱码 | 通过 |
| R2-S5 长标题与数值混排 | `13`/`24`（`第 3 关 · 节庆橱窗` + `偏好单` 徽标 + `基础报酬 ¥30` / `偏好小费 +¥10` + 右上 `当前余额 ¥30`）、`07`（`余额不足 · 还差 ¥30`）：各自在容器内完整显示，无重叠裁切 | 通过 |
| R3 构建与运行说明可独立复现（总体） | README 命令逐条在本机复跑（`pacman` 清单、`cmake -G Ninja`、`cmake --build`、`ctest`、`windeployqt`）；安装清单与实际包/版本一致 | 通过 |
| R3-S6 Windows 协作者按文档首次构建 | 按 README 命令序列在干净构建目录复跑成功；历史缺口（gcc 未装）已在 README:31 与 CI `install` 补齐 | 通过 |
| R3-S7 运行时依赖库的解析方式有说明 | README:81-91 给出三种启动方式、`C:\msys64\ucrt64\bin` 条件与缺失 `Qt6Widgets.dll` 的表现，:247 常见问题给出 `windeployqt`；`windeployqt` 实测可用 | 通过 |
| 提案/设计约束：不改游戏规则、盘面、结算与存档 | `git diff --stat 93e42a1..HEAD` 仅 `CMakeLists.txt`、`src/ui/Theme.cpp`、`README.md`、两个工作流与 openspec 目录；`src/core`、`src/persistence`、`tests` 零改动 | 通过 |
| 设计约束：字体用回退列表、不做平台条件编译 | `Theme.cpp` 单一路径 `setFamilies()`，无 `#ifdef` | 通过 |
| 设计约束：CI 不固定 MSYS2 快照并给出理由 | `design.md:51` 已写明理由/替代缓解/后续路径，经 `action.yml` 独立核对成立；`windows-build.yml` 无无效 `release:` 输入 | 通过（V-002 备选路径） |

## Findings

### V-001: README 把测试可执行文件位置差异归因于生成器，且 macOS 截图命令路径存疑

- Category: implementation
- Severity: low
- Requirement: `specs/build-portability/spec.md` R3「构建与运行说明可独立复现」；tasks 3.4「两个平台的构建、运行、测试命令成对出现」
- Evidence: 本轮 `README.md:121` 表述为「测试可执行文件与主程序一样输出到构建根目录（`build/test_ui`、`build/test_ui.exe`）：`CMakeLists.txt` 中的 `qt_standard_project_setup()` 会把运行时输出目录设为构建根目录，与使用的生成器无关，两个平台一致」；`README.md:115` macOS 命令为 `./build/test_ui`；`grep -n "build/tests/test_ui" README.md` 无匹配。独立验证：`/c/msys64/ucrt64/lib/cmake/Qt6Core/Qt6CoreMacros.cmake:3750-3751` 设置 `CMAKE_RUNTIME_OUTPUT_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}`；同一工程分别以 Ninja 与 Unix Makefiles 配置构建，四个可执行文件在两种生成器下均落在构建根目录（Makefiles 下链接路径为 `../test_ui.exe`）
- Expected: 位置说明归因于 `qt_standard_project_setup()`，并据此给出两平台一致的命令路径
- Actual: 已按 Expected 修正（本轮取证对象即修复后文本）
- Repair guidance: 无需进一步修复
- Acceptance checks: `grep -n "build/tests/test_ui" README.md` 无匹配；两种生成器构建产物均在构建根目录；README 不再出现「随生成器不同」
- Repair status: verified-resolved
- Repair notes: 修复方改 `README.md` 两处（纯文档）：第 121 行改为归因 `qt_standard_project_setup()`，第 115 行 macOS 截图命令由 `./build/tests/test_ui` 改为 `./build/test_ui`
- Reverification notes: 2026-12-13 本轮重新取证。除文档核对与 Qt 源码检查外，另做 Ninja / Unix Makefiles 双生成器实测，厂商行为与平台无关，macOS 默认生成器为 Unix Makefiles 故 `build/test_ui` 成立（macOS 侧仍无本机实测）

### V-002: Windows 工作流未按设计固定 MSYS2 快照版本

- Category: planning
- Severity: low
- Requirement: `design.md` Risks / Trade-offs「MSYS2 为滚动发行版……CI 若加入，固定安装版本而非始终取最新」及其 2026-12-13 修订
- Evidence: `design.md:51` 现为「**CI 不固定 MSYS2 快照**」并给出理由（`release` 为布尔输入、10 个输入中无快照/包版本项、注入日期会抛 `YAML 1.2 Core Schema` 类型错误）、替代缓解（`cache: true` + 每次全量构建与三组测试）与后续升级路径（另开变更评估自建仓库或自托管运行器）。独立核对 `https://raw.githubusercontent.com/msys2/setup-msys2/v2/action.yml`：输入为 `msystem`、`path-type`、`update`、`install`、`pacboy`、`release`（`description: 'Retrieve and extract base installation from upstream GitHub Releases'`，`default: true`）、`location`、`platform-check-severity`、`cache`、`suppress-deprecation-warnings`，与设计文本逐项一致；`git diff ad62794..HEAD -- .github/workflows/windows-build.yml` 为空，无效 `release:` 输入已回滚
- Expected: 满足 finding 验收标准之一——工作流固定快照并运行成功，**或** design 明确改为不固定并给出理由
- Actual: 采行备选路径，`design.md:51` 已明确改为不固定并给出可核实理由；工作流取最新快照（`update: true` + `cache: true`）
- Repair guidance: 无需进一步修复；若日后要求强可复现性，按 design 所述另开变更
- Acceptance checks: `design.md` 明文「CI 不固定 MSYS2 快照」+ 理由；`windows-build.yml` 无无效输入且一次运行 success（HEAD `7c60b0b` run `49055668458`）
- Repair status: verified-resolved
- Repair notes: 修复方先试 `release: "2026-11-20"`，run 5/run 6 因输入类型错误失败（提交 `4ca94d6` 的 CI 运行结论为 `failure`），随后以 `ea263a1` 回滚并改走规划修订
- Reverification notes: 2026-12-13 本轮重新取证。原 finding 的 Expected 中「`msys2/setup-msys2` 支持的快照日期输入」与工具实际能力不符，备选路径成立且理由可独立核实

## Residual Risks

- macOS `.app` 产物未直接观测：GitHub 日志端点 403（需 admin 权限），仅到步骤级；依据为 `if(APPLE)` 分支与基线逐字等价 + macOS CI Build/Test success。若需强证据，可由 macOS 成员本地构建一次并确认 `build/fireworks_shop.app`。
- macOS 字体观感未比对：`cjkFamilies` 首项仍为 `PingFang SC`，预期与原行为一致，但无像素级对比。
- `offscreen` 平台插件的 Qt 字体库不含 `Microsoft YaHei`（195 族），截图由通用族 + 逐字形回退渲染；默认 `windows` 平台下 `cjkFamilies` 精确命中 `Microsoft YaHei`。是否需要对 `offscreen` 字体库差异另做处理，不属本变更范围。
- `macos-build.yml` 额外声明了 `workflow_dispatch` 手动触发，与 tasks 4.3「只在推送与拉取请求时触发」的字面表述不一致（不影响规格行为，且自 `c4dd74c` 起即存在）。建议后续在 tasks 文本或工作流中择一收敛。
- CI 不固定 MSYS2 快照导致的版本漂移风险由每次全量构建与三组测试兜底，属 design 已接受的风险。

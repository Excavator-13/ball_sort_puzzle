# Implementation Verification

- Change: add-windows-build-support
- Schema: spec-driven
- Verdict: FAIL
- Verified at: 2026-12-08 23:39 +0800
- Implementation roots: `D:\AI_Projects\VScode\C++\ball_sort_puzzle`
- Verified revision: `ad62794`（工作区干净，`git status --porcelain` 无输出；无未提交或未跟踪改动）

## Summary

三条规格需求、七个场景全部取得当前可执行证据：在 MSYS2 UCRT64 下从**外部空目录**独立完成配置与构建（`Configuring done` / `Generating done`，38/38 链接成功，退出码 0），`ctest` 3/3 通过（`core_rules` 0.10s、`progress_save` 0.17s、`ui_walkthrough` 41.30s），离线渲染 24 张截图；本机字体目录确认未安装 `PingFang SC` / `Hiragino Sans GB` / `Avenir Next` / `Helvetica Neue`，因此截图真实走过了备选链，中文与 `¥` 数值完整、无缺字、无裁切、无重叠；HEAD 上 Windows 与 macOS 两个 CI 工作流均为 `success`。

结论仍为 **FAIL**，由两处**低**严重度偏差决定：README 本次新增的说明把测试可执行文件的位置差异归因于「生成器不同」（实测是 `qt_standard_project_setup()` 造成，与生成器无关，并连带使 macOS 截图命令路径存疑）；Windows 工作流未按 design 固定 MSYS2 快照版本。两者都不影响「按文档配置 → 构建 → 运行 → 测试」主路径，无阻塞性缺陷。

残余风险（非 finding）：macOS 侧 `.app` 产物与字体观感未直接观测，仅由「APPLE 分支与原文件逐字等价 + CI 构建步骤 success」间接支撑；7 张含动画的截图两次运行像素哈希不同（文件名与张数稳定），动画帧不确定性属预期。

## Verification Basis

| Path or scope | Revision / content fingerprint / file inventory |
| ------------- | ---------------------------------------------- |
| `D:\AI_Projects\VScode\C++\ball_sort_puzzle`（实现与规划同一根） | `ad62794`，`git ls-files --cached --others --exclude-standard` 共 68 个文件，工作区干净 |
| `CMakeLists.txt` | `4f775ad` 版本，`if(APPLE)` 包裹 `MACOSX_BUNDLE` 与四个属性 |
| `src/ui/Theme.cpp` | `a492b4e` 版本，`cjkFamilies` / `latinFamilies` + `setFamilies()` |
| `README.md` | `75a077d` 版本，双平台小节 |
| `.github/workflows/windows-build.yml` / `macos-build.yml` | 1022 B / 839 B，`ad62794` 内容 |
| CI 运行记录 | 仓库 `Excavator-13/ball_sort_puzzle`，HEAD `ad62794` 上 Windows run#4 `48093778674`、macOS run#4 `48093778919`，均 `success` |

- `verification-state.json` SHA-256：`cb8a3605e57aee3d2ecba34026bda3a31be80ac20e572ce6fc54471944c4dccb`（68 文件）
- 采集命令：`python3 .agents/skills/openspec-e13-verify-change/scripts/verification_snapshot.py capture --root "D:/AI_Projects/VScode/C++/ball_sort_puzzle" --output <临时文件>`（验收前、验收后各一次）
- 对比命令：`... compare <before> <after>` → `{"changed": false, "roots": []}`，退出码 0
- 排除项：未额外指定 `--exclude`；脚本按 `.gitignore` 自动排除 `build/` 等构建产物，并自动排除 `implementation-notes.md` / `verification.md` / `verification-state.json`
- 范围：**全量**首次验收（无历史 `verification-state.json` 基线），无复用证据
- 不可用输入：GitHub Actions 运行日志（`/logs` 端点返回 403 "Must have admin rights"），故 CI 只到**步骤级**结论，无法取得逐测试输出与产物清单；本机无 macOS 环境

## Apply Handoff Review

`openspec/changes/add-windows-build-support/implementation-notes.md`（Updated 2026-12-08 22:46）。freshness：**修订号过时** —— notes 记 `93e42a1` + 未提交改动，当前为 `ad62794` 且工作区干净（相关改动已提交）。其实现映射与文件定位与当前代码一致，可作为调查线索使用；结论均重新独立取证，未直接沿用。

| Reminder | Disposition | Evidence |
| --- | --- | --- |
| 4.4 / 5.3 已具备证据（Windows、macOS CI 各 success） | **已确认** | API 复核 run#4 两个工作流 `conclusion=success`，sha `ad62794`，steps：Configure/Build/Test 全 success |
| 工作流已被 GitHub 解析通过 | **已确认** | 8 次运行记录存在，`on` 触发、`msystem`/`update`/`cache`/`install` 均被接受 |
| 已修复 gcc 缺失（run 1 `No CMAKE_CXX_COMPILER`） | **已确认** | `windows-build.yml` 现装 `mingw-w64-ucrt-x86_64-gcc`；README 第 31 行注明 `qt6-base` 只带运行时库；run 2/3/4 均 success |
| macOS 运行器标签改为 `macos-latest` | **已确认** | `macos-build.yml` 现为 `macos-latest`；run 3/4 正常分配到运行器（`runner_name=GitHub Actions 1000000007`） |
| CI 未固定 MSYS2 快照日期 | **确认存在偏差** → 见 V-002 | `windows-build.yml` 无 `release:` 输入，仅 `update: true` + `cache: true` |
| 截图基线为 24 张（17 张是中断结果） | **已确认** | 本机 ctest 与两次手动运行均稳定产出 24 张，文件名集合一致 |
| macOS 侧只验证构建与测试，未做观感比对 | **确认为证据缺口**（残余风险，未升为 finding） | design 已接受该风险；CI 步骤 success 只覆盖构建与 `ui_walkthrough` 行为断言 |
| `sans-serif` 通用族名行为未单独验证 | **确认为残余风险** | 备选链末项 `sans-serif` 实际由 `setStyleHint(QFont::SansSerif)` 兜底；本机 `Microsoft YaHei`（`msyh.ttc`）命中，未触及该末端分支 |
| `ucrt64\bin` 在 PATH 是本机可双击运行的隐式条件 | **已确认并已在文档显式化** | README 第 84、91、247 行写出该条件与 `windeployqt` 替代做法 |
| 无阻塞性环境问题遗留 | **已确认** | 本次验收无环境阻断；仅 CI 日志权限受限，不影响结论 |

## Checks

| Command or inspection | Result | Notes |
| --------------------- | ------ | ----- |
| `openspec status --change add-windows-build-support --json` | 通过 | 4 个产物 `done`，`isPlanningComplete=true`，17/17 任务勾选 |
| `openspec validate add-windows-build-support --type change --strict --json --no-interactive` | 通过 | `valid: true`，`issues: []`，0 失败 |
| `cmake -S . -B /tmp/vfy-build -G Ninja -DCMAKE_BUILD_TYPE=Release`（仓库外空目录） | 通过 | `Configuring done (2.9s)` / `Generating done (0.5s)`，退出码 0；`CMakeCache.txt` 存在 |
| `cmake --build /tmp/vfy-build` | 通过 | `[38/38] Linking CXX executable test_ui.exe`，退出码 0；日志与 `build.ninja` 中 bundle/Info.plist 相关条目计数为 0，无 bundle 警告 |
| `ls /tmp/vfy-build/*.exe` | 通过 | 四个目标齐全：`fireworks_shop.exe`(458554) / `test_core.exe`(161041) / `test_persistence.exe`(140947) / `test_ui.exe`(546481)，全部在构建根目录 |
| `ctest --test-dir . --output-on-failure` | 通过 | 3/3：`core_rules` 0.10s、`progress_save` 0.17s、`ui_walkthrough` 41.30s，退出码 0 |
| `FIREWORKS_SCREENSHOTS=<dir> QT_QPA_PLATFORM=offscreen ./test_ui.exe`（连续两次） | 通过 | 两次退出码 0，各 24 张，文件名集合完全一致；7 张含动画帧的 PNG 像素哈希不同（动画时序），非文字差异 |
| 截图目视核对（`02`、`04`、`07`、`05`、`13`、`18`、`24`） | 通过 | 标题、按钮、长文案、`¥30`/`¥0`/`还差 ¥30`、错误提示均完整，无方块缺字、无裁切、无重叠 |
| `ls /c/Windows/Fonts` + 用户字体目录 | 通过（用于判定场景有效性） | 无 `PingFang`/`Hiragino`/`Avenir`/`Helvetica`；有 `msyh.ttc`（雅黑）、`segoeui.ttf`、`arial.ttf` → 截图确实走备选链 |
| `QT_QPA_PLATFORM=offscreen timeout 5 ./fireworks_shop.exe` | 通过 | 退出码 124（进程存活至超时），说明 Qt 插件与依赖库解析正常、事件循环可启动 |
| `windeployqt --release fireworks_shop.exe` | 通过 | 退出码 0，生成 `platforms/qwindows.dll` 与依赖 DLL；仅告警 translations `catalogs.json` 缺失，不影响运行 |
| `pacman -Qo /ucrt64/bin/windeployqt.exe`、`ls /ucrt64/lib/cmake/Qt6` | 通过 | 两者均由 `mingw-w64-ucrt-x86_64-qt6-base 6.12.1-2` 提供，README 安装清单完整 |
| `pacman -Q` 工具链版本核对 | 通过 | gcc 16.2.0-7 / cmake 4.5.1-2 / ninja 1.13.2-1 / qt6-base 6.12.1-2，与 README 与 design 记录一致 |
| `git status --porcelain`（验收前后） | 通过 | 两次均无输出；未修改代码或规划文档 |
| Probe：`qt_standard_project_setup()` 后 `CMAKE_RUNTIME_OUTPUT_DIRECTORY` | 发现问题线索 | Ninja 与 Unix Makefiles 两种生成器均得到 `<build>/`；不调用该函数时为 `P-NOTFOUND`（即默认落回子目录）→ 位置差异源于 Qt 函数，而非生成器（见 V-001） |
| GitHub API：`/actions/runs`、`/jobs`、`/check-runs` | 通过 | HEAD `ad62794` 上 Windows run#4 `48093778674`、macOS run#4 `48093778919` 均 `success`；两步中的 Configure/Build/Test 全 `success` |

## Requirement Coverage

| Requirement / scenario | Evidence | Result |
| ---------------------- | -------- | ------ |
| R1 双平台构建与验证（总体） | 本机 Windows 全流程 + 两平台 CI 步骤级 success；`tests/CMakeLists.txt` 平台无关，两平台跑同一 CTest 套件 | 通过 |
| R1-S1 在 Windows 上配置并构建 | 仓库外空目录 `cmake` 配置成功、38/38 构建成功、四个可执行文件齐全、无 bundle 产物 | 通过 |
| R1-S2 在 Windows 上运行测试 | `ctest` 3/3 通过（规则/存档/界面流程三类），`ui_walkthrough` 41.30s 跑完全流程 | 通过 |
| R1-S3 在 macOS 上构建不受影响 | `CMakeLists.txt` 的 `if(APPLE)` 分支与基线 `93e42a1` 逐字等价（仅缩进变化）；macOS CI run#4 Build/Test 均 success | 通过（`.app` 产物未直接观测，见残余风险） |
| R2 缺少首选字体时的文字呈现（总体） | 本机无首选字体，24 张截图中文/数值完整 | 通过 |
| R2-S4 未安装首选字体的平台启动界面 | `02`、`13`、`05`、`07`、`18`、`24` 截图：中文全部正常，无缺字乱码 | 通过 |
| R2-S5 长标题与数值混排 | `13-level-three-preference-start`（`第 3 关 · 节庆橱窗` + `基础报酬 ¥30` / `偏好小费 +¥10` + 右上 `当前余额 ¥30`）、`02`、`07`（`余额不足 · 还差 ¥30`）：各自在容器内完整显示，无重叠裁切 | 通过 |
| R3 构建与运行说明可独立复现（总体） | README 命令逐条在本机复跑；安装清单与实际包集合一致 | 通过（含 V-001 的文档准确性问题） |
| R3-S6 Windows 协作者按文档首次构建 | 按 README 命令序列（`pacman` 清单 → `cmake -S . -B build -G Ninja` → `cmake --build build` → `ctest`）复跑成功；`gcc` 缺失这一历史坑已在文档与 CI 中补齐 | 通过 |
| R3-S7 运行时依赖库的解析方式有说明 | README 第 81-91 行给出三种启动方式、`C:\msys64\ucrt64\bin` 条件、缺失 `Qt6Widgets.dll` 的表现与 `windeployqt` 做法；`windeployqt` 实测可用 | 通过 |
| 提案/设计约束：不改游戏规则、盘面、结算与存档 | `git diff 93e42a1..HEAD --stat`：仅 `CMakeLists.txt`、`src/ui/Theme.cpp`、`README.md`、两个工作流与 openspec 目录；`src/core`、`src/persistence` 零改动 | 通过 |
| 设计约束：字体用回退列表、不做平台条件编译 | `Theme.cpp` 单一路径 `setFamilies()`，无 `#ifdef` | 通过 |
| 设计约束：CI 固定安装版本而非始终取最新 | `windows-build.yml` 无 `release:` 输入，仅默认最新快照 | **不通过** → V-002 |

## Findings

### V-001: README 把测试可执行文件位置差异归因于生成器，且 macOS 截图命令路径存疑

- Category: implementation
- Severity: low
- Requirement: `specs/build-portability/spec.md` R3「构建与运行说明可独立复现」；tasks 3.4「两个平台的构建、运行、测试命令成对出现」
- Evidence: `README.md:121` 新增句「注意测试可执行文件的位置随生成器不同：Windows 下直接生成在 `build/` 根目录（`build/test_ui.exe`），不在 `build/tests/` 子目录中」。独立实验：同一个最小工程分别用 `-G Ninja` 与 `-G "Unix Makefiles"` 配置，`qt_standard_project_setup()` 之后 `CMAKE_RUNTIME_OUTPUT_DIRECTORY` 均被设为顶层构建目录，`RUNTIME_OUTPUT_DIRECTORY` 目标属性同为该目录；去掉 `qt_standard_project_setup()` 的对照组该属性为 `P-NOTFOUND`（默认落回子目录）。即位置由 Qt 的 `qt_standard_project_setup()` 决定（`CMakeLists.txt:14`，基线 `93e42a1` 已存在），与生成器无关，且该 CMake 模块不含平台分支。本机实测四个可执行文件确实全部落在构建根目录。
- Expected: 位置说明应归因于 `qt_standard_project_setup()`（Qt 行为），并据此校正各平台的命令路径
- Actual: 归因为「生成器不同」；同一机制下 `README.md:115` 的 macOS 截图命令 `./build/tests/test_ui` 在文档指定的 Qt 6.12.1 组合下应指向 `build/test_ui`（该行本身来自基线，本次新增说明未纠正反而为其背书）
- Repair guidance: 把成因改为 `qt_standard_project_setup()` 将运行时输出目录设为构建根，并同步修正 macOS 截图命令路径（或改为不依赖具体路径的写法）。macOS 侧未实测，修复时若有 mac 机器宜顺带确认；此处仅需文档层面收敛，不动代码
- Acceptance checks: 在 macOS 与 Windows 各执行一次截图命令均能找到可执行文件；README 中不再出现「随生成器不同」的表述；`grep -n "build/tests/test_ui" README.md` 结果与实际布局一致
- Repair status: addressed-awaiting-verification
- Repair notes: 修改 `README.md` 两处（纯文档，未动代码）。① 第 121 行成因改为「`CMakeLists.txt` 中的 `qt_standard_project_setup()` 把运行时输出目录设为构建根目录，与生成器无关，两个平台一致」，并同时给出 `build/test_ui` 与 `build/test_ui.exe`；② 第 115 行 macOS 截图命令由 `./build/tests/test_ui` 改为 `./build/test_ui`。成因已在本机 Qt 6.12.1 源码复核：`/c/msys64/ucrt64/lib/cmake/Qt6Core/Qt6CoreMacros.cmake:3750-3751` 为 `if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY) set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})`。验收检查：`grep -n "build/tests/test_ui" README.md` 无匹配；`grep -n "qt_standard_project_setup" README.md` 命中第 121 行；实际布局核对 `build/test_ui.exe` 存在、`build/tests/test_ui.exe` 不存在；`build/tests/` 仅含 `CMakeFiles`、`CTestTestfile.cmake` 与 `*_autogen`，无任何可执行文件。macOS 侧未实测，判定依据为 Qt 行为与平台无关。
- Reverification notes: 2026-12-08 首次验收发现。macOS 判定依据为 Qt 6.12.1 的 `QtInitProject.cmake`/`qt_standard_project_setup` 行为（与平台无关）＋双生成器对照实验，非 macOS 实测

### V-002: Windows 工作流未按设计固定 MSYS2 快照版本

- Category: implementation
- Severity: low
- Requirement: `design.md` Risks / Trade-offs「MSYS2 为滚动发行版……CI 若加入，固定安装版本而非始终取最新」
- Evidence: `.github/workflows/windows-build.yml:19-27` 仅设置 `msystem: UCRT64`、`update: true`、`cache: true` 与 `install` 列表，没有 `release:`（`msys2/setup-msys2` 支持的快照日期输入），即每次运行取最新快照。`implementation-notes.md` 第 48 行自述「实际保留了默认最新快照，因为无法在本机确认可用的快照标识」
- Expected: CI 安装固定的 MSYS2 快照日期（如 `release: 2026-11-28`），使 Qt/工具链版本可复现
- Actual: 始终取最新快照，`pacman -Syu` + 最新包使构建环境随时间漂移；design 已明确指出这可能改变字体度量或平台插件行为
- Repair guidance: 在 `windows-build.yml` 的 `setup-msys2` 步骤补 `release: <一个可用的 YYYY-MM-DD>`，并跑一次工作流确认成功；若确无可用快照标识，应回到规划侧把该决策改为「不固定」并记录理由，而不是留一条未落实的约束
- Acceptance checks: 工作流文件中出现 `release:` 且一次运行 success；或 design 已明确改为不固定并给出理由
- Repair status: pending
- Repair notes: **尝试修复后受阻，需要规划侧决定，未标记为已修复。** 按 guidance 在 `windows-build.yml` 的 `setup-msys2` 增加 `release: "2026-11-20"`（run 5 报 `TypeError: Input does not meet YAML 1.2 "Core Schema" specification: release`；加引号后 run 6 同样报错）。进一步核查该 action 的 `action.yml` 与 README 后确认：`release` 是**布尔输入**（`description: 'Retrieve and extract base installation from upstream GitHub Releases'`，`default: true`），语义为「是否下载最新安装器发布版」，**不存在接受 YYYY-MM-DD 的快照日期输入**；`setup-msys2@v2` 的全部输入中也没有可用于固定 MSYS2 快照或包版本的项（`msystem`/`path-type`/`update`/`install`/`pacboy`/`release`/`location`/`platform-check-severity`/`cache`/`suppress-deprecation-warnings`）。因此 finding 的 Expected 中「`msys2/setup-msys2` 支持的快照日期输入」与工具实际能力不符，该修复目标在当前 action 下不可达。已撤销无效输入，恢复 run 4 时已验证通过的配置。建议路径：由 planning 侧（update-change）把 design 中「CI 若加入，固定安装版本而非始终取最新」改为「不固定快照并说明理由」，或另行决定自建固定仓库等高成本方案。见本字段后的结论说明。
- Reverification notes: 2026-12-08 首次验收发现。属可复现性加固项，不影响当前构建与测试通过

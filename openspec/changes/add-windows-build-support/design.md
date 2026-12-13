## Context

现有项目由 macOS 环境建立并验证：`CMakeLists.txt` 使用 `qt_add_executable(... MACOSX_BUNDLE ...)` 并设置四个 `MACOSX_BUNDLE_*` 属性，README 只给 `brew install cmake qt` 一条路径。界面字体在三处构造中写死 `PingFang SC` 与 `Avenir Next`，这两个字体族在 Windows 上不存在。

本次实测环境为 Windows + MSYS2 UCRT64（g++ 16.2.0、CMake 4.5.1、Qt 6.12.1），该环境下 38 个构建目标全部成功，`core_rules`、`progress_save`、`ui_walkthrough` 三组测试全部通过，说明限制在构建配置与文档，不在代码逻辑。动机见 proposal.md。

## Goals / Non-Goals

**Goals:**

- 让 Windows 协作者按文档从零完成配置、构建、运行与测试，不需要口头补充环境经验。
- 保持 macOS 现有构建方式与界面观感不变。
- 使界面文字在缺少首选字体的平台上按确定的备选字体呈现，而不是依赖运行时默认值。

**Non-Goals:**

- 不改变游戏规则、盘面、结算、存档任何行为对应的规格。
- 不引入新的构建系统（如 Bazel、Meson），仍使用 CMake。
- 不为 Windows 提供安装包、签名或自动分发流程。
- 不在本次变更中解决 Linux 构建，尽管改动方向与之兼容。

## Decisions

**Windows 工具链选 MSYS2 UCRT64 + MinGW-w64，而不是 MSVC。**

成员机器已有 UCRT64 下的 g++，Qt 通过 pacman 的 `qt6-base` 安装，与编译器 ABI 一致；MSVC 路线需要额外安装数 GB 的 Build Tools 并在 Qt 官网另选 `msvc2022_64` 包。代价是不能混用官方 MSVC 版 Qt 二进制，且产出的程序依赖 MinGW 与 UCRT 运行时，跨机器分发时需要一并拷贝依赖库。

**依赖安装必须以全量升级开头。**

实测只执行 `pacman -S cmake ninja qt6-base` 而不先 `pacman -Syu`，会得到链接旧 zlib 的 CMake：进程启动即退出，返回码 127 且不打印任何信息，表现为“命令没反应”。因此文档把 `pacman -Syu` 列为不可跳过的前置步骤，并把 `cmake --version` 作为安装后的确认手段。

**字体采用字体族回退列表，不做平台条件编译。**

用一次 `setFamilies` 传入「首选字体 → 系统中文字体 → 通用无衬线」，macOS 上仍命中苹方，Windows 上稳定命中雅黑。相比 `#ifdef` 分支，单一代码路径更易维护，也不必为每个新平台再改一次。备选顺序需覆盖中日韩字形的常见系统字体，避免落到不含中文字形的西文字体上。

**`MACOSX_BUNDLE` 收进 `if(APPLE)`。**

这些属性在非 Apple 平台被 CMake 忽略，保留不会导致失败，但会让构建文件携带无意义的意图，也会让后来者以为 Windows 下同样产出应用包。包起来是零风险改动。生成的程序在 Windows 上仍为普通可执行文件，不需要对应属性。

**Windows 运行方式以文档说明为主，不改为自包含分发。**

依赖库能否解析取决于系统 PATH 是否包含 Qt 的 bin 目录。文档同时给出「终端内运行」与「把 Qt bin 加入 PATH」两种方式，并说明对外分发时才需要部署依赖库。把部署产物放进仓库会让仓库体积失控，也不属于本次范围。

**CI 作为可选步骤，不阻塞本次验收。**

规格要求的可复现性可由文档加一次真实构建达成；CI 的价值在于防止回归。若本次一并加入，则在 Windows 运行器上安装 MSYS2 与 `qt6-base` 后执行配置与测试；若暂缓，应另开变更，而不是让本次验收悬空。

## Risks / Trade-offs

- [本机没有 macOS 环境，无法验证 macOS 侧未回归] → 改动的 `if(APPLE)` 与字体回退在 macOS 上等价于原行为；请 macOS 成员按原命令重新构建一次，或由可选 CI 的 macOS 任务验证。
- [MSYS2 为滚动发行版，Qt 小版本升级可能改变字体度量或平台插件行为] → 文档记录实测通过的版本组合；**CI 不固定 MSYS2 快照**：`msys2/setup-msys2@v2` 的 `release` 输入是布尔开关（控制是否下载最新安装器发布版），其全部输入（`msystem`、`path-type`、`update`、`install`、`pacboy`、`release`、`location`、`platform-check-severity`、`cache`、`suppress-deprecation-warnings`）中没有任何一项可固定快照或包版本，已核对该 action 的 `action.yml` 与 README；传入日期会因输入类型不符在读取时抛 `YAML 1.2 Core Schema` 错误。因此改用 `cache: true` 缩短耗时，并以每次运行的全量构建与三组测试作为回归闸门——版本漂移若改变行为会在 CI 直接失败，而不是靠冻结版本预防。若日后需要更强的可复现性，另开变更评估自建固定仓库或自托管运行器。
- [MinGW 构建的程序在未安装 MSYS2 的机器上无法直接运行] → 文档明确分发时使用依赖库部署步骤，并说明其适用场景。
- [`ucrt64\bin` 位于系统 PATH 是当前机器能直接双击运行的隐式条件] → 文档显式写出该条件，不把“能直接双击”当作默认成立。
- [全局 PATH 中存在 `ucrt64\bin` 会造成与其他工具链同名程序、同名动态库混用的风险] → 属于机器级配置，不在仓库范围内；文档只提示存在该影响，不擅自修改机器环境。

## Migration Plan

无数据迁移。已有 `build` 目录的用户在切换编译器或生成器后需删除该目录重新配置；README 的 Windows 章节在首次使用时即覆盖此情况。回滚方式为撤销本次对构建文件与字体的改动，不影响存档与进度文件。

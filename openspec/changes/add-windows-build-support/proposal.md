## Why

现有 Demo 只在 macOS 上被构建和验证过，README 的构建步骤也只有 `brew install cmake qt`。组内 Windows 成员克隆仓库后无法按文档复现，实际尝试中连续踩到「直接 `pacman -S` 装出跑不起来的 cmake」和「找不到 Qt 动态库」两个问题，排查成本远超构建本身。同一份代码已在 Windows 上通过全部三组测试，说明限制来自构建与文档，而不是代码本身。

## What Changes

- 在 README 中新增 Windows 构建章节：MSYS2 UCRT64 路线、`pacman -Syu` 前置条件、配置与构建命令、运行时的两种方式。
- 界面字体改为带回退链的字体族集合，使未安装 `PingFang SC` / `Avenir Next` 的平台仍按确定的字体排版，而不是依赖 Qt 的隐式默认回退。
- 把 `MACOSX_BUNDLE` 及其四个属性收进 `if(APPLE)`，让非 Apple 平台的构建配置不再携带无效设置。
- 可选：为仓库增加 Windows CI 任务，使「能否在 Windows 构建」由自动化回答，而不是靠人试。

## Capabilities

### New Capabilities

- `build-portability`: 同一份源码在 macOS 与 Windows 上均可配置、构建、运行并通过同一套测试，且界面文字在缺少首选字体的平台上仍完整呈现。

### Modified Capabilities

## Impact

- `README.md`：新增 Windows 环境要求与构建、运行、测试步骤。
- `CMakeLists.txt`：`MACOSX_BUNDLE` 相关属性改为仅在 Apple 平台生效。
- `src/ui/Theme.cpp`：`displayFont`、`bodyFont`、`numericFont` 三处字体构造改为字体族回退列表。
- 可选新增 `.github/workflows/` 下的 Windows 构建任务。
- 不涉及游戏规则、盘面、结算与存档逻辑，`fireworks_core` 与 `fireworks_persistence` 不产生平台相关改动。

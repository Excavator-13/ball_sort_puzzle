## 1. 构建配置跨平台化

- [x] 1.1 将 `MACOSX_BUNDLE` 参数与四个 `MACOSX_BUNDLE_*` 属性收进 `if(APPLE)` 块，非 Apple 平台不再携带这些设置；验证方式：在 Windows 删除 `build` 后重新配置，`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` 输出 `Configuring done`，且 `build/CMakeCache.txt` 存在
- [x] 1.2 确认非 Apple 平台不再生成应用包相关目标属性；验证方式：构建后 `build/fireworks_shop.exe` 存在且可直接运行，构建日志中无 bundle 相关警告
- [x] 1.3 在 Windows UCRT64 下从空 `build` 完整构建一次；验证方式：`cmake --build build` 结束返回 0，产出 `fireworks_shop.exe`、`test_core.exe`、`test_persistence.exe`、`test_ui.exe` 四个文件

## 2. 界面字体回退

- [x] 2.1 将 `src/ui/Theme.cpp` 中 `displayFont`、`bodyFont`、`numericFont` 三处的单一字体族改为字体族回退列表（首选字体 → 系统中文字体 → 通用无衬线），数值字体同样处理；验证方式：三处不再出现只传单个字体族的构造，且构建通过
- [x] 2.2 确认回退链覆盖常见中文字形字体，避免落到不含中文的字体；验证方式：在回退列表中逐一确认每个候选字体在目标平台存在，最后一个候选为通用族
- [x] 2.3 在 Windows 上导出界面截图并逐张检查文字完整性；验证方式：`FIREWORKS_SCREENSHOTS=<目录> QT_QPA_PLATFORM=offscreen ./build/test_ui.exe` 生成与变更前相同数量的截图，标题、按钮文案、`¥` 数值均无缺字、裁切或重叠

## 3. 构建文档

- [x] 3.1 在 `README.md` 新增 Windows 章节，含 MSYS2 UCRT64 前置条件、`pacman -Syu` 不可跳过的说明、CMake/Ninja/Qt 安装命令；验证方式：章节中的每条命令在干净环境可原样执行，无占位符或未解释的路径
- [x] 3.2 章节内写明安装后的确认步骤（`cmake --version` 应输出正常版本号），并说明启动即退出且无输出即代表缺依赖库；验证方式：按该确认步骤能在依赖损坏时得到明确判断
- [x] 3.3 章节内写明运行与测试方式，覆盖“终端内运行”“将 Qt bin 加入 PATH 后运行”“对外分发时部署依赖库”三种情形；验证方式：三种情形各自在文档中有可执行命令，无隐含前提
- [x] 3.4 保留并标注 macOS 章节与 Windows 章节的对应关系，注明两个平台均已实测；验证方式：README 中两个平台的构建、运行、测试命令成对出现

## 4. 持续集成

- [x] 4.1 新增 Windows 构建工作流：使用运行器上的 MSYS2 环境安装 `qt6-base`、`cmake`、`ninja`，依次执行配置、构建与测试；验证方式：工作流文件语法可被解析，步骤与 README 命令一致，`ctest` 以非零退出码作为失败条件
- [x] 4.2 新增 macOS 构建工作流任务，使用与 README 一致的 `brew` 依赖与配置命令，用于守护 `if(APPLE)` 改动；验证方式：任务中包含构建与测试步骤，且不依赖本机环境
- [x] 4.3 工作流只在推送与拉取请求时触发，并缓存依赖安装以控制时长；验证方式：触发条件明确写在工作流配置中，重复运行不会重复完整下载
- [x] 4.4 推送后确认工作流在两个平台均通过；验证方式：首次运行结果为成功，失败时按日志修正后重跑至通过

## 5. 集成验证

- [x] 5.1 在 Windows 上运行完整测试套件；验证方式：`ctest --test-dir build --output-on-failure` 三组测试全部通过，`ui_walkthrough` 完成全流程
- [x] 5.2 确认游戏行为未受影响；验证方式：对比变更前后的界面截图，盘面、成品、结算与商店页面的布局与文案一致，仅字体度量存在合理差异
- [x] 5.3 确认非目标平台无回归；验证方式：macOS 成员或 macOS CI 任务按原命令构建成功，并产出应用包

# 分拣小店 · 烟花铺（Fireworks Shop Demo）

一个可独立试玩的桌面 Demo（macOS / Windows）：接顾客订单，把彩球分拣成烟花，按成品顺序燃放并结算收入；用赚到的钱购买工作台灯牌或星形烟花，在下一单看见变化。

- C++17 + Qt 6 Widgets + CMake
- 标准 C++ 游戏规则与 Qt 界面分离
- 三关固定盘面，第三关同一盘面提供普通单 / 偏好单
- 本地版本化 JSON 存档（余额、已购外观、已开放关卡）

## 环境要求

两个平台均已实测：各自从空目录完成一次配置、构建与全量测试。

### macOS

- macOS 13 或更新版本（验证环境：macOS 27.2.1 / Apple Silicon）
- Xcode Command Line Tools（`xcode-select --install`）
- CMake ≥ 3.21
- Qt ≥ 6.5（验证环境：Qt 6.12.1，Homebrew）

```bash
brew install cmake qt
```

### Windows

- Windows 10 或更新版本（验证环境：Windows + MSYS2 UCRT64）
- [MSYS2](https://www.msys2.org/)，使用其中的 **MSYS2 UCRT64** 环境
- MinGW-w64 的 g++ 编译器，以及 CMake ≥ 3.21、Ninja、Qt ≥ 6.5，均由 MSYS2 提供（验证组合：g++ 16.2.0、CMake 4.5.1、Ninja 1.13.2、Qt 6.12.1）

注意 `qt6-base` 只带 `gcc-libs` 等运行时库，不含编译器本身，因此 `gcc` 需要单独安装。

**安装依赖前必须先做全量升级。** MSYS2 是滚动发行版，只装新包而不做 `pacman -Syu`，会得到链接旧版依赖的 CMake：进程启动即退出，返回码 127，且不打印任何错误，表现为“命令没有反应”。

在 MSYS2 UCRT64 终端中依次执行：

```bash
pacman -Sy --needed msys2-keyring   # 先更新密钥环，避免验签失败
pacman -Syu                         # 全量升级；若提示关闭终端，重开后再次执行
pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
                   mingw-w64-ucrt-x86_64-cmake \
                   mingw-w64-ucrt-x86_64-ninja \
                   mingw-w64-ucrt-x86_64-qt6-base
```

安装后确认：

```bash
cmake --version                 # 应输出 cmake version x.y.z
ls /ucrt64/lib/cmake/Qt6        # 应能看到 Qt6Config.cmake 等文件
```

若 `cmake --version` 没有任何输出，追加 `echo "exit=$?"` 查看返回码；返回 127 表示缺少运行时依赖库，通常源于跳过了 `pacman -Syu`。

## 构建与运行

以下命令均在仓库根目录执行。启动后直接进入订单台，新档余额为 `¥0`，只开放第一关。

### macOS

```bash
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

open build/fireworks_shop.app
# 或直接运行：
# ./build/fireworks_shop.app/Contents/MacOS/fireworks_shop
```

### Windows

在 **MSYS2 UCRT64** 终端中执行，路径使用 `/d/...` 形式的挂载路径：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

产物是单个可执行文件 `build/fireworks_shop.exe`（非 Apple 平台不生成应用包）。启动方式有三种：

1. 在 MSYS2 UCRT64 终端中运行：`./build/fireworks_shop.exe`
2. 若已把 `C:\msys64\ucrt64\bin` 加入系统 PATH，可直接双击 `build\fireworks_shop.exe`
3. 需要分发给未安装 MSYS2 的机器时，先部署依赖库再连同整个目录分发：

```bash
windeployqt --release build/fireworks_shop.exe
```

所需动态库（`Qt6Core`、`Qt6Gui`、`Qt6Widgets` 及 MinGW 运行时）位于 `C:\msys64\ucrt64\bin`。该目录既不在 PATH、也没有部署依赖库时，直接双击会提示找不到 `Qt6Widgets.dll`。

## 运行测试

两个平台使用同一条命令。Windows 下请在 MSYS2 UCRT64 终端中执行。

```bash
ctest --test-dir build --output-on-failure
```

CTest 包含三组测试：

| 测试 | 覆盖内容 |
| --- | --- |
| `core_rules` | 移动合法性、锁定成品、撤销 / 重开、三关参考走法、偏好判定、单次结算、购买与关卡经济 |
| `progress_save` | 存档缺失、版本字段、JSON 往返、损坏存档、写入失败与重试、失败不破坏旧档 |
| `ui_walkthrough` | 真实 Qt 控件上的接单、选中 / 非法落点、三关行走、灯牌 / 星形两条消费路径、结算、存档恢复、连点与失败重试 |

`ui_walkthrough` 默认使用 offscreen 平台，不弹出窗口；需要在真实窗口中重放并生成截图时按平台执行：

```bash
# macOS
QT_QPA_PLATFORM=cocoa \
FIREWORKS_SCREENSHOTS="$PWD/build/cocoa-screenshots" \
./build/test_ui

# Windows（MSYS2 UCRT64 终端，默认使用 windows 平台，会弹出窗口）
FIREWORKS_SCREENSHOTS="$PWD/build/shots" ./build/test_ui.exe
```

截图会写入 `build/screenshots`（CTest）或上面指定的目录，可用于核对演示状态。测试可执行文件与主程序一样输出到构建根目录（`build/test_ui`、`build/test_ui.exe`）：`CMakeLists.txt` 中的 `qt_standard_project_setup()` 会把运行时输出目录设为构建根目录，与使用的生成器无关，两个平台一致。

## 玩法与操作

1. 在订单台选择已开放的关卡接单。第一关通关后开放第二关，第二关交货后开放第三关；已开放关卡可反复接单。
2. 分拣时点击一根非空、未完成成品的管，选中其顶球；空管或有空位且顶球同色的管会高亮。再次点击已选管可取消选择。
3. 点击高亮的落点完成一次移动。点击非法落点（满管、顶部异色）不会改变盘面和历史，选中状态与高亮保持。
4. 一根管装满 4 颗同色球时，会就地变成对应颜色的烟花；该管退出普通移球，只有撤销 / 重开可以还原。
5. 所有球都做成烟花后可点击「交货」。交货后按本局完成顺序逐发燃放，展示基础报酬、小费和新余额。
6. 撤销恢复最后一次有效移动前的盘面与完成顺序；重开恢复同一订单初始盘面并清空历史，订单类型保持不变。
7. 「放弃订单」清除本局移球进度，余额和关卡进度不变。

## 演示脚本（首次接触的同学也能独立走完）

### 0. 准备新档

```bash
# macOS
rm -f "$HOME/Library/Application Support/FireworksShop/FireworksShopDemo/progress.json"
open build/fireworks_shop.app

# Windows（MSYS2 UCRT64 终端）
rm -f "$APPDATA/FireworksShop/FireworksShopDemo/progress.json"
./build/fireworks_shop.exe
```

订单台应显示余额 `¥0`，只有第一关可接。存档路径由 Qt `QStandardPaths::AppDataLocation` 决定，组织名 / 应用名在 `src/app/main.cpp` 中设置：macOS 落在 `~/Library/Application Support/`，Windows 落在 `%APPDATA%\`（即 `C:\Users\<用户名>\AppData\Roaming\FireworksShop\FireworksShopDemo\progress.json`）。

### 1. 第一关：两发烟花

接「第一单」：

1. 选中第 2 管（自下而上 `BBB R`），顶球是红球；第 1 管（`RRR`）应出现绿色落点高亮。
2. 点击第 1 管，红球落入，第 1 管做成红色烟花，完成顺序出现「红色」。
3. 选中第 3 管（`B`），点击第 2 管，蓝色烟花完成。
4. 「交货 · 获得 ¥30」→ 结算页按「红色 → 蓝色」燃放，新余额 `¥30`。

去外观商店：两件商品各 `¥30`，买下任意一件后余额为 `¥0`，另一件立即显示「余额不足 · 还差 ¥30」。

### 2. 第二关：空管周转

回到订单台，第二关已开放。灯牌若已购买，会出现在盘面上方。

参考走法（A–D 从左到右；`AD` 表示把 A 的顶球移到 D）：

```text
AD  CD  AC  BA  BA  BD  BD
```

完成后交货，完成顺序为「绿色 → 红色 → 蓝色」，余额再 `+¥30`，第三关开放。此单不涉及偏好小费。

### 3. 第三关：偏好单

在订单台接「偏好单 · 小费 +10」。第三关的普通单和偏好单使用完全相同的初始盘面；偏好单另外显示“红色第一个、蓝色最后一个”的实时状态。

参考走法（可解，达成偏好）：

```text
AE AF BA BE BA BF DB DF CD CE CF CD BE
```

完成后侧栏显示「已达成 · 小费 +¥10」，完成顺序为「红色 → 绿色 → 黄色 → 蓝色」，交货结算 `¥30 + ¥10 = ¥40`。如果已购买星形烟花，本次及以后的交货燃放都会变成星形。

### 4. 第三关：普通单 / 顺序冲突

再次接第三关偏好单，使用另一条合法走法：

```text
AE AF BA BE BA BF DE DF CD CE CF CD
```

蓝色会在第二发完成，侧栏当场显示「顺序冲突」，但仍然可以做完盘面并领取基础报酬 `¥30`。想补救时按「撤销」退回造成冲突的移动，偏好状态会重新计算为「待达成」。

### 5. 存档验证

关闭应用再打开：

- 余额、已购灯牌 / 星形烟花、已开放关卡均应恢复；
- 订单台可继续接单；
- 已购灯牌自动出现在后续分拣盘面，已购星形烟花自动用于后续交货燃放。

## 规则与固定内容

每管容量 4。三关初始盘面（自下而上）：

| 关卡 | 管序列（A→F） | 基础报酬 | 偏好 |
| --- | --- | --- | --- |
| 1 玻璃橱窗 | `RRR / BBBR / B` | ¥30 | 无 |
| 2 后巷工作台 | `RRGB / BBRR / GGGB / -` | ¥30 | 无 |
| 3 节庆橱窗 | `RRGB / GRBR / YGBY / YYGB / - / -` | ¥30 | 红先、蓝后，小费 ¥10 |

颜色：`R` 红、`G` 绿、`B` 蓝、`Y` 黄、`-` 空管。

经济：新档余额 0；每关基础报酬 30；偏好小费 10；两件外观各 30。首单可买任意一件；完成第二关后可买齐两件。每次接单是独立一局，重接完成后可再获得一次报酬。

## 实现结构

```text
CMakeLists.txt
src/
  core/          # 不依赖 Qt：Color / Board / SortingSession / Levels / Progress
  persistence/   # SaveStore：版本化 JSON、QStandardPaths、QSaveFile 原子提交
  ui/            # Theme、订单台、分拣盘面、结算、商店、主窗口
  app/main.cpp   # 应用入口
tests/
  test_core.cpp
  test_persistence.cpp
  test_ui.cpp
openspec/changes/archive/2026-12-08-fireworks-shop-demo/   # 变更提案、设计和验收记录
```

几个关键实现选择：

- **规则即状态**：完成成品由“满管且同色”推导；完成顺序单独保存，撤销时整体恢复快照（盘面 + 顺序），避免画面与规则不同步。
- **快照历史**：每次合法移动前压入完整 `BoardState`，非法点击不写历史；撤销只弹出一份快照。
- **单次结算**：`SortingSession::deliver()` 先在内存中把本局标为已交付，再交给界面写盘；连点交货不会重复发钱。
- **先写盘后提交**：购买和交货先计算候选局外状态并 `QSaveFile::commit()`，成功后才替换内存状态；失败保留“重试保存”入口，存档不会出现部分更新。
- **外观与规则解耦**：商品只记 ID，灯牌和星形绽放由界面按购买状态绘制，不改变订单条件、分拣或结算。
- **绘制与状态解耦**：`SortingBoardWidget` 只读取 `SortingSession`；动画由本次 `MoveResult` 派生，撤销 / 重开时取消动画并按规则状态重绘。

## 常见问题

**CMake 找不到 Qt（macOS）**：确认 `brew --prefix qt` 正常，并显式传入 `-DCMAKE_PREFIX_PATH`。

**`cmake` 命令没有输出、也没有任何反应（Windows）**：用 `cmake --version; echo "exit=$?"` 查看返回码。返回 127 表示缺少运行时依赖库，通常是安装依赖时跳过了 `pacman -Syu`；执行全量升级后再重装 CMake 即可。

**双击 exe 提示找不到 `Qt6Widgets.dll`（Windows）**：`C:\msys64\ucrt64\bin` 不在系统 PATH 中。改在 MSYS2 UCRT64 终端里运行，或执行 `windeployqt --release build/fireworks_shop.exe` 部署依赖库。

**想从头演示**：删除上面的 `progress.json`，重新启动即回到新档。

**无图形环境运行测试**：`ctest` 已为 UI 测试设置 `QT_QPA_PLATFORM=offscreen`，Windows 同样适用。真实窗口重放见「运行测试」一节的分平台命令。

**应用窗口没有出现**：直接从终端运行可执行文件查看 Qt 错误输出——macOS 为 `./build/fireworks_shop.app/Contents/MacOS/fireworks_shop`，Windows 为 `./build/fireworks_shop.exe`；确认 Qt 与构建时使用的一致。

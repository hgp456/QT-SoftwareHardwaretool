# 智能嵌入式系统课程工具

《智能嵌入式系统设计》中任务优先级、划分与调度算法的图形化实现。

这个版本做了跨平台重构，核心目标有两个：

1. **桌面端**：Qt 6 图形界面，支持导入任务、查看划分结果、任务关系图和甘特图。
2. **嵌入式端**：算法核心是完全独立的 C++17 静态库，不依赖 Qt、Boost、Python，可以直接交叉编译到嵌入式平台。

## 目录结构

```
core/            纯 C++17 算法核心（无 Qt / Boost / Python）
  include/       公开头文件
  src/           算法、输入解析、算法 runner、无 GUI CLI
ui/              Qt 6 桌面界面
  mainwindow.*   主窗口 + 侧边导航
  algorithmpage.* 统一的算法工作区
  taskinputpanel.* 复用输入表单
  resultview.*   统一的文本 / 关系图 / 甘特图结果面板
  ganttchartwidget.* 原生 Qt 甘特图（不再依赖 matplotlib）
  svggraphview.* Graphviz SVG 查看器
  helpdialog.*   内置 Qt Help 手册
resources/       QSS、帮助文档、内置示例、图标（编译进 qrc）
tools/qt/        Bazel 的 Qt 6 本地 SDK 发现规则
```

### 核心与界面的边界

`core` 不包含任何 `QString`、`QVector`、`QObject` 或 Qt 头文件：

- 输入统一为 `embedded::TaskSet`（`std::vector` / `std::string`）。
- 输出统一为 `embedded::CoreResult`：`std::string` 文本、DOT 文本、纯数据 `GanttInfo`。
- Qt 层只负责把 `TaskSet` 交给核心，把 `CoreResult` 转成界面模型并渲染。

因此嵌入式版本可以直接链接 `libembedded_core.a`，或者在自定义入口中调用：

```cpp
embedded::TaskSet taskSet = ...;
std::string error;
embedded::CoreResult result = embedded::runCoreAlgorithm("hspa", taskSet, &error);
```

`core_cli` 是同一套核心的无 GUI 命令行入口，可用来在目标板上做冒烟测试。

## 构建

### 依赖

- C++17 编译器
- Qt 6.4+（仅桌面端；需要 Widgets、Svg、SvgWidgets、Help；Ubuntu 24.04 的 Qt 6.4.2 可用）
- Graphviz（可选，仅用于桌面端关系图渲染；缺失时文本结果和甘特图仍可用）

不再需要 Boost、Python、matplotlib、numpy、seaborn。

### Bazel（推荐）

```bash
# Bazel 通过 qmake -query 自动发现 Qt 6。
# 如果 qmake 不在 PATH：
export QT_ROOT=/opt/homebrew/opt/qt      # macOS Homebrew
# export QT_ROOT=/path/to/Qt/6.x/gcc_64  # Linux

bazel build //:core_cli //:embedded_design_tool
bazel test  //:core_smoke //:gui_smoke //:help_smoke
bazel run   //:embedded_design_tool
```

目标：

| 目标 | 说明 |
|---|---|
| `//:core` | 纯 C++ 静态库，嵌入式版本直接链接 |
| `//:core_cli` | 无 Qt 的命令行入口 |
| `//:embedded_design_tool` | Qt 桌面程序 |

Ubuntu 24.04 依赖：

```bash
sudo apt install cmake ninja-build qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools graphviz
```

### CMake（保留）

```bash
cmake --preset macos-debug          # 或 macos-release
cmake --build --preset macos-debug
ctest --test-dir build/macos-debug --output-on-failure
```

Linux / Windows 使用默认 preset 并传入 Qt 路径：

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
cmake --build build
```

只构建可移植核心（不依赖 Qt）：

```bash
cmake --preset core-only
cmake --build --preset core-only
./build/core-only/core_cli --smoke-test --samples resources/samples
```

## 无界面运行

```bash
# 运行单个任务文件
./build/core-only/core_cli --algo hspa --file resources/samples/hspa.txt

# 输出 DOT 图
./build/core-only/core_cli --algo hspa --file resources/samples/hspa.txt --dot graph.dot

# 冒烟测试
./build/core-only/core_cli --smoke-test --samples resources/samples
```

支持的算法 id：`taspa`、`muppa`、`mmm`、`kl`、`hspa`、`hspa-cp`、`hspa-ga`。

## 桌面端功能

- 左侧导航 + 首页算法卡片。
- 每个算法页复用同一套输入表单，按算法自动显示/隐藏字段。
- 结果直接内嵌在页面中，不再弹出多个独立窗口。
- 关系图：Graphviz dot 渲染为 SVG，支持缩放、适应窗口、导出 SVG。
- 甘特图：原生 Qt 绘制，支持缩放、导出 PNG/SVG。
- 内置示例（`resources/samples`），无需准备外部文件即可演示。
- 内置 Qt Help 手册，macOS/Linux/Windows 行为一致。
- 批量运行：HSPA / HSPA 关键路径支持选择任务集文件夹，统计平均调度长度和平均耗时。

## 输入格式

各类任务文件使用空行分隔数据段，矩阵每行一个任务，元素用逗号或空格分隔。

- **TaPSA**：任务数、软件执行时间、释放时间、依赖矩阵
- **MuPPA**：核心数、任务数、软件执行时间、释放时间、依赖矩阵
- **MMM**：任务数、模块数、模块最大任务数、通信矩阵
- **KL**：任务数、通信矩阵
- **HSPA 系列**：核心数、FPGA 数、任务数、软件执行时间、硬件执行时间、面积、面积约束、释放时间、通信矩阵

参考 `resources/samples/` 或 `软硬件文件/` 下的示例。

## 嵌入式移植说明

更完整的接入示例、无文件系统/无异常配置和交叉编译说明见 [docs/EMBEDDED.md](docs/EMBEDDED.md)。

- `core` 只使用标准库容器、字符串和算法（`std::ifstream` 仅在文件解析入口使用）。
- 目标板如果没有文件系统，可以直接构造 `embedded::TaskSet`，或使用 `parseTaskSetText` 处理内存中的文本，不经过文件 IO。
- 关系图 DOT 文本由核心生成，但核心不调用 Graphviz；目标板可以忽略或自行落盘。
- 甘特图数据是纯结构体 `GanttInfo`，目标板可以自行绘制或上报。
- 随机算法（HSPA-GA、KL 初始划分）如需可复现结果，可在目标板上固定随机种子。

## 原版本

原始 Windows / Qt Creator 工程保留在 `master` 分支。当前跨平台重构在独立分支 `refactor/cross-platform`，未修改 `master`。

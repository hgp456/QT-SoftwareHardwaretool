# 嵌入式版本接入说明

`core/` 是独立的 C++17 静态库，不依赖 Qt、Boost、Python，也不依赖桌面端的任何资源。桌面程序只是它的一层可视化外壳。

## 最小调用方式

```cpp
#include "algorithm_runner.h"

embedded::TaskSet taskSet;
taskSet.taskCount = 3;
taskSet.coreCount = 2;
taskSet.fpgaCount = 1;
taskSet.softExecTime = {4, 5, 4};
taskSet.hardExecTime = {2, 3, 1};
taskSet.hardwareArea = {4, 2, 4};
taskSet.areaConstraint = 8;
taskSet.releaseTime = {0, 0, 0};
taskSet.communicationCost = {
    {0, 1, 0},
    {0, 0, 2},
    {0, 0, 0},
};

std::string error;
embedded::CoreResult result = embedded::runCoreAlgorithm("hspa", taskSet, &error);
if (!error.empty()) {
    // 处理错误
}

// result.text      纯文本结果
// result.dotSource Graphviz DOT 文本（目标板可以忽略）
// result.ganttInfo 纯数据，可自行绘制或上报
```

## 构建

CMake：

```bash
cmake -S . -B build-embedded -G Ninja \
  -DEMBEDDED_TOOL_BUILD_GUI=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-embedded
```

只取静态库：

```bash
# 产物：build-embedded/libembedded_core.a
```

Bazel：

```bash
bazel build //:core
# 产物：bazel-bin/libcore.a
```

交叉编译时把 `CMAKE_CXX_COMPILER` / `CMAKE_SYSROOT` 指向目标工具链即可；`core` 没有平台相关的构建步骤。

## 无文件系统 / 无异常 / 无 RTTI

- **无文件系统**：定义 `EMBEDDED_CORE_NO_FILE_IO`（CMake 选项同名），
  `parseTaskSetFile` 会返回错误，使用 `parseTaskSetText` 或直接构造 `TaskSet`。
- **无异常**：`runCoreAlgorithm` 的 `try/catch` 已在预处理阶段按编译器能力关闭，
  可以直接使用 `-fno-exceptions`。
- **无 RTTI**：核心不使用 `dynamic_cast` / `typeid`，可以使用 `-fno-rtti`。

已在本机用以下组合验证通过：

```bash
cmake -S . -B /tmp/core-noexc -G Ninja \
  -DEMBEDDED_TOOL_BUILD_GUI=OFF \
  -DCMAKE_CXX_FLAGS="-fno-exceptions -fno-rtti"
cmake --build /tmp/core-noexc
/tmp/core-noexc/core_cli --smoke-test --samples resources/samples
```

## 依赖与运行时

- 标准库：`std::vector`、`std::string`、`std::random`、`std::algorithm`。
- 文件 IO 只在 `parseTaskSetFile` 中使用，可关闭。
- 不调用 Graphviz；DOT 只是字符串。
- 不依赖任何 GUI 组件；`GanttInfo` 是纯 POD 结构。
- `HSPA-GA` 和 `KL` 的初始划分使用随机数；需要可复现结果时固定随机种子即可。

## 内存注意事项

算法按任务数分配 `std::vector`，主要内存开销来自：

- `TaskSet.communicationCost`：N×N 矩阵；
- `Taspa` 的优先级/顺序数组：O(N)；
- `hspa` / `hspa_ga` 的任务、核心、FPGA 列表：O(N + 核心数 + FPGA 数)。

任务规模较大时，建议在目标板上限制 N，或把通信矩阵改为稀疏表示后替换 `TaskSet` 的输入层。

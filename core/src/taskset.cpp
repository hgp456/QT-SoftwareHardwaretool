#include "taskset.h"

#include <cstdlib>
#include <sstream>

#ifndef EMBEDDED_CORE_NO_FILE_IO
#include <fstream>
#endif

namespace embedded {
namespace {

using Block = std::vector<std::string>;
using Blocks = std::vector<Block>;

std::string trim(const std::string &value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

Blocks splitBlocks(const std::string &text)
{
    Blocks blocks;
    Block current;
    std::istringstream stream(text);
    std::string line;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        line = trim(line);
        if (line.empty()) {
            if (!current.empty()) {
                blocks.push_back(current);
                current.clear();
            }
            continue;
        }
        current.push_back(line);
    }
    if (!current.empty())
        blocks.push_back(current);

    return blocks;
}

bool parseInts(const std::string &line, std::vector<int> *values, std::string *error, const std::string &context)
{
    std::string normalized = line;
    for (char &ch : normalized) {
        if (ch == ',' || ch == '\t' || ch == '\r')
            ch = ' ';
    }

    std::istringstream stream(normalized);
    std::string token;
    while (stream >> token) {
        char *end = nullptr;
        const long value = std::strtol(token.c_str(), &end, 10);
        if (end == token.c_str() || *end != '\0') {
            if (error)
                *error = context + "：无法解析数值“" + token + "”";
            return false;
        }
        if (value < 0) {
            if (error)
                *error = context + "：数值不能为负数（" + token + "）";
            return false;
        }
        values->push_back(static_cast<int>(value));
    }
    return true;
}

bool parseBlock(const Block &block, std::vector<int> *values, std::string *error, const std::string &context)
{
    for (const std::string &line : block) {
        if (!parseInts(line, values, error, context))
            return false;
    }
    return true;
}

bool parseMatrix(const Blocks &blocks, std::size_t firstBlock, int taskCount,
                 std::vector<std::vector<int>> *matrix, std::string *error)
{
    if (firstBlock >= blocks.size()) {
        if (error)
            *error = "缺少依赖/通信矩阵（期望 " + std::to_string(taskCount) + " 行）";
        return false;
    }

    std::vector<std::vector<int>> rows;
    for (std::size_t i = firstBlock; i < blocks.size(); ++i) {
        for (const std::string &line : blocks[i]) {
            std::vector<int> row;
            if (!parseInts(line, &row, error, "依赖/通信矩阵第 " + std::to_string(rows.size() + 1) + " 行"))
                return false;
            rows.push_back(std::move(row));
        }
    }

    if (static_cast<int>(rows.size()) != taskCount) {
        if (error)
            *error = "依赖/通信矩阵应有 " + std::to_string(taskCount) + " 行，实际为 "
                     + std::to_string(rows.size()) + " 行";
        return false;
    }

    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (static_cast<int>(rows[i].size()) != taskCount) {
            if (error)
                *error = "依赖/通信矩阵第 " + std::to_string(i + 1) + " 行应有 "
                         + std::to_string(taskCount) + " 列，实际为 "
                         + std::to_string(rows[i].size()) + " 列";
            return false;
        }
    }

    *matrix = std::move(rows);
    return true;
}

bool firstValue(const Blocks &blocks, std::size_t index, int *value)
{
    if (index >= blocks.size() || blocks[index].empty())
        return false;
    std::vector<int> values;
    std::string error;
    if (!parseBlock(blocks[index], &values, &error, "第 " + std::to_string(index + 1) + " 段") || values.empty())
        return false;
    *value = values.front();
    return true;
}

bool parseVectorBlock(const Blocks &blocks, std::size_t index, std::vector<int> *target,
                      const std::string &name, std::string *error)
{
    if (index >= blocks.size()) {
        if (error)
            *error = "缺少“" + name + "”（第 " + std::to_string(index + 1) + " 段）";
        return false;
    }
    std::vector<int> values;
    if (!parseBlock(blocks[index], &values, error, name))
        return false;
    *target = std::move(values);
    return true;
}

bool requireSize(const std::vector<int> &values, int expected, const std::string &name, std::string *error)
{
    if (static_cast<int>(values.size()) == expected)
        return true;
    if (error)
        *error = name + "应有 " + std::to_string(expected) + " 个值，实际为 "
                 + std::to_string(values.size()) + " 个";
    return false;
}

bool validate(TaskSet *taskSet, InputMode mode, std::string *error)
{
    if (taskSet->taskCount <= 0) {
        if (error)
            *error = "任务数量必须大于 0";
        return false;
    }

    const int n = taskSet->taskCount;
    const bool needsSoftTime = mode != InputMode::GraphPartition && mode != InputMode::ModulePartition;
    const bool needsRelease = mode == InputMode::TaskPriority || mode == InputMode::MultiProcessor
                              || mode == InputMode::HardwareSoftware;
    const bool needsHardware = mode == InputMode::HardwareSoftware;

    if (needsSoftTime && !requireSize(taskSet->softExecTime, n, "任务执行时间", error))
        return false;
    if (needsHardware) {
        if (!requireSize(taskSet->hardExecTime, n, "任务硬执行时间", error))
            return false;
        if (!requireSize(taskSet->hardwareArea, n, "任务面积表", error))
            return false;
    }

    if (needsRelease) {
        if (taskSet->releaseTime.empty()) {
            taskSet->releaseTime.assign(n, 0);
        } else if (!requireSize(taskSet->releaseTime, n, "任务释放时间", error)) {
            return false;
        }
    }

    if (mode == InputMode::ModulePartition) {
        if (taskSet->modulesNum <= 0) {
            if (error)
                *error = "模块数量必须大于 0";
            return false;
        }
        if (taskSet->maxTasksPerModule <= 0) {
            if (error)
                *error = "模块最大任务数必须大于 0";
            return false;
        }
    }

    return true;
}

} // namespace

ParseResult parseTaskSetText(const std::string &text, InputMode mode)
{
    ParseResult result;
    const Blocks blocks = splitBlocks(text);
    if (blocks.empty()) {
        result.error = "文件内容为空";
        return result;
    }

    TaskSet &task = result.data;

    switch (mode) {
    case InputMode::TaskPriority: {
        if (!firstValue(blocks, 0, &task.taskCount)) {
            result.error = "缺少任务数量（第 1 段）";
            return result;
        }
        if (!parseVectorBlock(blocks, 1, &task.softExecTime, "任务执行时间", &result.error))
            return result;
        if (!parseVectorBlock(blocks, 2, &task.releaseTime, "任务释放时间", &result.error))
            return result;
        if (!parseMatrix(blocks, 3, task.taskCount, &task.communicationCost, &result.error))
            return result;
        break;
    }
    case InputMode::MultiProcessor: {
        if (!firstValue(blocks, 0, &task.coreCount)) {
            result.error = "缺少调度核心数（第 1 段）";
            return result;
        }
        if (!firstValue(blocks, 1, &task.taskCount)) {
            result.error = "缺少任务数量（第 2 段）";
            return result;
        }
        if (!parseVectorBlock(blocks, 2, &task.softExecTime, "任务执行时间", &result.error))
            return result;
        if (!parseVectorBlock(blocks, 3, &task.releaseTime, "任务释放时间", &result.error))
            return result;
        if (!parseMatrix(blocks, 4, task.taskCount, &task.communicationCost, &result.error))
            return result;
        break;
    }
    case InputMode::ModulePartition: {
        if (!firstValue(blocks, 0, &task.taskCount)) {
            result.error = "缺少任务数（第 1 段）";
            return result;
        }
        if (!firstValue(blocks, 1, &task.modulesNum)) {
            result.error = "缺少模块数（第 2 段）";
            return result;
        }
        if (!firstValue(blocks, 2, &task.maxTasksPerModule)) {
            result.error = "缺少模块最大任务数（第 3 段）";
            return result;
        }
        if (!parseMatrix(blocks, 3, task.taskCount, &task.communicationCost, &result.error))
            return result;
        break;
    }
    case InputMode::GraphPartition: {
        if (!firstValue(blocks, 0, &task.taskCount)) {
            result.error = "缺少任务数（第 1 段）";
            return result;
        }
        if (!parseMatrix(blocks, 1, task.taskCount, &task.communicationCost, &result.error))
            return result;
        break;
    }
    case InputMode::HardwareSoftware: {
        if (!firstValue(blocks, 0, &task.coreCount)) {
            result.error = "缺少调度核心数（第 1 段）";
            return result;
        }
        if (!firstValue(blocks, 1, &task.fpgaCount)) {
            result.error = "缺少硬件（FPGA）数量（第 2 段）";
            return result;
        }
        if (!firstValue(blocks, 2, &task.taskCount)) {
            result.error = "缺少任务数量（第 3 段）";
            return result;
        }
        if (!parseVectorBlock(blocks, 3, &task.softExecTime, "任务软执行时间", &result.error))
            return result;
        if (!parseVectorBlock(blocks, 4, &task.hardExecTime, "任务硬执行时间", &result.error))
            return result;
        if (!parseVectorBlock(blocks, 5, &task.hardwareArea, "任务面积表", &result.error))
            return result;
        if (!firstValue(blocks, 6, &task.areaConstraint)) {
            result.error = "缺少任务面积约束（第 7 段）";
            return result;
        }
        if (!parseVectorBlock(blocks, 7, &task.releaseTime, "任务释放时间", &result.error))
            return result;
        if (!parseMatrix(blocks, 8, task.taskCount, &task.communicationCost, &result.error))
            return result;
        break;
    }
    }

    if (!validate(&task, mode, &result.error))
        return result;

    result.ok = true;
    return result;
}

#ifndef EMBEDDED_CORE_NO_FILE_IO
ParseResult parseTaskSetFile(const std::string &path, InputMode mode)
{
    ParseResult result;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        result.error = "无法打开文件：" + path;
        return result;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    result = parseTaskSetText(buffer.str(), mode);
    if (!result.ok)
        result.error = path + "\n" + result.error;
    return result;
}
#else
ParseResult parseTaskSetFile(const std::string &path, InputMode)
{
    ParseResult result;
    result.error = "文件输入已禁用（EMBEDDED_CORE_NO_FILE_IO）：" + path;
    return result;
}
#endif

std::string inputModeName(InputMode mode)
{
    switch (mode) {
    case InputMode::TaskPriority:
        return "TaPSA 任务优先级";
    case InputMode::MultiProcessor:
        return "MuPPA 多处理器划分";
    case InputMode::ModulePartition:
        return "MMM 多模块划分";
    case InputMode::GraphPartition:
        return "KL 图划分";
    case InputMode::HardwareSoftware:
        return "HSPA 软硬件划分";
    }
    return {};
}

} // namespace embedded

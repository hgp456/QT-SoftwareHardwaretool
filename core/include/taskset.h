#ifndef EMBEDDED_CORE_TASKSET_H
#define EMBEDDED_CORE_TASKSET_H

#include <string>
#include <vector>

namespace embedded {

/** The input layouts supported by the tool. */
enum class InputMode {
    TaskPriority,       // TaPSA: task count, execution time, release time, dependencies
    MultiProcessor,     // MuPPA: core count + task data
    ModulePartition,    // MMM: module count, maximum module size, communication matrix
    GraphPartition,     // KL: task count + communication matrix
    HardwareSoftware    // HSPA family: CPU/FPGA, soft/hard execution, area, dependencies
};

enum class PartitionLink {
    Single,   // 单链接
    Full,     // 全链接
    Average   // 均链接
};

/**
 * Algorithm-independent task set.
 *
 * Not every field is meaningful for every algorithm; the parser fills the
 * fields required by the selected input mode and leaves the rest empty.
 */
struct TaskSet {
    int coreCount = 0;
    int fpgaCount = 0;
    int taskCount = 0;

    int modulesNum = 0;
    int maxTasksPerModule = 0;

    int areaConstraint = 0;

    std::vector<int> softExecTime;   // software / normal execution time
    std::vector<int> hardExecTime;   // hardware execution time
    std::vector<int> hardwareArea;   // hardware area per task
    std::vector<int> releaseTime;    // release time per task

    std::vector<std::vector<int>> communicationCost;

    PartitionLink link = PartitionLink::Single;
};

struct ParseResult {
    bool ok = false;
    std::string error;
    TaskSet data;
};

/** Parse a task file from the host filesystem. */
ParseResult parseTaskSetFile(const std::string &path, InputMode mode);
/** Parse task data already held in memory (used by the Qt resource loader). */
ParseResult parseTaskSetText(const std::string &text, InputMode mode);

/** Human readable name for validation messages and batch reports. */
std::string inputModeName(InputMode mode);

} // namespace embedded

#endif // EMBEDDED_CORE_TASKSET_H

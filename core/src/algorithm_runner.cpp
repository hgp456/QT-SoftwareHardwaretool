#include "algorithm_runner.h"

#include "haspa.h"
#include "haspa_criticalpath.h"
#include "hspa_ga.h"
#include "kl.h"
#include "mmm.h"
#include "muppa.h"
#include "taspa.h"

#include <algorithm>
#include <stdexcept>

namespace embedded {
namespace {

std::string nodeName(int index)
{
    return "T" + std::to_string(index + 1);
}

std::string dagDot(const std::vector<std::vector<int>> &comm,
                   const std::vector<int> &values,
                   bool hspaStyle,
                   const std::vector<int> &hardExec,
                   const std::vector<int> &area,
                   const std::vector<int> &hardwareUse)
{
    const int n = static_cast<int>(comm.size());
    std::string dot = "digraph G {\n";
    dot += "  graph [rankdir=LR, bgcolor=\"white\", pad=0.2];\n";
    dot += "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\", margin=\"0.12,0.06\"];\n";
    dot += "  edge [color=\"#90A4AE\", arrowsize=0.7, fontname=\"Helvetica\", fontsize=9];\n";

    for (int i = 0; i < n; ++i) {
        const std::string name = nodeName(i);
        dot += "  " + name + " [label=\"";
        if (hspaStyle) {
            dot += name + "\\n(";
            dot += std::to_string(i < static_cast<int>(values.size()) ? values[i] : 0) + ",";
            dot += std::to_string(i < static_cast<int>(hardExec.size()) ? hardExec[i] : 0) + ",";
            dot += std::to_string(i < static_cast<int>(area.size()) ? area[i] : 0) + ")";
            dot += "\"";
            const bool hardware = i < static_cast<int>(hardwareUse.size()) && hardwareUse[i] == HARDWARE;
            dot += ", fillcolor=\"" + std::string(hardware ? "#E76F51" : "#F4A261") + "\"";
            dot += ", fontcolor=\"white\"";
        } else {
            dot += name + "\\n" + std::to_string(i < static_cast<int>(values.size()) ? values[i] : 0);
            dot += "\", fillcolor=\"#FFF3E0\", color=\"#E0A04B\"";
        }
        dot += "];\n";
    }

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < static_cast<int>(comm[i].size()); ++j) {
            if (comm[i][j] == 0)
                continue;
            dot += "  " + nodeName(i) + " -> " + nodeName(j);
            if (hspaStyle)
                dot += " [label=\"" + std::to_string(comm[i][j]) + "\"]";
            dot += ";\n";
        }
    }

    dot += "}\n";
    return dot;
}

std::string clusterDot(const std::vector<std::vector<int>> &comm,
                       const std::vector<std::vector<int>> &clusters)
{
    static const char *shapes[] = {"box", "ellipse", "circle", "diamond", "triangle",
                                   "hexagon", "octagon", "star", "doublecircle", "folder"};
    static const char *colors[] = {"#4F6BED", "#F4A261", "#2A9D8F", "#7B61FF", "#E76F51",
                                   "#0F766E", "#7C5E54", "#64748B", "#DB2777", "#84CC16"};

    const int n = static_cast<int>(comm.size());
    std::string dot = "graph G {\n";
    dot += "  graph [bgcolor=\"white\", pad=0.2, overlap=false];\n";
    dot += "  node [shape=circle, style=\"filled\", fontname=\"Helvetica\", fillcolor=\"#ECEFF1\", color=\"#90A4AE\"];\n";
    dot += "  edge [color=\"#B0BEC5\", fontname=\"Helvetica\", fontsize=9];\n";

    for (int i = 0; i < n; ++i)
        dot += "  " + nodeName(i) + ";\n";

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < static_cast<int>(comm[i].size()); ++j) {
            if (comm[i][j] == 0)
                continue;
            dot += "  " + nodeName(i) + " -- " + nodeName(j)
                   + " [label=\"" + std::to_string(comm[i][j]) + "\"];\n";
        }
    }

    for (std::size_t c = 0; c < clusters.size(); ++c) {
        const std::string shape = shapes[c % (sizeof(shapes) / sizeof(shapes[0]))];
        const std::string color = colors[c % (sizeof(colors) / sizeof(colors[0]))];
        for (int node : clusters[c]) {
            if (node < 0 || node >= n)
                continue;
            dot += "  " + nodeName(node) + " [shape=" + shape + ", fillcolor=\"" + color
                   + "\", color=\"" + color + "\"];\n";
        }
    }

    dot += "}\n";
    return dot;
}

std::string klDot(const KL &kl)
{
    static const char *colors[] = {"#4F6BED", "#F4A261"};
    static const char *shapes[] = {"box", "ellipse"};

    const int n = static_cast<int>(kl.commCost.size());
    std::string dot = "graph G {\n";
    dot += "  graph [bgcolor=\"white\", pad=0.2, overlap=false];\n";
    dot += "  node [shape=circle, style=\"filled\", fontname=\"Helvetica\", fillcolor=\"#ECEFF1\", color=\"#90A4AE\"];\n";
    dot += "  edge [color=\"#B0BEC5\", fontname=\"Helvetica\", fontsize=9];\n";

    for (int i = 0; i < n; ++i)
        dot += "  " + nodeName(i) + ";\n";

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < static_cast<int>(kl.commCost[i].size()); ++j) {
            if (kl.commCost[i][j] == 0)
                continue;
            dot += "  " + nodeName(i) + " -- " + nodeName(j)
                   + " [label=\"" + std::to_string(kl.commCost[i][j]) + "\"];\n";
        }
    }

    const std::vector<int> *groups[] = {&kl.union1, &kl.union2};
    for (int g = 0; g < 2; ++g) {
        for (int node : *groups[g]) {
            if (node < 0 || node >= n)
                continue;
            dot += "  " + nodeName(node) + " [shape=" + shapes[g] + ", fillcolor=\"" + colors[g]
                   + "\", color=\"" + colors[g] + "\"];\n";
        }
    }

    dot += "}\n";
    return dot;
}

void fillTaskSet(haspa &solver, const TaskSet &taskSet)
{
    solver.taskattribute.sortExectime = taskSet.softExecTime;
    solver.taskattribute.hardExectime = taskSet.hardExecTime;
    solver.taskattribute.hardwareArea = taskSet.hardwareArea;
    solver.taskattribute.areaConstraints = taskSet.areaConstraint;
    solver.taskattribute.relesetime = taskSet.releaseTime;
    solver.taskattribute.CommunicationCost = taskSet.communicationCost;
    solver.cpu.resize(taskSet.coreCount);
    solver.fpga.resize(taskSet.fpgaCount);
}

void fillTaskSet(HASPA_CRITICALPATH &solver, const TaskSet &taskSet)
{
    solver.taskattribute.sortExectime = taskSet.softExecTime;
    solver.taskattribute.hardExectime = taskSet.hardExecTime;
    solver.taskattribute.hardwareArea = taskSet.hardwareArea;
    solver.taskattribute.areaConstraints = taskSet.areaConstraint;
    solver.taskattribute.relesetime = taskSet.releaseTime;
    solver.taskattribute.CommunicationCost = taskSet.communicationCost;
    solver.cpu.resize(taskSet.coreCount);
    solver.fpga.resize(taskSet.fpgaCount);
}

void fillTaskSet(hspa_ga &solver, const TaskSet &taskSet)
{
    solver.taskattribute.sortExectime = taskSet.softExecTime;
    solver.taskattribute.hardExectime = taskSet.hardExecTime;
    solver.taskattribute.hardwareArea = taskSet.hardwareArea;
    solver.taskattribute.areaConstraints = taskSet.areaConstraint;
    solver.taskattribute.relesetime = taskSet.releaseTime;
    solver.taskattribute.CommunicationCost = taskSet.communicationCost;
    solver.cpu.resize(taskSet.coreCount);
    solver.fpga.resize(taskSet.fpgaCount);
}

template <typename Solver>
CoreResult runHardwareSoftware(const std::string &title, const TaskSet &taskSet)
{
    Solver solver(taskSet.taskCount);
    fillTaskSet(solver, taskSet);
    solver.run();

    std::vector<int> hardwareUse;
    hardwareUse.reserve(solver.TaskList.size());
    for (const ProcessunitBlock &task : solver.TaskList)
        hardwareUse.push_back(task.hardwareuse);

    CoreResult result;
    result.title = title;
    result.text = solver.output + "\n" + solver.result_output();
    result.dotSource = dagDot(taskSet.communicationCost, taskSet.softExecTime, true,
                              taskSet.hardExecTime, taskSet.hardwareArea, hardwareUse);
    result.ganttInfo = solver.ganttInfo;
    result.coreCount = static_cast<int>(solver.cpu.size());
    result.fpgaCount = static_cast<int>(solver.fpga.size());
    result.endTime = solver.runtime;
    result.hasGantt = !result.ganttInfo.empty();
    return result;
}

} // namespace

static CoreResult runCoreAlgorithmImpl(const std::string &id, const TaskSet &taskSet, std::string *error)
{
        if (taskSet.taskCount <= 0) {
            if (error)
                *error = "任务数量必须大于 0";
            return {};
        }

        if (id == "taspa") {
            Taspa taspa(taskSet.taskCount);
            taspa.val = taskSet.softExecTime;
            taspa.Retime = taskSet.releaseTime;
            taspa.array = taskSet.communicationCost;
            taspa.Run();

            CoreResult result;
            result.title = "TaPSA 任务优先级结果";
            result.text = taspa.order_print();
            result.dotSource = dagDot(taspa.array, taspa.val, false, {}, {}, {});
            return result;
        }

        if (id == "muppa") {
            Taspa taspa(taskSet.taskCount);
            taspa.val = taskSet.softExecTime;
            taspa.Retime = taskSet.releaseTime;
            taspa.array = taskSet.communicationCost;
            taspa.Run();

            muppa solver(taskSet.taskCount);
            solver.t = taspa;
            solver.CORENUM = taskSet.coreCount;
            solver.Run();

            CoreResult result;
            result.title = "MuPPA 多处理器划分结果";
            result.text = taspa.order_print() + "\n" + solver.result_output();
            result.dotSource = dagDot(taspa.array, taspa.val, false, {}, {}, {});
            result.ganttInfo = solver.ganttInfo;
            // MuPPA stores zero-based task ids; display them one-based like HSPA.
            for (GanttInfo &info : result.ganttInfo)
                ++info.taskNumber;
            result.coreCount = solver.CORENUM;
            result.endTime = solver.time;
            result.hasGantt = !result.ganttInfo.empty();
            return result;
        }

        if (id == "mmm") {
            MMM solver(taskSet.taskCount);
            solver.modulesNum = taskSet.modulesNum;
            solver.maxTaskNum = taskSet.maxTasksPerModule;
            solver.commCost = taskSet.communicationCost;
            solver.clusterarrayOri = taskSet.communicationCost;

            switch (taskSet.link) {
            case PartitionLink::Single:
                solver.Run();
                break;
            case PartitionLink::Full:
                solver.Run_MMMCAA();
                break;
            case PartitionLink::Average:
                solver.Run_MMMAAA();
                break;
            }

            CoreResult result;
            result.title = "MMM 多模块划分结果";
            result.text = solver.result_print();
            result.dotSource = clusterDot(taskSet.communicationCost, solver.Kc);
            return result;
        }

        if (id == "kl") {
            KL solver(taskSet.taskCount);
            solver.commCost = taskSet.communicationCost;
            solver.Run();

            CoreResult result;
            result.title = "KL 图划分结果";
            result.text = solver.output1;
            result.dotSource = klDot(solver);
            return result;
        }

        if (id == "hspa")
            return runHardwareSoftware<haspa>("HSPA 软硬件划分结果", taskSet);
        if (id == "hspa-cp")
            return runHardwareSoftware<HASPA_CRITICALPATH>("HSPA 关键路径划分结果", taskSet);
        if (id == "hspa-ga")
            return runHardwareSoftware<hspa_ga>("HSPA 遗传算法划分结果", taskSet);

        if (error)
            *error = "未知算法：" + id;
        return {};
}

CoreResult runCoreAlgorithm(const std::string &id, const TaskSet &taskSet, std::string *error)
{
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
    try {
        return runCoreAlgorithmImpl(id, taskSet, error);
    } catch (const std::exception &exception) {
        if (error)
            *error = std::string("算法执行失败：") + exception.what();
        return {};
    } catch (...) {
        if (error)
            *error = "算法执行失败（未知异常）";
        return {};
    }
#else
    return runCoreAlgorithmImpl(id, taskSet, error);
#endif
}

} // namespace embedded

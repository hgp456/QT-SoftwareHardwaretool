#include "resultdata.h"

#include <algorithm>

namespace {

GanttChartData buildGantt(const embedded::CoreResult &coreResult)
{
    GanttChartData chart;
    if (!coreResult.hasGantt || coreResult.ganttInfo.empty())
        return chart;

    int coreCount = coreResult.coreCount;
    for (const auto &info : coreResult.ganttInfo) {
        if (!info.hardwareuse)
            coreCount = std::max(coreCount, info.coreNumber + 1);
    }

    // Hardware tasks share the FPGA resource; assign them to non-overlapping
    // lanes so parallel tasks stay readable.
    std::vector<const embedded::GanttInfo *> hardwareTasks;
    for (const auto &info : coreResult.ganttInfo) {
        if (info.hardwareuse)
            hardwareTasks.push_back(&info);
    }
    std::sort(hardwareTasks.begin(), hardwareTasks.end(), [](const auto *lhs, const auto *rhs) {
        if (lhs->startTime != rhs->startTime)
            return lhs->startTime < rhs->startTime;
        return lhs->taskNumber < rhs->taskNumber;
    });

    std::vector<int> laneEnd;
    std::vector<int> hardwareLane;
    hardwareLane.reserve(hardwareTasks.size());
    for (const auto *info : hardwareTasks) {
        int lane = 0;
        while (lane < static_cast<int>(laneEnd.size()) && laneEnd[lane] > info->startTime)
            ++lane;
        if (lane == static_cast<int>(laneEnd.size()))
            laneEnd.push_back(0);
        laneEnd[lane] = info->startTime + std::max(1, info->duration);
        hardwareLane.push_back(lane);
    }

    for (int lane = 0; lane < static_cast<int>(laneEnd.size()); ++lane)
        chart.resources << (laneEnd.size() == 1 ? QStringLiteral("FPGA")
                                                : QStringLiteral("FPGA 通道 %1").arg(lane + 1));
    for (int core = 0; core < coreCount; ++core)
        chart.resources << QStringLiteral("Core %1").arg(core);

    const int hardwareLaneCount = static_cast<int>(laneEnd.size());
    chart.endTime = coreResult.endTime;
    chart.tasks.reserve(coreResult.ganttInfo.size());

    std::size_t hardwareIndex = 0;
    for (const auto &info : coreResult.ganttInfo) {
        GanttTask task;
        task.taskNumber = info.taskNumber;
        task.start = info.startTime;
        task.duration = info.duration;
        task.hardware = info.hardwareuse;

        if (info.hardwareuse) {
            task.row = hardwareLane[hardwareIndex++];
        } else {
            const int core = std::clamp(info.coreNumber, 0, std::max(0, coreCount - 1));
            task.row = hardwareLaneCount + core;
        }

        chart.endTime = std::max(chart.endTime, task.start + std::max(1, task.duration));
        chart.tasks.push_back(task);
    }

    return chart;
}

} // namespace

ResultData toResultData(const embedded::CoreResult &coreResult)
{
    ResultData result;
    result.title = QString::fromStdString(coreResult.title);
    result.text = QString::fromStdString(coreResult.text);
    result.graph.dotSource = QString::fromStdString(coreResult.dotSource);
    result.gantt = buildGantt(coreResult);
    return result;
}

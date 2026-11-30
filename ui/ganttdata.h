#ifndef EMBEDDED_TOOL_GANTTDATA_H
#define EMBEDDED_TOOL_GANTTDATA_H

#include "ganttinfo.h"

#include <QStringList>
#include <vector>

/** A single bar in the Gantt chart. */
struct GanttTask {
    int taskNumber = 0;
    int row = 0;
    int start = 0;
    int duration = 0;
    bool hardware = false;
};

/** Everything the native Gantt chart widget needs to draw a schedule. */
struct GanttChartData {
    QStringList resources;
    int endTime = 0;
    std::vector<GanttTask> tasks;

    bool isEmpty() const { return resources.isEmpty() || tasks.empty(); }
};

#endif // EMBEDDED_TOOL_GANTTDATA_H

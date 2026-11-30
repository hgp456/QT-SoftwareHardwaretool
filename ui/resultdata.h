#ifndef EMBEDDED_TOOL_RESULTDATA_H
#define EMBEDDED_TOOL_RESULTDATA_H

#include "algorithm_runner.h"
#include "ganttdata.h"

#include <QString>

struct GraphData {
    QString title = QStringLiteral("任务关系图");
    QString dotSource;
};

/** Algorithm output consumed by ResultView. */
struct ResultData {
    QString title;
    QString text;
    GraphData graph;
    GanttChartData gantt;

    bool hasGraph() const { return !graph.dotSource.trimmed().isEmpty(); }
    bool hasGantt() const { return !gantt.isEmpty(); }
};

/** Convert the portable core result into the Qt presentation model. */
ResultData toResultData(const embedded::CoreResult &coreResult);

#endif // EMBEDDED_TOOL_RESULTDATA_H

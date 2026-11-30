#ifndef EMBEDDED_CORE_ALGORITHM_RUNNER_H
#define EMBEDDED_CORE_ALGORITHM_RUNNER_H

#include "ganttinfo.h"
#include "taskset.h"

#include <string>
#include <vector>

namespace embedded {

/**
 * Portable algorithm output.
 *
 * `dotSource` is plain Graphviz DOT text; the desktop UI renders it, while an
 * embedded/headless build can ignore it or write it to a file.
 */
struct CoreResult {
    std::string title;
    std::string text;
    std::string dotSource;
    std::vector<GanttInfo> ganttInfo;

    int coreCount = 0;
    int fpgaCount = 0;
    int endTime = 0;
    bool hasGantt = false;
};

/** Algorithm ids: taspa, muppa, mmm, kl, hspa, hspa-cp, hspa-ga. */
CoreResult runCoreAlgorithm(const std::string &id, const TaskSet &taskSet, std::string *error);

} // namespace embedded

#endif // EMBEDDED_CORE_ALGORITHM_RUNNER_H

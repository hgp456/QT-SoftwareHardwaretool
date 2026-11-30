#ifndef EMBEDDED_CORE_ESHC_H
#define EMBEDDED_CORE_ESHC_H

#include "ganttinfo.h"
#include "haspa.h"

#include <vector>

namespace embedded {

class eshc
{
public:
    explicit eshc(int tasknum);

    std::vector<Coretype> cpu;
    std::vector<Coretype> fpga;
    taskAttribute taskattribute;
    std::vector<ProcessunitBlock> TaskList;
    std::vector<GanttInfo> ganttInfo;
    Taspa taspa;

    int run();
    int task_init(std::vector<ProcessunitBlock> &Task);
};

} // namespace embedded

#endif // EMBEDDED_CORE_ESHC_H

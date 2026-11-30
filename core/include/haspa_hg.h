#ifndef EMBEDDED_CORE_HASPA_HG_H
#define EMBEDDED_CORE_HASPA_HG_H

#include "core_types.h"

#include <vector>

namespace embedded {

struct ProcessunitBlock
{
    int id = 0;
    int time = 0;
    std::vector<int> pre;
    std::vector<int> succ;
    int ESTCheckTime = 0;
    int releasetime = 0;
    int earliestStartTime = 0;
    int latestStartTime = 0;
    int need_time = 0; // 需要时间
    int exec_time = 0; // 执行时间
    int wait_time = 0; // 等待时间
    int arrive_time = 0; // 到达时间(开始时间)
    int finish_time = 0; // 结束时间
    bool finfish = false;
    int hardwareuse = SOFTWARE;
    bool running = false;
    int usedResouceIndex = 0;
};

class HASPA_HG
{
public:
    HASPA_HG();
    int run();
    int Schedule(std::vector<ProcessunitBlock> &Task);
};

} // namespace embedded

#endif // EMBEDDED_CORE_HASPA_HG_H

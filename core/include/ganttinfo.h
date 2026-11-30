#ifndef EMBEDDED_CORE_GANTTINFO_H
#define EMBEDDED_CORE_GANTTINFO_H

namespace embedded {

/** Scheduling information produced by the HSPA / MuPPA algorithms. */
struct GanttInfo {
    bool hardwareuse = false;
    int fpgaIndex = 0;
    int fpganumber = 0;
    int coreNumber = 0;
    int taskNumber = 0;
    int startTime = 0;
    int duration = 0;
};

} // namespace embedded

#endif // EMBEDDED_CORE_GANTTINFO_H

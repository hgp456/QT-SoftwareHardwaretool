#ifndef EMBEDDED_CORE_HASPA_H
#define EMBEDDED_CORE_HASPA_H

#include "bitset.h"
#include "core_types.h"
#include "ganttinfo.h"
#include "haspa_hg.h"
#include "taspa.h"

#include <string>
#include <vector>

namespace embedded {

struct ConstraintSolution {
    Bitset variables;
    float gain = 0;
    int s = 0;
};

struct CoreAttribute
{
    int corenum = 0;
    int hardwarenum = 0;
};

struct taskAttribute
{
    int taskNum = 0;
    int areaConstraints = 0;
    int softwaretimeSum = 0;
    std::vector<int> sortExectime;
    std::vector<int> hardExectime;
    std::vector<int> hardwareArea;
    std::vector<int> hardawaregain;
    std::vector<float> hardwaregainavg;
    std::vector<int> taskorder;
    std::vector<int> relesetime;
    std::vector<std::vector<int>> CommunicationCost;
};

struct PCB
{
    std::string job_name; // 作业名字
    int need_time = 0;
    int exec_time = 0;
    int wait_time = 0;
    int arrive_time = 0;
    int finish_time = 0;
    int level = 0;
    double arround_time = 0;
    double weight_arround_time = 0;
};

struct Coretype
{
    int runningtask = 0;
    int status = IDLE;
    int busytime = 0;
    int idletime = 0;
    std::vector<int> finishtask;
};

class haspa
{
public:
    explicit haspa(int tasknum);

    std::vector<Coretype> cpu;
    std::vector<Coretype> fpga;
    taskAttribute taskattribute;
    CoreAttribute Core;
    ConstraintSolution constraintsolution;
    ConstraintSolution bestSolution;
    Taspa taspa;
    std::vector<ProcessunitBlock> TaskList;
    std::vector<int> relytasklist;

    int task_init(std::vector<ProcessunitBlock> &Task);
    int hardwaregainCalculation();
    int constraint_calculation();
    int scheduling();
    int run();
    int datastructtrans();
    int critical_path();
    int Schedule(std::vector<ProcessunitBlock> &Task);
    int checkresourceCPUStatus();
    int checkresourceFPGAStatus();
    int logresourceCPUStatus();
    int logresourceFPGAStatus();

    int runtime = 0;
    std::string result_output();
    std::string output;
    std::vector<GanttInfo> ganttInfo;
};

} // namespace embedded

#endif // EMBEDDED_CORE_HASPA_H

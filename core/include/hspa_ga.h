#ifndef EMBEDDED_CORE_HSPA_GA_H
#define EMBEDDED_CORE_HSPA_GA_H

#include "haspa.h"

#include <string>
#include <vector>

namespace embedded {

class hspa_ga
{
public:
    explicit hspa_ga(int tasknum);

    std::vector<Coretype> cpu;
    std::vector<Coretype> fpga;
    taskAttribute taskattribute;
    CoreAttribute Core;
    ConstraintSolution constraintsolution;
    ConstraintSolution bestSolution;
    Taspa taspa;
    std::vector<ProcessunitBlock> TaskList;
    std::vector<int> relytasklist;
    std::vector<int> ScheduletimeResult;
    std::vector<int> HardwareUseSituation;
    std::vector<float> fitnessUnion;

    int task_init(std::vector<ProcessunitBlock> &Task);
    int hardwaregainCalculation();
    int constraint_calculation();
    int scheduling();
    int run();
    int datastructtrans();
    int Schedule(std::vector<ProcessunitBlock> &Task);
    int checkresourceCPUStatus();
    int checkresourceFPGAStatus();
    int logresourceCPUStatus();
    int logresourceFPGAStatus();
    int GetHardWareParition();
    int squreUsed = 0;
    int task_reinit(std::vector<ProcessunitBlock> &Task);
    int runtime = 0;
    int geneticAlgorithm();
    int GeneAlpha();
    std::vector<GanttInfo> ganttInfo;

    std::vector<Bitset> crossover(const std::vector<Bitset> &group, int tasknum);
    std::vector<Bitset> mutate(const std::vector<Bitset> &group);

    std::string result_output();
    std::string output;
};

} // namespace embedded

#endif // EMBEDDED_CORE_HSPA_GA_H

#ifndef EMBEDDED_CORE_MUPPA_H
#define EMBEDDED_CORE_MUPPA_H

#include "core_types.h"
#include "ganttinfo.h"
#include "taspa.h"

#include <string>
#include <vector>

namespace embedded {

struct muppatasktype
{
    int num = 0;   // 编号
    int value = 0; // 价值
    int privalue = 0;
    int retime = 0;
    int out = 0;
    int order = 0;
    int sameprivalue = 0;
    bool finish = false;
    bool running = false;
    std::vector<int> relyFunction;
    int relyNum = 0;
};

struct coretype
{
    int runningtask = 0;
    int status = 0;
    int lefttime = 0;
    int busytime = 0;
    std::vector<int> finishjob;
};

class muppa
{
public:
    explicit muppa(int max);

    void core_init();
    int CORENUM = 0;
    int MAX = 0;
    std::vector<coretype> core;
    std::vector<int> taskTable;
    std::vector<muppatasktype> task;
    bool RelyFinish(int tasknum);
    int order_print();
    int Scheduling();
    int time = 0;
    int Run();
    void task_init();
    int rely_anas();

    Taspa t;
    std::vector<GanttInfo> ganttInfo;
    std::string result_output();
};

} // namespace embedded

#endif // EMBEDDED_CORE_MUPPA_H

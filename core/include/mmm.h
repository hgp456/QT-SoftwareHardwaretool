#ifndef EMBEDDED_CORE_MMM_H
#define EMBEDDED_CORE_MMM_H

#include <string>
#include <vector>

namespace embedded {

class MMM
{
public:
    explicit MMM(int tasknum);
    int MaxAjacent();
    void clusterarrayinit();
    std::string result_print();

    void Run();        // 单链接
    void Run_MMMCAA(); // 全链接
    void Run_MMMAAA(); // 均链接

    int Kc_init();

    int TASKNUM = 0;
    std::vector<std::vector<int>> Kc;
    std::vector<std::vector<int>> clusterarray;
    std::vector<std::vector<int>> clusterarrayOri;
    std::vector<std::vector<int>> commCost;
    int modulesNum = 0;
    int maxTaskNum = 0;
    int cost = 0;
};

} // namespace embedded

#endif // EMBEDDED_CORE_MMM_H

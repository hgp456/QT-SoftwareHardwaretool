#ifndef EMBEDDED_CORE_TASPA_H
#define EMBEDDED_CORE_TASPA_H

#include <string>
#include <vector>

namespace embedded {

struct tasktype
{
    int num = 0;          // 编号
    int value = 0;        // 价值
    int privalue = 0;     // 优先级值
    int retime = 0;       // 释放时间
    int out = 0;          // 出度
    int order = 0;        // 执行顺序
    int sameprivalue = 0; // 同样优先级值处理
    int softorhard = 0;
};

class Taspa
{
public:
    explicit Taspa(int max);
    void Run();
    std::string order_print();

    std::vector<std::vector<int>> array;
    std::vector<int> val;
    std::vector<int> Retime;
    std::vector<int> Opri;
    std::vector<int> TempOpri1;
    std::vector<int> O;
    std::vector<int> MaxOpRiFlag;
    std::vector<tasktype> task;
    std::vector<tasktype> tasktable;

    int MaxOpri(int i);
    void order_output();
    void task_init();
    void out_calculate();
    void order_calculate();
    void out_calculatehaspa();
    void RunHaspa();
    int MaxOprihaspa(int i);

    int MAX = 0;
    int resize(int max);
};

} // namespace embedded

#endif // EMBEDDED_CORE_TASPA_H

#ifndef EMBEDDED_CORE_KL_H
#define EMBEDDED_CORE_KL_H

#include <string>
#include <vector>

namespace embedded {

class KL
{
public:
    explicit KL(int tasknum);

    std::vector<int> union1;
    std::vector<int> union2;
    std::vector<int> D;
    int TASKNUM = 0;

    int dCalulator();
    int gcalculator();
    std::vector<std::vector<int>> commCost;
    int Run();

    std::string output1;
    std::vector<int> G;
    std::vector<int> A;
    std::vector<int> B;
};

} // namespace embedded

#endif // EMBEDDED_CORE_KL_H

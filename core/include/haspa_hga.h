#ifndef EMBEDDED_CORE_HASPA_HGA_H
#define EMBEDDED_CORE_HASPA_HGA_H

#include "haspa_hg.h"

namespace embedded {

class haspa_hga
{
public:
    haspa_hga();
    int run();
    int Schedule(std::vector<ProcessunitBlock> &Task);
};

} // namespace embedded

#endif // EMBEDDED_CORE_HASPA_HGA_H

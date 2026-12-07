#include "timbrelab/core/BuildInfo.h"

namespace timbrelab::core
{
    std::string_view projectVersion() noexcept
    {
        return TIMBRELAB_VERSION;
    }
}

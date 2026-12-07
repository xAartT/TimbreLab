#pragma once

#include <stdexcept>

namespace timbrelab::core
{
    [[noreturn]] inline void notImplemented()
    {
        throw std::logic_error ("não implementado");
    }
}

#pragma once

#include <stdexcept>

namespace timbrelab
{
    [[noreturn]] inline void notImplemented()
    {
        throw std::logic_error ("não implementado");
    }
}

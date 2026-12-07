#pragma once

#include <cstddef>

namespace timbrelab::test
{
    /** Conta alocações feitas por esta thread enquanto o escopo existe (operator new global substituído). */
    class ScopedAllocationCounter
    {
    public:
        ScopedAllocationCounter();
        ~ScopedAllocationCounter();

        std::size_t count() const;
    };
}

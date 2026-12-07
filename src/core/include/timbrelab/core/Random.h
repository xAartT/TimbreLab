#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace timbrelab::core
{
    /** FNV-1a de 64 bits sobre os bytes da string. */
    std::uint64_t fnv1a64 (std::string_view text);

    /**
     * Sequência pseudoaleatória determinística de um subsistema:
     * xoshiro256** com estado = 4 saídas de SplitMix64(seed XOR fnv1a64(subsystemId)).
     */
    class RandomStream
    {
    public:
        RandomStream (std::uint64_t seed, std::string_view subsystemId);

        std::uint64_t next();

        /** Double em [0, 1): (next() >> 11) · 2⁻⁵³. */
        double uniform01();

        /** Double em [a, b): a + (b − a) · uniform01(). */
        double uniformRange (double a, double b);

    private:
        std::array<std::uint64_t, 4> state {};
    };
}

#include "timbrelab/core/Random.h"

#include <cmath>

namespace timbrelab::core
{
    namespace
    {
        std::uint64_t splitMix64 (std::uint64_t& state) noexcept
        {
            state += 0x9e3779b97f4a7c15ull;
            std::uint64_t z = state;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
            return z ^ (z >> 31);
        }

        constexpr std::uint64_t rotl (std::uint64_t x, int k) noexcept
        {
            return (x << k) | (x >> (64 - k));
        }
    }

    std::uint64_t fnv1a64 (std::string_view text)
    {
        std::uint64_t hash = 0xcbf29ce484222325ull;
        for (const char c : text)
        {
            hash ^= static_cast<std::uint8_t> (c);
            hash *= 0x100000001b3ull;
        }
        return hash;
    }

    RandomStream::RandomStream (std::uint64_t seed, std::string_view subsystemId)
    {
        std::uint64_t sm = seed ^ fnv1a64 (subsystemId);
        for (auto& word : state)
            word = splitMix64 (sm);
    }

    std::uint64_t RandomStream::next()
    {
        auto& s = state;
        const std::uint64_t result = rotl (s[1] * 5, 7) * 9;
        const std::uint64_t t = s[1] << 17;

        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];
        s[2] ^= t;
        s[3] = rotl (s[3], 45);

        return result;
    }

    double RandomStream::uniform01()
    {
        return static_cast<double> (next() >> 11) * 0x1.0p-53;
    }

    double RandomStream::uniformRange (double a, double b)
    {
        const double r = a + (b - a) * uniform01();
        // O arredondamento pode, em casos extremos, alcançar b; o intervalo é [a, b).
        return r < b ? r : std::nextafter (b, a);
    }
}

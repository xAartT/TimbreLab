#include "timbrelab/core/Random.h"
#include "NotImplemented.h"

namespace timbrelab::core
{
    std::uint64_t fnv1a64 (std::string_view) { notImplemented(); }

    RandomStream::RandomStream (std::uint64_t, std::string_view) { notImplemented(); }
    std::uint64_t RandomStream::next() { notImplemented(); }
    double RandomStream::uniform01() { notImplemented(); }
    double RandomStream::uniformRange (double, double) { notImplemented(); }
}

#include "timbrelab/core/InfluenceMap.h"
#include "NotImplemented.h"

namespace timbrelab::core
{
    std::span<const InfluenceEntry> defaultInfluenceMap() { notImplemented(); }

    TimbreDna applyInfluence (const TimbreDna&, const CharacteristicValues&,
                              const CharacteristicValues&, std::span<const InfluenceEntry>)
    {
        notImplemented();
    }
}

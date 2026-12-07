#pragma once

#include "timbrelab/core/Macros.h"
#include "timbrelab/core/TimbreDna.h"

#include <span>

namespace timbrelab::core
{
    /** Uma característica influencia um campo do DNA com um peso em [-1, 1]. */
    struct InfluenceEntry
    {
        Characteristic source;
        DnaField target;
        float weight;
    };

    /** Influence Map inicial do MVP. */
    std::span<const InfluenceEntry> defaultInfluenceMap();

    /**
     * DNA efetivo:
     *   efetivo[f] = clamp01( base[f] + Σ peso(m, f) · (current[m] − atGeneration[m]) )
     */
    TimbreDna applyInfluence (const TimbreDna& base,
                              const CharacteristicValues& atGeneration,
                              const CharacteristicValues& current,
                              std::span<const InfluenceEntry> map);
}

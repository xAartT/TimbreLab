#pragma once

#include "timbrelab/core/Macros.h"
#include "timbrelab/core/Preset.h"
#include "timbrelab/core/TimbreDna.h"

#include <cstdint>
#include <set>

namespace timbrelab::core
{
    /**
     * Sorteia o DNA base. Cada dimensão usa RandomStream(seed, "dna." + dimensionId), um uniform01()
     * por campo na ordem de dnaFieldCatalog(). Free: campo = u. Guided: campo = clamp01(alvo + (u − 0,5)·0,3),
     * com alvo = DNA efetivo de um DNA 0,5 com referência 0,5. Dimensão travada copia `previous`.
     */
    TimbreDna generateDna (std::uint64_t seed, GenerationMode mode, const CharacteristicValues& macros,
                           const std::set<Dimension>& locks, const TimbreDna& previous);

    /** Estado de um instrumento gerado a partir de `state` com a seed e o modo dados. */
    PresetState applyGeneration (const PresetState& state, std::uint64_t seed, GenerationMode mode);
}

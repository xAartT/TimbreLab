#pragma once

#include "timbrelab/core/Macros.h"
#include "timbrelab/core/Preset.h"
#include "timbrelab/core/TimbreDna.h"

#include <cstdint>
#include <optional>
#include <set>
#include <span>

namespace timbrelab::core
{
    /** Faixa de um campo do DNA numa família. */
    struct FieldRange
    {
        float lo;
        float hi;
    };

    /** Faixas da família para os 18 campos, na ordem de dnaFieldCatalog(). */
    std::span<const FieldRange> familyRanges (Family family);

    /**
     * Como o overload sem família, mas no Guided cada campo fica na faixa [lo, hi] da família:
     * centro = lo + (hi − lo)·alvo; campo = clamp(centro + (u − 0,5)·0,3·(hi − lo), lo, hi).
     * Sem família, a faixa é [0, 1]. Free ignora a família.
     */
    TimbreDna generateDna (std::uint64_t seed, GenerationMode mode, std::optional<Family> family,
                           const CharacteristicValues& macros, const std::set<Dimension>& locks, const TimbreDna& previous);

    /** Como o overload sem família; grava `family` em Guided e null em Free. */
    PresetState applyGeneration (const PresetState& state, std::uint64_t seed, GenerationMode mode, std::optional<Family> family);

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

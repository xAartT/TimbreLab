#include "timbrelab/core/Generation.h"

#include "timbrelab/core/Architect.h"
#include "timbrelab/core/InfluenceMap.h"
#include "timbrelab/core/Random.h"

#include <algorithm>
#include <array>
#include <string>

namespace timbrelab::core
{
    namespace
    {
        constexpr float kGuidedSpread = 0.3f; // faixa total: alvo ± 0,15
        constexpr std::uint32_t kGeneratorVersion = 1;
    }

    namespace
    {
        using Ranges = std::array<FieldRange, kNumDnaFields>;

        // Faixas [lo, hi] por campo, na ordem de dnaFieldCatalog().
        constexpr Ranges kPad { { { 0.30f, 0.70f }, { 0.00f, 0.35f }, { 0.00f, 1.00f },
                                  { 0.10f, 0.50f }, { 0.60f, 1.00f },
                                  { 0.00f, 0.35f }, { 0.00f, 0.20f },
                                  { 0.60f, 1.00f }, { 0.60f, 1.00f }, { 0.70f, 0.95f },
                                  { 0.00f, 0.40f }, { 0.30f, 0.70f },
                                  { 0.00f, 0.40f }, { 0.20f, 0.80f },
                                  { 0.30f, 0.80f }, { 0.10f, 0.50f },
                                  { 0.40f, 1.00f }, { 0.60f, 1.00f } } };
        constexpr Ranges kLead { { { 0.55f, 0.95f }, { 0.00f, 0.40f }, { 0.00f, 1.00f },
                                   { 0.20f, 0.70f }, { 0.30f, 0.70f },
                                   { 0.65f, 0.95f }, { 0.10f, 0.50f },
                                   { 0.40f, 0.80f }, { 0.60f, 1.00f }, { 0.25f, 0.55f },
                                   { 0.10f, 0.60f }, { 0.30f, 0.70f },
                                   { 0.00f, 0.30f }, { 0.30f, 0.90f },
                                   { 0.10f, 0.50f }, { 0.40f, 0.75f },
                                   { 0.10f, 0.60f }, { 0.10f, 0.50f } } };
        constexpr Ranges kBass { { { 0.15f, 0.50f }, { 0.00f, 0.30f }, { 0.00f, 1.00f },
                                   { 0.30f, 0.80f }, { 0.20f, 0.55f },
                                   { 0.75f, 1.00f }, { 0.20f, 0.60f },
                                   { 0.30f, 0.60f }, { 0.40f, 0.90f }, { 0.10f, 0.40f },
                                   { 0.10f, 0.60f }, { 0.20f, 0.50f },
                                   { 0.00f, 0.25f }, { 0.00f, 0.50f },
                                   { 0.00f, 0.30f }, { 0.20f, 0.60f },
                                   { 0.00f, 0.40f }, { 0.00f, 0.25f } } };
        constexpr Ranges kTextures { { { 0.20f, 0.90f }, { 0.20f, 0.90f }, { 0.00f, 1.00f },
                                       { 0.20f, 0.90f }, { 0.50f, 1.00f },
                                       { 0.00f, 0.60f }, { 0.00f, 0.50f },
                                       { 0.50f, 1.00f }, { 0.30f, 1.00f }, { 0.60f, 1.00f },
                                       { 0.00f, 0.80f }, { 0.30f, 0.70f },
                                       { 0.40f, 1.00f }, { 0.00f, 1.00f },
                                       { 0.50f, 1.00f }, { 0.00f, 0.80f },
                                       { 0.20f, 1.00f }, { 0.50f, 1.00f } } };
    }

    std::span<const FieldRange> familyRanges (Family family)
    {
        switch (family)
        {
            case Family::pad:      return kPad;
            case Family::lead:     return kLead;
            case Family::bass:     return kBass;
            case Family::textures: return kTextures;
        }
        return kPad;
    }

    TimbreDna generateDna (std::uint64_t seed, GenerationMode mode, std::optional<Family> family,
                           const CharacteristicValues& macros, const std::set<Dimension>& locks, const TimbreDna& previous)
    {
        CharacteristicValues neutral {};
        neutral.fill (0.5f);
        TimbreDna neutralDna;
        neutralDna.fields.fill (0.5f);
        const auto target = applyInfluence (neutralDna, neutral, macros, defaultInfluenceMap());
        const auto ranges = family.has_value() ? familyRanges (*family) : std::span<const FieldRange> {};

        TimbreDna dna;
        for (std::size_t d = 0; d < kNumDimensions; ++d)
        {
            const auto dimension = static_cast<Dimension> (d);
            const bool locked = locks.contains (dimension);
            RandomStream stream (seed, "dna." + std::string (dimensionId (dimension)));

            for (const auto& info : dnaFieldCatalog())
            {
                if (info.dimension != dimension)
                    continue;
                if (locked)
                {
                    dna[info.field] = previous[info.field];
                    continue;
                }
                const auto u = static_cast<float> (stream.uniform01());
                if (mode == GenerationMode::free)
                {
                    dna[info.field] = u;
                    continue;
                }
                const auto range = ranges.empty() ? FieldRange { 0.0f, 1.0f } : ranges[index (info.field)];
                const float width = range.hi - range.lo;
                const float centre = range.lo + width * target[info.field];
                dna[info.field] = std::clamp (centre + (u - 0.5f) * kGuidedSpread * width, range.lo, range.hi);
            }
        }
        return dna;
    }

    PresetState applyGeneration (const PresetState& state, std::uint64_t seed, GenerationMode mode, std::optional<Family> family)
    {
        if (mode == GenerationMode::free)
            family.reset();

        PresetState out = state;
        out.seed = seed;
        out.mode = mode;
        out.family = family;
        out.generatorVersion = kGeneratorVersion;
        out.dnaBase = generateDna (seed, mode, family, state.macros, state.locks, state.dnaBase);
        out.macrosAtGeneration = state.macros;
        out.graph = applyArchitect (mvpTemplate(), out.dnaBase);
        out.overrides.clear();
        return out;
    }

    TimbreDna generateDna (std::uint64_t seed, GenerationMode mode, const CharacteristicValues& macros,
                           const std::set<Dimension>& locks, const TimbreDna& previous)
    {
        return generateDna (seed, mode, std::nullopt, macros, locks, previous);
    }

    PresetState applyGeneration (const PresetState& state, std::uint64_t seed, GenerationMode mode)
    {
        return applyGeneration (state, seed, mode, std::nullopt);
    }
}

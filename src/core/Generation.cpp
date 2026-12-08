#include "timbrelab/core/Generation.h"

#include "timbrelab/core/Architect.h"
#include "timbrelab/core/InfluenceMap.h"
#include "timbrelab/core/Random.h"

#include "NotImplemented.h"

#include <algorithm>
#include <string>

namespace timbrelab::core
{
    namespace
    {
        constexpr float kGuidedSpread = 0.3f; // faixa total: alvo ± 0,15
        constexpr std::uint32_t kGeneratorVersion = 1;
    }

    std::span<const FieldRange> familyRanges (Family)
    {
        notImplemented();
    }

    TimbreDna generateDna (std::uint64_t, GenerationMode, std::optional<Family>,
                           const CharacteristicValues&, const std::set<Dimension>&, const TimbreDna&)
    {
        notImplemented();
    }

    PresetState applyGeneration (const PresetState&, std::uint64_t, GenerationMode, std::optional<Family>)
    {
        notImplemented();
    }

    TimbreDna generateDna (std::uint64_t seed, GenerationMode mode, const CharacteristicValues& macros,
                           const std::set<Dimension>& locks, const TimbreDna& previous)
    {
        CharacteristicValues neutral {};
        neutral.fill (0.5f);
        TimbreDna neutralDna;
        neutralDna.fields.fill (0.5f);
        const auto target = applyInfluence (neutralDna, neutral, macros, defaultInfluenceMap());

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
                dna[info.field] = mode == GenerationMode::free
                                      ? u
                                      : std::clamp (target[info.field] + (u - 0.5f) * kGuidedSpread, 0.0f, 1.0f);
            }
        }
        return dna;
    }

    PresetState applyGeneration (const PresetState& state, std::uint64_t seed, GenerationMode mode)
    {
        PresetState out = state;
        out.seed = seed;
        out.mode = mode;
        out.generatorVersion = kGeneratorVersion;
        out.dnaBase = generateDna (seed, mode, state.macros, state.locks, state.dnaBase);
        out.macrosAtGeneration = state.macros;
        out.graph = applyArchitect (mvpTemplate(), out.dnaBase);
        out.overrides.clear();
        return out;
    }
}

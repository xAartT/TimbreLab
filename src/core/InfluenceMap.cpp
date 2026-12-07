#include "timbrelab/core/InfluenceMap.h"

#include <algorithm>
#include <array>

namespace timbrelab::core
{
    namespace
    {
        using C = Characteristic;
        using F = DnaField;

        // Pesos iniciais do MVP: dados ajustáveis; o contrato é o formato e a fórmula.
        constexpr std::array<InfluenceEntry, 21> kDefaultMap {{
            { C::brightness, F::harmonicTilt,            0.8f },
            { C::brightness, F::spectralEvolutionAmount, 0.3f },

            { C::metallic,   F::harmonicInharmonicity,   0.8f },
            { C::metallic,   F::resonanceAmount,         0.6f },
            { C::metallic,   F::noiseLevel,              0.15f },

            { C::attack,     F::transientSharpness,      0.8f },
            { C::attack,     F::transientAttackNoise,    0.4f },

            { C::movement,   F::modulationDepth,         0.8f },
            { C::movement,   F::modulationRate,          0.3f },
            { C::movement,   F::spectralEvolutionAmount, 0.4f },

            { C::warmth,     F::harmonicTilt,           -0.4f },
            { C::warmth,     F::resonancePosition,      -0.2f },

            { C::noise,      F::noiseLevel,              0.8f },
            { C::noise,      F::noiseColor,              0.2f },

            { C::width,      F::ensembleDetune,          0.7f },
            { C::width,      F::ensembleWidth,           0.8f },
            { C::width,      F::modulationDepth,         0.1f },

            { C::decay,      F::amplitudeShapeDecay,     0.8f },
            { C::decay,      F::amplitudeShapeSustain,   0.4f },
            { C::decay,      F::amplitudeShapeRelease,   0.5f },
            { C::decay,      F::spectralEvolutionTime,   0.3f },
        }};
    }

    std::span<const InfluenceEntry> defaultInfluenceMap()
    {
        return kDefaultMap;
    }

    TimbreDna applyInfluence (const TimbreDna& base,
                              const CharacteristicValues& atGeneration,
                              const CharacteristicValues& current,
                              std::span<const InfluenceEntry> map)
    {
        std::array<float, kNumDnaFields> offsets {};

        for (const auto& entry : map)
        {
            const auto c = index (entry.source);
            offsets[index (entry.target)] += entry.weight * (current[c] - atGeneration[c]);
        }

        TimbreDna effective;
        for (std::size_t i = 0; i < kNumDnaFields; ++i)
            effective.fields[i] = std::clamp (base.fields[i] + offsets[i], 0.0f, 1.0f);

        return effective;
    }
}

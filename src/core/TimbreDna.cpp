#include "timbrelab/core/TimbreDna.h"

#include <array>

namespace timbrelab::core
{
    namespace
    {
        constexpr std::array<std::string_view, kNumDimensions> kDimensionIds {
            "harmonic", "spectralEvolution", "transient", "amplitudeShape",
            "resonance", "noise", "modulation", "ensemble",
        };

        constexpr std::array<DnaFieldInfo, kNumDnaFields> kFields {{
            { DnaField::harmonicTilt,            Dimension::harmonic,          "harmonic",          "tilt" },
            { DnaField::harmonicInharmonicity,   Dimension::harmonic,          "harmonic",          "inharmonicity" },
            { DnaField::harmonicOddEven,         Dimension::harmonic,          "harmonic",          "oddEven" },
            { DnaField::spectralEvolutionAmount, Dimension::spectralEvolution, "spectralEvolution", "amount" },
            { DnaField::spectralEvolutionTime,   Dimension::spectralEvolution, "spectralEvolution", "time" },
            { DnaField::transientSharpness,      Dimension::transient,         "transient",         "sharpness" },
            { DnaField::transientAttackNoise,    Dimension::transient,         "transient",         "attackNoise" },
            { DnaField::amplitudeShapeDecay,     Dimension::amplitudeShape,    "amplitudeShape",    "decay" },
            { DnaField::amplitudeShapeSustain,   Dimension::amplitudeShape,    "amplitudeShape",    "sustain" },
            { DnaField::amplitudeShapeRelease,   Dimension::amplitudeShape,    "amplitudeShape",    "release" },
            { DnaField::resonanceAmount,         Dimension::resonance,         "resonance",         "amount" },
            { DnaField::resonancePosition,       Dimension::resonance,         "resonance",         "position" },
            { DnaField::noiseLevel,              Dimension::noise,             "noise",             "level" },
            { DnaField::noiseColor,              Dimension::noise,             "noise",             "color" },
            { DnaField::modulationDepth,         Dimension::modulation,        "modulation",        "depth" },
            { DnaField::modulationRate,          Dimension::modulation,        "modulation",        "rate" },
            { DnaField::ensembleDetune,          Dimension::ensemble,          "ensemble",          "detune" },
            { DnaField::ensembleWidth,           Dimension::ensemble,          "ensemble",          "width" },
        }};
    }

    std::span<const DnaFieldInfo> dnaFieldCatalog()
    {
        return kFields;
    }

    std::string_view dimensionId (Dimension d)
    {
        return kDimensionIds[static_cast<std::size_t> (d)];
    }

    std::optional<Dimension> dimensionFromId (std::string_view id)
    {
        for (std::size_t i = 0; i < kDimensionIds.size(); ++i)
            if (kDimensionIds[i] == id)
                return static_cast<Dimension> (i);
        return std::nullopt;
    }
}

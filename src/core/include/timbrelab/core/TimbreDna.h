#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace timbrelab::core
{
    enum class Dimension : std::size_t
    {
        harmonic,
        spectralEvolution,
        transient,
        amplitudeShape,
        resonance,
        noise,
        modulation,
        ensemble
    };

    inline constexpr std::size_t kNumDimensions = 8;

    enum class DnaField : std::size_t
    {
        harmonicTilt,
        harmonicInharmonicity,
        harmonicOddEven,
        spectralEvolutionAmount,
        spectralEvolutionTime,
        transientSharpness,
        transientAttackNoise,
        amplitudeShapeDecay,
        amplitudeShapeSustain,
        amplitudeShapeRelease,
        resonanceAmount,
        resonancePosition,
        noiseLevel,
        noiseColor,
        modulationDepth,
        modulationRate,
        ensembleDetune,
        ensembleWidth
    };

    inline constexpr std::size_t kNumDnaFields = 18;

    constexpr std::size_t index (DnaField f) noexcept { return static_cast<std::size_t> (f); }

    /** Timbre DNA: cada campo é um float em [0, 1]. */
    struct TimbreDna
    {
        std::array<float, kNumDnaFields> fields {};

        float& operator[] (DnaField f) noexcept { return fields[index (f)]; }
        float operator[] (DnaField f) const noexcept { return fields[index (f)]; }

        bool operator== (const TimbreDna&) const = default;
    };

    /** Identificação de um campo do DNA na serialização. */
    struct DnaFieldInfo
    {
        DnaField field;
        Dimension dimension;
        std::string_view dimensionId;
        std::string_view fieldId;
    };

    /** Todos os campos do DNA, na ordem de DnaField. */
    std::span<const DnaFieldInfo> dnaFieldCatalog();

    std::string_view dimensionId (Dimension d);
    std::optional<Dimension> dimensionFromId (std::string_view id);
}

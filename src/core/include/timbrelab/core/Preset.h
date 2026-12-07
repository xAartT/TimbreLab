#pragma once

#include "timbrelab/core/Graph.h"
#include "timbrelab/core/Macros.h"
#include "timbrelab/core/Overrides.h"
#include "timbrelab/core/TimbreDna.h"

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace timbrelab::core
{
    inline constexpr std::uint32_t kPresetFormatVersion = 1;

    enum class GenerationMode { free, guided };
    enum class Family { pad, lead, bass, textures };

    /** Estado completo do instrumento: conteúdo do preset e do estado salvo pelo DAW. */
    struct PresetState
    {
        std::uint32_t formatVersion = kPresetFormatVersion;
        std::uint32_t generatorVersion = 1;
        std::uint64_t seed = 0;
        GenerationMode mode = GenerationMode::free;
        std::optional<Family> family;
        CharacteristicValues macrosAtGeneration {};
        CharacteristicValues macros {};
        float masterDb = 0.0f;
        std::set<Dimension> locks;
        TimbreDna dnaBase;
        InstrumentGraph graph;
        std::vector<ParamOverride> overrides;
        int polyphony = 16;

        bool operator== (const PresetState&) const = default;
    };

    /** Estado de um plugin recém-instanciado. */
    PresetState initialState();

    std::string serializePreset (const PresetState& state);

    enum class PresetErrorCode
    {
        malformedJson,
        wrongFormat,
        newerFormatVersion,
        missingField,
        wrongType,
        invalidValue,
        invalidGraph
    };

    struct PresetError
    {
        PresetErrorCode code;
        std::string message;
    };

    struct LoadReport
    {
        std::optional<PresetError> error;
        std::vector<std::string> warnings;

        bool ok() const noexcept { return ! error.has_value(); }
    };

    /** Carrega o preset em target. Em caso de erro, target não é alterado. */
    LoadReport loadPreset (std::string_view json, const NodeCatalog& catalog, PresetState& target);
}

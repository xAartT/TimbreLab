#pragma once

#include "timbrelab/core/Graph.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace timbrelab::core
{
    /** Valor de parâmetro definido manualmente pelo usuário. */
    struct ParamOverride
    {
        std::string node;
        std::string param;
        float value;

        bool operator== (const ParamOverride&) const = default;
    };

    class OverrideSet
    {
    public:
        void set (std::string_view node, std::string_view param, float value);
        void reset (std::string_view node, std::string_view param);
        std::optional<float> find (std::string_view node, std::string_view param) const;
        const std::vector<ParamOverride>& items() const noexcept { return overrides; }

    private:
        std::vector<ParamOverride> overrides;
    };

    /** Grafo final: valores calculados (Architect), substituídos pelos overrides existentes. */
    InstrumentGraph applyOverrides (const InstrumentGraph& computed, const OverrideSet& overrides);
}

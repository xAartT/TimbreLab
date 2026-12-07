#include <catch2/catch_test_macros.hpp>

#include "timbrelab/core/Overrides.h"

using namespace timbrelab;

namespace
{
    // Simula a saída do Architect para dois valores de macro.
    core::InstrumentGraph computedWithCutoff (float cutoff)
    {
        core::InstrumentGraph g;
        g.nodes = {
            { "filter", "filter", { { "cutoff", cutoff }, { "resonance", 0.3f } } },
            { "output", "output", {} },
        };
        return g;
    }

    float param (const core::InstrumentGraph& g, const std::string& node, const std::string& name)
    {
        for (const auto& n : g.nodes)
            if (n.id == node)
                return n.params.at (name);
        FAIL ("node inexistente: " << node);
        return 0.0f;
    }
}

TEST_CASE ("parâmetro com override ignora as macros até o reset e depois volta ao valor calculado")
{
    core::OverrideSet overrides;
    overrides.set ("filter", "cutoff", 1800.0f);

    const auto beforeMacroChange = core::applyOverrides (computedWithCutoff (1000.0f), overrides);
    const auto afterMacroChange = core::applyOverrides (computedWithCutoff (2000.0f), overrides);

    CHECK (param (beforeMacroChange, "filter", "cutoff") == 1800.0f);
    CHECK (param (afterMacroChange, "filter", "cutoff") == 1800.0f);
    CHECK (param (afterMacroChange, "filter", "resonance") == 0.3f);

    overrides.reset ("filter", "cutoff");

    CHECK_FALSE (overrides.find ("filter", "cutoff").has_value());
    CHECK (param (core::applyOverrides (computedWithCutoff (2000.0f), overrides), "filter", "cutoff") == 2000.0f);
}

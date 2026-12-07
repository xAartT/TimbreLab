#pragma once

#include "timbrelab/core/Graph.h"

namespace timbrelab::test
{
    /**
     * Catálogo mínimo, independente do catálogo do MVP:
     *   osc    — sem entrada, saída "out", parâmetro level (0–1, modulável)
     *   fx     — entrada "in", saída "out", parâmetro mix (0–1)
     *   lfo    — fonte de modulação, parâmetro rate (0–1)
     *   output — entrada "in"
     */
    inline core::NodeCatalog makeTestCatalog()
    {
        return core::NodeCatalog ({
            { "osc",    {},       { "out" }, { { "level", 0.0f, 1.0f, 0.5f, true } } },
            { "fx",     { "in" }, { "out" }, { { "mix", 0.0f, 1.0f, 0.5f, false } } },
            { "lfo",    {},       {},        { { "rate", 0.0f, 1.0f, 0.5f, false } } },
            { "output", { "in" }, {},        {} },
        });
    }

    /** Grafo válido no catálogo de teste: lfo1 modula o1.level; o1 → out. */
    inline core::InstrumentGraph makeTestGraph()
    {
        core::InstrumentGraph g;
        g.nodes = {
            { "lfo1", "lfo",    { { "rate", 0.5f } } },
            { "o1",   "osc",    { { "level", 0.5f } } },
            { "out",  "output", {} },
        };
        g.connections = {
            { core::ConnectionKind::audio, "o1", "out", "in", "", 0.0f },
            { core::ConnectionKind::mod, "lfo1", "o1", "", "level", 0.25f },
        };
        return g;
    }
}

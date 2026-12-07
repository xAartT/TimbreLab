#pragma once

#include <nlohmann/json.hpp>

namespace timbrelab::test
{
    /**
     * Preset válido (formato D7) montado à mão, independente do serializador.
     * O grafo é o de makeTestGraph() e deve ser carregado com makeTestCatalog().
     */
    inline nlohmann::json makeValidPresetJson()
    {
        using nlohmann::json;

        const json characteristics = {
            { "brightness", 0.5 }, { "metallic", 0.5 }, { "attack", 0.5 }, { "movement", 0.5 },
            { "warmth", 0.5 }, { "noise", 0.5 }, { "width", 0.5 }, { "decay", 0.5 },
        };

        json macros = characteristics;
        macros["master"] = 0.0;

        const json dnaBase = {
            { "harmonic",          { { "tilt", 0.5 }, { "inharmonicity", 0.5 }, { "oddEven", 0.5 } } },
            { "spectralEvolution", { { "amount", 0.5 }, { "time", 0.5 } } },
            { "transient",         { { "sharpness", 0.5 }, { "attackNoise", 0.5 } } },
            { "amplitudeShape",    { { "decay", 0.5 }, { "sustain", 0.5 }, { "release", 0.5 } } },
            { "resonance",         { { "amount", 0.5 }, { "position", 0.5 } } },
            { "noise",             { { "level", 0.5 }, { "color", 0.5 } } },
            { "modulation",        { { "depth", 0.5 }, { "rate", 0.5 } } },
            { "ensemble",          { { "detune", 0.5 }, { "width", 0.5 } } },
        };

        const json graph = {
            { "nodes", json::array ({
                { { "id", "lfo1" }, { "type", "lfo" },    { "params", { { "rate", 0.5 } } } },
                { { "id", "o1" },   { "type", "osc" },    { "params", { { "level", 0.5 } } } },
                { { "id", "out" },  { "type", "output" }, { "params", json::object() } },
            }) },
            { "connections", json::array ({
                { { "kind", "audio" }, { "from", "o1" }, { "to", "out" }, { "toPort", "in" } },
                { { "kind", "mod" }, { "from", "lfo1" }, { "to", "o1" }, { "toParam", "level" }, { "amount", 0.25 } },
            }) },
        };

        return {
            { "format", "timbrelab.preset" },
            { "formatVersion", 1 },
            { "generatorVersion", 1 },
            { "seed", "0x00000000000004d2" },
            { "mode", "guided" },
            { "family", "pad" },
            { "macrosAtGeneration", characteristics },
            { "macros", macros },
            { "locks", json::array ({ "transient" }) },
            { "dnaBase", dnaBase },
            { "graph", graph },
            { "overrides", json::array ({ { { "node", "o1" }, { "param", "level" }, { "value", 0.75 } } }) },
            { "performance", { { "polyphony", 16 } } },
            { "effects", json::object() },
        };
    }
}

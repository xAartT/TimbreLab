#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "timbrelab/core/Architect.h"
#include "timbrelab/core/Preset.h"
#include "timbrelab/core/Random.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <vector>

using namespace timbrelab;
using core::DnaField;

namespace
{
    core::TimbreDna dnaFilled (float v)
    {
        core::TimbreDna dna;
        dna.fields.fill (v);
        return dna;
    }

    float param (const core::InstrumentGraph& g, const std::string& node, const std::string& name)
    {
        for (const auto& n : g.nodes)
            if (n.id == node)
                return n.params.at (name);
        FAIL ("node ausente: " << node);
        return 0.0f;
    }

    float amount (const core::InstrumentGraph& g, const std::string& from, const std::string& to, const std::string& toParam)
    {
        for (const auto& c : g.connections)
            if (c.kind == core::ConnectionKind::mod && c.from == from && c.to == to && c.toParam == toParam)
                return c.amount;
        FAIL ("modulação ausente: " << from << " -> " << to << "." << toParam);
        return 0.0f;
    }

    double expo (double x, double a, double b) { return a * std::pow (b / a, x); }

    /** Valores esperados pela tabela de mapeamento da spec: chave "node.param" ou "from>to.param". */
    std::map<std::string, double> expectedValues (const core::TimbreDna& dna)
    {
        const auto f = [&dna] (DnaField field) { return static_cast<double> (dna[field]); };
        const double h = f (DnaField::harmonicInharmonicity);
        const double attack = expo (f (DnaField::transientSharpness), 2.0, 0.001);
        const double release = expo (f (DnaField::amplitudeShapeRelease), 0.02, 10.0);
        const double lfo1Rate = expo (f (DnaField::modulationRate), 0.05, 12.0);
        const double wave = f (DnaField::harmonicOddEven) > 0.5 ? 1.0 : 0.0;

        return {
            { "filter.cutoff", std::clamp (expo (f (DnaField::harmonicTilt), 150.0, 18000.0)
                                               * std::pow (2.0, 2.0 * f (DnaField::resonancePosition) - 1.0), 20.0, 20000.0) },
            { "oscA.wave", wave },
            { "oscB.wave", wave },
            { "fmCarrier.level", 0.7 * h * h },
            { "fmCarrier.index", 4.0 * h },
            { "oscA.level", 0.5 * (1.0 - 0.6 * h) },
            { "oscB.level", 0.5 * (1.0 - 0.6 * h) },
            { "envFilter>filter.cutoff", 0.6 * f (DnaField::spectralEvolutionAmount) },
            { "envFilter.decay", expo (f (DnaField::spectralEvolutionTime), 0.05, 4.0) },
            { "envAmp.attack", attack },
            { "envFilter.attack", attack },
            { "envFm>fmCarrier.index", 0.8 * f (DnaField::transientAttackNoise) },
            { "envAmp.decay", expo (f (DnaField::amplitudeShapeDecay), 0.05, 8.0) },
            { "envAmp.sustain", f (DnaField::amplitudeShapeSustain) },
            { "envAmp.release", release },
            { "envFilter.release", release },
            { "filter.resonance", 0.85 * f (DnaField::resonanceAmount) },
            { "noise.level", 0.4 * f (DnaField::noiseLevel) * f (DnaField::noiseLevel) },
            { "noise.color", f (DnaField::noiseColor) },
            { "lfo1>filter.cutoff", 0.3 * f (DnaField::modulationDepth) },
            { "lfo2>oscA.detune", 0.05 * f (DnaField::modulationDepth) },
            { "lfo1.rate", lfo1Rate },
            { "lfo2.rate", std::min (20.0, 1.5 * lfo1Rate) },
            { "oscA.detune", -25.0 * f (DnaField::ensembleDetune) },
            { "oscB.detune", 25.0 * f (DnaField::ensembleDetune) },
            { "amp.spread", f (DnaField::ensembleWidth) },

            // Valores fixos.
            { "oscA.octave", 0.0 },
            { "oscB.octave", 0.0 },
            { "fmMod.ratio", 1.4142 },
            { "fmMod.level", 1.0 },
            { "fmMod.index", 0.0 },
            { "fmCarrier.ratio", 1.0 },
            { "filter.mode", 0.0 },
            { "amp.gain", 0.8 },
            { "envFilter.sustain", 0.0 },
            { "envFm.attack", 0.001 },
            { "envFm.decay", 0.08 },
            { "envFm.sustain", 0.0 },
            { "envFm.release", 0.08 },
            { "lfo1.shape", 0.0 },
            { "lfo2.shape", 0.0 },
            { "envAmp>amp.gain", 1.0 },
        };
    }

    float actualValue (const core::InstrumentGraph& g, const std::string& key)
    {
        if (const auto arrow = key.find ('>'); arrow != std::string::npos)
        {
            const auto dot = key.find ('.', arrow);
            return amount (g, key.substr (0, arrow), key.substr (arrow + 1, dot - arrow - 1), key.substr (dot + 1));
        }
        const auto dot = key.find ('.');
        return param (g, key.substr (0, dot), key.substr (dot + 1));
    }

    using Topology = std::tuple<std::vector<std::pair<std::string, std::string>>,
                                std::vector<std::tuple<core::ConnectionKind, std::string, std::string, std::string, std::string>>>;

    Topology topology (const core::InstrumentGraph& g)
    {
        Topology t;
        for (const auto& n : g.nodes)
            std::get<0> (t).emplace_back (n.id, n.type);
        for (const auto& c : g.connections)
            std::get<1> (t).emplace_back (c.kind, c.from, c.to, c.toPort, c.toParam);
        return t;
    }

    core::TimbreDna randomDna (core::RandomStream& random)
    {
        core::TimbreDna dna;
        for (auto& v : dna.fields)
            v = static_cast<float> (random.uniform01());
        return dna;
    }
}

TEST_CASE ("Architect escreve no template os valores da tabela de mapeamento e os valores fixos")
{
    const auto fieldIndex = GENERATE (Catch::Generators::range<std::size_t> (0, core::kNumDnaFields));
    const auto value = GENERATE (0.0f, 0.5f, 1.0f);

    auto dna = dnaFilled (0.5f);
    dna.fields[fieldIndex] = value;
    INFO ("campo " << core::dnaFieldCatalog()[fieldIndex].dimensionId << "." << core::dnaFieldCatalog()[fieldIndex].fieldId
                   << " = " << value);

    const auto graph = core::applyArchitect (core::mvpTemplate(), dna);

    for (const auto& [key, expected] : expectedValues (dna))
    {
        INFO (key);
        const double actual = actualValue (graph, key);
        CHECK (std::abs (actual - expected) <= 1e-4 * std::abs (expected) + 1e-7);
    }
}

TEST_CASE ("Architect mantém todo parâmetro dentro da faixa do catálogo e o grafo válido para qualquer DNA")
{
    const auto& catalog = core::mvpNodeCatalog();
    core::RandomStream random (0x5eed1234u, "test.architect.range");

    for (int i = 0; i < 200; ++i)
    {
        const auto graph = core::applyArchitect (core::mvpTemplate(), randomDna (random));
        INFO ("DNA " << i);
        CHECK (core::validate (graph, catalog).empty());

        for (const auto& node : graph.nodes)
            for (const auto& spec : catalog.find (node.type)->params)
            {
                INFO (node.id << "." << spec.name);
                const float v = node.params.at (spec.name);
                CHECK (v >= spec.minValue);
                CHECK (v <= spec.maxValue);
            }
    }
}

TEST_CASE ("Architect não muda a topologia do grafo")
{
    core::RandomStream random (0x7090u, "test.architect.topology");
    const auto input = core::mvpTemplate();

    for (int i = 0; i < 20; ++i)
        CHECK (topology (core::applyArchitect (input, randomDna (random))) == topology (input));
}

TEST_CASE ("Architect ignora node do template ausente e preserva node fora do template")
{
    auto graph = core::mvpTemplate();
    std::erase_if (graph.nodes, [] (const auto& n) { return n.id == "noise"; });
    std::erase_if (graph.connections, [] (const auto& c) { return c.from == "noise"; });
    graph.nodes.push_back ({ "extraLfo", "lfo", { { "rate", 3.3f }, { "shape", 2.0f } } });

    core::InstrumentGraph result;
    REQUIRE_NOTHROW (result = core::applyArchitect (graph, dnaFilled (0.8f)));

    CHECK (std::none_of (result.nodes.begin(), result.nodes.end(), [] (const auto& n) { return n.id == "noise"; }));
    CHECK (param (result, "extraLfo", "rate") == 3.3f);
    CHECK (param (result, "extraLfo", "shape") == 2.0f);
    CHECK (topology (result) == topology (graph));
}

TEST_CASE ("estado inicial tem o grafo gerado pelo Architect a partir do DNA base 0,5")
{
    CHECK (core::initialState().graph == core::applyArchitect (core::mvpTemplate(), dnaFilled (0.5f)));
}

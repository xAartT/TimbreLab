#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "support/Render.h"
#include "timbrelab/core/Architect.h"
#include "timbrelab/core/Generation.h"
#include "timbrelab/core/InfluenceMap.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <set>
#include <vector>

using namespace timbrelab;
using core::Characteristic;
using core::Dimension;
using core::GenerationMode;

namespace
{
    using Fields = std::array<float, core::kNumDnaFields>;

    core::CharacteristicValues filled (float v)
    {
        core::CharacteristicValues values {};
        values.fill (v);
        return values;
    }

    core::TimbreDna dnaFilled (float v)
    {
        core::TimbreDna dna;
        dna.fields.fill (v);
        return dna;
    }

    /** Macros do CA de Guided: brightness 0,9, decay 0,2, demais 0,5. */
    core::CharacteristicValues guidedMacros()
    {
        auto m = filled (0.5f);
        m[core::index (Characteristic::brightness)] = 0.9f;
        m[core::index (Characteristic::decay)] = 0.2f;
        return m;
    }

    /** Alvo do Guided: DNA efetivo de um DNA 0,5 com referência 0,5. */
    core::TimbreDna guidedTarget (const core::CharacteristicValues& macros)
    {
        return core::applyInfluence (dnaFilled (0.5f), filled (0.5f), macros, core::defaultInfluenceMap());
    }

    void checkFields (const core::TimbreDna& dna, const Fields& expected)
    {
        for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
        {
            INFO (core::dnaFieldCatalog()[i].dimensionId << "." << core::dnaFieldCatalog()[i].fieldId);
            CHECK (std::abs (dna.fields[i] - expected[i]) <= 1e-6f);
        }
    }

    bool inDimension (std::size_t field, const std::set<Dimension>& dims)
    {
        return dims.contains (core::dnaFieldCatalog()[field].dimension);
    }

    // Valores de referência calculados por uma implementação independente em Python
    // (SplitMix64, xoshiro256**, FNV-1a, Influence Map padrão), conferida contra os
    // valores de referência do PRNG em RandomTests.cpp.
    struct FreeGolden
    {
        std::uint64_t seed;
        Fields fields;
    };

    constexpr std::array<FreeGolden, 3> kFreeGolden {{
        { 0x0ull, { 0.464745726f, 0.067492652f, 0.132576027f, 0.008701693f, 0.556749388f, 0.382721451f, 0.646102456f, 0.284350769f, 0.624313499f,
                    0.439499604f, 0.442256995f, 0.798699648f, 0.732199752f, 0.812161461f, 0.214764983f, 0.999438020f, 0.900362632f, 0.140958234f } },
        { 0x4d2ull, { 0.437898597f, 0.378599371f, 0.976504625f, 0.971392715f, 0.078673560f, 0.265276345f, 0.119760091f, 0.990620153f, 0.459472824f,
                      0.938933137f, 0.754552676f, 0.397699287f, 0.551191486f, 0.863356920f, 0.637122427f, 0.859406174f, 0.479965575f, 0.534744155f } },
        { 0xffffffffffffffffull, { 0.523158240f, 0.079461038f, 0.415303033f, 0.587610349f, 0.236174498f, 0.466512655f, 0.506850428f, 0.319426563f, 0.517876016f,
                                   0.794827629f, 0.924983594f, 0.670208008f, 0.680221772f, 0.552916124f, 0.952143389f, 0.409680771f, 0.541928696f, 0.564392349f } },
    }};

    constexpr Fields kGuidedGolden1234 { 0.801369579f, 0.463579811f, 0.642951388f, 0.761417815f, 0.283602068f, 0.429582904f, 0.385928027f, 0.407186046f, 0.367841847f,
                                         0.481679941f, 0.576365803f, 0.469309786f, 0.515357446f, 0.609007076f, 0.541136728f, 0.607821852f, 0.493989672f, 0.510423246f };
}

TEST_CASE ("geração Free reproduz os valores de referência do DNA")
{
    const auto golden = GENERATE (from_range (kFreeGolden));
    INFO ("seed 0x" << std::hex << golden.seed);
    checkFields (core::generateDna (golden.seed, GenerationMode::free, filled (0.5f), {}, dnaFilled (0.5f)), golden.fields);
}

TEST_CASE ("geração Guided reproduz os valores de referência do DNA")
{
    checkFields (core::generateDna (1234, GenerationMode::guided, guidedMacros(), {}, dnaFilled (0.5f)), kGuidedGolden1234);
}

TEST_CASE ("geração Guided fica a até 0,15 do alvo das características, dentro de [0, 1]")
{
    auto alternating = filled (0.0f);
    for (std::size_t i = 0; i < core::kNumCharacteristics; i += 2)
        alternating[i] = 1.0f;
    const std::array<core::CharacteristicValues, 5> macroSets { filled (0.0f), filled (1.0f), filled (0.5f), alternating, guidedMacros() };

    for (std::size_t m = 0; m < macroSets.size(); ++m)
    {
        const auto target = guidedTarget (macroSets[m]);
        for (std::uint64_t seed = 1; seed <= 100; ++seed)
        {
            const auto dna = core::generateDna (seed, GenerationMode::guided, macroSets[m], {}, dnaFilled (0.5f));
            for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
            {
                INFO ("macros " << m << ", seed " << seed << ", campo " << i);
                CHECK (dna.fields[i] >= std::max (0.0f, target.fields[i] - 0.15f) - 1e-6f);
                CHECK (dna.fields[i] <= std::min (1.0f, target.fields[i] + 0.15f) + 1e-6f);
            }
        }
    }
}

TEST_CASE ("seeds diferentes geram DNAs diferentes")
{
    std::vector<core::TimbreDna> dnas;
    for (std::uint64_t seed = 1; seed <= 100; ++seed)
        dnas.push_back (core::generateDna (seed, GenerationMode::free, filled (0.5f), {}, dnaFilled (0.5f)));

    for (std::size_t a = 0; a < dnas.size(); ++a)
        for (std::size_t b = a + 1; b < dnas.size(); ++b)
        {
            INFO ("seeds " << a + 1 << " e " << b + 1);
            CHECK (dnas[a] != dnas[b]);
        }
}

TEST_CASE ("geração Free ignora as características")
{
    const auto a = core::generateDna (77, GenerationMode::free, filled (0.5f), {}, dnaFilled (0.5f));
    const auto b = core::generateDna (77, GenerationMode::free, guidedMacros(), {}, dnaFilled (0.5f));
    const auto c = core::generateDna (77, GenerationMode::free, filled (1.0f), {}, dnaFilled (0.5f));
    CHECK (a == b);
    CHECK (a == c);
}

TEST_CASE ("dimensões travadas mantêm o DNA anterior sem alterar o sorteio das demais")
{
    const auto mode = GENERATE (GenerationMode::free, GenerationMode::guided);
    INFO ((mode == GenerationMode::free ? "free" : "guided"));

    core::TimbreDna previous;
    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
        previous.fields[i] = 0.01f * static_cast<float> (i + 1);

    const std::set<Dimension> locks { Dimension::harmonic, Dimension::amplitudeShape };
    const auto locked = core::generateDna (999, mode, guidedMacros(), locks, previous);
    const auto free = core::generateDna (999, mode, guidedMacros(), {}, previous);

    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
    {
        INFO ("campo " << i);
        if (inDimension (i, locks))
            CHECK (locked.fields[i] == previous.fields[i]);
        else
            CHECK (locked.fields[i] == free.fields[i]);
    }
}

TEST_CASE ("applyGeneration monta o estado do instrumento gerado")
{
    auto input = core::initialState();
    input.macros[core::index (Characteristic::brightness)] = 0.7f;
    input.macros[core::index (Characteristic::width)] = 0.2f;
    input.macrosAtGeneration = filled (0.3f);
    input.masterDb = -6.0f;
    input.locks = { Dimension::noise };
    input.polyphony = 8;
    input.seed = 42;
    input.dnaBase = dnaFilled (0.2f);
    input.overrides = { { "filter", "cutoff", 900.0f } };
    for (auto& n : input.graph.nodes)
        if (n.id == "amp")
            n.params["gain"] = 0.1f;

    const auto out = core::applyGeneration (input, 0xabcdefull, GenerationMode::guided);

    CHECK (out.seed == 0xabcdefull);
    CHECK (out.mode == GenerationMode::guided);
    CHECK (out.generatorVersion == 1);
    CHECK (out.dnaBase == core::generateDna (0xabcdefull, GenerationMode::guided, input.macros, input.locks, input.dnaBase));
    CHECK (out.macrosAtGeneration == input.macros);
    CHECK (out.graph == core::applyArchitect (core::mvpTemplate(), out.dnaBase));
    CHECK (out.overrides.empty());

    CHECK (out.macros == input.macros);
    CHECK (out.masterDb == input.masterDb);
    CHECK (out.locks == input.locks);
    CHECK_FALSE (out.family.has_value());
    CHECK (out.polyphony == input.polyphony);
}

TEST_CASE ("seeds diferentes soam diferentes no render")
{
    using namespace timbrelab::test;
    constexpr double sr = 48000.0;

    struct Measure
    {
        double centroid, level;
    };

    std::vector<Measure> measures;
    for (std::uint64_t seed = 1; seed <= 5; ++seed)
    {
        const auto state = core::applyGeneration (core::initialState(), seed, GenerationMode::free);
        Renderer r (sr, state.graph);
        r.noteOn (57, 100);
        r.render (1.0);

        std::vector<float> mid (r.left.size());
        for (std::size_t i = 0; i < mid.size(); ++i)
            mid[i] = 0.5f * (r.left[i] + r.right[i]);

        const auto begin = samplesFor (0.2, sr), count = samplesFor (0.5, sr);
        double weighted = 0.0, total = 0.0;
        for (double f = 50.0; f <= 12000.0; f += 50.0)
        {
            const double m = toneAmplitude (mid, begin, count, f, sr);
            weighted += f * m;
            total += m;
        }
        measures.push_back ({ weighted / std::max (total, 1e-30), rms (mid, begin, count) });
    }

    const auto differs = [] (double a, double b) { return std::abs (a - b) >= 0.1 * std::max (std::abs (a), std::abs (b)); };
    for (std::size_t a = 0; a < measures.size(); ++a)
        for (std::size_t b = a + 1; b < measures.size(); ++b)
        {
            INFO ("seeds " << a + 1 << " e " << b + 1 << ": centróide " << measures[a].centroid << " / " << measures[b].centroid
                           << " Hz; RMS " << measures[a].level << " / " << measures[b].level);
            CHECK ((differs (measures[a].centroid, measures[b].centroid) || differs (measures[a].level, measures[b].level)));
        }
}

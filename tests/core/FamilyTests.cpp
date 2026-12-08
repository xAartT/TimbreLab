#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "timbrelab/core/Architect.h"
#include "timbrelab/core/Generation.h"
#include "timbrelab/core/InfluenceMap.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>

using namespace timbrelab;
using core::Characteristic;
using core::Dimension;
using core::Family;
using core::GenerationMode;

namespace
{
    using Ranges = std::array<core::FieldRange, core::kNumDnaFields>;

    // Tabela de faixas da spec, na ordem de dnaFieldCatalog().
    constexpr Ranges kPad { { { 0.30f, 0.70f }, { 0.00f, 0.35f }, { 0.00f, 1.00f }, { 0.10f, 0.50f }, { 0.60f, 1.00f }, { 0.00f, 0.35f },
                              { 0.00f, 0.20f }, { 0.60f, 1.00f }, { 0.60f, 1.00f }, { 0.70f, 0.95f }, { 0.00f, 0.40f }, { 0.30f, 0.70f },
                              { 0.00f, 0.40f }, { 0.20f, 0.80f }, { 0.30f, 0.80f }, { 0.10f, 0.50f }, { 0.40f, 1.00f }, { 0.60f, 1.00f } } };
    constexpr Ranges kLead { { { 0.55f, 0.95f }, { 0.00f, 0.40f }, { 0.00f, 1.00f }, { 0.20f, 0.70f }, { 0.30f, 0.70f }, { 0.65f, 0.95f },
                               { 0.10f, 0.50f }, { 0.40f, 0.80f }, { 0.60f, 1.00f }, { 0.25f, 0.55f }, { 0.10f, 0.60f }, { 0.30f, 0.70f },
                               { 0.00f, 0.30f }, { 0.30f, 0.90f }, { 0.10f, 0.50f }, { 0.40f, 0.75f }, { 0.10f, 0.60f }, { 0.10f, 0.50f } } };
    constexpr Ranges kBass { { { 0.15f, 0.50f }, { 0.00f, 0.30f }, { 0.00f, 1.00f }, { 0.30f, 0.80f }, { 0.20f, 0.55f }, { 0.75f, 1.00f },
                               { 0.20f, 0.60f }, { 0.30f, 0.60f }, { 0.40f, 0.90f }, { 0.10f, 0.40f }, { 0.10f, 0.60f }, { 0.20f, 0.50f },
                               { 0.00f, 0.25f }, { 0.00f, 0.50f }, { 0.00f, 0.30f }, { 0.20f, 0.60f }, { 0.00f, 0.40f }, { 0.00f, 0.25f } } };
    constexpr Ranges kTextures { { { 0.20f, 0.90f }, { 0.20f, 0.90f }, { 0.00f, 1.00f }, { 0.20f, 0.90f }, { 0.50f, 1.00f }, { 0.00f, 0.60f },
                                   { 0.00f, 0.50f }, { 0.50f, 1.00f }, { 0.30f, 1.00f }, { 0.60f, 1.00f }, { 0.00f, 0.80f }, { 0.30f, 0.70f },
                                   { 0.40f, 1.00f }, { 0.00f, 1.00f }, { 0.50f, 1.00f }, { 0.00f, 0.80f }, { 0.20f, 1.00f }, { 0.50f, 1.00f } } };

    const Ranges& expectedRanges (Family f)
    {
        switch (f)
        {
            case Family::pad: return kPad;
            case Family::lead: return kLead;
            case Family::bass: return kBass;
            case Family::textures: return kTextures;
        }
        return kPad;
    }

    constexpr std::array<Family, 4> kFamilies { Family::pad, Family::lead, Family::bass, Family::textures };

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

    core::CharacteristicValues brightDecayMacros()
    {
        auto m = filled (0.5f);
        m[core::index (Characteristic::brightness)] = 0.9f;
        m[core::index (Characteristic::decay)] = 0.2f;
        return m;
    }

    // Valores de referência: implementação independente em Python (mesma usada na geração por seed).
    constexpr std::array<float, core::kNumDnaFields> kPadGolden1234 {
        0.620547832f, 0.162252934f, 0.642951388f, 0.404567126f, 0.713440827f, 0.150354016f, 0.077185605f, 0.762874418f, 0.747136739f,
        0.820419985f, 0.230546321f, 0.487723914f, 0.206142978f, 0.565404246f, 0.570568364f, 0.343128741f, 0.696393803f, 0.804169299f
    };
}

TEST_CASE ("tabela de faixas das famílias é válida e igual à da spec")
{
    for (const auto family : kFamilies)
    {
        const auto ranges = core::familyRanges (family);
        REQUIRE (ranges.size() == core::kNumDnaFields);
        const auto& expected = expectedRanges (family);
        for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
        {
            INFO ("família " << static_cast<int> (family) << ", campo " << i);
            CHECK (ranges[i].lo >= 0.0f);
            CHECK (ranges[i].hi <= 1.0f);
            CHECK (ranges[i].lo < ranges[i].hi);
            CHECK (ranges[i].lo == expected[i].lo);
            CHECK (ranges[i].hi == expected[i].hi);
        }
    }
}

TEST_CASE ("Guided com família fica dentro da faixa e perto do centro dado pelas características")
{
    for (const auto family : kFamilies)
        for (const float macroValue : { 0.0f, 0.5f, 1.0f })
        {
            const auto macros = filled (macroValue);
            const auto target = core::applyInfluence (dnaFilled (0.5f), filled (0.5f), macros, core::defaultInfluenceMap());
            const auto& ranges = expectedRanges (family);

            for (std::uint64_t seed = 1; seed <= 100; ++seed)
            {
                const auto dna = core::generateDna (seed, GenerationMode::guided, family, macros, {}, dnaFilled (0.5f));
                for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
                {
                    const auto [lo, hi] = ranges[i];
                    const float centre = lo + (hi - lo) * target.fields[i];
                    INFO ("família " << static_cast<int> (family) << ", macros " << macroValue << ", seed " << seed << ", campo " << i);
                    CHECK (dna.fields[i] >= lo);
                    CHECK (dna.fields[i] <= hi);
                    CHECK (std::abs (dna.fields[i] - centre) <= 0.15f * (hi - lo) + 1e-6f);
                }
            }
        }
}

TEST_CASE ("Guided com família reproduz os valores de referência do DNA")
{
    const auto dna = core::generateDna (1234, GenerationMode::guided, Family::pad, brightDecayMacros(), {}, dnaFilled (0.5f));
    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
    {
        INFO ("campo " << i);
        CHECK (std::abs (dna.fields[i] - kPadGolden1234[i]) <= 1e-6f);
    }
}

TEST_CASE ("Guided sem família gera o mesmo DNA que antes das famílias")
{
    for (std::uint64_t seed = 1; seed <= 20; ++seed)
    {
        INFO ("seed " << seed);
        CHECK (core::generateDna (seed, GenerationMode::guided, std::nullopt, brightDecayMacros(), {}, dnaFilled (0.5f))
               == core::generateDna (seed, GenerationMode::guided, brightDecayMacros(), {}, dnaFilled (0.5f)));
    }
}

TEST_CASE ("Free ignora a família e o estado gerado fica sem família")
{
    const auto plain = core::generateDna (55, GenerationMode::free, std::nullopt, filled (0.5f), {}, dnaFilled (0.5f));
    for (const auto family : kFamilies)
        CHECK (core::generateDna (55, GenerationMode::free, family, filled (0.5f), {}, dnaFilled (0.5f)) == plain);

    const auto state = core::applyGeneration (core::initialState(), 55, GenerationMode::free, Family::pad);
    CHECK_FALSE (state.family.has_value());
    CHECK (state.dnaBase == plain);
}

TEST_CASE ("lock prevalece sobre a faixa da família")
{
    core::TimbreDna previous;
    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
        previous.fields[i] = 0.01f * static_cast<float> (i + 1); // fora de várias faixas do Pad

    const std::set<Dimension> locks { Dimension::amplitudeShape, Dimension::ensemble };
    const auto locked = core::generateDna (321, GenerationMode::guided, Family::pad, filled (0.5f), locks, previous);
    const auto unlocked = core::generateDna (321, GenerationMode::guided, Family::pad, filled (0.5f), {}, previous);

    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
    {
        INFO ("campo " << i);
        if (locks.contains (core::dnaFieldCatalog()[i].dimension))
            CHECK (locked.fields[i] == previous.fields[i]);
        else
            CHECK (locked.fields[i] == unlocked.fields[i]);
    }
}

TEST_CASE ("applyGeneration em Guided com família grava a família e monta o resto do estado")
{
    auto input = core::initialState();
    input.macros[core::index (Characteristic::warmth)] = 0.8f;
    input.locks = { Dimension::noise };
    input.overrides = { { "amp", "gain", 0.3f } };

    const auto out = core::applyGeneration (input, 0xbeefull, GenerationMode::guided, Family::bass);

    CHECK (out.family == Family::bass);
    CHECK (out.seed == 0xbeefull);
    CHECK (out.mode == GenerationMode::guided);
    CHECK (out.generatorVersion == 1);
    CHECK (out.dnaBase == core::generateDna (0xbeefull, GenerationMode::guided, Family::bass, input.macros, input.locks, input.dnaBase));
    CHECK (out.macrosAtGeneration == input.macros);
    CHECK (out.graph == core::applyArchitect (core::mvpTemplate(), out.dnaBase));
    CHECK (out.overrides.empty());
    CHECK (out.locks == input.locks);
    CHECK (out.macros == input.macros);
}

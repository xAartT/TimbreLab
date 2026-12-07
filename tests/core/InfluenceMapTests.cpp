#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "timbrelab/core/InfluenceMap.h"

#include <array>
#include <set>

using namespace timbrelab;
using core::Characteristic;
using core::DnaField;
using Catch::Matchers::WithinAbs;

namespace
{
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

    core::TimbreDna dnaRamp()
    {
        core::TimbreDna dna;
        for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
            dna.fields[i] = static_cast<float> (i) / static_cast<float> (core::kNumDnaFields);
        return dna;
    }
}

TEST_CASE ("com as macros nos valores da geração o DNA efetivo é igual ao base")
{
    const auto base = dnaRamp();
    core::CharacteristicValues atGeneration { 0.1f, 0.9f, 0.3f, 0.5f, 0.7f, 0.2f, 1.0f, 0.0f };

    const auto effective = core::applyInfluence (base, atGeneration, atGeneration, core::defaultInfluenceMap());

    CHECK (effective == base);
}

TEST_CASE ("DNA efetivo soma as influências ponderadas pelo deslocamento de cada macro desde a geração")
{
    const std::array<core::InfluenceEntry, 3> map {{
        { Characteristic::brightness, DnaField::harmonicTilt, 0.8f },
        { Characteristic::warmth, DnaField::harmonicTilt, -0.4f },
        { Characteristic::metallic, DnaField::harmonicInharmonicity, 0.5f },
    }};

    const auto base = dnaFilled (0.5f);
    const auto atGeneration = filled (0.5f);
    auto current = atGeneration;
    current[core::index (Characteristic::brightness)] = 0.75f;
    current[core::index (Characteristic::warmth)] = 0.9f;
    current[core::index (Characteristic::metallic)] = 0.3f;

    const auto effective = core::applyInfluence (base, atGeneration, current, map);

    // 0.5 + 0.8·0.25 − 0.4·0.4 = 0.54
    CHECK_THAT (effective[DnaField::harmonicTilt], WithinAbs (0.54, 1e-6));
    // 0.5 + 0.5·(−0.2) = 0.4
    CHECK_THAT (effective[DnaField::harmonicInharmonicity], WithinAbs (0.4, 1e-6));

    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
    {
        const auto field = static_cast<DnaField> (i);
        if (field == DnaField::harmonicTilt || field == DnaField::harmonicInharmonicity)
            continue;
        INFO ("campo sem influência #" << i);
        CHECK (effective[field] == base[field]);
    }
}

TEST_CASE ("DNA efetivo fica sempre em [0, 1]")
{
    const auto map = core::defaultInfluenceMap();
    const std::array<float, 3> baseValues { 0.0f, 0.5f, 1.0f };

    core::CharacteristicValues alternating {};
    for (std::size_t i = 0; i < alternating.size(); ++i)
        alternating[i] = (i % 2 == 0) ? 0.0f : 1.0f;
    core::CharacteristicValues alternatingInverse {};
    for (std::size_t i = 0; i < alternatingInverse.size(); ++i)
        alternatingInverse[i] = 1.0f - alternating[i];

    const std::array<std::pair<core::CharacteristicValues, core::CharacteristicValues>, 3> moves {{
        { filled (0.0f), filled (1.0f) },
        { filled (1.0f), filled (0.0f) },
        { alternating, alternatingInverse },
    }};

    for (const float b : baseValues)
        for (const auto& [atGeneration, current] : moves)
        {
            const auto effective = core::applyInfluence (dnaFilled (b), atGeneration, current, map);
            for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
            {
                INFO ("base " << b << ", campo #" << i);
                CHECK (effective.fields[i] >= 0.0f);
                CHECK (effective.fields[i] <= 1.0f);
            }
        }
}

TEST_CASE ("aumentar uma característica move os campos influenciados no sentido do peso")
{
    const auto map = core::defaultInfluenceMap();
    REQUIRE_FALSE (map.empty());

    std::set<Characteristic> covered;
    for (const auto& entry : map)
        covered.insert (entry.source);
    CHECK (covered.size() == core::kNumCharacteristics);

    const auto base = dnaFilled (0.5f);
    const auto atGeneration = filled (0.5f);

    for (const auto& entry : map)
    {
        auto current = atGeneration;
        current[core::index (entry.source)] = 0.6f;

        const auto effective = core::applyInfluence (base, atGeneration, current, map);

        INFO ("característica #" << core::index (entry.source) << " → campo #" << core::index (entry.target));
        if (entry.weight > 0.0f)
            CHECK (effective[entry.target] > base[entry.target]);
        else if (entry.weight < 0.0f)
            CHECK (effective[entry.target] < base[entry.target]);
    }
}

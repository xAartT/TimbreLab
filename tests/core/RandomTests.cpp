#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include "timbrelab/core/Random.h"

#include <array>
#include <cstdint>

using namespace timbrelab;

namespace
{
    struct Golden
    {
        std::uint64_t seed;
        std::array<std::uint64_t, 8> next;
        std::array<double, 8> uniform01;
    };

    // Valores de referência para subsystemId "dna.harmonic", calculados por uma
    // implementação independente (SplitMix64, xoshiro256**, FNV-1a), conferida
    // contra os vetores de teste publicados de cada algoritmo.
    constexpr std::array<Golden, 3> kGolden {{
        { 0x0ull,
          { 0x76f9936e3fb7d88full, 0x114732ce2eeaad8aull, 0x21f080a3e52f1f36ull, 0x33387cce537a7c55ull,
            0x5a977c2b02c601bbull, 0x15949b09ec05e42aull, 0xe0f86248389fab2cull, 0xdf9ccca614b8802bull },
          { 0x1.dbe64db8fedf6p-2, 0x1.14732ce2eeaa8p-4, 0x1.0f84051f2978cp-3, 0x1.99c3e6729bd3cp-3,
            0x1.6a5df0ac0b180p-2, 0x1.5949b09ec05e0p-4, 0x1.c1f0c490713f5p-1, 0x1.bf39994c29710p-1 } },
        { 0x4d2ull,
          { 0x701a1f58e34d4946ull, 0x60ebe36cb4bf9e86ull, 0xf9fc3504ff8c9413ull, 0xc9f7fc0f663affa9ull,
            0x9a178c404a0bdf87ull, 0x79d6e828f3dd74d3ull, 0xbc2b8b17410c6519ull, 0x35b012396d0ba6a4ull },
          { 0x1.c0687d638d352p-2, 0x1.83af8db2d2fe6p-2, 0x1.f3f86a09ff192p-1, 0x1.93eff81ecc75fp-1,
            0x1.342f18809417bp-1, 0x1.e75ba0a3cf75cp-2, 0x1.7857162e8218cp-1, 0x1.ad8091cb685d0p-3 } },
        { 0xffffffffffffffffull,
          { 0x85edb2ca0b4e8697ull, 0x14578efdbf6f9366ull, 0x6a514caff8e5b8c7ull, 0x86a7cff13a20989eull,
            0x7c15987bdb2dc536ull, 0x2dcecb04c020a4a7ull, 0xc33ffcf02aeb1468ull, 0x90e0177f1c5113bfull },
          { 0x1.0bdb6594169d0p-1, 0x1.4578efdbf6f90p-4, 0x1.a94532bfe396ep-2, 0x1.0d4f9fe274413p-1,
            0x1.f05661ef6cb70p-2, 0x1.6e76582601050p-3, 0x1.867ff9e055d62p-1, 0x1.21c02efe38a22p-1 } },
    }};

    std::array<std::uint64_t, 8> firstEight (std::uint64_t seed, const char* subsystemId)
    {
        core::RandomStream stream (seed, subsystemId);
        std::array<std::uint64_t, 8> values {};
        for (auto& v : values)
            v = stream.next();
        return values;
    }
}

TEST_CASE ("sequência de seed e subsistema fixos reproduz os valores de referência")
{
    const auto golden = GENERATE (from_range (kGolden));
    INFO ("seed 0x" << std::hex << golden.seed);

    CHECK (firstEight (golden.seed, "dna.harmonic") == golden.next);

    core::RandomStream stream (golden.seed, "dna.harmonic");
    for (std::size_t i = 0; i < golden.uniform01.size(); ++i)
    {
        INFO ("uniform01 #" << i);
        CHECK (stream.uniform01() == golden.uniform01[i]);
    }
}

TEST_CASE ("sequência de um subsistema não depende do consumo de outros subsistemas")
{
    const auto isolated = firstEight (1234, "dna.harmonic");

    core::RandomStream other (1234, "dna.noise");
    for (int i = 0; i < 100; ++i)
        other.next();

    core::RandomStream stream (1234, "dna.harmonic");
    std::array<std::uint64_t, 8> interleaved {};
    for (auto& v : interleaved)
    {
        v = stream.next();
        other.next();
    }

    CHECK (interleaved == isolated);
    CHECK (firstEight (1234, "dna.harmonic") == isolated);
}

TEST_CASE ("seeds ou subsistemas diferentes produzem sequências diferentes")
{
    CHECK (firstEight (1234, "dna.harmonic") != firstEight (1235, "dna.harmonic"));
    CHECK (firstEight (0, "dna.harmonic") != firstEight (0xffffffffffffffffull, "dna.harmonic"));
    CHECK (firstEight (1234, "dna.harmonic") != firstEight (1234, "dna.noise"));
}

TEST_CASE ("distribuições uniformes ficam dentro do intervalo semiaberto")
{
    core::RandomStream stream (42, "test.range");

    for (int i = 0; i < 100'000; ++i)
    {
        const double u = stream.uniform01();
        REQUIRE (u >= 0.0);
        REQUIRE (u < 1.0);

        const double r = stream.uniformRange (-3.0, 5.0);
        REQUIRE (r >= -3.0);
        REQUIRE (r < 5.0);
    }
}

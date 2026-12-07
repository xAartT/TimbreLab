#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "support/PresetJson.h"
#include "support/TestCatalog.h"
#include "timbrelab/core/Preset.h"

#include <cstdint>
#include <string>

using namespace timbrelab;
using core::Dimension;
using core::PresetErrorCode;
using Catch::Matchers::ContainsSubstring;

namespace
{
    /** Estado arbitrário, diferente de qualquer preset de teste: alvo que não pode mudar em erro. */
    core::PresetState sentinelState()
    {
        core::PresetState s;
        s.seed = 77;
        s.generatorVersion = 3;
        s.mode = core::GenerationMode::guided;
        s.family = core::Family::bass;
        s.macros.fill (0.25f);
        s.macrosAtGeneration.fill (0.75f);
        s.masterDb = -12.0f;
        s.dnaBase.fields.fill (0.125f);
        s.graph = test::makeTestGraph();
        return s;
    }

    /** Estado equivalente a makeValidPresetJson(). */
    core::PresetState expectedFromValidJson()
    {
        core::PresetState s;
        s.formatVersion = 1;
        s.generatorVersion = 1;
        s.seed = 0x4d2;
        s.mode = core::GenerationMode::guided;
        s.family = core::Family::pad;
        s.macrosAtGeneration.fill (0.5f);
        s.macros.fill (0.5f);
        s.masterDb = 0.0f;
        s.locks = { Dimension::transient };
        s.dnaBase.fields.fill (0.5f);
        s.graph = test::makeTestGraph();
        s.overrides = { { "o1", "level", 0.75f } };
        s.polyphony = 16;
        return s;
    }

    struct Attempt
    {
        core::LoadReport report;
        core::PresetState target;
    };

    Attempt load (const std::string& text)
    {
        Attempt a { {}, sentinelState() };
        a.report = core::loadPreset (text, test::makeTestCatalog(), a.target);
        return a;
    }

    Attempt load (const nlohmann::json& json) { return load (json.dump()); }

    void checkRejected (const Attempt& a, PresetErrorCode code)
    {
        REQUIRE_FALSE (a.report.ok());
        CHECK (a.report.error->code == code);
        CHECK_FALSE (a.report.error->message.empty());
        CHECK (a.target == sentinelState());
    }
}

TEST_CASE ("salvar e carregar um preset reproduz o estado idêntico")
{
    const std::uint64_t seed = GENERATE (0ull, (1ull << 53) + 1, 0xffffffffffffffffull);

    core::PresetState original;
    original.generatorVersion = 2;
    original.seed = seed;
    original.mode = core::GenerationMode::guided;
    original.family = core::Family::textures;
    original.macrosAtGeneration = { 0.1f, 0.2f, 1.0f / 3.0f, 0.4f, 0.5f, 0.6f, 0.7f, 0.0f };
    original.macros = { 0.9f, 0.8f, 2.0f / 3.0f, 0.6f, 0.5f, 0.4f, 0.3f, 1.0f };
    original.masterDb = -3.5f;
    original.locks = { Dimension::transient, Dimension::ensemble };
    for (std::size_t i = 0; i < core::kNumDnaFields; ++i)
        original.dnaBase.fields[i] = 1.0f / static_cast<float> (i + 3);
    original.graph = test::makeTestGraph();
    original.overrides = { { "o1", "level", 0.1f } };
    original.polyphony = 12;

    INFO ("seed 0x" << std::hex << seed);

    const auto text = core::serializePreset (original);

    core::PresetState loaded = sentinelState();
    const auto report = core::loadPreset (text, test::makeTestCatalog(), loaded);

    REQUIRE (report.ok());
    CHECK (loaded == original);
}

TEST_CASE ("preset de versão de formato mais nova é recusado sem alterar o estado")
{
    auto json = test::makeValidPresetJson();
    json["formatVersion"] = core::kPresetFormatVersion + 1;

    const auto a = load (json);

    checkRejected (a, PresetErrorCode::newerFormatVersion);
    CHECK_THAT (a.report.error->message, ContainsSubstring ("versão de preset mais nova que o plugin"));
}

TEST_CASE ("preset malformado, incompleto ou com grafo inválido é recusado sem alterar o estado")
{
    SECTION ("JSON malformado")
    {
        checkRejected (load (std::string ("{ \"format\": ")), PresetErrorCode::malformedJson);
    }
    SECTION ("formato diferente")
    {
        auto json = test::makeValidPresetJson();
        json["format"] = "outro.formato";
        checkRejected (load (json), PresetErrorCode::wrongFormat);
    }
    SECTION ("campo obrigatório ausente")
    {
        const std::string field = GENERATE ("format", "formatVersion", "generatorVersion", "seed", "mode",
                                            "macros", "macrosAtGeneration", "dnaBase", "graph");
        INFO ("campo " << field);

        auto json = test::makeValidPresetJson();
        json.erase (field);
        const auto a = load (json);

        checkRejected (a, PresetErrorCode::missingField);
        CHECK_THAT (a.report.error->message, ContainsSubstring (field));
    }
    SECTION ("campo com tipo errado")
    {
        auto json = test::makeValidPresetJson();
        json["seed"] = 1234;
        checkRejected (load (json), PresetErrorCode::wrongType);
    }
    SECTION ("família definida em geração livre")
    {
        auto json = test::makeValidPresetJson();
        json["mode"] = "free";
        json["family"] = "pad";
        checkRejected (load (json), PresetErrorCode::invalidValue);
    }
    SECTION ("grafo inválido")
    {
        auto json = test::makeValidPresetJson();
        json["graph"]["nodes"].push_back ({ { "id", "o1" }, { "type", "osc" }, { "params", { { "level", 0.5 } } } });
        checkRejected (load (json), PresetErrorCode::invalidGraph);
    }
    SECTION ("override de parâmetro inexistente no grafo")
    {
        auto json = test::makeValidPresetJson();
        json["overrides"] = { { { "node", "o1" }, { "param", "pitch" }, { "value", 0.5 } } };
        checkRejected (load (json), PresetErrorCode::invalidGraph);
    }
}

TEST_CASE ("campos desconhecidos no preset são ignorados")
{
    auto json = test::makeValidPresetJson();
    json["campoFuturo"] = { { "x", 1 } };
    json["graph"]["nodes"][1]["comentario"] = "oscilador principal";
    json["dnaBase"]["harmonic"]["campoFuturo"] = 0.3;

    const auto a = load (json);

    REQUIRE (a.report.ok());
    CHECK (a.target == expectedFromValidJson());
}

TEST_CASE ("valores de macro e de DNA fora de faixa são limitados com aviso")
{
    auto json = test::makeValidPresetJson();
    json["macros"]["brightness"] = 1.7;
    json["macros"]["master"] = 20.0;
    json["dnaBase"]["harmonic"]["tilt"] = -0.2;

    const auto a = load (json);

    REQUIRE (a.report.ok());
    CHECK (a.report.warnings.size() >= 3);

    auto expected = expectedFromValidJson();
    expected.macros[core::index (core::Characteristic::brightness)] = 1.0f;
    expected.masterDb = 6.0f;
    expected.dnaBase[core::DnaField::harmonicTilt] = 0.0f;
    CHECK (a.target == expected);
}

TEST_CASE ("preset de outra versão do gerador carrega o grafo salvo sem regenerar")
{
    auto json = test::makeValidPresetJson();
    json["generatorVersion"] = 999;

    const auto a = load (json);

    REQUIRE (a.report.ok());
    auto expected = expectedFromValidJson();
    expected.generatorVersion = 999;
    CHECK (a.target == expected);
    CHECK (a.target.graph == test::makeTestGraph());
}

TEST_CASE ("lock de dimensão inexistente é ignorado")
{
    auto json = test::makeValidPresetJson();
    json["locks"] = { "transient", "dimensaoInexistente", "ensemble" };

    const auto a = load (json);

    REQUIRE (a.report.ok());
    CHECK (a.target.locks == std::set<Dimension> { Dimension::transient, Dimension::ensemble });
}

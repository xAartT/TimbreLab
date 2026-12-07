#include <catch2/catch_test_macros.hpp>

#include "support/TestCatalog.h"
#include "timbrelab/core/Graph.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>

using namespace timbrelab;
using core::ConnectionKind;
using core::GraphErrorCode;

namespace
{
    bool hasIssue (const std::vector<core::GraphIssue>& issues, GraphErrorCode code)
    {
        return std::any_of (issues.begin(), issues.end(), [code] (const auto& i) {
            return i.code == code && ! i.detail.empty();
        });
    }
}

TEST_CASE ("template do MVP tem os nodes e o roteamento de áudio definidos e é um grafo válido")
{
    const auto graph = core::mvpTemplate();

    const std::map<std::string, std::string> expectedNodes {
        { "oscA", "oscillator" }, { "oscB", "oscillator" },
        { "fmMod", "fmOperator" }, { "fmCarrier", "fmOperator" },
        { "noise", "noise" }, { "mixer", "mixer" }, { "filter", "filter" }, { "amp", "amp" },
        { "envAmp", "envelope" }, { "envFilter", "envelope" }, { "envFm", "envelope" },
        { "lfo1", "lfo" }, { "lfo2", "lfo" }, { "output", "output" },
    };

    std::map<std::string, std::string> actualNodes;
    for (const auto& node : graph.nodes)
        actualNodes[node.id] = node.type;
    CHECK (actualNodes == expectedNodes);
    CHECK (graph.nodes.size() == expectedNodes.size());

    std::set<std::pair<std::string, std::string>> audio;
    for (const auto& c : graph.connections)
        if (c.kind == ConnectionKind::audio)
            audio.emplace (c.from, c.to);

    const std::set<std::pair<std::string, std::string>> expectedAudio {
        { "oscA", "mixer" }, { "oscB", "mixer" }, { "fmCarrier", "mixer" }, { "noise", "mixer" },
        { "mixer", "filter" }, { "filter", "amp" }, { "amp", "output" }, { "fmMod", "fmCarrier" },
    };
    CHECK (audio == expectedAudio);

    CHECK (core::validate (graph, core::mvpNodeCatalog()).empty());
}

TEST_CASE ("validação rejeita grafos estruturalmente inválidos apontando o motivo")
{
    const auto catalog = test::makeTestCatalog();
    auto graph = test::makeTestGraph();

    REQUIRE (core::validate (graph, catalog).empty());

    SECTION ("ID de node duplicado")
    {
        graph.nodes.push_back ({ "o1", "osc", { { "level", 0.5f } } });
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::duplicateNodeId));
    }
    SECTION ("tipo de node inexistente")
    {
        graph.nodes.push_back ({ "x", "granular", {} });
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::unknownNodeType));
    }
    SECTION ("conexão para node inexistente")
    {
        graph.connections.push_back ({ ConnectionKind::audio, "o1", "ghost", "in", "", 0.0f });
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::unknownNode));
    }
    SECTION ("conexão de áudio para porta inexistente")
    {
        graph.connections[0].toPort = "sidechain";
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::unknownPort));
    }
    SECTION ("modulação para parâmetro inexistente")
    {
        graph.connections[1].toParam = "pitch";
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::unknownParam));
    }
    SECTION ("parâmetro fora da faixa")
    {
        graph.nodes[1].params["level"] = 1.5f;
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::paramOutOfRange));
    }
    SECTION ("ciclo de áudio")
    {
        graph.nodes.push_back ({ "fx1", "fx", { { "mix", 0.5f } } });
        graph.nodes.push_back ({ "fx2", "fx", { { "mix", 0.5f } } });
        graph.connections.push_back ({ ConnectionKind::audio, "fx1", "fx2", "in", "", 0.0f });
        graph.connections.push_back ({ ConnectionKind::audio, "fx2", "fx1", "in", "", 0.0f });
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::audioCycle));
    }
    SECTION ("nenhum node output")
    {
        graph.nodes.erase (graph.nodes.begin() + 2);
        graph.connections.erase (graph.connections.begin());
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::outputCount));
    }
    SECTION ("mais de um node output")
    {
        graph.nodes.push_back ({ "out2", "output", {} });
        CHECK (hasIssue (core::validate (graph, catalog), GraphErrorCode::outputCount));
    }
}

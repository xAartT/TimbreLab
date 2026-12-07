#include <catch2/catch_test_macros.hpp>

#include "PluginProcessor.h"
#include "support/AllocationCounter.h"
#include "timbrelab/core/Architect.h"
#include "timbrelab/core/InfluenceMap.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace timbrelab;

namespace
{
    constexpr double sr = 48000.0;

    void setHost (TimbreLabProcessor& p, const juce::String& id, float value)
    {
        auto* param = p.parameterState().getParameter (id);
        REQUIRE (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    float graphParam (const core::InstrumentGraph& g, const std::string& node, const std::string& name)
    {
        for (const auto& n : g.nodes)
            if (n.id == node)
                return n.params.at (name);
        FAIL ("node ausente: " << node);
        return 0.0f;
    }

    void setGraphParam (core::InstrumentGraph& g, const std::string& node, const std::string& name, float value)
    {
        for (auto& n : g.nodes)
            if (n.id == node)
                n.params[name] = value;
    }

    /** Grafo esperado depois de aplicar as macros do estado `after` sobre `before`. */
    core::InstrumentGraph expectedGraph (const core::PresetState& before, const core::CharacteristicValues& macros)
    {
        const auto dna = core::applyInfluence (before.dnaBase, before.macrosAtGeneration, macros, core::defaultInfluenceMap());
        return core::applyArchitect (before.graph, dna);
    }

    void prepare (TimbreLabProcessor& p, int blockSize)
    {
        p.setRateAndBufferSizeDetails (sr, blockSize);
        p.prepareToPlay (sr, blockSize);
    }
}

TEST_CASE ("mudar uma característica no host recalcula o grafo do estado pelo Influence Map e pelo Architect")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    const auto before = p.currentState();

    setHost (p, "brightness", 0.9f);
    p.applyMacroChanges();

    auto macros = before.macros;
    macros[core::index (core::Characteristic::brightness)] = 0.9f;

    const auto& after = p.currentState();
    CHECK (after.macros == macros);
    CHECK (after.graph == expectedGraph (before, macros));
    CHECK (after.macrosAtGeneration == before.macrosAtGeneration);
    CHECK (after.dnaBase == before.dnaBase);
}

TEST_CASE ("override prevalece sobre o valor recalculado pela característica")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    REQUIRE (p.setParameterOverride ("filter", "cutoff", 500.0f));
    const float cutoffBefore = graphParam (p.currentState().graph, "filter", "cutoff");

    setHost (p, "brightness", 0.9f);
    p.applyMacroChanges();

    CHECK (graphParam (p.currentState().graph, "filter", "cutoff") != cutoffBefore);
    CHECK (graphParam (p.playedGraph(), "filter", "cutoff") == 500.0f);
}

TEST_CASE ("sem mudança de característica o grafo do estado não muda, nem com mudança só do master")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    const auto initial = p.currentState().graph;

    p.applyMacroChanges();
    CHECK (p.currentState().graph == initial);

    setHost (p, "brightness", 0.7f);
    p.applyMacroChanges();
    const auto changed = p.currentState().graph;
    p.applyMacroChanges();
    CHECK (p.currentState().graph == changed);

    setHost (p, "master", -12.0f);
    p.applyMacroChanges();
    CHECK (p.currentState().graph == changed);
}

TEST_CASE ("restaurar o estado mantém o grafo salvo até uma característica mudar")
{
    juce::ScopedJuceInitialiser_GUI juce;

    auto saved = core::initialState();
    setGraphParam (saved.graph, "filter", "cutoff", 1234.0f);
    const auto json = core::serializePreset (saved);

    TimbreLabProcessor p;
    p.setStateInformation (json.data(), static_cast<int> (json.size()));
    REQUIRE (p.lastStateError().isEmpty());

    p.applyMacroChanges();
    CHECK (graphParam (p.currentState().graph, "filter", "cutoff") == 1234.0f);

    setHost (p, "brightness", 0.8f);
    p.applyMacroChanges();
    auto macros = saved.macros;
    macros[core::index (core::Characteristic::brightness)] = 0.8f;
    CHECK (p.currentState().graph == expectedGraph (saved, macros));
    CHECK (graphParam (p.currentState().graph, "filter", "cutoff") != 1234.0f);
}

TEST_CASE ("salvar o estado logo após mudar uma característica no host salva o grafo recalculado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    const auto before = p.currentState();

    setHost (p, "decay", 0.2f);

    juce::MemoryBlock data;
    p.getStateInformation (data);

    auto loaded = core::initialState();
    const auto report = core::loadPreset (std::string_view (static_cast<const char*> (data.getData()), data.getSize()),
                                          core::mvpNodeCatalog(), loaded);
    REQUIRE (report.ok());

    auto macros = before.macros;
    macros[core::index (core::Characteristic::decay)] = 0.2f;
    CHECK (loaded.graph == expectedGraph (before, macros));
}

TEST_CASE ("mover uma característica com nota segurada muda o som sem silenciar a voz")
{
    juce::ScopedJuceInitialiser_GUI juce;
    constexpr int window = 240; // 5 ms
    TimbreLabProcessor p;
    prepare (p, window);

    setHost (p, "brightness", 0.1f);
    p.applyMacroChanges();

    juce::AudioBuffer<float> buffer (2, window);
    std::vector<double> levels;
    const auto renderWindow = [&] (juce::MidiBuffer midi) {
        buffer.clear();
        p.processBlock (buffer, midi);
        levels.push_back (buffer.getRMSLevel (0, 0, window));
    };

    juce::MidiBuffer on;
    on.addEvent (juce::MidiMessage::noteOn (1, 57, static_cast<juce::uint8> (100)), 0);
    renderWindow (on);
    for (int i = 1; i < 100; ++i) // 0,5 s
        renderWindow ({});

    double before = 0.0;
    for (std::size_t i = levels.size() - 10; i < levels.size(); ++i) // 50 ms antes
        before += levels[i] * levels[i];
    before = std::sqrt (before / 10.0);
    REQUIRE (before > 0.0);
    const auto checkFrom = levels.size() - 10;

    const auto graphBefore = p.currentState().graph;
    setHost (p, "brightness", 0.9f);
    p.applyMacroChanges();
    REQUIRE (p.currentState().graph != graphBefore);

    for (int i = 0; i < 20; ++i) // 100 ms depois
        renderWindow ({});

    for (std::size_t i = checkFrom; i < levels.size(); ++i)
    {
        INFO ("janela " << i << ": " << levels[i] << " (antes: " << before << ")");
        CHECK (levels[i] >= 0.25 * before);
    }
}

TEST_CASE ("características mudando entre blocos não fazem o processBlock alocar nem mudar o grafo")
{
    juce::ScopedJuceInitialiser_GUI juce;
    constexpr int blockSize = 256;
    TimbreLabProcessor p;
    prepare (p, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, static_cast<juce::uint8> (100)), 0);
    p.processBlock (buffer, midi); // aquece
    midi.clear();

    const auto graphBefore = p.currentState().graph;
    std::size_t allocations = 0;
    for (int block = 0; block < 50; ++block)
    {
        setHost (p, "brightness", static_cast<float> (block % 10) / 10.0f);
        setHost (p, "movement", static_cast<float> ((block + 5) % 10) / 10.0f);
        test::ScopedAllocationCounter counter;
        p.processBlock (buffer, midi);
        allocations += counter.count();
    }

    CHECK (allocations == 0);
    CHECK (p.currentState().graph == graphBefore);

    p.applyMacroChanges();
    CHECK (p.currentState().graph != graphBefore);
}

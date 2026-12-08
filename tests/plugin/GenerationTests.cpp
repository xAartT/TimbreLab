#include <catch2/catch_test_macros.hpp>

#include "PluginProcessor.h"
#include "timbrelab/core/Generation.h"

#include <cmath>
#include <string>
#include <vector>

using namespace timbrelab;
using core::Dimension;
using core::GenerationMode;

namespace
{
    constexpr double sr = 48000.0;

    void setHost (TimbreLabProcessor& p, const juce::String& id, float value)
    {
        auto* param = p.parameterState().getParameter (id);
        REQUIRE (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    struct HostValue
    {
        std::string id;
        float value;
        bool operator== (const HostValue&) const = default;
    };

    std::vector<HostValue> hostValues (juce::AudioProcessor& p)
    {
        std::vector<HostValue> values;
        for (auto* param : p.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param);
            REQUIRE (ranged != nullptr);
            values.push_back ({ ranged->getParameterID().toStdString(), ranged->getValue() });
        }
        return values;
    }

    bool sameFieldsIn (Dimension d, const core::TimbreDna& a, const core::TimbreDna& b)
    {
        for (const auto& info : core::dnaFieldCatalog())
            if (info.dimension == d && a[info.field] != b[info.field])
                return false;
        return true;
    }
}

TEST_CASE ("gerar com seed e modo aplica a geração ao estado com as características do host")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    REQUIRE (p.setParameterOverride ("filter", "cutoff", 700.0f));
    setHost (p, "brightness", 0.8f);
    setHost (p, "decay", 0.3f);

    auto before = p.currentState();
    before.macros[core::index (core::Characteristic::brightness)] = 0.8f;
    before.macros[core::index (core::Characteristic::decay)] = 0.3f;
    const auto host = hostValues (p);

    p.generate (1234, GenerationMode::guided);

    CHECK (p.currentState() == core::applyGeneration (before, 1234, GenerationMode::guided));
    CHECK (hostValues (p) == host);
}

TEST_CASE ("gerar com nota segurada troca o instrumento com fade")
{
    juce::ScopedJuceInitialiser_GUI juce;
    constexpr int window = 240; // 5 ms
    TimbreLabProcessor p;
    p.setRateAndBufferSizeDetails (sr, window);
    p.prepareToPlay (sr, window);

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
    for (std::size_t i = levels.size() - 10; i < levels.size(); ++i)
        before += levels[i] * levels[i];
    before = std::sqrt (before / 10.0);
    REQUIRE (before > 0.0);

    p.generate (5, GenerationMode::free);
    const auto first = levels.size();
    for (int i = 0; i < 12; ++i) // 60 ms
        renderWindow ({});

    double after = 0.0;
    for (std::size_t i = first + 8; i < first + 12; ++i) // 40 a 60 ms
        after += levels[i] * levels[i];
    after = std::sqrt (after / 4.0);

    INFO ("RMS antes: " << before << "; 40–60 ms depois: " << after);
    CHECK (after < 0.01 * before);
}

TEST_CASE ("gerar com seed nova usa seeds diferentes e devolve a seed do estado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;

    const auto first = p.generateWithNewSeed (GenerationMode::free);
    CHECK (p.currentState().seed == first);
    const auto second = p.generateWithNewSeed (GenerationMode::guided);
    CHECK (p.currentState().seed == second);
    CHECK (p.currentState().mode == GenerationMode::guided);
    CHECK (first != second);
}

TEST_CASE ("locks ficam no estado, não mudam o som, sobrevivem ao estado salvo e valem na próxima geração")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    p.generate (10, GenerationMode::free);
    const auto graph = p.currentState().graph;

    p.setLock (Dimension::noise, true);
    p.setLock (Dimension::ensemble, true);
    p.setLock (Dimension::ensemble, false);
    CHECK (p.currentState().locks == std::set<Dimension> { Dimension::noise });
    CHECK (p.currentState().graph == graph);

    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    TimbreLabProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    CHECK (restored.currentState().locks == std::set<Dimension> { Dimension::noise });

    const auto dnaBefore = restored.currentState().dnaBase;
    restored.generate (11, GenerationMode::free);
    CHECK (sameFieldsIn (Dimension::noise, restored.currentState().dnaBase, dnaBefore));
    CHECK_FALSE (sameFieldsIn (Dimension::harmonic, restored.currentState().dnaBase, dnaBefore));
}

TEST_CASE ("gerar em Guided com família grava a família, que sobrevive ao estado salvo; em Free fica sem família")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    setHost (p, "warmth", 0.7f);
    auto before = p.currentState();
    before.macros[core::index (core::Characteristic::warmth)] = 0.7f;

    p.generate (77, GenerationMode::guided, core::Family::textures);
    CHECK (p.currentState() == core::applyGeneration (before, 77, GenerationMode::guided, core::Family::textures));
    CHECK (p.currentState().family == core::Family::textures);

    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    TimbreLabProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    CHECK (restored.currentState().family == core::Family::textures);

    p.generate (78, GenerationMode::free, core::Family::pad);
    CHECK_FALSE (p.currentState().family.has_value());
}

TEST_CASE ("gerar com seed nova em Guided com família grava a família")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor p;
    const auto seed = p.generateWithNewSeed (GenerationMode::guided, core::Family::lead);
    CHECK (p.currentState().seed == seed);
    CHECK (p.currentState().family == core::Family::lead);
    CHECK (p.currentState().mode == GenerationMode::guided);
}

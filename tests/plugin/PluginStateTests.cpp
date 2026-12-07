#include <catch2/catch_test_macros.hpp>

#include "PluginProcessor.h"
#include "support/ExpectedMacros.h"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

using namespace timbrelab;

namespace
{
    struct HostParam
    {
        std::string id;
        float minValue;
        float maxValue;
        float defaultValue;

        bool operator== (const HostParam&) const = default;
    };

    std::vector<HostParam> hostParams (juce::AudioProcessor& processor)
    {
        std::vector<HostParam> result;
        for (auto* p : processor.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
            REQUIRE (ranged != nullptr);
            const auto& range = ranged->getNormalisableRange();
            result.push_back ({ ranged->getParameterID().toStdString(),
                                range.start,
                                range.end,
                                ranged->convertFrom0to1 (ranged->getDefaultValue()) });
        }
        return result;
    }

    void restore (juce::AudioProcessor& processor, const juce::MemoryBlock& block)
    {
        processor.setStateInformation (block.getData(), static_cast<int> (block.getSize()));
    }
}

TEST_CASE ("host vê as 9 macros, e a lista não muda ao restaurar um estado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;

    const auto initial = hostParams (processor);

    REQUIRE (initial.size() == test::kExpectedMacros.size());
    for (std::size_t i = 0; i < initial.size(); ++i)
    {
        const auto& expected = test::kExpectedMacros[i];
        INFO ("posição " << i << ", esperado " << expected.id);
        CHECK (initial[i].id == expected.id);
        CHECK (initial[i].minValue == expected.minValue);
        CHECK (initial[i].maxValue == expected.maxValue);
        CHECK (initial[i].defaultValue == expected.defaultValue);
    }

    juce::MemoryBlock state;
    processor.getStateInformation (state);
    restore (processor, state);

    CHECK (hostParams (processor) == initial);
}

TEST_CASE ("estado inválido vindo do DAW deixa o plugin no estado inicial e registra o erro")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;

    // Primeiro, leva o plugin a um estado diferente do inicial.
    juce::MemoryBlock saved;
    processor.getStateInformation (saved);
    auto json = nlohmann::json::parse (saved.toString().toStdString());
    json["seed"] = "0x000000000000002a";
    const auto modified = json.dump();
    restore (processor, juce::MemoryBlock (modified.data(), modified.size()));
    REQUIRE (processor.currentState().seed == 0x2a);

    const std::string garbage = "isto não é um preset";
    restore (processor, juce::MemoryBlock (garbage.data(), garbage.size()));

    CHECK (processor.currentState() == core::initialState());
    CHECK (processor.lastStateError().isNotEmpty());
}

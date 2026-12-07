#include <catch2/catch_test_macros.hpp>

#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>

using namespace timbrelab;

namespace
{
    constexpr double sr = 48000.0;
    constexpr int blockSize = 512;

    /** Renderiza blocos e devolve o RMS do canal esquerdo. */
    double renderRms (TimbreLabProcessor& p, int blocks, juce::MidiBuffer firstBlockMidi = {})
    {
        juce::AudioBuffer<float> buffer (2, blockSize);
        double sum = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            juce::MidiBuffer midi;
            if (b == 0)
                midi = firstBlockMidi;
            p.processBlock (buffer, midi);
            for (int i = 0; i < blockSize; ++i)
                sum += static_cast<double> (buffer.getSample (0, i)) * buffer.getSample (0, i);
        }
        return std::sqrt (sum / (blocks * blockSize));
    }

    void prepare (TimbreLabProcessor& p)
    {
        p.setRateAndBufferSizeDetails (sr, blockSize);
        p.prepareToPlay (sr, blockSize);
    }

    juce::MidiBuffer noteOn (int note)
    {
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, note, static_cast<juce::uint8> (100)), 0);
        return midi;
    }

    bool hasOverride (const TimbreLabProcessor& p, const std::string& node, const std::string& param)
    {
        const auto& o = p.currentState().overrides;
        return std::any_of (o.begin(), o.end(), [&] (const auto& x) { return x.node == node && x.param == param; });
    }
}

TEST_CASE ("nota do teclado na tela ou do MIDI do host gera áudio")
{
    juce::ScopedJuceInitialiser_GUI juce;

    SECTION ("teclado na tela")
    {
        TimbreLabProcessor p;
        prepare (p);
        p.keyboardState().noteOn (1, 60, 0.8f);
        CHECK (renderRms (p, 20) > 0.0);
    }
    SECTION ("MIDI do host")
    {
        TimbreLabProcessor p;
        prepare (p);
        CHECK (renderRms (p, 20, noteOn (60)) > 0.0);
    }
}

TEST_CASE ("override de parâmetro pelo processor altera o som, persiste no estado e pode ser removido")
{
    juce::ScopedJuceInitialiser_GUI juce;

    TimbreLabProcessor reference;
    prepare (reference);
    const double referenceRms = renderRms (reference, 40, noteOn (60));

    TimbreLabProcessor edited;
    prepare (edited);
    REQUIRE (edited.setParameterOverride ("oscA", "level", 0.1f));
    REQUIRE (edited.setParameterOverride ("oscB", "level", 0.1f));
    CHECK (hasOverride (edited, "oscA", "level"));
    CHECK (renderRms (edited, 40, noteOn (60)) < 0.5 * referenceRms);

    // Sobrevive a salvar/restaurar.
    juce::MemoryBlock saved;
    edited.getStateInformation (saved);
    TimbreLabProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    CHECK (hasOverride (restored, "oscA", "level"));

    // Remoção.
    REQUIRE (edited.resetParameterOverride ("oscA", "level"));
    CHECK_FALSE (hasOverride (edited, "oscA", "level"));

    // Node ou parâmetro inexistente.
    const auto before = edited.currentState();
    CHECK_FALSE (edited.setParameterOverride ("ghost", "level", 0.5f));
    CHECK_FALSE (edited.setParameterOverride ("oscA", "pitch", 0.5f));
    CHECK_FALSE (edited.resetParameterOverride ("ghost", "level"));
    CHECK (edited.currentState() == before);
}

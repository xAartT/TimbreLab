#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "support/AllocationCounter.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace timbrelab;

namespace
{
    constexpr double sr = 48000.0;

    void prepare (TimbreLabProcessor& p, int blockSize)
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

    template <typename T>
    T* findComponent (juce::Component& c, const juce::String& id)
    {
        if (auto* typed = dynamic_cast<T*> (&c); typed != nullptr && c.getComponentID() == id)
            return typed;
        for (auto* child : c.getChildren())
            if (auto* found = findComponent<T> (*child, id))
                return found;
        return nullptr;
    }

    std::size_t nearestBin (double frequency)
    {
        const auto f = dsp::displayFrequencies();
        std::size_t best = 0;
        for (std::size_t i = 1; i < f.size(); ++i)
            if (std::abs (std::log (f[i] / frequency)) < std::abs (std::log (f[best] / frequency)))
                best = i;
        return best;
    }

    /** Processa `seconds` de áudio em blocos; a primeira chamada pode levar MIDI. */
    void run (TimbreLabProcessor& p, double seconds, int blockSize, juce::MidiBuffer first = {})
    {
        juce::AudioBuffer<float> buffer (2, blockSize);
        const int blocks = static_cast<int> (seconds * sr / blockSize);
        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            juce::MidiBuffer midi;
            if (b == 0)
                midi = first;
            p.processBlock (buffer, midi);
        }
    }
}

TEST_CASE ("processBlock envia o meio da saída estéreo, ou o canal mono, para a análise")
{
    juce::ScopedJuceInitialiser_GUI juce;
    constexpr int blockSize = 512;

    SECTION ("estéreo")
    {
        TimbreLabProcessor p;
        prepare (p, blockSize);
        juce::AudioBuffer<float> buffer (2, blockSize);
        auto midi = noteOn (60);
        p.processBlock (buffer, midi);
        juce::MidiBuffer none;
        buffer.clear();
        p.processBlock (buffer, none);

        std::vector<float> pulled (4 * blockSize);
        const int n = p.analysisSamples().pop (pulled.data(), static_cast<int> (pulled.size()));
        REQUIRE (n == 2 * blockSize);
        for (int i = 0; i < blockSize; ++i)
            CHECK (pulled[static_cast<std::size_t> (blockSize + i)] == 0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i)));
    }
    SECTION ("mono")
    {
        TimbreLabProcessor p;
        prepare (p, blockSize);
        juce::AudioBuffer<float> buffer (1, blockSize);
        auto midi = noteOn (60);
        p.processBlock (buffer, midi);

        std::vector<float> pulled (2 * blockSize);
        const int n = p.analysisSamples().pop (pulled.data(), static_cast<int> (pulled.size()));
        REQUIRE (n == blockSize);
        for (int i = 0; i < blockSize; ++i)
            CHECK (pulled[static_cast<std::size_t> (i)] == buffer.getSample (0, i));
    }
}

TEST_CASE ("com a FIFO da análise cheia o processBlock não aloca e o áudio não muda")
{
    juce::ScopedJuceInitialiser_GUI juce;
    constexpr int blockSize = 256;
    TimbreLabProcessor p, reference;
    prepare (p, blockSize);
    prepare (reference, blockSize);

    juce::AudioBuffer<float> a (2, blockSize), b (2, blockSize);
    std::size_t allocations = 0;
    bool same = true;
    const int blocks = static_cast<int> (10.0 * sr / blockSize);
    for (int block = 0; block < blocks; ++block)
    {
        a.clear();
        b.clear();
        auto midiA = block == 0 ? noteOn (57) : juce::MidiBuffer {};
        auto midiB = midiA;
        {
            test::ScopedAllocationCounter counter;
            p.processBlock (a, midiA);
            allocations += counter.count();
        }
        reference.processBlock (b, midiB);
        // O processor de referência tem a FIFO esvaziada a cada bloco: análise sempre com espaço.
        std::vector<float> sink (blockSize);
        reference.analysisSamples().pop (sink.data(), blockSize);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < blockSize; ++i)
                same = same && a.getSample (ch, i) == b.getSample (ch, i);
    }
    CHECK (allocations == 0);
    CHECK (same);
}

TEST_CASE ("editor mostra o espectro no centro e o botão Técnico alterna com o painel técnico")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    auto* spectrum = findComponent<juce::Component> (editor, "spectrum");
    auto* technical = findComponent<juce::Button> (editor, "technical");
    REQUIRE (spectrum != nullptr);
    REQUIRE (technical != nullptr);
    const auto controls = editor.parameterControls();
    REQUIRE_FALSE (controls.empty());
    const auto before = processor.currentState();

    CHECK (spectrum->isVisible());
    CHECK_FALSE (controls.front().slider->isShowing());

    technical->setToggleState (true, juce::sendNotificationSync);
    CHECK_FALSE (spectrum->isVisible());
    editor.setVisible (true);
    CHECK (controls.front().slider->isVisible());
    CHECK (controls.front().slider->getParentComponent()->isVisible());

    technical->setToggleState (false, juce::sendNotificationSync);
    CHECK (spectrum->isVisible());
    CHECK (processor.currentState() == before);
}

TEST_CASE ("espectro ao vivo mostra o pico na frequência da nota")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    prepare (processor, 480);
    REQUIRE (processor.setParameterOverride ("oscA", "wave", 3.0f));
    REQUIRE (processor.setParameterOverride ("oscB", "level", 0.0f));
    REQUIRE (processor.setParameterOverride ("fmCarrier", "level", 0.0f));
    REQUIRE (processor.setParameterOverride ("noise", "level", 0.0f));
    TimbreLabEditor editor (processor);

    run (processor, 0.2, 480, noteOn (57));
    editor.refreshSpectrum();

    const auto& levels = editor.spectrumLevels();
    const auto peak = static_cast<long> (std::max_element (levels.begin(), levels.end()) - levels.begin());
    INFO ("pico no bin " << peak << " (" << dsp::displayFrequencies()[static_cast<std::size_t> (peak)] << " Hz)");
    CHECK (std::abs (peak - static_cast<long> (nearestBin (220.0))) <= 1);
}

TEST_CASE ("cada atualização do espectro acrescenta ao espectrograma a curva exibida, até 120 colunas")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    prepare (processor, 1600);
    TimbreLabEditor editor (processor);

    run (processor, 1600.0 / sr, 1600, noteOn (60));
    for (int i = 0; i < 125; ++i)
    {
        run (processor, 1600.0 / sr, 1600);
        editor.refreshSpectrum();
        CHECK (editor.spectrogram().size() == std::min (i + 1, 120));
        CHECK (editor.spectrogram().column (editor.spectrogram().size() - 1) == editor.spectrumLevels());
    }
}

TEST_CASE ("sem áudio novo o espectro cai até o piso respeitando 60 dB por segundo")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    prepare (processor, 480);
    TimbreLabEditor editor (processor);

    run (processor, 0.2, 480, noteOn (57));
    editor.refreshSpectrum();
    auto previous = editor.spectrumLevels();
    const float start = *std::max_element (previous.begin(), previous.end());
    REQUIRE (start > dsp::kFloorDb + 30.0f);

    for (int i = 0; i < 60; ++i) // 2 s sem processar áudio
    {
        editor.refreshSpectrum();
        const auto& now = editor.spectrumLevels();
        for (std::size_t b = 0; b < now.size(); ++b)
            CHECK (now[b] >= std::max (dsp::kFloorDb, previous[b] - 2.0f) - 1e-4f);
        previous = now;
    }
    for (const auto v : editor.spectrumLevels())
        CHECK (v == dsp::kFloorDb);
}

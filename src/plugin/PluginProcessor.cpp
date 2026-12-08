#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

#include "timbrelab/core/Architect.h"
#include "timbrelab/core/Generation.h"
#include "timbrelab/core/Graph.h"
#include "timbrelab/core/InfluenceMap.h"
#include "timbrelab/core/Macros.h"

namespace timbrelab
{
    namespace
    {
        // Versão do ID dos parâmetros no VST3; só muda se o significado de um ID mudar.
        constexpr int kParameterVersion = 1;

        juce::String toJuce (std::string_view text)
        {
            return juce::String::fromUTF8 (text.data(), static_cast<int> (text.size()));
        }
    }

    TimbreLabProcessor::TimbreLabProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          parameters (*this, nullptr, "TimbreLab", createParameterLayout()),
          state (core::initialState())
    {
        appliedMacros = state.macros;
        engine.loadInstrument (playedGraph(), state.polyphony);
        startTimerHz (30);
    }

    TimbreLabProcessor::~TimbreLabProcessor()
    {
        stopTimer();
    }

    juce::AudioProcessorValueTreeState::ParameterLayout TimbreLabProcessor::createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (const auto& macro : core::macroCatalog())
        {
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { toJuce (macro.id), kParameterVersion },
                toJuce (macro.name),
                juce::NormalisableRange<float> (macro.minValue, macro.maxValue),
                macro.defaultValue));
        }
        return layout;
    }

    void TimbreLabProcessor::pullMacrosFromParameters()
    {
        const auto macros = core::macroCatalog();
        for (std::size_t i = 0; i < macros.size(); ++i)
        {
            const float value = parameters.getRawParameterValue (toJuce (macros[i].id))->load();
            if (i < core::kNumCharacteristics)
                state.macros[i] = value;
            else
                state.masterDb = value;
        }
    }

    void TimbreLabProcessor::pushMacrosToParameters()
    {
        const auto macros = core::macroCatalog();
        for (std::size_t i = 0; i < macros.size(); ++i)
        {
            auto* param = parameters.getParameter (toJuce (macros[i].id));
            const float value = i < core::kNumCharacteristics ? state.macros[i] : state.masterDb;
            param->setValueNotifyingHost (param->convertTo0to1 (value));
        }
    }

    void TimbreLabProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        engine.prepare (sampleRate, samplesPerBlock);
        scratch.assign (static_cast<std::size_t> (juce::jmax (1, samplesPerBlock)), 0.0f);
        keyboard.reset();
    }

    void TimbreLabProcessor::releaseResources() {}

    bool TimbreLabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
    }

    void TimbreLabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();

        // Teclado na tela entra no mesmo caminho do MIDI do host.
        keyboard.processNextMidiBuffer (midi, 0, numSamples, true);

        std::size_t count = 0;
        for (const auto metadata : midi)
        {
            if (count == events.size())
                break;
            const auto message = metadata.getMessage();
            if (message.isNoteOn())
                events[count++] = { dsp::NoteEvent::Type::noteOn, metadata.samplePosition, message.getNoteNumber(), message.getVelocity() };
            else if (message.isNoteOff())
                events[count++] = { dsp::NoteEvent::Type::noteOff, metadata.samplePosition, message.getNoteNumber(), 0 };
        }

        engine.setMasterDb (parameters.getRawParameterValue ("master")->load());

        buffer.clear();
        if (numSamples == 0 || buffer.getNumChannels() == 0)
            return;

        float* left = buffer.getWritePointer (0);

        if (buffer.getNumChannels() > 1)
        {
            const float* right = buffer.getWritePointer (1);
            engine.process (left, buffer.getWritePointer (1), numSamples, std::span (events.data(), count));

            // Análise: meio (L + R)/2, em pedaços do buffer pré-alocado.
            const int chunk = static_cast<int> (analysisScratch.size());
            for (int start = 0; start < numSamples; start += chunk)
            {
                const int length = std::min (chunk, numSamples - start);
                for (int i = 0; i < length; ++i)
                    analysisScratch[static_cast<std::size_t> (i)] = 0.5f * (left[start + i] + right[start + i]);
                analysisFifo.push (analysisScratch.data(), length);
            }
            return;
        }

        // Saída mono: o canal direito vai para o buffer de rascunho, em pedaços do tamanho preparado.
        if (scratch.empty())
            return;
        const int chunk = static_cast<int> (scratch.size());
        std::size_t first = 0;
        for (int start = 0; start < numSamples; start += chunk)
        {
            const int length = std::min (chunk, numSamples - start);
            std::size_t last = first;
            while (last < count && events[last].sampleOffset < start + length)
                events[last++].sampleOffset -= start;
            engine.process (left + start, scratch.data(), length, std::span (events.data() + first, last - first));
            first = last;
        }
        analysisFifo.push (left, numSamples);
    }

    juce::AudioProcessorEditor* TimbreLabProcessor::createEditor()
    {
        return new TimbreLabEditor (*this);
    }

    bool TimbreLabProcessor::hasEditor() const { return true; }

    const juce::String TimbreLabProcessor::getName() const { return JucePlugin_Name; }
    bool TimbreLabProcessor::acceptsMidi() const { return true; }
    bool TimbreLabProcessor::producesMidi() const { return false; }
    bool TimbreLabProcessor::isMidiEffect() const { return false; }
    double TimbreLabProcessor::getTailLengthSeconds() const { return 0.0; }

    int TimbreLabProcessor::getNumPrograms() { return 1; }
    int TimbreLabProcessor::getCurrentProgram() { return 0; }
    void TimbreLabProcessor::setCurrentProgram (int) {}
    const juce::String TimbreLabProcessor::getProgramName (int) { return {}; }
    void TimbreLabProcessor::changeProgramName (int, const juce::String&) {}

    void TimbreLabProcessor::getStateInformation (juce::MemoryBlock& destData)
    {
        applyMacroChanges();
        pullMacrosFromParameters();
        const auto json = core::serializePreset (state);
        destData.replaceAll (json.data(), json.size());
    }

    void TimbreLabProcessor::setStateInformation (const void* data, int sizeInBytes)
    {
        const std::string_view json (static_cast<const char*> (data), static_cast<std::size_t> (juce::jmax (0, sizeInBytes)));
        const auto report = core::loadPreset (json, core::mvpNodeCatalog(), state);

        if (report.ok())
        {
            lastError.clear();
        }
        else
        {
            // Sem diálogo: o host pode restaurar o estado sem interface. Volta ao estado inicial e registra.
            state = core::initialState();
            lastError = toJuce (report.error->message);
            juce::Logger::writeToLog ("Timbre Lab: estado do DAW inválido, usando o estado inicial: " + lastError);
        }

        for (const auto& warning : report.warnings)
            juce::Logger::writeToLog ("Timbre Lab: " + toJuce (warning));

        pushMacrosToParameters();
        appliedMacros = state.macros;
        engine.loadInstrument (playedGraph(), state.polyphony);
    }

    const core::PresetState& TimbreLabProcessor::currentState() const
    {
        return state;
    }

    juce::String TimbreLabProcessor::lastStateError() const
    {
        return lastError;
    }

    core::InstrumentGraph TimbreLabProcessor::playedGraph() const
    {
        core::OverrideSet overrides;
        for (const auto& o : state.overrides)
            overrides.set (o.node, o.param, o.value);
        return core::applyOverrides (state.graph, overrides);
    }

    bool TimbreLabProcessor::hasGraphParameter (const std::string& node, const std::string& param) const
    {
        for (const auto& n : state.graph.nodes)
        {
            if (n.id != node)
                continue;
            const auto* spec = core::mvpNodeCatalog().find (n.type);
            return spec != nullptr
                && std::any_of (spec->params.begin(), spec->params.end(), [&] (const auto& p) { return p.name == param; });
        }
        return false;
    }

    bool TimbreLabProcessor::setParameterOverride (const std::string& node, const std::string& param, float value)
    {
        if (! hasGraphParameter (node, param))
            return false;

        auto& overrides = state.overrides;
        const auto it = std::find_if (overrides.begin(), overrides.end(),
                                      [&] (const auto& o) { return o.node == node && o.param == param; });
        if (it != overrides.end())
            it->value = value;
        else
            overrides.push_back ({ node, param, value });

        engine.updateParameters (playedGraph());
        return true;
    }

    bool TimbreLabProcessor::resetParameterOverride (const std::string& node, const std::string& param)
    {
        if (! hasGraphParameter (node, param))
            return false;

        std::erase_if (state.overrides, [&] (const auto& o) { return o.node == node && o.param == param; });
        engine.updateParameters (playedGraph());
        return true;
    }

    core::CharacteristicValues TimbreLabProcessor::hostCharacteristics() const
    {
        core::CharacteristicValues values {};
        const auto macros = core::macroCatalog();
        for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
            values[i] = parameters.getRawParameterValue (toJuce (macros[i].id))->load();
        return values;
    }

    void TimbreLabProcessor::applyMacroChanges()
    {
        const auto values = hostCharacteristics();
        if (values == appliedMacros)
            return;

        state.macros = values;
        const auto dna = core::applyInfluence (state.dnaBase, state.macrosAtGeneration, state.macros, core::defaultInfluenceMap());
        state.graph = core::applyArchitect (state.graph, dna);
        appliedMacros = values;
        engine.updateParameters (playedGraph());
    }

    void TimbreLabProcessor::generate (std::uint64_t seed, core::GenerationMode mode)
    {
        generate (seed, mode, std::nullopt);
    }

    std::uint64_t TimbreLabProcessor::generateWithNewSeed (core::GenerationMode mode)
    {
        return generateWithNewSeed (mode, std::nullopt);
    }

    void TimbreLabProcessor::generate (std::uint64_t seed, core::GenerationMode mode, std::optional<core::Family> family)
    {
        state.macros = hostCharacteristics();
        state = core::applyGeneration (state, seed, mode, family);
        appliedMacros = state.macros;
        engine.loadInstrument (playedGraph(), state.polyphony);
    }

    std::uint64_t TimbreLabProcessor::generateWithNewSeed (core::GenerationMode mode, std::optional<core::Family> family)
    {
        const auto seed = static_cast<std::uint64_t> (juce::Random::getSystemRandom().nextInt64());
        generate (seed, mode, family);
        return seed;
    }

    double TimbreLabProcessor::analysisSampleRate() const
    {
        const double rate = getSampleRate();
        return rate > 0.0 ? rate : 48000.0;
    }

    void TimbreLabProcessor::setLock (core::Dimension dimension, bool locked)
    {
        if (locked)
            state.locks.insert (dimension);
        else
            state.locks.erase (dimension);
    }

    void TimbreLabProcessor::timerCallback()
    {
        applyMacroChanges();
    }

    juce::MidiKeyboardState& TimbreLabProcessor::keyboardState()
    {
        return keyboard;
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new timbrelab::TimbreLabProcessor();
}

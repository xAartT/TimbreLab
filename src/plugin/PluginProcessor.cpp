#include "PluginProcessor.h"

#include "timbrelab/core/Graph.h"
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

    void TimbreLabProcessor::prepareToPlay (double, int) {}
    void TimbreLabProcessor::releaseResources() {}

    bool TimbreLabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto& out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
    }

    void TimbreLabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
    {
        juce::ScopedNoDenormals noDenormals;
        buffer.clear();
    }

    juce::AudioProcessorEditor* TimbreLabProcessor::createEditor()
    {
        return new juce::GenericAudioProcessorEditor (*this);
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
    }

    const core::PresetState& TimbreLabProcessor::currentState() const
    {
        return state;
    }

    juce::String TimbreLabProcessor::lastStateError() const
    {
        return lastError;
    }

    bool TimbreLabProcessor::setParameterOverride (const std::string&, const std::string&, float)
    {
        throw std::logic_error ("não implementado");
    }

    bool TimbreLabProcessor::resetParameterOverride (const std::string&, const std::string&)
    {
        throw std::logic_error ("não implementado");
    }

    juce::MidiKeyboardState& TimbreLabProcessor::keyboardState()
    {
        throw std::logic_error ("não implementado");
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new timbrelab::TimbreLabProcessor();
}

#include "PluginProcessor.h"

namespace timbrelab
{
    TimbreLabProcessor::TimbreLabProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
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

    void TimbreLabProcessor::getStateInformation (juce::MemoryBlock&) {}
    void TimbreLabProcessor::setStateInformation (const void*, int) {}

    const core::PresetState& TimbreLabProcessor::currentState() const
    {
        throw std::logic_error ("não implementado");
    }

    juce::String TimbreLabProcessor::lastStateError() const
    {
        throw std::logic_error ("não implementado");
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new timbrelab::TimbreLabProcessor();
}

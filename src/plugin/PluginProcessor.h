#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "timbrelab/core/Preset.h"

namespace timbrelab
{
    /** Fase 0: instrumento mínimo que recebe MIDI e produz silêncio. */
    class TimbreLabProcessor final : public juce::AudioProcessor
    {
    public:
        TimbreLabProcessor();

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;
        bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
        using AudioProcessor::processBlock;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override;

        const juce::String getName() const override;
        bool acceptsMidi() const override;
        bool producesMidi() const override;
        bool isMidiEffect() const override;
        double getTailLengthSeconds() const override;

        int getNumPrograms() override;
        int getCurrentProgram() override;
        void setCurrentProgram (int index) override;
        const juce::String getProgramName (int index) override;
        void changeProgramName (int index, const juce::String& newName) override;

        void getStateInformation (juce::MemoryBlock& destData) override;
        void setStateInformation (const void* data, int sizeInBytes) override;

        /** Estado completo atual do instrumento. */
        const core::PresetState& currentState() const;

        /** Último erro ao restaurar o estado do DAW (vazio se não houve). */
        juce::String lastStateError() const;

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimbreLabProcessor)
    };
}

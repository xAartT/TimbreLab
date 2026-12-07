#pragma once

#include "PluginProcessor.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <string>
#include <vector>

namespace timbrelab
{
    /** Editor minimalista preto e dourado: master, painel técnico e teclado na tela. */
    class TimbreLabEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit TimbreLabEditor (TimbreLabProcessor& processor);
        ~TimbreLabEditor() override;

        /** Controle de um parâmetro de node no painel técnico. */
        struct ParameterControl
        {
            std::string node;
            std::string param;
            juce::Slider* slider;
        };

        juce::MidiKeyboardComponent& keyboard();
        std::vector<ParameterControl> parameterControls();

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimbreLabEditor)
    };
}

#pragma once

#include "PluginProcessor.h"
#include "timbrelab/dsp/Spectrum.h"
#include "timbrelab/core/Macros.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace timbrelab
{
    /** Paleta e estilo do Timbre Lab: fundo preto, destaque dourado, minimalista. */
    class TimbreLabLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        static const juce::Colour black;
        static const juce::Colour gold;
        static const juce::Colour goldDim;
        static const juce::Colour panel;

        TimbreLabLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    };

    /** Editor minimalista preto e dourado: geração, master, características, locks, painel técnico e teclado na tela. */
    class TimbreLabEditor final : public juce::AudioProcessorEditor,
                                  private juce::Timer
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

        /** Passo de 30 Hz do espectro: retira as amostras, analisa, suaviza e acrescenta uma coluna ao espectrograma. */
        void refreshSpectrum();

        /** Curva exibida (dB por bin de exibição). */
        const dsp::SpectrumLevels& spectrumLevels() const;

        /** Histórico do espectrograma. */
        const dsp::SpectrogramHistory& spectrogram() const;

        /** Atualiza os knobs do painel técnico com o grafo do estado (ou o override). */
        void syncWithProcessor();

        void paint (juce::Graphics&) override;
        void resized() override;
        bool keyPressed (const juce::KeyPress& key) override;
        void visibilityChanged() override;

    private:
        void timerCallback() override;

        core::GenerationMode selectedMode() const;
        std::optional<core::Family> selectedFamily() const;

        /** Seletor, campo de seed e locks passam a mostrar o estado. */
        void syncGeneration();

        /** Gera com a seed digitada se válida e diferente da atual; o campo volta a mostrar a seed do estado. */
        void commitSeedField();

        void afterGeneration();

        class SpectrumView;
        class ParamSlider;
        struct NodeCard;
        class TechnicalPanel;

        TimbreLabProcessor& processor;
        TimbreLabLookAndFeel lookAndFeel;

        dsp::SpectrumAnalyzer spectrumAnalyzer;
        dsp::SpectrumSmoother spectrumSmoother;
        dsp::SpectrogramHistory spectrogramHistory;
        std::vector<float> pulledSamples = std::vector<float> (32768);
        std::unique_ptr<SpectrumView> spectrumView;
        juce::TextButton technicalButton;
        int timerTicks = 0;

        juce::Label title;
        juce::Slider master;
        juce::Label masterLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

        juce::ComboBox modeSelector;
        juce::ComboBox familySelector;
        juce::TextEditor seedField;
        juce::TextButton generateButton;
        std::array<juce::TextButton, core::kNumDimensions> lockButtons;
        std::uint64_t shownSeed = ~std::uint64_t {};
        core::GenerationMode shownMode = core::GenerationMode::free;

        std::array<juce::Slider, core::kNumCharacteristics> characteristicKnobs;
        std::array<juce::Label, core::kNumCharacteristics> characteristicLabels;
        std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, core::kNumCharacteristics> characteristicAttachments;

        std::unique_ptr<TechnicalPanel> panel;
        juce::Viewport viewport;
        juce::MidiKeyboardComponent keyboardComponent;
        int keyboardOctave = 5;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimbreLabEditor)
    };
}

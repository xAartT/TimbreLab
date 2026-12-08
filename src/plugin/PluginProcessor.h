#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "timbrelab/core/Preset.h"
#include "timbrelab/dsp/Engine.h"
#include "timbrelab/dsp/Spectrum.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace timbrelab
{
    /** Instrumento: toca o grafo do estado com polifonia, expõe as macros e guarda o estado. */
    class TimbreLabProcessor final : public juce::AudioProcessor,
                                     private juce::Timer
    {
    public:
        TimbreLabProcessor();
        ~TimbreLabProcessor() override;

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

        /** Grava um override de parâmetro de node; false se node/parâmetro não existe no grafo. */
        bool setParameterOverride (const std::string& node, const std::string& param, float value);

        /** Remove o override; false se node/parâmetro não existe no grafo. */
        bool resetParameterOverride (const std::string& node, const std::string& param);

        /** Estado do teclado na tela; notas dele entram no mesmo caminho do MIDI do host. */
        juce::MidiKeyboardState& keyboardState();

        /** Parâmetros do host (as 9 macros). */
        juce::AudioProcessorValueTreeState& parameterState() { return parameters; }

        /** Grafo tocado: grafo do estado com os overrides aplicados. */
        core::InstrumentGraph playedGraph() const;

        /**
         * Aplica ao grafo do estado e ao motor as características mudadas no host desde a última
         * aplicação (Influence Map + Architect). Thread de mensagens; também chamada por um timer.
         */
        void applyMacroChanges();

        /** Gera um instrumento com a seed e o modo dados (características lidas do host) e o carrega com fade. */
        void generate (std::uint64_t seed, core::GenerationMode mode);

        /** Gera com uma seed nova, de fonte não determinística; devolve a seed usada. */
        std::uint64_t generateWithNewSeed (core::GenerationMode mode);

        /** Como generate, com família (usada só em Guided; em Free o estado fica sem família). */
        void generate (std::uint64_t seed, core::GenerationMode mode, std::optional<core::Family> family);

        /** Como generateWithNewSeed, com família. */
        std::uint64_t generateWithNewSeed (core::GenerationMode mode, std::optional<core::Family> family);

        /** FIFO com o meio (L + R)/2 da saída, depois do master, para a análise espectral. */
        dsp::SampleFifo& analysisSamples() { return analysisFifo; }

        /** Taxa usada na análise: a de prepareToPlay, ou 48 kHz antes dele. */
        double analysisSampleRate() const;

        /** Trava ou destrava uma dimensão do DNA para as próximas gerações. */
        void setLock (core::Dimension dimension, bool locked);

    private:
        static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

        /** Copia os valores das macros do host para o estado. */
        void pullMacrosFromParameters();

        /** Aplica os valores de macro do estado aos parâmetros do host. */
        void pushMacrosToParameters();

        void timerCallback() override;

        /** Valores das características do host. */
        core::CharacteristicValues hostCharacteristics() const;

        /** Existe no grafo do estado um node com esse parâmetro? */
        bool hasGraphParameter (const std::string& node, const std::string& param) const;

        juce::AudioProcessorValueTreeState parameters;
        core::PresetState state;
        core::CharacteristicValues appliedMacros {};
        juce::String lastError;

        dsp::Engine engine;
        juce::MidiKeyboardState keyboard;
        std::array<dsp::NoteEvent, 1024> events {};
        std::vector<float> scratch;
        dsp::SampleFifo analysisFifo { 32768 };
        std::vector<float> analysisScratch = std::vector<float> (1024);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimbreLabProcessor)
    };
}

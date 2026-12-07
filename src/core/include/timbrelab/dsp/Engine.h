#pragma once

#include "timbrelab/core/Graph.h"

#include <memory>
#include <span>

namespace timbrelab::dsp
{
    /** Vozes pré-alocadas; a polifonia efetiva fica em [1, kMaxVoices]. */
    inline constexpr int kMaxVoices = 32;

    struct NoteEvent
    {
        enum class Type { noteOn, noteOff };

        Type type;
        int sampleOffset; // posição no bloco passado a process()
        int note;         // 0–127
        int velocity;     // 0–127; note on com 0 = note off
    };

    /**
     * Motor polifônico que executa o grafo do instrumento.
     *
     * Thread de áudio: process(). Demais métodos: fora da thread de áudio
     * (podem alocar); a entrega ao áudio é sem lock.
     */
    class Engine
    {
    public:
        Engine();
        ~Engine();

        Engine (const Engine&) = delete;
        Engine& operator= (const Engine&) = delete;

        /** Configura taxa e tamanho máximo de bloco; para todas as vozes. */
        void prepare (double sampleRate, int maxBlockSize);

        /** Troca de instrumento: vozes ativas fazem fade-out de 30 ms. */
        void loadInstrument (const core::InstrumentGraph& graph, int polyphony);

        /** Novos valores de parâmetro (mesma topologia), aplicados às vozes ativas com suavização. */
        void updateParameters (const core::InstrumentGraph& graph);

        /** Ganho de saída em dB, com suavização de 20 ms. */
        void setMasterDb (float db);

        /** Renderiza numSamples amostras (qualquer tamanho), aplicando os eventos nos offsets. */
        void process (float* left, float* right, int numSamples, std::span<const NoteEvent> events);

        /** Vozes soando (inclui release e fade-out). */
        int activeVoiceCount() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}

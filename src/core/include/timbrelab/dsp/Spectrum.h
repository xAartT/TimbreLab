#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <span>
#include <vector>

namespace timbrelab::dsp
{
    inline constexpr int kFftSize = 4096;
    inline constexpr int kDisplayBins = 256;
    inline constexpr float kFloorDb = -90.0f;
    inline constexpr float kCeilingDb = 6.0f;

    using SpectrumLevels = std::array<float, kDisplayBins>;

    /** Frequências centrais dos bins de exibição: 256, geométricas, de 20 Hz a 20 kHz. */
    std::span<const double> displayFrequencies();

    /** FIFO de amostras com um produtor e um consumidor, sem lock e sem alocação após a construção. */
    class SampleFifo
    {
    public:
        explicit SampleFifo (int capacity);

        /** Copia até n amostras; devolve quantas couberam (o resto é descartado). Nunca bloqueia. */
        int push (const float* samples, int n);

        /** Retira até maxN amostras; devolve quantas retirou. */
        int pop (float* destination, int maxN);

        int capacity() const noexcept;

    private:
        std::vector<float> buffer;
        std::atomic<std::uint64_t> writePosition { 0 };
        std::atomic<std::uint64_t> readPosition { 0 };
    };

    /** Espectro em dBFS nos bins de exibição: FFT de 4096 pontos com janela de Hann sobre as últimas 4096 amostras. */
    class SpectrumAnalyzer
    {
    public:
        SpectrumAnalyzer();

        void setSampleRate (double sampleRate);

        /** Acrescenta amostras à janela (guarda as últimas 4096; começa com zeros). */
        void pushSamples (const float* samples, int n);

        /** Analisa a janela atual; valores limitados a [kFloorDb, kCeilingDb]. */
        SpectrumLevels analyze();

    private:
        double rate = 48000.0;
        std::vector<float> window;
        int filled = 0;
    };

    /** Suavização de exibição: subida imediata, queda limitada a 60 dB/s. Começa no piso. */
    class SpectrumSmoother
    {
    public:
        SpectrumSmoother();

        void update (const SpectrumLevels& levels, double dtSeconds);
        const SpectrumLevels& values() const noexcept;

    private:
        SpectrumLevels current {};
    };

    /** Histórico do espectrograma: as últimas 120 colunas, da mais antiga (0) à mais nova. */
    class SpectrogramHistory
    {
    public:
        static constexpr int kColumns = 120;

        void push (const SpectrumLevels& column);
        int size() const noexcept;
        const SpectrumLevels& column (int index) const;

    private:
        std::array<SpectrumLevels, kColumns> columns {};
        int first = 0;
        int count = 0;
    };

    struct Rgb
    {
        std::uint8_t r, g, b;
        bool operator== (const Rgb&) const = default;
    };

    /** Cor da paleta espectral para a frequência (Hz). */
    Rgb spectralColour (double frequency);
}

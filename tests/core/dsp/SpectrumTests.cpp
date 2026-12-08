#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "support/AllocationCounter.h"
#include "timbrelab/dsp/Spectrum.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <thread>
#include <vector>

using namespace timbrelab;
using namespace timbrelab::dsp;

namespace
{
    std::vector<float> tones (double sampleRate, std::size_t count, std::initializer_list<std::pair<double, double>> partials)
    {
        std::vector<float> x (count, 0.0f);
        for (std::size_t n = 0; n < count; ++n)
        {
            double v = 0.0;
            for (const auto& [frequency, amplitude] : partials)
                v += amplitude * std::sin (2.0 * std::numbers::pi * frequency * static_cast<double> (n) / sampleRate);
            x[n] = static_cast<float> (v);
        }
        return x;
    }

    std::size_t nearestBin (double frequency)
    {
        const auto f = displayFrequencies();
        std::size_t best = 0;
        for (std::size_t i = 1; i < f.size(); ++i)
            if (std::abs (std::log (f[i] / frequency)) < std::abs (std::log (f[best] / frequency)))
                best = i;
        return best;
    }

    SpectrumLevels analyse (double sampleRate, const std::vector<float>& x)
    {
        SpectrumAnalyzer analyzer;
        analyzer.setSampleRate (sampleRate);
        analyzer.pushSamples (x.data(), static_cast<int> (x.size()));
        return analyzer.analyze();
    }

    double toDb (double amplitude) { return 20.0 * std::log10 (amplitude); }
}

TEST_CASE ("bins de exibição são 256 frequências geométricas de 20 Hz a 20 kHz")
{
    const auto f = displayFrequencies();
    REQUIRE (f.size() == static_cast<std::size_t> (kDisplayBins));
    CHECK (std::abs (f.front() - 20.0) <= 20.0 * 1e-9);
    CHECK (std::abs (f.back() - 20000.0) <= 20000.0 * 1e-9);
    const double ratio = f[1] / f[0];
    for (std::size_t i = 1; i < f.size(); ++i)
        CHECK (std::abs (f[i] / f[i - 1] - ratio) <= ratio * 1e-9);
}

TEST_CASE ("senoide de 1 kHz lê o nível certo no bin de 1 kHz")
{
    const auto rate = GENERATE (48000.0, 44100.0);
    INFO ("taxa " << rate);
    const auto levels = analyse (rate, tones (rate, 8192, { { 1000.0, 0.5 } }));

    const auto peak = static_cast<std::size_t> (std::max_element (levels.begin(), levels.end()) - levels.begin());
    CHECK (peak == nearestBin (1000.0));
    CHECK (std::abs (levels[nearestBin (1000.0)] - toDb (0.5)) <= 1.5);
}

TEST_CASE ("senoide de 1 kHz não vaza para bins a mais de uma oitava")
{
    const auto levels = analyse (48000.0, tones (48000.0, 8192, { { 1000.0, 0.5 } }));
    const auto f = displayFrequencies();
    for (std::size_t i = 0; i < f.size(); ++i)
        if (f[i] < 500.0 || f[i] > 2000.0)
        {
            INFO (f[i] << " Hz");
            CHECK (levels[i] <= -60.0f);
        }
}

TEST_CASE ("dois tons aparecem como máximos locais com o nível de cada um")
{
    const auto levels = analyse (48000.0, tones (48000.0, 8192, { { 200.0, 0.25 }, { 5000.0, 0.125 } }));
    for (const auto& [frequency, amplitude] : { std::pair { 200.0, 0.25 }, std::pair { 5000.0, 0.125 } })
    {
        const auto b = nearestBin (frequency);
        INFO (frequency << " Hz: " << levels[b] << " dB");
        CHECK (levels[b] >= levels[b - 1]);
        CHECK (levels[b] >= levels[b + 1]);
        CHECK (std::abs (levels[b] - toDb (amplitude)) <= 1.5);
    }
}

TEST_CASE ("silêncio lê o piso e nenhum valor sai da faixa de exibição")
{
    SECTION ("janela inteira de silêncio")
    {
        const auto levels = analyse (48000.0, std::vector<float> (8192, 0.0f));
        for (const auto v : levels)
            CHECK (v == kFloorDb);
    }
    SECTION ("menos de 4096 amostras de silêncio")
    {
        const auto levels = analyse (48000.0, std::vector<float> (100, 0.0f));
        for (const auto v : levels)
            CHECK (v == kFloorDb);
    }
    SECTION ("amplitude 4")
    {
        const auto levels = analyse (48000.0, tones (48000.0, 8192, { { 1000.0, 4.0 }, { 3000.0, 4.0 } }));
        for (const auto v : levels)
        {
            CHECK (v >= kFloorDb);
            CHECK (v <= kCeilingDb);
        }
        CHECK (levels[nearestBin (1000.0)] == kCeilingDb);
    }
}

TEST_CASE ("suavização sobe na hora e cai no máximo 60 dB por segundo")
{
    SpectrumSmoother smoother;
    SpectrumLevels loud;
    loud.fill (0.0f);
    smoother.update (loud, 1.0 / 30.0);
    for (const auto v : smoother.values())
        CHECK (v == 0.0f);

    SpectrumLevels silence;
    silence.fill (kFloorDb);
    for (int i = 0; i < 15; ++i)
        smoother.update (silence, 1.0 / 30.0);
    for (const auto v : smoother.values())
        CHECK (std::abs (v - (-30.0f)) <= 0.1f);

    SpectrumLevels mid;
    mid.fill (-10.0f);
    smoother.update (mid, 1.0 / 30.0);
    for (const auto v : smoother.values())
        CHECK (v == -10.0f);
}

TEST_CASE ("FIFO de amostras preserva a ordem entre threads, descarta o excedente e não aloca")
{
    SECTION ("ordem entre threads")
    {
        constexpr int total = 1'000'000;
        SampleFifo fifo (4096);
        std::atomic<bool> stop { false }, producerFailed { false };
        std::thread producer ([&] {
            try
            {
                std::vector<float> block (1000);
                int next = 0, size = 1;
                while (next < total && ! stop)
                {
                    const int n = std::min (size, total - next);
                    for (int i = 0; i < n; ++i)
                        block[static_cast<std::size_t> (i)] = static_cast<float> (next + i);
                    int written = 0;
                    while (written < n && ! stop)
                        written += fifo.push (block.data() + written, n - written);
                    next += n;
                    size = size % 997 + 1;
                }
            }
            catch (...)
            {
                producerFailed = true;
            }
        });

        std::vector<float> out (777);
        int expected = 0;
        bool ordered = true;
        try
        {
            while (expected < total && ! producerFailed)
            {
                const int n = fifo.pop (out.data(), static_cast<int> (out.size()));
                for (int i = 0; i < n; ++i)
                    ordered = ordered && out[static_cast<std::size_t> (i)] == static_cast<float> (expected + i);
                expected += n;
            }
        }
        catch (...)
        {
            stop = true;
            producer.join();
            throw;
        }
        producer.join();
        CHECK_FALSE (producerFailed);
        CHECK (ordered);
        CHECK (expected == total);
    }

    SECTION ("cheia descarta o excedente, sem alocar")
    {
        SampleFifo fifo (1000);
        std::vector<float> in (1500), out (1500);
        for (std::size_t i = 0; i < in.size(); ++i)
            in[i] = static_cast<float> (i);

        int pushed = 0, popped = 0;
        std::size_t allocations = 0;
        {
            test::ScopedAllocationCounter counter;
            pushed = fifo.push (in.data(), 1500);
            popped = fifo.pop (out.data(), 1500);
            allocations = counter.count();
        }
        CHECK (pushed == 1000);
        CHECK (popped == 1000);
        CHECK (out[0] == 0.0f);
        CHECK (out[999] == 999.0f);
        CHECK (allocations == 0);
    }
}

TEST_CASE ("espectrograma guarda as últimas 120 colunas em ordem")
{
    SpectrogramHistory history;
    for (int i = 0; i < 121; ++i)
    {
        SpectrumLevels column;
        column.fill (static_cast<float> (-i));
        history.push (column);
        CHECK (history.size() == std::min (i + 1, 120));
    }
    CHECK (history.column (0)[0] == -1.0f);
    CHECK (history.column (119)[0] == -120.0f);
}

TEST_CASE ("paleta espectral usa as cores das âncoras e interpola entre elas")
{
    struct Anchor
    {
        double hz;
        Rgb colour;
    };
    const std::vector<Anchor> anchors {
        { 20.0, { 0x7C, 0x3A, 0xED } }, { 150.0, { 0x25, 0x63, 0xEB } }, { 500.0, { 0x06, 0xB6, 0xD4 } }, { 2000.0, { 0x22, 0xC5, 0x5E } },
        { 6000.0, { 0xEA, 0xB3, 0x08 } }, { 12000.0, { 0xF9, 0x73, 0x16 } }, { 20000.0, { 0xEF, 0x44, 0x44 } },
    };

    for (const auto& a : anchors)
    {
        INFO (a.hz << " Hz");
        CHECK (spectralColour (a.hz) == a.colour);
    }

    for (std::size_t i = 0; i + 1 < anchors.size(); ++i)
    {
        const auto c = spectralColour (std::sqrt (anchors[i].hz * anchors[i + 1].hz));
        const auto mid = [] (std::uint8_t x, std::uint8_t y) { return (static_cast<int> (x) + static_cast<int> (y)) / 2.0; };
        INFO ("entre " << anchors[i].hz << " e " << anchors[i + 1].hz << " Hz");
        CHECK (std::abs (c.r - mid (anchors[i].colour.r, anchors[i + 1].colour.r)) <= 1.0);
        CHECK (std::abs (c.g - mid (anchors[i].colour.g, anchors[i + 1].colour.g)) <= 1.0);
        CHECK (std::abs (c.b - mid (anchors[i].colour.b, anchors[i + 1].colour.b)) <= 1.0);
    }

    CHECK (spectralColour (5.0) == anchors.front().colour);
    CHECK (spectralColour (30000.0) == anchors.back().colour);
}

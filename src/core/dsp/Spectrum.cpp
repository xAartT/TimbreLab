#include "timbrelab/dsp/Spectrum.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace timbrelab::dsp
{
    namespace
    {
        constexpr double kMinHz = 20.0;
        constexpr double kMaxHz = 20000.0;
        constexpr double kFallDbPerSecond = 60.0;

        const std::array<double, kDisplayBins>& frequencies()
        {
            static const auto table = [] {
                std::array<double, kDisplayBins> f {};
                for (int i = 0; i < kDisplayBins; ++i)
                    f[static_cast<std::size_t> (i)] = kMinHz * std::pow (kMaxHz / kMinHz, static_cast<double> (i) / (kDisplayBins - 1));
                return f;
            }();
            return table;
        }

        /** FFT complexa radix-2 iterativa, in place. */
        void fft (std::vector<std::complex<double>>& x)
        {
            const std::size_t n = x.size();
            for (std::size_t i = 1, j = 0; i < n; ++i)
            {
                std::size_t bit = n >> 1;
                for (; (j & bit) != 0; bit >>= 1)
                    j ^= bit;
                j ^= bit;
                if (i < j)
                    std::swap (x[i], x[j]);
            }
            for (std::size_t len = 2; len <= n; len <<= 1)
            {
                const double angle = -2.0 * std::numbers::pi / static_cast<double> (len);
                const std::complex<double> step (std::cos (angle), std::sin (angle));
                for (std::size_t start = 0; start < n; start += len)
                {
                    std::complex<double> w (1.0, 0.0);
                    for (std::size_t k = 0; k < len / 2; ++k)
                    {
                        const auto even = x[start + k];
                        const auto odd = x[start + k + len / 2] * w;
                        x[start + k] = even + odd;
                        x[start + k + len / 2] = even - odd;
                        w *= step;
                    }
                }
            }
        }

        float toDisplayDb (double amplitude)
        {
            if (amplitude <= 0.0)
                return kFloorDb;
            return std::clamp (static_cast<float> (20.0 * std::log10 (amplitude)), kFloorDb, kCeilingDb);
        }
    }

    std::span<const double> displayFrequencies()
    {
        return frequencies();
    }

    //==============================================================================
    SampleFifo::SampleFifo (int capacityToUse) : buffer (static_cast<std::size_t> (std::max (1, capacityToUse))) {}

    int SampleFifo::push (const float* samples, int n)
    {
        const auto write = writePosition.load (std::memory_order_relaxed);
        const auto read = readPosition.load (std::memory_order_acquire);
        const auto size = static_cast<std::uint64_t> (buffer.size());
        const auto free = size - (write - read);
        const auto count = std::min<std::uint64_t> (free, static_cast<std::uint64_t> (std::max (0, n)));

        for (std::uint64_t i = 0; i < count; ++i)
            buffer[static_cast<std::size_t> ((write + i) % size)] = samples[i];

        writePosition.store (write + count, std::memory_order_release);
        return static_cast<int> (count);
    }

    int SampleFifo::pop (float* destination, int maxN)
    {
        const auto read = readPosition.load (std::memory_order_relaxed);
        const auto write = writePosition.load (std::memory_order_acquire);
        const auto size = static_cast<std::uint64_t> (buffer.size());
        const auto count = std::min<std::uint64_t> (write - read, static_cast<std::uint64_t> (std::max (0, maxN)));

        for (std::uint64_t i = 0; i < count; ++i)
            destination[i] = buffer[static_cast<std::size_t> ((read + i) % size)];

        readPosition.store (read + count, std::memory_order_release);
        return static_cast<int> (count);
    }

    int SampleFifo::capacity() const noexcept
    {
        return static_cast<int> (buffer.size());
    }

    //==============================================================================
    SpectrumAnalyzer::SpectrumAnalyzer() : window (static_cast<std::size_t> (kFftSize), 0.0f) {}

    void SpectrumAnalyzer::setSampleRate (double sampleRate)
    {
        if (sampleRate > 0.0)
            rate = sampleRate;
    }

    void SpectrumAnalyzer::pushSamples (const float* samples, int n)
    {
        if (n <= 0)
            return;
        if (n >= kFftSize)
        {
            std::copy (samples + (n - kFftSize), samples + n, window.begin());
        }
        else
        {
            std::move (window.begin() + n, window.end(), window.begin());
            std::copy (samples, samples + n, window.end() - n);
        }
        filled = std::min (kFftSize, filled + n);
    }

    SpectrumLevels SpectrumAnalyzer::analyze()
    {
        constexpr auto size = static_cast<std::size_t> (kFftSize);
        std::vector<std::complex<double>> x (size);
        double windowSum = 0.0;
        for (std::size_t i = 0; i < size; ++i)
        {
            const double hann = 0.5 - 0.5 * std::cos (2.0 * std::numbers::pi * static_cast<double> (i) / static_cast<double> (size - 1));
            windowSum += hann;
            x[i] = { hann * static_cast<double> (window[i]), 0.0 };
        }
        fft (x);

        // Amplitude de senoide por bin da FFT: |X|·2/Σw.
        const std::size_t half = size / 2;
        std::vector<double> amplitude (half + 1);
        for (std::size_t k = 0; k <= half; ++k)
            amplitude[k] = 2.0 * std::abs (x[k]) / windowSum;

        const double binHz = rate / static_cast<double> (size);
        const auto& f = frequencies();
        const double ratio = f[1] / f[0];

        SpectrumLevels levels {};
        for (std::size_t i = 0; i < f.size(); ++i)
        {
            const double lowHz = i == 0 ? f[0] / std::sqrt (ratio) : std::sqrt (f[i - 1] * f[i]);
            const double highHz = i + 1 == f.size() ? f[i] * std::sqrt (ratio) : std::sqrt (f[i] * f[i + 1]);
            const auto first = static_cast<std::size_t> (std::ceil (lowHz / binHz));
            const auto last = std::min (half, static_cast<std::size_t> (std::floor (highHz / binHz)));

            double value = 0.0;
            if (first <= last && first <= half)
            {
                for (std::size_t k = first; k <= last; ++k)
                    value = std::max (value, amplitude[k]);
            }
            else
            {
                const double position = std::min (f[i] / binHz, static_cast<double> (half));
                const auto below = std::min (half, static_cast<std::size_t> (std::floor (position)));
                const auto above = std::min (half, below + 1);
                const double t = position - static_cast<double> (below);
                value = amplitude[below] + (amplitude[above] - amplitude[below]) * t;
            }
            levels[i] = toDisplayDb (value);
        }
        return levels;
    }

    //==============================================================================
    SpectrumSmoother::SpectrumSmoother() { current.fill (kFloorDb); }

    void SpectrumSmoother::update (const SpectrumLevels& levels, double dtSeconds)
    {
        const auto fall = static_cast<float> (kFallDbPerSecond * dtSeconds);
        for (std::size_t i = 0; i < current.size(); ++i)
            current[i] = std::max ({ levels[i], current[i] - fall, kFloorDb });
    }

    const SpectrumLevels& SpectrumSmoother::values() const noexcept
    {
        return current;
    }

    //==============================================================================
    void SpectrogramHistory::push (const SpectrumLevels& column)
    {
        if (count < kColumns)
        {
            columns[static_cast<std::size_t> ((first + count) % kColumns)] = column;
            ++count;
        }
        else
        {
            columns[static_cast<std::size_t> (first)] = column;
            first = (first + 1) % kColumns;
        }
    }

    int SpectrogramHistory::size() const noexcept
    {
        return count;
    }

    const SpectrumLevels& SpectrogramHistory::column (int index) const
    {
        return columns[static_cast<std::size_t> ((first + std::clamp (index, 0, std::max (0, count - 1))) % kColumns)];
    }

    //==============================================================================
    Rgb spectralColour (double frequency)
    {
        struct Anchor
        {
            double hz;
            Rgb colour;
        };
        static constexpr std::array<Anchor, 7> anchors { {
            { 20.0, { 0x7C, 0x3A, 0xED } },
            { 150.0, { 0x25, 0x63, 0xEB } },
            { 500.0, { 0x06, 0xB6, 0xD4 } },
            { 2000.0, { 0x22, 0xC5, 0x5E } },
            { 6000.0, { 0xEA, 0xB3, 0x08 } },
            { 12000.0, { 0xF9, 0x73, 0x16 } },
            { 20000.0, { 0xEF, 0x44, 0x44 } },
        } };

        if (! (frequency > anchors.front().hz))
            return anchors.front().colour;
        if (frequency >= anchors.back().hz)
            return anchors.back().colour;

        std::size_t i = 0;
        while (frequency > anchors[i + 1].hz)
            ++i;
        const auto& a = anchors[i];
        const auto& b = anchors[i + 1];
        const double t = std::log (frequency / a.hz) / std::log (b.hz / a.hz);
        const auto mix = [t] (std::uint8_t x, std::uint8_t y) {
            return static_cast<std::uint8_t> (std::lround (x + (static_cast<double> (y) - x) * t));
        };
        return { mix (a.colour.r, b.colour.r), mix (a.colour.g, b.colour.g), mix (a.colour.b, b.colour.b) };
    }
}

#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace timbrelab::test
{
    inline std::size_t samplesFor (double seconds, double sampleRate)
    {
        return static_cast<std::size_t> (std::llround (seconds * sampleRate));
    }

    /** Amplitude da componente em `frequency` (Goertzel com janela de Hann, normalizado: senoide de amplitude A → A). */
    inline double toneAmplitude (const std::vector<float>& x, std::size_t begin, std::size_t count,
                                 double frequency, double sampleRate)
    {
        const double w = 2.0 * std::numbers::pi * frequency / sampleRate;
        const double coeff = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0, windowSum = 0.0;

        for (std::size_t n = 0; n < count; ++n)
        {
            const double hann = 0.5 - 0.5 * std::cos (2.0 * std::numbers::pi * static_cast<double> (n) / static_cast<double> (count - 1));
            windowSum += hann;
            const double s0 = static_cast<double> (x[begin + n]) * hann + coeff * s1 - s2;
            s2 = s1;
            s1 = s0;
        }

        const double power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
        return 2.0 * std::sqrt (std::max (power, 0.0)) / windowSum;
    }

    inline double rms (const std::vector<float>& x, std::size_t begin, std::size_t count)
    {
        double sum = 0.0;
        for (std::size_t n = 0; n < count; ++n)
            sum += static_cast<double> (x[begin + n]) * static_cast<double> (x[begin + n]);
        return std::sqrt (sum / static_cast<double> (count));
    }

    inline double toDb (double ratio)
    {
        return 20.0 * std::log10 (std::max (ratio, 1e-30));
    }

    /** Frequência por cruzamentos de zero ascendentes com interpolação linear. */
    inline double estimateFrequency (const std::vector<float>& x, std::size_t begin, std::size_t count, double sampleRate)
    {
        double first = -1.0, last = -1.0;
        int crossings = 0;
        for (std::size_t n = begin + 1; n < begin + count; ++n)
        {
            const double a = x[n - 1], b = x[n];
            if (a < 0.0 && b >= 0.0)
            {
                const double t = static_cast<double> (n - 1) + a / (a - b);
                if (first < 0.0)
                    first = t;
                last = t;
                ++crossings;
            }
        }
        if (crossings < 2)
            return 0.0;
        return sampleRate * static_cast<double> (crossings - 1) / (last - first);
    }

    inline double noteFrequency (int note)
    {
        return 440.0 * std::pow (2.0, (note - 69) / 12.0);
    }
}

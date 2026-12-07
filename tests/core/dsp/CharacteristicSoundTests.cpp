#include <catch2/catch_test_macros.hpp>

#include "support/Render.h"
#include "timbrelab/core/Architect.h"
#include "timbrelab/core/InfluenceMap.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace timbrelab;
using namespace timbrelab::test;
using core::Characteristic;

namespace
{
    constexpr double sr = 48000.0;
    constexpr int note = 57; // 220 Hz
    constexpr double f0 = 220.0;

    struct Take
    {
        std::vector<float> left, right, mid;
    };

    /** Nota 57, velocity 100, com a característica no valor dado e as demais em 0,5. */
    Take render (Characteristic c, float value, double heldSeconds, double releaseSeconds = 0.0)
    {
        core::CharacteristicValues neutral {};
        neutral.fill (0.5f);
        auto macros = neutral;
        macros[core::index (c)] = value;

        core::TimbreDna base;
        base.fields.fill (0.5f);
        const auto dna = core::applyInfluence (base, neutral, macros, core::defaultInfluenceMap());

        Renderer r (sr, core::applyArchitect (core::mvpTemplate(), dna));
        r.noteOn (note, 100);
        r.render (heldSeconds);
        if (releaseSeconds > 0.0)
        {
            r.noteOff (note);
            r.render (releaseSeconds);
        }

        Take t { r.left, r.right, {} };
        t.mid.resize (t.left.size());
        for (std::size_t i = 0; i < t.left.size(); ++i)
            t.mid[i] = 0.5f * (t.left[i] + t.right[i]);
        return t;
    }

    std::size_t at (double seconds) { return samplesFor (seconds, sr); }

    /** Centróide espectral (Hz) pelas magnitudes de 50 Hz a maxHz em passos de step. */
    double centroid (const std::vector<float>& x, std::size_t begin, std::size_t count, double step = 50.0, double maxHz = 12000.0)
    {
        double weighted = 0.0, total = 0.0;
        for (double f = step; f <= maxHz; f += step)
        {
            const double m = toneAmplitude (x, begin, count, f, sr);
            weighted += f * m;
            total += m;
        }
        return weighted / std::max (total, 1e-30);
    }
}

TEST_CASE ("Brightness alta aumenta o centróide espectral")
{
    const auto low = render (Characteristic::brightness, 0.1f, 0.7);
    const auto high = render (Characteristic::brightness, 0.9f, 0.7);
    const auto cLow = centroid (low.mid, at (0.2), at (0.5));
    const auto cHigh = centroid (high.mid, at (0.2), at (0.5));
    INFO ("centróide 0,1: " << cLow << " Hz; 0,9: " << cHigh << " Hz");
    CHECK (cHigh >= 1.2 * cLow);
}

TEST_CASE ("Warmth alta diminui o centróide espectral")
{
    const auto low = render (Characteristic::warmth, 0.1f, 0.7);
    const auto high = render (Characteristic::warmth, 0.9f, 0.7);
    const auto cLow = centroid (low.mid, at (0.2), at (0.5));
    const auto cHigh = centroid (high.mid, at (0.2), at (0.5));
    INFO ("centróide 0,1: " << cLow << " Hz; 0,9: " << cHigh << " Hz");
    CHECK (cHigh <= 0.9 * cLow);
}

TEST_CASE ("Metallic alta aumenta a energia fora dos harmônicos")
{
    const auto inharmonicFraction = [] (const Take& t) {
        double outside = 0.0, total = 0.0;
        for (double f = 50.0; f <= 12000.0; f += 5.0)
        {
            const double m = toneAmplitude (t.mid, at (0.2), at (0.5), f, sr);
            const double k = std::max (1.0, std::round (f / f0));
            const bool harmonic = std::abs (f - k * f0) <= 0.03 * k * f0;
            total += m * m;
            if (! harmonic)
                outside += m * m;
        }
        return outside / std::max (total, 1e-30);
    };

    const auto low = inharmonicFraction (render (Characteristic::metallic, 0.1f, 0.7));
    const auto high = inharmonicFraction (render (Characteristic::metallic, 0.9f, 0.7));
    INFO ("fração inarmônica 0,1: " << low << "; 0,9: " << high);
    CHECK (high >= 2.0 * low);
}

TEST_CASE ("Attack alto atinge o pico do envelope mais cedo")
{
    const auto timeToPeak = [] (const Take& t) {
        const auto window = at (0.005);
        std::vector<double> env;
        for (std::size_t b = 0; b + window <= at (1.5); b += window)
            env.push_back (rms (t.mid, b, window));
        const double peak = *std::max_element (env.begin(), env.end());
        const auto first = std::find_if (env.begin(), env.end(), [peak] (double v) { return v >= 0.9 * peak; });
        return 0.005 * static_cast<double> (first - env.begin());
    };

    const auto low = timeToPeak (render (Characteristic::attack, 0.1f, 1.5));
    const auto high = timeToPeak (render (Characteristic::attack, 0.9f, 1.5));
    INFO ("tempo até 90% do pico 0,1: " << low << " s; 0,9: " << high << " s");
    CHECK (high < 0.5 * low);
}

TEST_CASE ("Movement alto aumenta a variação do centróide no tempo")
{
    const auto variation = [] (const Take& t) {
        std::vector<double> values;
        const auto window = at (0.05);
        for (std::size_t b = at (0.5); b + window <= at (2.5); b += window)
            values.push_back (centroid (t.mid, b, window, 100.0));
        double mean = 0.0;
        for (const auto v : values)
            mean += v;
        mean /= static_cast<double> (values.size());
        double var = 0.0;
        for (const auto v : values)
            var += (v - mean) * (v - mean);
        return std::sqrt (var / static_cast<double> (values.size())) / mean;
    };

    const auto low = variation (render (Characteristic::movement, 0.1f, 2.5));
    const auto high = variation (render (Characteristic::movement, 0.9f, 2.5));
    INFO ("coeficiente de variação 0,1: " << low << "; 0,9: " << high);
    CHECK (high >= 2.0 * low);
}

TEST_CASE ("Noise alto aumenta a planicidade espectral")
{
    const auto flatness = [] (const Take& t) {
        double logSum = 0.0, sum = 0.0;
        int count = 0;
        for (double f = 100.0; f <= 12000.0; f += 50.0)
        {
            const double m = toneAmplitude (t.mid, at (0.2), at (0.5), f, sr) + 1e-12;
            logSum += std::log (m);
            sum += m;
            ++count;
        }
        return std::exp (logSum / count) / (sum / count);
    };

    const auto low = flatness (render (Characteristic::noise, 0.1f, 0.7));
    const auto high = flatness (render (Characteristic::noise, 0.9f, 0.7));
    INFO ("planicidade 0,1: " << low << "; 0,9: " << high);
    CHECK (high >= 2.0 * low);
}

TEST_CASE ("Width alta aumenta a energia lateral do estéreo")
{
    const auto sideToMid = [] (const Take& t) {
        double side = 0.0, mid = 0.0;
        for (std::size_t i = at (0.2); i < at (1.0); ++i)
        {
            const double s = static_cast<double> (t.left[i]) - t.right[i];
            const double m = static_cast<double> (t.left[i]) + t.right[i];
            side += s * s;
            mid += m * m;
        }
        return side / std::max (mid, 1e-30);
    };

    const auto low = sideToMid (render (Characteristic::width, 0.1f, 1.0));
    const auto high = sideToMid (render (Characteristic::width, 0.9f, 1.0));
    INFO ("lado/meio 0,1: " << low << "; 0,9: " << high);
    CHECK (high >= 4.0 * low);
}

TEST_CASE ("Decay alto mantém mais nível na sustentação e no release")
{
    const auto low = render (Characteristic::decay, 0.1f, 1.0, 0.5);
    const auto high = render (Characteristic::decay, 0.9f, 1.0, 0.5);

    const auto held = [] (const Take& t) { return rms (t.mid, at (0.8), at (0.2)); };
    const auto tail = [] (const Take& t) { return rms (t.mid, at (1.2), at (0.2)); };

    INFO ("sustentação 0,1: " << held (low) << "; 0,9: " << held (high));
    INFO ("release 0,1: " << tail (low) << "; 0,9: " << tail (high));
    CHECK (held (high) > held (low));
    CHECK (tail (high) > tail (low));
}

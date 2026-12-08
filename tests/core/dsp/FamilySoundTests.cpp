#include <catch2/catch_test_macros.hpp>

#include "support/Render.h"
#include "timbrelab/core/Generation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

using namespace timbrelab;
using namespace timbrelab::test;
using core::Family;

namespace
{
    constexpr double sr = 48000.0;

    std::size_t at (double seconds) { return samplesFor (seconds, sr); }

    struct Metrics
    {
        double timeToPeak, releaseRatio, centroid, flatness, sideToMid;
    };

    double median (std::vector<double> v)
    {
        std::sort (v.begin(), v.end());
        return 0.5 * (v[(v.size() - 1) / 2] + v[v.size() / 2]);
    }

    /** Nota 57 segurada 1 s e solta por 0,6 s, no instrumento gerado em Guided com a família e macros 0,5. */
    Metrics measure (Family family, std::uint64_t seed)
    {
        auto input = core::initialState(); // macros nos defaults (0,5)
        const auto state = core::applyGeneration (input, seed, core::GenerationMode::guided, family);

        Renderer r (sr, state.graph);
        r.noteOn (57, 100);
        r.render (1.0);
        r.noteOff (57);
        r.render (0.6);

        std::vector<float> mid (r.left.size());
        double side = 0.0, centre = 0.0;
        for (std::size_t i = 0; i < mid.size(); ++i)
        {
            mid[i] = 0.5f * (r.left[i] + r.right[i]);
            if (i >= at (0.2) && i < at (1.0))
            {
                const double s = static_cast<double> (r.left[i]) - r.right[i];
                const double m = static_cast<double> (r.left[i]) + r.right[i];
                side += s * s;
                centre += m * m;
            }
        }

        Metrics out {};

        const auto window = at (0.005);
        std::vector<double> env;
        for (std::size_t b = 0; b + window <= at (1.0); b += window)
            env.push_back (rms (mid, b, window));
        const double peak = *std::max_element (env.begin(), env.end());
        const auto first = std::find_if (env.begin(), env.end(), [peak] (double v) { return v >= 0.9 * peak; });
        out.timeToPeak = 0.005 * static_cast<double> (first - env.begin());

        out.releaseRatio = rms (mid, at (1.3), at (0.2)) / std::max (rms (mid, at (0.8), at (0.2)), 1e-30);

        double weighted = 0.0, total = 0.0, logSum = 0.0, flatSum = 0.0;
        int count = 0;
        for (double f = 50.0; f <= 12000.0; f += 50.0)
        {
            const double m = toneAmplitude (mid, at (0.2), at (0.5), f, sr);
            weighted += f * m;
            total += m;
            if (f >= 100.0)
            {
                logSum += std::log (m + 1e-12);
                flatSum += m + 1e-12;
                ++count;
            }
        }
        out.centroid = weighted / std::max (total, 1e-30);
        out.flatness = std::exp (logSum / count) / (flatSum / count);
        out.sideToMid = side / std::max (centre, 1e-30);
        return out;
    }

    /** Medianas das métricas nas seeds 1 a 20, calculadas uma vez por família. */
    const Metrics& medians (Family family)
    {
        static std::map<Family, Metrics> cache;
        if (const auto it = cache.find (family); it != cache.end())
            return it->second;

        std::vector<double> a, b, c, d, e;
        for (std::uint64_t seed = 1; seed <= 20; ++seed)
        {
            const auto m = measure (family, seed);
            a.push_back (m.timeToPeak);
            b.push_back (m.releaseRatio);
            c.push_back (m.centroid);
            d.push_back (m.flatness);
            e.push_back (m.sideToMid);
        }
        return cache[family] = { median (a), median (b), median (c), median (d), median (e) };
    }
}

TEST_CASE ("Pad tem ataque mais lento que Lead e Bass")
{
    const auto pad = medians (Family::pad).timeToPeak;
    const auto lead = medians (Family::lead).timeToPeak;
    const auto bass = medians (Family::bass).timeToPeak;
    INFO ("mediana do tempo até o pico: Pad " << pad << " s, Lead " << lead << " s, Bass " << bass << " s");
    CHECK (pad >= 4.0 * lead);
    CHECK (pad >= 4.0 * bass);
}

TEST_CASE ("Pad tem release mais longo que Bass")
{
    const auto pad = medians (Family::pad).releaseRatio;
    const auto bass = medians (Family::bass).releaseRatio;
    INFO ("mediana release/sustentação: Pad " << pad << ", Bass " << bass);
    CHECK (pad > bass);
}

TEST_CASE ("Bass é mais escuro que Lead")
{
    const auto bass = medians (Family::bass).centroid;
    const auto lead = medians (Family::lead).centroid;
    INFO ("mediana do centróide: Bass " << bass << " Hz, Lead " << lead << " Hz");
    CHECK (bass <= 0.7 * lead);
}

TEST_CASE ("Textures é mais ruidoso que Lead")
{
    const auto textures = medians (Family::textures).flatness;
    const auto lead = medians (Family::lead).flatness;
    INFO ("mediana da planicidade: Textures " << textures << ", Lead " << lead);
    CHECK (textures >= 2.0 * lead);
}

TEST_CASE ("Pad é mais largo que Bass")
{
    const auto pad = medians (Family::pad).sideToMid;
    const auto bass = medians (Family::bass).sideToMid;
    INFO ("mediana lado/meio: Pad " << pad << ", Bass " << bass);
    CHECK (pad >= 4.0 * bass);
}

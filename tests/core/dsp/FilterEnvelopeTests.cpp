#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "support/Render.h"

#include <algorithm>

using namespace timbrelab;
using namespace timbrelab::test;
using Catch::Matchers::WithinAbs;

namespace
{
    constexpr double sr = 48000.0;

    /** Amplitude em dB de uma senoide na nota, com o filtro dado. */
    double sineLevelDb (int note, float mode, float cutoff, float resonance)
    {
        auto g = sineGraph();
        setParam (g, "filter", "mode", mode);
        setParam (g, "filter", "cutoff", cutoff);
        setParam (g, "filter", "resonance", resonance);

        Renderer r (sr, g);
        r.noteOn (note);
        r.render (1.0);
        return toDb (toneAmplitude (r.left, r.at (0.5), r.at (0.5), noteFrequency (note), sr));
    }

    double unfilteredDb (int note) { return sineLevelDb (note, 0.0f, 20000.0f, 0.0f); }

    constexpr int low = 59;  // ≈ 247 Hz
    constexpr int mid = 83;  // ≈ 988 Hz
    constexpr int high = 107; // ≈ 3951 Hz
}

TEST_CASE ("filtro passa-baixa, passa-alta e passa-banda atenuam fora da banda")
{
    SECTION ("passa-baixa")
    {
        CHECK (unfilteredDb (high) - sineLevelDb (high, 0.0f, 1000.0f, 0.0f) >= 20.0);
        CHECK_THAT (sineLevelDb (low, 0.0f, 1000.0f, 0.0f) - unfilteredDb (low), WithinAbs (0.0, 3.0));
    }
    SECTION ("passa-alta")
    {
        CHECK (unfilteredDb (low) - sineLevelDb (low, 2.0f, 1000.0f, 0.0f) >= 20.0);
        CHECK_THAT (sineLevelDb (high, 2.0f, 1000.0f, 0.0f) - unfilteredDb (high), WithinAbs (0.0, 3.0));
    }
    SECTION ("passa-banda")
    {
        const double centre = sineLevelDb (mid, 1.0f, 1000.0f, 0.5f) - unfilteredDb (mid);
        CHECK (centre - (sineLevelDb (low, 1.0f, 1000.0f, 0.5f) - unfilteredDb (low)) >= 10.0);
        CHECK (centre - (sineLevelDb (high, 1.0f, 1000.0f, 0.5f) - unfilteredDb (high)) >= 10.0);
    }
}

TEST_CASE ("envelope de amplitude segue ataque, decay, sustain e release")
{
    constexpr float attack = 0.1f, decay = 0.2f, sustain = 0.5f, release = 0.3f;

    auto g = sineGraph();
    setParam (g, "envAmp", "attack", attack);
    setParam (g, "envAmp", "decay", decay);
    setParam (g, "envAmp", "sustain", sustain);
    setParam (g, "envAmp", "release", release);

    Renderer r (sr, g, 16, 64);
    r.noteOn (105); // ≈ 3520 Hz: janelas de 1 ms têm vários períodos
    r.render (1.0);
    r.noteOff (105);
    r.render (0.5);

    const auto window = r.at (0.001);
    auto levelAt = [&] (double t) { return rms (r.left, r.at (t), window); };

    // Pico no fim do ataque.
    double peakTime = 0.0, peak = 0.0;
    for (double t = 0.0; t < 0.4; t += 0.001)
        if (const double v = levelAt (t); v > peak)
        {
            peak = v;
            peakTime = t;
        }
    CHECK_THAT (peakTime, WithinAbs (attack, 0.005));

    // Sustain atingido após o decay.
    CHECK_THAT (toDb (levelAt (attack + decay) / peak), WithinAbs (toDb (sustain), 1.0));

    // Após o release, ≤ −60 dB do nível de sustain.
    const double sustainLevel = levelAt (0.9);
    CHECK (toDb (levelAt (1.0 + release) / sustainLevel) <= -60.0);
}

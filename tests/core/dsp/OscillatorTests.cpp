#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "support/Render.h"

using namespace timbrelab;
using namespace timbrelab::test;
using Catch::Matchers::WithinRel;
using Catch::Matchers::WithinAbs;

namespace
{
    double measuredPitch (double sampleRate, core::InstrumentGraph graph, int note)
    {
        Renderer r (sampleRate, graph);
        r.noteOn (note);
        r.render (1.0);
        return estimateFrequency (r.left, r.at (0.5), r.at (0.5), sampleRate);
    }
}

TEST_CASE ("oscilador soa na afinação da nota com octave e detune em qualquer taxa de amostragem")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 96000.0);
    INFO ("taxa " << sampleRate);

    CHECK_THAT (measuredPitch (sampleRate, sineGraph(), 69), WithinRel (440.0, 0.005));

    auto octaveUp = sineGraph();
    setParam (octaveUp, "oscA", "octave", 1.0f);
    CHECK_THAT (measuredPitch (sampleRate, octaveUp, 69), WithinRel (880.0, 0.005));

    auto detuned = sineGraph();
    setParam (detuned, "oscA", "detune", 100.0f);
    CHECK_THAT (measuredPitch (sampleRate, detuned, 69), WithinRel (466.16, 0.005));
}

TEST_CASE ("formas de onda têm o conteúdo harmônico esperado")
{
    constexpr double sr = 48000.0;
    const double f = noteFrequency (57); // 220 Hz

    struct Expected
    {
        float wave;
        const char* name;
    };
    const auto shape = GENERATE (Expected { 0.0f, "saw" }, Expected { 1.0f, "square" },
                                 Expected { 2.0f, "triangle" }, Expected { 3.0f, "sine" });
    INFO ("forma " << shape.name);

    Renderer r (sr, singleOscillatorGraph (shape.wave));
    r.noteOn (57);
    r.render (1.0);

    const auto begin = r.at (0.5), count = r.at (0.5);
    const double a1 = toneAmplitude (r.left, begin, count, f, sr);
    const double h2 = toDb (toneAmplitude (r.left, begin, count, 2 * f, sr) / a1);
    const double h3 = toDb (toneAmplitude (r.left, begin, count, 3 * f, sr) / a1);

    REQUIRE (a1 > 0.0);
    switch (static_cast<int> (shape.wave))
    {
        case 0: // saw: 1/n
            CHECK_THAT (h2, WithinAbs (toDb (1.0 / 2.0), 1.0));
            CHECK_THAT (h3, WithinAbs (toDb (1.0 / 3.0), 1.0));
            break;
        case 1: // square: ímpares 1/n
            CHECK (h2 < -40.0);
            CHECK_THAT (h3, WithinAbs (toDb (1.0 / 3.0), 1.0));
            break;
        case 2: // triangle: ímpares 1/n²
            CHECK (h2 < -40.0);
            CHECK_THAT (h3, WithinAbs (toDb (1.0 / 9.0), 1.0));
            break;
        default: // sine
            CHECK (h2 < -60.0);
            CHECK (h3 < -60.0);
            break;
    }
}

TEST_CASE ("saw em nota aguda tem aliasing atenuado")
{
    constexpr double sr = 48000.0;
    const double f = noteFrequency (100); // ≈ 2637 Hz; 10º harmônico rebate em ≈ 21,63 kHz

    Renderer r (sr, singleOscillatorGraph (0.0f));
    r.noteOn (100);
    r.render (1.0);

    const auto begin = r.at (0.5), count = r.at (0.5);
    const double fundamental = toneAmplitude (r.left, begin, count, f, sr);
    const double alias = toneAmplitude (r.left, begin, count, sr - 10.0 * f, sr);

    CHECK (toDb (alias / fundamental) <= -30.0);
}

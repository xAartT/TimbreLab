#include <catch2/catch_test_macros.hpp>

#include "support/Render.h"

using namespace timbrelab;
using namespace timbrelab::test;

namespace
{
    core::InstrumentGraph fmGraph (float index)
    {
        auto g = core::mvpTemplate();
        setParam (g, "oscA", "level", 0.0f);
        setParam (g, "oscB", "level", 0.0f);
        setParam (g, "noise", "level", 0.0f);
        setParam (g, "fmCarrier", "level", 0.8f);
        setParam (g, "fmCarrier", "ratio", 1.0f);
        setParam (g, "fmCarrier", "index", index);
        setParam (g, "fmMod", "level", 1.0f);
        setParam (g, "fmMod", "ratio", 1.41f);
        return g;
    }

    core::InstrumentGraph noiseGraph (float color)
    {
        auto g = core::mvpTemplate();
        setParam (g, "oscA", "level", 0.0f);
        setParam (g, "oscB", "level", 0.0f);
        setParam (g, "fmCarrier", "level", 0.0f);
        setParam (g, "noise", "level", 1.0f);
        setParam (g, "noise", "color", color);
        return g;
    }

    double highBandAmplitude (const std::vector<float>& x, std::size_t begin, std::size_t count, double sr)
    {
        double sum = 0.0;
        int bins = 0;
        for (double f = 6000.0; f <= 14000.0; f += 500.0, ++bins)
            sum += toneAmplitude (x, begin, count, f, sr);
        return sum / bins;
    }
}

TEST_CASE ("operador FM gera bandas laterais inarmônicas só com índice maior que zero")
{
    constexpr double sr = 48000.0;
    const double fc = noteFrequency (57);
    const double fm = fc * 1.41;

    Renderer pure (sr, fmGraph (0.0f));
    pure.noteOn (57);
    pure.render (1.0);

    Renderer modulated (sr, fmGraph (2.0f));
    modulated.noteOn (57);
    modulated.render (1.0);

    const auto begin = pure.at (0.5), count = pure.at (0.5);

    const double pureFundamental = toneAmplitude (pure.left, begin, count, fc, sr);
    REQUIRE (pureFundamental > 0.0);
    CHECK (toDb (toneAmplitude (pure.left, begin, count, 2 * fc, sr) / pureFundamental) < -60.0);
    CHECK (toDb (toneAmplitude (pure.left, begin, count, fc + fm, sr) / pureFundamental) < -80.0);

    const double modFundamental = toneAmplitude (modulated.left, begin, count, fc, sr);
    CHECK (toDb (toneAmplitude (modulated.left, begin, count, fc + fm, sr) / modFundamental) >= -30.0);
}

TEST_CASE ("cor do ruído controla a energia em altas frequências")
{
    constexpr double sr = 48000.0;

    Renderer dark (sr, noiseGraph (0.0f));
    dark.noteOn (60);
    dark.render (1.0);

    Renderer white (sr, noiseGraph (1.0f));
    white.noteOn (60);
    white.render (1.0);

    const auto begin = dark.at (0.5), count = dark.at (0.5);
    const double darkHigh = highBandAmplitude (dark.left, begin, count, sr);
    const double whiteHigh = highBandAmplitude (white.left, begin, count, sr);

    REQUIRE (whiteHigh > 0.0);
    CHECK (toDb (whiteHigh / darkHigh) >= 20.0);
}

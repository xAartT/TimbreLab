#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "support/Render.h"

#include <algorithm>

using namespace timbrelab;
using namespace timbrelab::test;
using Catch::Matchers::WithinRel;

namespace
{
    constexpr double sr = 48000.0;

    double sustainedRms (Renderer& r) { return rms (r.left, r.at (0.5), r.at (0.2)); }

    double toneDb (const Renderer& r, double from, double length, int note)
    {
        return toDb (toneAmplitude (r.left, r.at (from), r.at (length), noteFrequency (note), sr));
    }
}

TEST_CASE ("velocity escala o volume pela curva quadrática")
{
    Renderer loud (sr, sineGraph());
    loud.noteOn (69, 127);
    loud.render (0.8);

    Renderer soft (sr, sineGraph());
    soft.noteOn (69, 64);
    soft.render (0.8);

    const double expected = (64.0 / 127.0) * (64.0 / 127.0);
    CHECK_THAT (sustainedRms (soft) / sustainedRms (loud), WithinRel (expected, 0.01));
}

TEST_CASE ("master em dB ajusta o ganho de saída")
{
    Renderer reference (sr, sineGraph());
    reference.noteOn (69);
    reference.render (0.8);

    Renderer attenuated (sr, sineGraph());
    attenuated.engine.setMasterDb (-6.0f);
    attenuated.noteOn (69);
    attenuated.render (0.8);

    CHECK_THAT (sustainedRms (attenuated) / sustainedRms (reference), WithinRel (0.501, 0.01));
}

TEST_CASE ("spread zero mantém o centro e spread máximo alterna os lados por nota")
{
    Renderer centred (sr, sineGraph());
    centred.noteOn (69);
    centred.render (0.5);
    CHECK (centred.left == centred.right);

    auto wide = sineGraph();
    setParam (wide, "amp", "spread", 1.0f);
    setParam (wide, "envAmp", "release", 0.01f);

    Renderer r (sr, wide);
    r.noteOn (69);
    r.render (0.5);
    r.noteOff (69);
    r.render (0.1);
    r.noteOn (69);
    r.render (0.5);

    const double firstBalance = rms (r.left, r.at (0.2), r.at (0.2)) - rms (r.right, r.at (0.2), r.at (0.2));
    const double secondBalance = rms (r.left, r.at (0.8), r.at (0.2)) - rms (r.right, r.at (0.8), r.at (0.2));

    CHECK (r.left != r.right);
    CHECK (firstBalance * secondBalance < 0.0);
}

TEST_CASE ("nota além da polifonia rouba a voz mais antiga, preferindo vozes em release")
{
    SECTION ("sem vozes em release: rouba a mais antiga")
    {
        Renderer r (sr, sineGraph(), 2);
        r.noteOn (57);
        r.render (0.05);
        r.noteOn (64);
        r.render (0.05);
        r.noteOn (69);
        r.render (0.4);

        // A partir de 10 ms após a nota nova (t = 0,11 s).
        CHECK (toneDb (r, 0.11, 0.3, 57) < -60.0);
        CHECK (toneDb (r, 0.11, 0.3, 64) > -40.0);
        CHECK (toneDb (r, 0.11, 0.3, 69) > -40.0);
    }
    SECTION ("com voz em release: rouba a que está em release, mesmo não sendo a mais antiga")
    {
        auto g = sineGraph();
        setParam (g, "envAmp", "release", 2.0f);

        Renderer r (sr, g, 2);
        r.noteOn (57);
        r.render (0.05);
        r.noteOn (64);
        r.render (0.05);
        r.noteOff (64);
        r.render (0.05);
        r.noteOn (69);
        r.render (0.4);

        CHECK (toneDb (r, 0.16, 0.3, 64) < -60.0);
        CHECK (toneDb (r, 0.16, 0.3, 57) > -40.0);
        CHECK (toneDb (r, 0.16, 0.3, 69) > -40.0);
    }
}

TEST_CASE ("note on de nota que já soa não ocupa outra voz")
{
    Renderer r (sr, sineGraph());
    r.noteOn (60);
    r.render (0.05);
    r.noteOn (60);
    r.render (0.05);

    CHECK (r.engine.activeVoiceCount() == 1);
}

TEST_CASE ("sem notas a saída é zero e após o release nenhuma voz fica ativa")
{
    auto g = sineGraph();
    setParam (g, "envAmp", "release", 0.1f);

    Renderer r (sr, g);
    r.render (0.1);
    CHECK (std::all_of (r.left.begin(), r.left.end(), [] (float v) { return v == 0.0f; }));

    r.noteOn (60);
    r.render (0.3);
    r.noteOff (60);
    r.render (0.2);

    CHECK (r.engine.activeVoiceCount() == 0);

    const auto from = r.now();
    r.render (0.1);
    CHECK (std::all_of (r.left.begin() + static_cast<long> (from), r.left.end(), [] (float v) { return v == 0.0f; }));
    CHECK (std::all_of (r.right.begin() + static_cast<long> (from), r.right.end(), [] (float v) { return v == 0.0f; }));
}

TEST_CASE ("note on respeita o offset dentro do bloco")
{
    dsp::Engine engine;
    engine.prepare (sr, 512);
    engine.loadInstrument (sineGraph(), 16);

    std::vector<float> l (512), r (512);
    const std::array<dsp::NoteEvent, 1> events { { { dsp::NoteEvent::Type::noteOn, 100, 69, 127 } } };
    engine.process (l.data(), r.data(), 512, events);

    CHECK (std::all_of (l.begin(), l.begin() + 100, [] (float v) { return v == 0.0f; }));
    CHECK (std::all_of (r.begin(), r.begin() + 100, [] (float v) { return v == 0.0f; }));
    CHECK (std::any_of (l.begin() + 100, l.begin() + 106, [] (float v) { return v != 0.0f; }));
}

#include <catch2/catch_test_macros.hpp>

#include "support/AllocationCounter.h"
#include "support/Render.h"

#include <array>
#include <cmath>
#include <vector>

using namespace timbrelab;
using namespace timbrelab::test;

TEST_CASE ("processamento de áudio com eventos de nota não aloca memória")
{
    dsp::Engine engine;
    engine.prepare (48000.0, 256);
    engine.loadInstrument (core::mvpTemplate(), 4);

    std::vector<float> l (256), r (256);
    std::size_t allocations = 0;

    {
        ScopedAllocationCounter counter;
        for (int block = 0; block < 200; ++block)
        {
            std::array<dsp::NoteEvent, 2> events {};
            std::size_t count = 0;
            if (block % 10 == 0)
                events[count++] = { dsp::NoteEvent::Type::noteOn, 7, 48 + block / 10, 100 }; // excede 4 vozes: roubo
            if (block % 10 == 5)
                events[count++] = { dsp::NoteEvent::Type::noteOff, 3, 48 + block / 10, 0 };
            engine.process (l.data(), r.data(), 256, std::span (events.data(), count));
        }
        allocations = counter.count();
    }

    CHECK (allocations == 0);
}

TEST_CASE ("parâmetros extremos nunca produzem NaN, infinito ou amostras fora de ±16")
{
    auto g = core::mvpTemplate();
    for (const auto* osc : { "oscA", "oscB" })
        setParam (g, osc, "level", 1.0f);
    setParam (g, "fmCarrier", "level", 1.0f);
    setParam (g, "fmCarrier", "index", 10.0f);
    setParam (g, "fmMod", "level", 1.0f);
    setParam (g, "noise", "level", 1.0f);
    setParam (g, "filter", "resonance", 1.0f);
    setParam (g, "amp", "gain", 1.0f);

    for (const float cutoff : { 20.0f, 20000.0f })
    {
        setParam (g, "filter", "cutoff", cutoff);
        INFO ("cutoff " << cutoff);

        Renderer r (48000.0, g, dsp::kMaxVoices);
        for (int note = 0; note < 128; note += 4)
            r.noteOn (note);
        r.render (1.0);

        bool finiteAndBounded = true;
        for (std::size_t i = 0; i < r.left.size(); ++i)
            for (const float v : { r.left[i], r.right[i] })
                if (! std::isfinite (v) || std::abs (v) > 16.0f)
                    finiteAndBounded = false;
        CHECK (finiteAndBounded);
    }
}

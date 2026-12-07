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
}

TEST_CASE ("carregar instrumento silencia as vozes ativas em até 30 ms e notas novas usam o grafo novo")
{
    Renderer r (sr, sineGraph(), 16, 64);
    r.noteOn (69);
    r.render (0.5);

    auto octaveUp = sineGraph();
    setParam (octaveUp, "oscA", "octave", 1.0f);
    r.engine.loadInstrument (octaveUp, 16);

    const auto swapAt = r.now();
    r.render (0.1);

    const auto silentFrom = swapAt + r.at (0.030);
    CHECK (std::all_of (r.left.begin() + static_cast<long> (silentFrom), r.left.end(), [] (float v) { return v == 0.0f; }));

    r.noteOn (69);
    r.render (1.0);
    CHECK_THAT (estimateFrequency (r.left, r.now() - r.at (0.5), r.at (0.5), sr), WithinRel (880.0, 0.005));
}

TEST_CASE ("atualizar parâmetros muda a nota que está soando sem silenciá-la nem reiniciar o envelope")
{
    Renderer r (sr, sineGraph(), 16, 64);
    r.noteOn (69);
    r.render (0.5);
    const double before = rms (r.left, r.at (0.3), r.at (0.2));

    auto quieter = sineGraph();
    setParam (quieter, "oscA", "level", 0.4f);
    r.engine.updateParameters (quieter);

    const auto changeAt = r.now();
    r.render (0.5);

    // Nunca cai perto de zero durante a transição (janelas de 5 ms).
    const auto window = r.at (0.005);
    for (auto i = changeAt; i + window <= r.now(); i += window)
        CHECK (rms (r.left, i, window) > 0.3 * before);

    // Termina na metade (level 0,8 → 0,4), sem novo ataque.
    CHECK_THAT (rms (r.left, r.now() - r.at (0.2), r.at (0.2)) / before, WithinRel (0.5, 0.01));
}

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "timbrelab/core/Graph.h"
#include "timbrelab/dsp/Modulation.h"

#include <array>
#include <cmath>
#include <utility>

using namespace timbrelab;
using Catch::Matchers::WithinRel;
using Catch::Matchers::WithinAbs;

namespace
{
    const core::ParamSpec& spec (const char* type, const char* name)
    {
        for (const auto& p : core::mvpNodeCatalog().find (type)->params)
            if (p.name == name)
                return p;
        throw std::runtime_error ("parâmetro inexistente no catálogo");
    }
}

TEST_CASE ("modulação aditiva desloca o valor normalizado, linear ou logarítmico, limitado à faixa")
{
    CHECK (dsp::isLogarithmic ("filter", "cutoff"));
    CHECK (dsp::isLogarithmic ("lfo", "rate"));
    CHECK_FALSE (dsp::isLogarithmic ("oscillator", "level"));
    CHECK_FALSE (dsp::isLogarithmic ("oscillator", "detune"));

    const auto& level = spec ("oscillator", "level");   // 0–1, linear
    const auto& detune = spec ("oscillator", "detune"); // −100–100, linear
    const auto& cutoff = spec ("filter", "cutoff");     // 20–20000, logarítmico

    CHECK_THAT (dsp::applyAdditiveModulation ("oscillator", level, 0.5f, 0.25f), WithinAbs (0.75, 1e-6));
    CHECK_THAT (dsp::applyAdditiveModulation ("oscillator", detune, 0.0f, 0.25f), WithinAbs (50.0, 1e-4));

    const float geometricMid = std::sqrt (20.0f * 20000.0f); // normalizado 0,5
    CHECK_THAT (dsp::normalize ("filter", cutoff, geometricMid), WithinAbs (0.5, 1e-5));
    CHECK_THAT (dsp::applyAdditiveModulation ("filter", cutoff, geometricMid, 0.25f),
                WithinRel (20.0 * std::pow (1000.0, 0.75), 1e-4));
    CHECK_THAT (dsp::denormalize ("filter", cutoff, 0.0f), WithinRel (20.0, 1e-5));

    // Limite em [0, 1] no normalizado.
    CHECK_THAT (dsp::applyAdditiveModulation ("oscillator", level, 0.9f, 0.5f), WithinAbs (1.0, 1e-6));
    CHECK_THAT (dsp::applyAdditiveModulation ("filter", cutoff, 100.0f, -2.0f), WithinRel (20.0, 1e-5));
}

TEST_CASE ("envelope em amp.gain modula de forma multiplicativa")
{
    const std::array<std::pair<float, float>, 1> full { { { 1.0f, 0.5f } } };
    const std::array<std::pair<float, float>, 1> half { { { 0.5f, 0.0f } } };
    const std::array<std::pair<float, float>, 2> twice { { { 1.0f, 0.5f }, { 1.0f, 0.5f } } };
    const std::array<std::pair<float, float>, 1> none { { { 0.0f, 0.0f } } };

    CHECK_THAT (dsp::applyVcaModulation (0.8f, full), WithinAbs (0.4, 1e-6));
    CHECK_THAT (dsp::applyVcaModulation (0.8f, half), WithinAbs (0.4, 1e-6));
    CHECK_THAT (dsp::applyVcaModulation (0.8f, twice), WithinAbs (0.2, 1e-6));
    CHECK_THAT (dsp::applyVcaModulation (0.8f, none), WithinAbs (0.8, 1e-6));
}

#pragma once

#include "timbrelab/core/Graph.h"

#include <span>
#include <string_view>
#include <utility>

namespace timbrelab::dsp
{
    /** Parâmetros com escala logarítmica na normalização: filter.cutoff e lfo.rate. */
    bool isLogarithmic (std::string_view nodeType, std::string_view param);

    /** Valor → [0, 1] na faixa do catálogo (linear ou logarítmico). */
    float normalize (std::string_view nodeType, const core::ParamSpec& spec, float value);

    /** [0, 1] → valor na faixa do catálogo. */
    float denormalize (std::string_view nodeType, const core::ParamSpec& spec, float normalized);

    /** Regra geral: desnorm( clamp01( norm(base) + Σ aᵢ·sᵢ ) ), com modulationSum = Σ aᵢ·sᵢ. */
    float applyAdditiveModulation (std::string_view nodeType, const core::ParamSpec& spec,
                                   float base, float modulationSum);

    /** VCA de amp.gain: gain · Π (1 − aᵢ + aᵢ·envᵢ), com pares (aᵢ, envᵢ). */
    float applyVcaModulation (float gain, std::span<const std::pair<float, float>> amountAndEnvelope);
}

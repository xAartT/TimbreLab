#include "timbrelab/dsp/Modulation.h"

#include "ModulationMath.h"

namespace timbrelab::dsp
{
    bool isLogarithmic (std::string_view nodeType, std::string_view param)
    {
        return (nodeType == "filter" && param == "cutoff") || (nodeType == "lfo" && param == "rate");
    }

    float normalize (std::string_view nodeType, const core::ParamSpec& spec, float value)
    {
        return detail::normalizeValue (isLogarithmic (nodeType, spec.name), spec.minValue, spec.maxValue, value);
    }

    float denormalize (std::string_view nodeType, const core::ParamSpec& spec, float normalized)
    {
        return detail::denormalizeValue (isLogarithmic (nodeType, spec.name), spec.minValue, spec.maxValue, normalized);
    }

    float applyAdditiveModulation (std::string_view nodeType, const core::ParamSpec& spec, float base, float modulationSum)
    {
        return detail::additive (isLogarithmic (nodeType, spec.name), spec.minValue, spec.maxValue, base, modulationSum);
    }

    float applyVcaModulation (float gain, std::span<const std::pair<float, float>> amountAndEnvelope)
    {
        for (const auto& [amount, envelope] : amountAndEnvelope)
            gain *= 1.0f - amount + amount * envelope;
        return gain;
    }
}

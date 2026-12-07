#pragma once

#include <algorithm>
#include <cmath>

namespace timbrelab::dsp::detail
{
    inline float normalizeValue (bool logarithmic, float minValue, float maxValue, float value)
    {
        if (logarithmic)
            return std::log (std::max (value, minValue) / minValue) / std::log (maxValue / minValue);
        return (value - minValue) / (maxValue - minValue);
    }

    inline float denormalizeValue (bool logarithmic, float minValue, float maxValue, float normalized)
    {
        if (logarithmic)
            return minValue * std::pow (maxValue / minValue, normalized);
        return minValue + (maxValue - minValue) * normalized;
    }

    inline float additive (bool logarithmic, float minValue, float maxValue, float base, float modulationSum)
    {
        const float n = std::clamp (normalizeValue (logarithmic, minValue, maxValue, base) + modulationSum, 0.0f, 1.0f);
        return denormalizeValue (logarithmic, minValue, maxValue, n);
    }
}

#pragma once

#include <array>
#include <string_view>

namespace timbrelab::test
{
    struct ExpectedMacro
    {
        std::string_view id;
        std::string_view name;
        float minValue;
        float maxValue;
        float defaultValue;
    };

    /** Tabela D1 da spec: as 9 macros do host, nesta ordem. */
    inline constexpr std::array<ExpectedMacro, 9> kExpectedMacros {{
        { "brightness", "Brightness",     0.0f,   1.0f, 0.5f },
        { "metallic",   "Metallic",       0.0f,   1.0f, 0.5f },
        { "attack",     "Attack",         0.0f,   1.0f, 0.5f },
        { "movement",   "Movement",       0.0f,   1.0f, 0.5f },
        { "warmth",     "Warmth",         0.0f,   1.0f, 0.5f },
        { "noise",      "Noise / Air",    0.0f,   1.0f, 0.5f },
        { "width",      "Width / Detune", 0.0f,   1.0f, 0.5f },
        { "decay",      "Decay / Length", 0.0f,   1.0f, 0.5f },
        { "master",     "Master",       -60.0f,   6.0f, 0.0f },
    }};
}

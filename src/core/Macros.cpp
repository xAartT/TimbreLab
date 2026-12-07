#include "timbrelab/core/Macros.h"

#include <array>

namespace timbrelab::core
{
    namespace
    {
        constexpr std::array<MacroInfo, 9> kMacros {{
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

        static_assert (kMacros.size() == kNumCharacteristics + 1, "8 características + master");
    }

    std::span<const MacroInfo> macroCatalog()
    {
        return kMacros;
    }
}

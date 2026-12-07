#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

namespace timbrelab::core
{
    /** As 8 características do MVP, na ordem em que são expostas ao host. */
    enum class Characteristic : std::size_t
    {
        brightness,
        metallic,
        attack,
        movement,
        warmth,
        noise,
        width,
        decay
    };

    inline constexpr std::size_t kNumCharacteristics = 8;

    /** Valor de cada característica (0–1), indexado por Characteristic. */
    using CharacteristicValues = std::array<float, kNumCharacteristics>;

    constexpr std::size_t index (Characteristic c) noexcept { return static_cast<std::size_t> (c); }

    /** Descrição de uma macro exposta ao host. */
    struct MacroInfo
    {
        std::string_view id;
        std::string_view name;
        float minValue;
        float maxValue;
        float defaultValue;
    };

    /** As 9 macros do host (8 características + master), na ordem de exposição. */
    std::span<const MacroInfo> macroCatalog();
}

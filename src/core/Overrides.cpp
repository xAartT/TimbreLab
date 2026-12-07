#include "timbrelab/core/Overrides.h"

#include <algorithm>

namespace timbrelab::core
{
    namespace
    {
        auto matcher (std::string_view node, std::string_view param)
        {
            return [node, param] (const ParamOverride& o) { return o.node == node && o.param == param; };
        }
    }

    void OverrideSet::set (std::string_view node, std::string_view param, float value)
    {
        const auto it = std::find_if (overrides.begin(), overrides.end(), matcher (node, param));
        if (it != overrides.end())
            it->value = value;
        else
            overrides.push_back ({ std::string (node), std::string (param), value });
    }

    void OverrideSet::reset (std::string_view node, std::string_view param)
    {
        std::erase_if (overrides, matcher (node, param));
    }

    std::optional<float> OverrideSet::find (std::string_view node, std::string_view param) const
    {
        const auto it = std::find_if (overrides.begin(), overrides.end(), matcher (node, param));
        if (it == overrides.end())
            return std::nullopt;
        return it->value;
    }

    InstrumentGraph applyOverrides (const InstrumentGraph& computed, const OverrideSet& overrides)
    {
        InstrumentGraph result = computed;
        for (const auto& o : overrides.items())
            for (auto& node : result.nodes)
                if (node.id == o.node)
                    node.params[o.param] = o.value;
        return result;
    }
}

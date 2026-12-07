#include "timbrelab/core/Overrides.h"
#include "NotImplemented.h"

namespace timbrelab::core
{
    void OverrideSet::set (std::string_view, std::string_view, float) { notImplemented(); }
    void OverrideSet::reset (std::string_view, std::string_view) { notImplemented(); }
    std::optional<float> OverrideSet::find (std::string_view, std::string_view) const { notImplemented(); }

    InstrumentGraph applyOverrides (const InstrumentGraph&, const OverrideSet&) { notImplemented(); }
}

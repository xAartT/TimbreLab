#include "timbrelab/core/Preset.h"
#include "NotImplemented.h"

namespace timbrelab::core
{
    PresetState initialState() { notImplemented(); }
    std::string serializePreset (const PresetState&) { notImplemented(); }
    LoadReport loadPreset (std::string_view, const NodeCatalog&, PresetState&) { notImplemented(); }
}

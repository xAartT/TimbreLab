#include "timbrelab/dsp/Modulation.h"
#include "../NotImplemented.h"

namespace timbrelab::dsp
{
    bool isLogarithmic (std::string_view, std::string_view) { notImplemented(); }
    float normalize (std::string_view, const core::ParamSpec&, float) { notImplemented(); }
    float denormalize (std::string_view, const core::ParamSpec&, float) { notImplemented(); }
    float applyAdditiveModulation (std::string_view, const core::ParamSpec&, float, float) { notImplemented(); }
    float applyVcaModulation (float, std::span<const std::pair<float, float>>) { notImplemented(); }
}

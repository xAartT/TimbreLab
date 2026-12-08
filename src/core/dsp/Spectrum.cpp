#include "timbrelab/dsp/Spectrum.h"

#include "../NotImplemented.h"

namespace timbrelab::dsp
{
    std::span<const double> displayFrequencies() { notImplemented(); }

    SampleFifo::SampleFifo (int capacityToUse) : buffer (static_cast<std::size_t> (capacityToUse)) {}
    int SampleFifo::push (const float*, int) { notImplemented(); }
    int SampleFifo::pop (float*, int) { notImplemented(); }
    int SampleFifo::capacity() const noexcept { return static_cast<int> (buffer.size()); }

    SpectrumAnalyzer::SpectrumAnalyzer() : window (static_cast<std::size_t> (kFftSize), 0.0f) {}
    void SpectrumAnalyzer::setSampleRate (double) { notImplemented(); }
    void SpectrumAnalyzer::pushSamples (const float*, int) { notImplemented(); }
    SpectrumLevels SpectrumAnalyzer::analyze() { notImplemented(); }

    SpectrumSmoother::SpectrumSmoother() { current.fill (kFloorDb); }
    void SpectrumSmoother::update (const SpectrumLevels&, double) { notImplemented(); }
    const SpectrumLevels& SpectrumSmoother::values() const noexcept { return current; }

    void SpectrogramHistory::push (const SpectrumLevels&) { notImplemented(); }
    int SpectrogramHistory::size() const noexcept { return count; }
    const SpectrumLevels& SpectrogramHistory::column (int) const { notImplemented(); }

    Rgb spectralColour (double) { notImplemented(); }
}

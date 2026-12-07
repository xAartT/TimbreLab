#include "timbrelab/dsp/Engine.h"
#include "../NotImplemented.h"

namespace timbrelab::dsp
{
    struct Engine::Impl {};

    Engine::Engine() { notImplemented(); }
    Engine::~Engine() = default;

    void Engine::prepare (double, int) { notImplemented(); }
    void Engine::loadInstrument (const core::InstrumentGraph&, int) { notImplemented(); }
    void Engine::updateParameters (const core::InstrumentGraph&) { notImplemented(); }
    void Engine::setMasterDb (float) { notImplemented(); }
    void Engine::process (float*, float*, int, std::span<const NoteEvent>) { notImplemented(); }
    int Engine::activeVoiceCount() const { notImplemented(); }
}

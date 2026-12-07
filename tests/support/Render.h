#pragma once

#include "support/Analysis.h"
#include "timbrelab/core/Graph.h"
#include "timbrelab/dsp/Engine.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace timbrelab::test
{
    inline void setParam (core::InstrumentGraph& graph, const std::string& node, const std::string& param, float value)
    {
        for (auto& n : graph.nodes)
            if (n.id == node)
            {
                n.params[param] = value;
                return;
            }
        throw std::runtime_error ("node inexistente no grafo de teste: " + node);
    }

    /** Template do MVP com só oscA soando (wave dada), sem oscB, FM nem ruído. */
    inline core::InstrumentGraph singleOscillatorGraph (float wave)
    {
        auto g = core::mvpTemplate();
        setParam (g, "oscA", "wave", wave);
        setParam (g, "oscB", "level", 0.0f);
        setParam (g, "fmCarrier", "level", 0.0f);
        setParam (g, "noise", "level", 0.0f);
        return g;
    }

    inline core::InstrumentGraph sineGraph() { return singleOscillatorGraph (3.0f); }

    /** Renderiza o motor em blocos, com eventos aplicados no início do bloco seguinte. */
    class Renderer
    {
    public:
        Renderer (double rate, const core::InstrumentGraph& graph, int polyphony = 16, int blockSize = 256)
            : sampleRate (rate), block (blockSize)
        {
            engine.prepare (sampleRate, block);
            engine.loadInstrument (graph, polyphony);
        }

        void noteOn (int note, int velocity = 127) { pending.push_back ({ dsp::NoteEvent::Type::noteOn, 0, note, velocity }); }
        void noteOff (int note) { pending.push_back ({ dsp::NoteEvent::Type::noteOff, 0, note, 0 }); }

        void render (double seconds)
        {
            auto remaining = samplesFor (seconds, sampleRate);
            std::vector<float> l (static_cast<std::size_t> (block)), r (static_cast<std::size_t> (block));
            while (remaining > 0)
            {
                const auto n = std::min<std::size_t> (remaining, static_cast<std::size_t> (block));
                engine.process (l.data(), r.data(), static_cast<int> (n), pending);
                pending.clear();
                left.insert (left.end(), l.begin(), l.begin() + static_cast<long> (n));
                right.insert (right.end(), r.begin(), r.begin() + static_cast<long> (n));
                remaining -= n;
            }
        }

        std::size_t at (double seconds) const { return samplesFor (seconds, sampleRate); }
        std::size_t now() const { return left.size(); }

        double sampleRate;
        int block;
        dsp::Engine engine;
        std::vector<dsp::NoteEvent> pending;
        std::vector<float> left, right;
    };
}

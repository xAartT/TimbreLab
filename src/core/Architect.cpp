#include "timbrelab/core/Architect.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace timbrelab::core
{
    namespace
    {
        float lin (float x, float a, float b) { return a + (b - a) * x; }
        float expo (float x, float a, float b) { return a * std::pow (b / a, x); }

        class Writer
        {
        public:
            explicit Writer (InstrumentGraph& g) : graph (g) {}

            /** Escreve o parâmetro, limitado à faixa do catálogo; ignora node ausente. */
            void param (std::string_view node, std::string_view name, float value)
            {
                for (auto& n : graph.nodes)
                {
                    if (n.id != node)
                        continue;
                    const auto* spec = mvpNodeCatalog().find (n.type);
                    if (spec == nullptr)
                        return;
                    for (const auto& p : spec->params)
                        if (p.name == name)
                            n.params[p.name] = std::clamp (value, p.minValue, p.maxValue);
                    return;
                }
            }

            /** Escreve o amount da modulação from → to.param; ignora conexão ausente. */
            void amount (std::string_view from, std::string_view to, std::string_view toParam, float value)
            {
                for (auto& c : graph.connections)
                    if (c.kind == ConnectionKind::mod && c.from == from && c.to == to && c.toParam == toParam)
                        c.amount = value;
            }

        private:
            InstrumentGraph& graph;
        };
    }

    InstrumentGraph applyArchitect (const InstrumentGraph& graph, const TimbreDna& dna)
    {
        InstrumentGraph result = graph;
        Writer w (result);
        const auto f = [&dna] (DnaField field) { return std::clamp (dna[field], 0.0f, 1.0f); };

        // Harmonic Structure + Resonance Profile.
        w.param ("filter", "cutoff", expo (f (DnaField::harmonicTilt), 150.0f, 18000.0f)
                                         * std::exp2 (2.0f * f (DnaField::resonancePosition) - 1.0f));
        const float wave = f (DnaField::harmonicOddEven) > 0.5f ? 1.0f : 0.0f;
        w.param ("oscA", "wave", wave);
        w.param ("oscB", "wave", wave);

        const float h = f (DnaField::harmonicInharmonicity);
        w.param ("fmCarrier", "level", 0.7f * h * h);
        w.param ("fmCarrier", "index", 4.0f * h);
        w.param ("oscA", "level", 0.5f * (1.0f - 0.6f * h));
        w.param ("oscB", "level", 0.5f * (1.0f - 0.6f * h));

        w.param ("filter", "resonance", 0.85f * f (DnaField::resonanceAmount));

        // Spectral Evolution.
        w.amount ("envFilter", "filter", "cutoff", 0.6f * f (DnaField::spectralEvolutionAmount));
        w.param ("envFilter", "decay", expo (f (DnaField::spectralEvolutionTime), 0.05f, 4.0f));

        // Transient Character.
        const float attack = expo (f (DnaField::transientSharpness), 2.0f, 0.001f);
        w.param ("envAmp", "attack", attack);
        w.param ("envFilter", "attack", attack);
        w.amount ("envFm", "fmCarrier", "index", 0.8f * f (DnaField::transientAttackNoise));

        // Amplitude Shape.
        w.param ("envAmp", "decay", expo (f (DnaField::amplitudeShapeDecay), 0.05f, 8.0f));
        w.param ("envAmp", "sustain", f (DnaField::amplitudeShapeSustain));
        const float release = expo (f (DnaField::amplitudeShapeRelease), 0.02f, 10.0f);
        w.param ("envAmp", "release", release);
        w.param ("envFilter", "release", release);

        // Noise Component.
        const float noise = f (DnaField::noiseLevel);
        w.param ("noise", "level", 0.4f * noise * noise);
        w.param ("noise", "color", f (DnaField::noiseColor));

        // Modulation Behavior.
        const float depth = f (DnaField::modulationDepth);
        w.amount ("lfo1", "filter", "cutoff", 0.3f * depth);
        w.amount ("lfo2", "oscA", "detune", 0.05f * depth);
        const float lfo1Rate = expo (f (DnaField::modulationRate), 0.05f, 12.0f);
        w.param ("lfo1", "rate", lfo1Rate);
        w.param ("lfo2", "rate", std::min (20.0f, 1.5f * lfo1Rate));

        // Ensemble.
        const float detune = f (DnaField::ensembleDetune);
        w.param ("oscA", "detune", lin (detune, 0.0f, -25.0f));
        w.param ("oscB", "detune", lin (detune, 0.0f, 25.0f));
        w.param ("amp", "spread", f (DnaField::ensembleWidth));

        // Valores fixos do template.
        w.param ("oscA", "octave", 0.0f);
        w.param ("oscB", "octave", 0.0f);
        w.param ("fmMod", "ratio", 1.4142f);
        w.param ("fmMod", "level", 1.0f);
        w.param ("fmMod", "index", 0.0f);
        w.param ("fmCarrier", "ratio", 1.0f);
        w.param ("filter", "mode", 0.0f);
        w.param ("amp", "gain", 0.8f);
        w.param ("envFilter", "sustain", 0.0f);
        w.param ("envFm", "attack", 0.001f);
        w.param ("envFm", "decay", 0.08f);
        w.param ("envFm", "sustain", 0.0f);
        w.param ("envFm", "release", 0.08f);
        w.param ("lfo1", "shape", 0.0f);
        w.param ("lfo2", "shape", 0.0f);
        w.amount ("envAmp", "amp", "gain", 1.0f);

        return result;
    }
}

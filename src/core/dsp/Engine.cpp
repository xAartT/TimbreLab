#include "timbrelab/dsp/Engine.h"

#include "ModulationMath.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <string>
#include <vector>

namespace timbrelab::dsp
{
    namespace
    {
        constexpr int kMaxNodes = 32;
        constexpr int kMaxParams = 4;
        constexpr int kMaxInputs = 8;
        constexpr int kMaxRoutes = 4;

        constexpr float kHeadroom = 0.25118864f; // −12 dB
        constexpr double kSmoothingSeconds = 0.020;
        constexpr double kStealFadeSeconds = 0.005;
        constexpr double kLoadFadeSeconds = 0.030;
        constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

        enum class Kind { none, oscillator, fmOperator, noise, mixer, filter, amp, envelope, lfo, output };

        // Índices fixos dos parâmetros de cada tipo (independentes da ordem do catálogo).
        namespace slot
        {
            enum Oscillator { oscWave, oscLevel, oscDetune, oscOctave };
            enum Fm { fmRatio, fmIndex, fmLevel };
            enum Noise { noiseLevel, noiseColor };
            enum Filter { filterMode, filterCutoff, filterResonance };
            enum Amp { ampGain, ampSpread };
            enum Envelope { envAttack, envDecay, envSustain, envRelease };
            enum Lfo { lfoRate, lfoShape };
        }

        struct KindInfo
        {
            const char* type;
            Kind kind;
            std::array<const char*, kMaxParams> params;
        };

        constexpr std::array<KindInfo, 9> kKinds {{
            { "oscillator", Kind::oscillator, { "wave", "level", "detune", "octave" } },
            { "fmOperator", Kind::fmOperator, { "ratio", "index", "level", nullptr } },
            { "noise",      Kind::noise,      { "level", "color", nullptr, nullptr } },
            { "mixer",      Kind::mixer,      { nullptr, nullptr, nullptr, nullptr } },
            { "filter",     Kind::filter,     { "mode", "cutoff", "resonance", nullptr } },
            { "amp",        Kind::amp,        { "gain", "spread", nullptr, nullptr } },
            { "envelope",   Kind::envelope,   { "attack", "decay", "sustain", "release" } },
            { "lfo",        Kind::lfo,        { "rate", "shape", nullptr, nullptr } },
            { "output",     Kind::output,     { nullptr, nullptr, nullptr, nullptr } },
        }};

        const KindInfo* findKind (const std::string& type)
        {
            for (const auto& k : kKinds)
                if (type == k.type)
                    return &k;
            return nullptr;
        }

        int findSlot (const KindInfo& info, const std::string& name)
        {
            for (int i = 0; i < kMaxParams; ++i)
                if (info.params[static_cast<std::size_t> (i)] != nullptr && name == info.params[static_cast<std::size_t> (i)])
                    return i;
            return -1;
        }

        struct Route
        {
            int source;
            float amount;
        };

        struct ParamDef
        {
            bool used = false;
            bool logarithmic = false;
            float minValue = 0.0f;
            float maxValue = 1.0f;
            float base = 0.0f;
            std::array<Route, kMaxRoutes> additive {};
            int numAdditive = 0;
            std::array<Route, kMaxRoutes> vca {};
            int numVca = 0;
        };

        struct NodeDef
        {
            Kind kind = Kind::none;
            std::array<ParamDef, kMaxParams> params {};
            std::array<int, kMaxInputs> inputs {};
            int numInputs = 0;
        };

        /** Grafo compilado: imutável depois de publicado. */
        struct Program
        {
            std::uint64_t id = 0;
            std::uint64_t generation = 0; // muda a cada carga de instrumento ou mudança de topologia
            int polyphony = 16;
            int numNodes = 0;
            std::array<NodeDef, kMaxNodes> nodes {};
            std::array<int, kMaxNodes> order {};
            int outputIndex = -1;
            int ampIndex = -1;
            bool hasVcaEnvelope = false;
            std::array<bool, kMaxNodes> isVcaEnvelope {};
        };

        enum class Stage { idle, attack, decay, release };

        struct EnvelopeState
        {
            Stage stage = Stage::idle;
            float value = 0.0f;
            long releaseSamples = 0;
            float decayParam = -1.0f, decayCoef = 0.0f;
            float releaseParam = -1.0f, releaseCoef = 0.0f;
        };

        struct Voice
        {
            bool active = false;
            bool held = false;
            int note = -1;
            float velocityGain = 0.0f;
            float side = 1.0f;
            std::uint64_t startOrder = 0;
            const Program* program = nullptr;

            // Fade-out (roubo ou carga de instrumento).
            int fadeRemaining = 0;
            int fadeTotal = 0;
            bool fadingForLoad = false;
            bool stealing = false;
            int pendingNote = -1;
            int pendingVelocity = 0;

            // Estado por node.
            std::array<float, kMaxNodes> out {};
            std::array<float, kMaxNodes> phase {};
            std::array<float, kMaxNodes> ic1 {};
            std::array<float, kMaxNodes> ic2 {};
            std::array<float, kMaxNodes> lowpass {};
            std::array<EnvelopeState, kMaxNodes> env {};
            std::uint32_t rng = 1;
        };

        float noteHz (int note)
        {
            return 440.0f * std::exp2 ((static_cast<float> (note) - 69.0f) / 12.0f);
        }

        float polyBlep (float t, float dt)
        {
            if (t < dt)
            {
                t /= dt;
                return t + t - t * t - 1.0f;
            }
            if (t > 1.0f - dt)
            {
                t = (t - 1.0f) / dt;
                return t * t + t + t + 1.0f;
            }
            return 0.0f;
        }

        float wrap (float phase)
        {
            return phase - std::floor (phase);
        }

        int roundedIndex (float value, int maxIndex)
        {
            return std::clamp (static_cast<int> (std::lround (value)), 0, maxIndex);
        }

        std::vector<std::string> topologySignature (const core::InstrumentGraph& graph)
        {
            std::vector<std::string> sig;
            for (const auto& n : graph.nodes)
                sig.push_back ("n:" + n.id + ":" + n.type);
            for (const auto& c : graph.connections)
                sig.push_back ((c.kind == core::ConnectionKind::audio ? "a:" : "m:") + c.from + ">" + c.to + "." + c.toPort + c.toParam);
            return sig;
        }
    }

    //==============================================================================
    struct Engine::Impl
    {
        double sampleRate = 48000.0;
        std::array<Voice, kMaxVoices> voices {};
        const Program* current = nullptr;

        std::array<std::array<float, kMaxParams>, kMaxNodes> smoothed {};
        std::array<std::array<float, kMaxParams>, kMaxNodes> smoothStep {};
        int rampRemaining = 0;

        std::atomic<float> masterDbTarget { 0.0f };
        float masterDbApplied = 0.0f;
        float masterGain = 1.0f;
        float masterStep = 0.0f;
        int masterRamp = 0;

        std::uint64_t noteCounter = 0;
        float nextSide = 1.0f;

        // Entrega sem lock: o áudio lê `pending`; ids só crescem.
        std::atomic<Program*> pending { nullptr };
        std::atomic<std::uint64_t> oldestInUse { 0 };
        std::atomic<int> activeVoices { 0 };

        // Thread de mensagens.
        std::vector<std::unique_ptr<Program>> programs;
        std::uint64_t nextId = 1;
        std::uint64_t generation = 0;
        std::vector<std::string> lastSignature;

        //==============================================================================
        // Thread de mensagens

        std::unique_ptr<Program> compile (const core::InstrumentGraph& graph, int polyphony) const
        {
            auto p = std::make_unique<Program>();
            p->polyphony = std::clamp (polyphony, 1, kMaxVoices);
            p->numNodes = std::min (static_cast<int> (graph.nodes.size()), kMaxNodes);

            std::map<std::string, int> indexOf;
            std::array<const KindInfo*, kMaxNodes> infos {};
            const auto& catalog = core::mvpNodeCatalog();

            for (int i = 0; i < p->numNodes; ++i)
            {
                const auto& node = graph.nodes[static_cast<std::size_t> (i)];
                indexOf[node.id] = i;
                const auto* info = findKind (node.type);
                const auto* spec = catalog.find (node.type);
                infos[static_cast<std::size_t> (i)] = info;
                auto& def = p->nodes[static_cast<std::size_t> (i)];
                if (info == nullptr || spec == nullptr)
                    continue;

                def.kind = info->kind;
                for (const auto& ps : spec->params)
                {
                    const int s = findSlot (*info, ps.name);
                    if (s < 0)
                        continue;
                    auto& param = def.params[static_cast<std::size_t> (s)];
                    param.used = true;
                    param.logarithmic = (info->kind == Kind::filter && s == slot::filterCutoff)
                                     || (info->kind == Kind::lfo && s == slot::lfoRate);
                    param.minValue = ps.minValue;
                    param.maxValue = ps.maxValue;
                    const auto it = node.params.find (ps.name);
                    const float value = it != node.params.end() ? it->second : ps.defaultValue;
                    param.base = std::clamp (value, ps.minValue, ps.maxValue);
                }
            }

            std::array<std::vector<int>, kMaxNodes> audioTargets {};
            for (const auto& c : graph.connections)
            {
                const auto from = indexOf.find (c.from);
                const auto to = indexOf.find (c.to);
                if (from == indexOf.end() || to == indexOf.end())
                    continue;
                auto& target = p->nodes[static_cast<std::size_t> (to->second)];

                if (c.kind == core::ConnectionKind::audio)
                {
                    if (target.numInputs < kMaxInputs)
                        target.inputs[static_cast<std::size_t> (target.numInputs++)] = from->second;
                    audioTargets[static_cast<std::size_t> (from->second)].push_back (to->second);
                    continue;
                }

                const auto* info = infos[static_cast<std::size_t> (to->second)];
                const int s = info != nullptr ? findSlot (*info, c.toParam) : -1;
                if (s < 0 || c.amount == 0.0f)
                    continue;

                auto& param = target.params[static_cast<std::size_t> (s)];
                const bool sourceIsEnvelope = p->nodes[static_cast<std::size_t> (from->second)].kind == Kind::envelope;
                if (target.kind == Kind::amp && s == slot::ampGain && sourceIsEnvelope)
                {
                    if (param.numVca < kMaxRoutes)
                    {
                        param.vca[static_cast<std::size_t> (param.numVca++)] = { from->second, c.amount };
                        p->isVcaEnvelope[static_cast<std::size_t> (from->second)] = true;
                        p->hasVcaEnvelope = true;
                    }
                }
                else if (param.numAdditive < kMaxRoutes)
                {
                    param.additive[static_cast<std::size_t> (param.numAdditive++)] = { from->second, c.amount };
                }
            }

            // Ordem: fontes de modulação primeiro, depois os nodes de áudio em ordem topológica.
            int count = 0;
            std::array<bool, kMaxNodes> placed {};
            for (int i = 0; i < p->numNodes; ++i)
            {
                const auto kind = p->nodes[static_cast<std::size_t> (i)].kind;
                if (kind == Kind::envelope || kind == Kind::lfo)
                {
                    p->order[static_cast<std::size_t> (count++)] = i;
                    placed[static_cast<std::size_t> (i)] = true;
                }
            }

            std::array<int, kMaxNodes> indegree {};
            for (int i = 0; i < p->numNodes; ++i)
                for (const int t : audioTargets[static_cast<std::size_t> (i)])
                    ++indegree[static_cast<std::size_t> (t)];

            for (bool progress = true; progress;)
            {
                progress = false;
                for (int i = 0; i < p->numNodes; ++i)
                {
                    if (placed[static_cast<std::size_t> (i)] || indegree[static_cast<std::size_t> (i)] > 0)
                        continue;
                    placed[static_cast<std::size_t> (i)] = true;
                    p->order[static_cast<std::size_t> (count++)] = i;
                    for (const int t : audioTargets[static_cast<std::size_t> (i)])
                        --indegree[static_cast<std::size_t> (t)];
                    progress = true;
                }
            }
            for (int i = 0; i < p->numNodes; ++i) // ciclo (grafo inválido): mantém tudo executável
                if (! placed[static_cast<std::size_t> (i)])
                    p->order[static_cast<std::size_t> (count++)] = i;

            for (int i = 0; i < p->numNodes; ++i)
            {
                const auto kind = p->nodes[static_cast<std::size_t> (i)].kind;
                if (kind == Kind::output && p->outputIndex < 0)
                    p->outputIndex = i;
                if (kind == Kind::amp && p->ampIndex < 0)
                    p->ampIndex = i;
            }

            return p;
        }

        void publish (std::unique_ptr<Program> program)
        {
            const auto inUse = oldestInUse.load (std::memory_order_acquire);
            const auto* latest = pending.load (std::memory_order_acquire);
            std::erase_if (programs, [&] (const auto& p) { return p->id < inUse && p.get() != latest; });

            program->id = nextId++;
            auto* raw = program.get();
            programs.push_back (std::move (program));
            pending.store (raw, std::memory_order_release);
        }

        //==============================================================================
        // Thread de áudio

        int samples (double seconds) const
        {
            return std::max (1, static_cast<int> (std::lround (seconds * sampleRate)));
        }

        float baseOf (const Voice& v, int node, int s) const
        {
            if (v.program == current)
                return smoothed[static_cast<std::size_t> (node)][static_cast<std::size_t> (s)];
            return v.program->nodes[static_cast<std::size_t> (node)].params[static_cast<std::size_t> (s)].base;
        }

        float paramValue (const Voice& v, int node, int s) const
        {
            const auto& def = v.program->nodes[static_cast<std::size_t> (node)].params[static_cast<std::size_t> (s)];
            float value = baseOf (v, node, s);

            if (def.numAdditive > 0)
            {
                float sum = 0.0f;
                for (int r = 0; r < def.numAdditive; ++r)
                    sum += def.additive[static_cast<std::size_t> (r)].amount * v.out[static_cast<std::size_t> (def.additive[static_cast<std::size_t> (r)].source)];
                value = detail::additive (def.logarithmic, def.minValue, def.maxValue, value, sum);
            }
            for (int r = 0; r < def.numVca; ++r)
            {
                const auto& route = def.vca[static_cast<std::size_t> (r)];
                value *= 1.0f - route.amount + route.amount * v.out[static_cast<std::size_t> (route.source)];
            }
            return value;
        }

        void switchTo (const Program* next)
        {
            if (current == nullptr)
            {
                current = next;
                resetSmoothing();
                return;
            }

            if (next->generation != current->generation)
            {
                for (auto& v : voices)
                    if (v.active)
                        startFade (v, samples (kLoadFadeSeconds), true);
                current = next;
                resetSmoothing();
                return;
            }

            for (auto& v : voices)
                if (v.program == current)
                    v.program = next;

            rampRemaining = samples (kSmoothingSeconds);
            for (int n = 0; n < next->numNodes; ++n)
                for (int s = 0; s < kMaxParams; ++s)
                {
                    const auto target = next->nodes[static_cast<std::size_t> (n)].params[static_cast<std::size_t> (s)].base;
                    auto& value = smoothed[static_cast<std::size_t> (n)][static_cast<std::size_t> (s)];
                    smoothStep[static_cast<std::size_t> (n)][static_cast<std::size_t> (s)] = (target - value) / static_cast<float> (rampRemaining);
                }
            current = next;
        }

        void resetSmoothing()
        {
            rampRemaining = 0;
            for (int n = 0; n < kMaxNodes; ++n)
                for (int s = 0; s < kMaxParams; ++s)
                    smoothed[static_cast<std::size_t> (n)][static_cast<std::size_t> (s)] =
                        n < current->numNodes ? current->nodes[static_cast<std::size_t> (n)].params[static_cast<std::size_t> (s)].base : 0.0f;
        }

        void advanceSmoothing()
        {
            if (rampRemaining <= 0)
                return;
            if (--rampRemaining == 0)
            {
                resetSmoothing(); // chega exatamente aos valores do programa atual
                return;
            }
            for (int n = 0; n < current->numNodes; ++n)
                for (int s = 0; s < kMaxParams; ++s)
                    smoothed[static_cast<std::size_t> (n)][static_cast<std::size_t> (s)] += smoothStep[static_cast<std::size_t> (n)][static_cast<std::size_t> (s)];
        }

        void advanceMaster()
        {
            const float db = masterDbTarget.load (std::memory_order_relaxed);
            if (db != masterDbApplied)
            {
                masterDbApplied = db;
                masterRamp = samples (kSmoothingSeconds);
                masterStep = (std::pow (10.0f, db / 20.0f) - masterGain) / static_cast<float> (masterRamp);
            }
            if (masterRamp > 0)
            {
                masterGain += masterStep;
                if (--masterRamp == 0)
                    masterGain = std::pow (10.0f, masterDbApplied / 20.0f);
            }
        }

        //==============================================================================
        // Vozes

        void startFade (Voice& v, int length, bool forLoad)
        {
            v.fadingForLoad = v.fadingForLoad || forLoad;
            if (v.fadeRemaining > 0)
                return; // já em fade: mantém o fade em curso
            v.fadeTotal = length;
            v.fadeRemaining = length;
        }

        void startNote (Voice& v, int voiceIndex, int note, int velocity)
        {
            v = Voice {};
            v.active = true;
            v.held = true;
            v.note = note;
            const float vel = static_cast<float> (velocity) / 127.0f;
            v.velocityGain = vel * vel;
            v.side = nextSide;
            nextSide = -nextSide;
            v.startOrder = ++noteCounter;
            v.program = current;
            v.rng = 0x9e3779b9u * static_cast<std::uint32_t> (voiceIndex + 1) ^ static_cast<std::uint32_t> (note * 7919 + 1);
            if (v.rng == 0)
                v.rng = 1;

            for (int n = 0; n < current->numNodes; ++n)
                if (current->nodes[static_cast<std::size_t> (n)].kind == Kind::envelope)
                    v.env[static_cast<std::size_t> (n)].stage = Stage::attack;
        }

        void retrigger (Voice& v, int velocity)
        {
            const float vel = static_cast<float> (velocity) / 127.0f;
            v.velocityGain = vel * vel;
            v.held = true;
            for (int n = 0; n < v.program->numNodes; ++n)
                if (v.program->nodes[static_cast<std::size_t> (n)].kind == Kind::envelope)
                {
                    auto& e = v.env[static_cast<std::size_t> (n)];
                    e.stage = Stage::attack;
                    e.releaseSamples = 0;
                }
        }

        void releaseVoice (Voice& v)
        {
            v.held = false;
            if (! v.program->hasVcaEnvelope)
            {
                startFade (v, samples (kStealFadeSeconds), false);
                return;
            }
            for (int n = 0; n < v.program->numNodes; ++n)
                if (v.program->nodes[static_cast<std::size_t> (n)].kind == Kind::envelope)
                {
                    auto& e = v.env[static_cast<std::size_t> (n)];
                    if (e.stage != Stage::idle)
                    {
                        e.stage = Stage::release;
                        e.releaseSamples = 0;
                    }
                }
        }

        void noteOn (int note, int velocity)
        {
            if (current == nullptr)
                return;
            if (velocity <= 0)
            {
                noteOff (note);
                return;
            }

            for (auto& v : voices)
                if (v.active && ! v.fadingForLoad && ! v.stealing && v.note == note && v.fadeRemaining == 0)
                {
                    retrigger (v, velocity);
                    return;
                }

            int allocated = 0;
            for (const auto& v : voices)
                if (v.active && ! v.fadingForLoad)
                    ++allocated;

            if (allocated < current->polyphony)
            {
                for (int i = 0; i < kMaxVoices; ++i)
                    if (! voices[static_cast<std::size_t> (i)].active)
                    {
                        startNote (voices[static_cast<std::size_t> (i)], i, note, velocity);
                        return;
                    }

                // Só restam vozes em fade de carga: reutiliza a mais próxima do fim.
                int best = 0;
                for (int i = 1; i < kMaxVoices; ++i)
                    if (voices[static_cast<std::size_t> (i)].fadeRemaining < voices[static_cast<std::size_t> (best)].fadeRemaining)
                        best = i;
                startNote (voices[static_cast<std::size_t> (best)], best, note, velocity);
                return;
            }

            // Roubo: a mais antiga em release; senão a mais antiga.
            int victim = -1;
            for (int pass = 0; pass < 2 && victim < 0; ++pass)
                for (int i = 0; i < kMaxVoices; ++i)
                {
                    const auto& v = voices[static_cast<std::size_t> (i)];
                    if (! v.active || v.fadingForLoad || v.stealing || (pass == 0 && v.held))
                        continue;
                    if (victim < 0 || v.startOrder < voices[static_cast<std::size_t> (victim)].startOrder)
                        victim = i;
                }

            if (victim < 0) // todas já estão sendo roubadas: troca a nota pendente da mais antiga
                for (int i = 0; i < kMaxVoices; ++i)
                    if (voices[static_cast<std::size_t> (i)].active && voices[static_cast<std::size_t> (i)].stealing
                        && (victim < 0 || voices[static_cast<std::size_t> (i)].startOrder < voices[static_cast<std::size_t> (victim)].startOrder))
                        victim = i;
            if (victim < 0)
                return;

            auto& v = voices[static_cast<std::size_t> (victim)];
            v.stealing = true;
            v.pendingNote = note;
            v.pendingVelocity = velocity;
            startFade (v, samples (kStealFadeSeconds), false);
        }

        void noteOff (int note)
        {
            for (auto& v : voices)
            {
                if (! v.active)
                    continue;
                if (v.stealing && v.pendingNote == note)
                {
                    v.pendingNote = -1;
                    continue;
                }
                if (! v.stealing && v.held && v.note == note)
                    releaseVoice (v);
            }
        }

        void finishFade (Voice& v, int index)
        {
            const int note = v.pendingNote;
            const int velocity = v.pendingVelocity;
            const bool start = v.stealing && note >= 0 && current != nullptr;
            v = Voice {};
            if (start)
                startNote (v, index, note, velocity);
        }

        //==============================================================================
        // Nodes

        float envelope (Voice& v, int n)
        {
            auto& e = v.env[static_cast<std::size_t> (n)];
            const auto sr = static_cast<float> (sampleRate);

            switch (e.stage)
            {
                case Stage::idle:
                    e.value = 0.0f;
                    break;
                case Stage::attack:
                    e.value += 1.0f / (std::max (baseOf (v, n, slot::envAttack), 1e-4f) * sr);
                    if (e.value >= 1.0f)
                    {
                        e.value = 1.0f;
                        e.stage = Stage::decay;
                    }
                    break;
                case Stage::decay:
                {
                    const float decay = baseOf (v, n, slot::envDecay);
                    if (decay != e.decayParam)
                    {
                        e.decayParam = decay;
                        e.decayCoef = std::pow (0.001f, 1.0f / (std::max (decay, 1e-4f) * sr));
                    }
                    const float sustain = baseOf (v, n, slot::envSustain);
                    e.value = sustain + (e.value - sustain) * e.decayCoef;
                    break;
                }
                case Stage::release:
                {
                    const float release = baseOf (v, n, slot::envRelease);
                    if (release != e.releaseParam)
                    {
                        e.releaseParam = release;
                        e.releaseCoef = std::pow (0.001f, 1.0f / (std::max (release, 1e-4f) * sr));
                    }
                    e.value *= e.releaseCoef;
                    if (static_cast<float> (++e.releaseSamples) >= release * sr)
                    {
                        e.value = 0.0f;
                        e.stage = Stage::idle;
                    }
                    break;
                }
            }
            return e.value;
        }

        float lfo (Voice& v, int n)
        {
            auto& phase = v.phase[static_cast<std::size_t> (n)];
            float value = 0.0f;
            switch (roundedIndex (paramValue (v, n, slot::lfoShape), 3))
            {
                case 0: value = std::sin (kTwoPi * phase); break;
                case 1: value = 1.0f - 4.0f * std::abs (phase - 0.5f); break;
                case 2: value = phase < 0.5f ? 1.0f : -1.0f; break;
                default: value = 2.0f * phase - 1.0f; break;
            }
            phase = wrap (phase + paramValue (v, n, slot::lfoRate) / static_cast<float> (sampleRate));
            return value;
        }

        float inputSum (const Voice& v, const NodeDef& def) const
        {
            float sum = 0.0f;
            for (int i = 0; i < def.numInputs; ++i)
                sum += v.out[static_cast<std::size_t> (def.inputs[static_cast<std::size_t> (i)])];
            return sum;
        }

        float oscillator (Voice& v, int n)
        {
            const float freq = noteHz (v.note) * std::exp2 (paramValue (v, n, slot::oscOctave))
                             * std::exp2 (paramValue (v, n, slot::oscDetune) / 1200.0f);
            const float dt = std::min (freq / static_cast<float> (sampleRate), 0.5f);
            auto& phase = v.phase[static_cast<std::size_t> (n)];

            float value = 0.0f;
            switch (roundedIndex (paramValue (v, n, slot::oscWave), 3))
            {
                case 0:
                    value = 2.0f * phase - 1.0f - polyBlep (phase, dt);
                    break;
                case 1:
                    value = (phase < 0.5f ? 1.0f : -1.0f) + polyBlep (phase, dt) - polyBlep (wrap (phase + 0.5f), dt);
                    break;
                case 2:
                    value = 1.0f - 4.0f * std::abs (phase - 0.5f);
                    break;
                default:
                    value = std::sin (kTwoPi * phase);
                    break;
            }
            phase = wrap (phase + dt);
            return paramValue (v, n, slot::oscLevel) * value;
        }

        float fmOperator (Voice& v, int n, const NodeDef& def)
        {
            auto& phase = v.phase[static_cast<std::size_t> (n)];
            const float value = paramValue (v, n, slot::fmLevel)
                              * std::sin (kTwoPi * phase + paramValue (v, n, slot::fmIndex) * inputSum (v, def));
            const float freq = noteHz (v.note) * paramValue (v, n, slot::fmRatio);
            phase = wrap (phase + std::min (freq / static_cast<float> (sampleRate), 0.5f));
            return value;
        }

        float noise (Voice& v, int n)
        {
            v.rng ^= v.rng << 13;
            v.rng ^= v.rng >> 17;
            v.rng ^= v.rng << 5;
            const float white = static_cast<float> (v.rng) * (2.0f / 4294967295.0f) - 1.0f;

            const float color = paramValue (v, n, slot::noiseColor);
            float shaped = white;
            if (color < 1.0f)
            {
                const float nyquist = 0.5f * static_cast<float> (sampleRate);
                const float cutoff = 200.0f * std::pow (nyquist / 200.0f, color);
                const float a = 1.0f - std::exp (-kTwoPi * cutoff / static_cast<float> (sampleRate));
                auto& lp = v.lowpass[static_cast<std::size_t> (n)];
                lp += a * (white - lp);
                shaped = lp;
            }
            return paramValue (v, n, slot::noiseLevel) * shaped;
        }

        float filter (Voice& v, int n, const NodeDef& def)
        {
            const auto sr = static_cast<float> (sampleRate);
            const float cutoff = std::clamp (paramValue (v, n, slot::filterCutoff), 20.0f, 0.45f * sr);
            const float q = 0.5f * std::pow (40.0f, paramValue (v, n, slot::filterResonance));
            const float k = 1.0f / q;
            const float g = std::tan (std::numbers::pi_v<float> * cutoff / sr);

            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;

            auto& ic1 = v.ic1[static_cast<std::size_t> (n)];
            auto& ic2 = v.ic2[static_cast<std::size_t> (n)];
            const float x = inputSum (v, def);
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;

            switch (roundedIndex (paramValue (v, n, slot::filterMode), 2))
            {
                case 0: return v2;                 // LP
                case 1: return k * v1;             // BP (pico em 0 dB)
                default: return x - k * v1 - v2;   // HP
            }
        }

        /** Renderiza uma amostra da voz; devolve o sinal mono e a posição estéreo. */
        float renderVoice (Voice& v, float& pan)
        {
            const auto& p = *v.program;
            for (int o = 0; o < p.numNodes; ++o)
            {
                const int n = p.order[static_cast<std::size_t> (o)];
                const auto& def = p.nodes[static_cast<std::size_t> (n)];
                float value = 0.0f;
                switch (def.kind)
                {
                    case Kind::envelope:   value = envelope (v, n); break;
                    case Kind::lfo:        value = lfo (v, n); break;
                    case Kind::oscillator: value = oscillator (v, n); break;
                    case Kind::fmOperator: value = fmOperator (v, n, def); break;
                    case Kind::noise:      value = noise (v, n); break;
                    case Kind::mixer:      value = inputSum (v, def); break;
                    case Kind::filter:     value = filter (v, n, def); break;
                    case Kind::amp:        value = inputSum (v, def) * paramValue (v, n, slot::ampGain) * v.velocityGain; break;
                    case Kind::output:     value = inputSum (v, def); break;
                    case Kind::none:       break;
                }
                v.out[static_cast<std::size_t> (n)] = value;
            }

            pan = p.ampIndex >= 0 ? paramValue (v, p.ampIndex, slot::ampSpread) * v.side : 0.0f;
            return p.outputIndex >= 0 ? v.out[static_cast<std::size_t> (p.outputIndex)] : 0.0f;
        }

        bool voiceFinished (const Voice& v) const
        {
            if (v.held || ! v.program->hasVcaEnvelope)
                return false;
            for (int n = 0; n < v.program->numNodes; ++n)
                if (v.program->isVcaEnvelope[static_cast<std::size_t> (n)] && v.env[static_cast<std::size_t> (n)].stage != Stage::idle)
                    return false;
            return true;
        }

        void process (float* left, float* right, int numSamples, std::span<const NoteEvent> events)
        {
            if (auto* next = pending.load (std::memory_order_acquire); next != nullptr && next != current)
                switchTo (next);

            constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;

            for (int i = 0; i < numSamples; ++i)
            {
                for (const auto& e : events)
                {
                    const int offset = std::clamp (e.sampleOffset, 0, std::max (0, numSamples - 1));
                    if (offset != i)
                        continue;
                    if (e.type == NoteEvent::Type::noteOn)
                        noteOn (e.note, e.velocity);
                    else
                        noteOff (e.note);
                }

                advanceMaster();
                advanceSmoothing();

                float l = 0.0f, r = 0.0f;
                for (int vi = 0; vi < kMaxVoices; ++vi)
                {
                    auto& v = voices[static_cast<std::size_t> (vi)];
                    if (! v.active)
                        continue;

                    float pan = 0.0f;
                    float sample = renderVoice (v, pan);

                    if (v.fadeRemaining > 0)
                    {
                        sample *= static_cast<float> (v.fadeRemaining) / static_cast<float> (v.fadeTotal);
                        if (--v.fadeRemaining == 0)
                        {
                            finishFade (v, vi);
                            continue;
                        }
                    }

                    const float angle = (std::clamp (pan, -1.0f, 1.0f) + 1.0f) * (halfPi * 0.5f);
                    l += sample * std::cos (angle);
                    r += sample * std::cos (halfPi - angle);

                    if (voiceFinished (v))
                        v = Voice {};
                }

                left[i] = l * kHeadroom * masterGain;
                right[i] = r * kHeadroom * masterGain;
            }

            std::uint64_t oldest = current != nullptr ? current->id : 0;
            int active = 0;
            for (const auto& v : voices)
                if (v.active)
                {
                    ++active;
                    oldest = std::min (oldest, v.program->id);
                }
            activeVoices.store (active, std::memory_order_relaxed);
            oldestInUse.store (oldest, std::memory_order_release);
        }
    };

    //==============================================================================
    Engine::Engine() : impl (std::make_unique<Impl>()) {}
    Engine::~Engine() = default;

    void Engine::prepare (double sampleRate, int)
    {
        impl->sampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
        for (auto& v : impl->voices)
            v = Voice {};
        impl->masterRamp = 0;
        impl->masterDbApplied = impl->masterDbTarget.load();
        impl->masterGain = std::pow (10.0f, impl->masterDbApplied / 20.0f);
        impl->activeVoices.store (0);
        if (impl->current != nullptr)
            impl->resetSmoothing();
    }

    void Engine::loadInstrument (const core::InstrumentGraph& graph, int polyphony)
    {
        auto program = impl->compile (graph, polyphony);
        program->generation = ++impl->generation;
        impl->lastSignature = topologySignature (graph);
        impl->publish (std::move (program));
    }

    void Engine::updateParameters (const core::InstrumentGraph& graph)
    {
        const auto* latest = impl->pending.load (std::memory_order_acquire);
        auto signature = topologySignature (graph);
        auto program = impl->compile (graph, latest != nullptr ? latest->polyphony : 16);

        if (latest == nullptr || signature != impl->lastSignature)
            program->generation = ++impl->generation; // topologia diferente: tratada como carga
        else
            program->generation = latest->generation;

        impl->lastSignature = std::move (signature);
        impl->publish (std::move (program));
    }

    void Engine::setMasterDb (float db)
    {
        impl->masterDbTarget.store (db, std::memory_order_relaxed);
    }

    void Engine::process (float* left, float* right, int numSamples, std::span<const NoteEvent> events)
    {
        impl->process (left, right, numSamples, events);
    }

    int Engine::activeVoiceCount() const
    {
        return impl->activeVoices.load (std::memory_order_relaxed);
    }
}

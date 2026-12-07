#include "timbrelab/core/Graph.h"

#include <algorithm>
#include <functional>
#include <set>
#include <utility>

namespace timbrelab::core
{
    NodeCatalog::NodeCatalog (std::vector<NodeTypeSpec> typesToUse)
        : types (std::move (typesToUse))
    {
    }

    const NodeTypeSpec* NodeCatalog::find (std::string_view type) const
    {
        const auto it = std::find_if (types.begin(), types.end(), [type] (const auto& t) { return t.type == type; });
        return it != types.end() ? &*it : nullptr;
    }

    namespace
    {
        const ParamSpec* findParam (const NodeTypeSpec& spec, std::string_view name)
        {
            const auto it = std::find_if (spec.params.begin(), spec.params.end(),
                                          [name] (const auto& p) { return p.name == name; });
            return it != spec.params.end() ? &*it : nullptr;
        }

        bool contains (const std::vector<std::string>& items, std::string_view value)
        {
            return std::find (items.begin(), items.end(), value) != items.end();
        }

        bool hasAudioCycle (const InstrumentGraph& graph)
        {
            std::map<std::string, std::vector<std::string>> edges;
            for (const auto& c : graph.connections)
                if (c.kind == ConnectionKind::audio)
                    edges[c.from].push_back (c.to);

            enum class Mark { none, visiting, done };
            std::map<std::string, Mark> marks;

            std::function<bool (const std::string&)> visit = [&] (const std::string& id) {
                auto& mark = marks[id];
                if (mark == Mark::visiting)
                    return true;
                if (mark == Mark::done)
                    return false;
                mark = Mark::visiting;
                for (const auto& next : edges[id])
                    if (visit (next))
                        return true;
                marks[id] = Mark::done;
                return false;
            };

            for (const auto& [from, targets] : edges)
                if (visit (from))
                    return true;
            return false;
        }
    }

    std::vector<GraphIssue> validate (const InstrumentGraph& graph, const NodeCatalog& catalog)
    {
        std::vector<GraphIssue> issues;
        auto report = [&issues] (GraphErrorCode code, std::string detail) {
            issues.push_back ({ code, std::move (detail) });
        };

        // Nodes: IDs únicos, tipos existentes, parâmetros conhecidos e dentro da faixa.
        std::map<std::string, const NodeTypeSpec*> nodeTypes;
        int outputs = 0;

        for (const auto& node : graph.nodes)
        {
            if (nodeTypes.contains (node.id))
                report (GraphErrorCode::duplicateNodeId, "ID de node duplicado: " + node.id);

            const auto* spec = catalog.find (node.type);
            nodeTypes[node.id] = spec;

            if (node.type == "output")
                ++outputs;

            if (spec == nullptr)
            {
                report (GraphErrorCode::unknownNodeType, "tipo de node inexistente: " + node.type + " (" + node.id + ")");
                continue;
            }

            for (const auto& [name, value] : node.params)
            {
                const auto* param = findParam (*spec, name);
                if (param == nullptr)
                    report (GraphErrorCode::unknownParam, "parâmetro inexistente: " + node.id + "." + name);
                else if (value < param->minValue || value > param->maxValue)
                    report (GraphErrorCode::paramOutOfRange, "parâmetro fora da faixa: " + node.id + "." + name);
            }
        }

        if (outputs != 1)
            report (GraphErrorCode::outputCount,
                    "o grafo deve ter exatamente um node output (tem " + std::to_string (outputs) + ")");

        // Conexões: nodes, portas e parâmetros existentes.
        for (const auto& c : graph.connections)
        {
            const auto from = nodeTypes.find (c.from);
            const auto to = nodeTypes.find (c.to);

            if (from == nodeTypes.end())
                report (GraphErrorCode::unknownNode, "conexão a partir de node inexistente: " + c.from);
            if (to == nodeTypes.end())
            {
                report (GraphErrorCode::unknownNode, "conexão para node inexistente: " + c.to);
                continue;
            }

            const auto* target = to->second;
            if (target == nullptr)
                continue; // tipo inexistente já reportado

            if (c.kind == ConnectionKind::audio)
            {
                if (! contains (target->audioInputs, c.toPort))
                    report (GraphErrorCode::unknownPort, "porta de áudio inexistente: " + c.to + "." + c.toPort);
            }
            else if (findParam (*target, c.toParam) == nullptr)
            {
                report (GraphErrorCode::unknownParam, "modulação para parâmetro inexistente: " + c.to + "." + c.toParam);
            }
        }

        if (hasAudioCycle (graph))
            report (GraphErrorCode::audioCycle, "conexões de áudio formam um ciclo");

        return issues;
    }

    const NodeCatalog& mvpNodeCatalog()
    {
        // Catálogo inicial do MVP; nomes e faixas serão refinados com o DSP.
        static const NodeCatalog catalog ({
            { "oscillator", {}, { "out" }, {
                { "wave",   0.0f,    3.0f, 0.0f, false }, // 0 saw, 1 square, 2 triangle, 3 sine
                { "level",  0.0f,    1.0f, 0.8f, true },
                { "detune", -100.0f, 100.0f, 0.0f, true }, // cents
                { "octave", -3.0f,   3.0f, 0.0f, false },
            } },
            { "fmOperator", { "phase" }, { "out" }, {
                { "ratio", 0.25f, 16.0f, 1.0f, false },
                { "index", 0.0f,  10.0f, 0.0f, true },
                { "level", 0.0f,  1.0f,  0.0f, true },
            } },
            { "noise", {}, { "out" }, {
                { "level", 0.0f, 1.0f, 0.0f, true },
                { "color", 0.0f, 1.0f, 0.5f, true },
            } },
            { "mixer", { "in1", "in2", "in3", "in4" }, { "out" }, {} },
            { "filter", { "in" }, { "out" }, {
                { "mode",      0.0f,  2.0f,     0.0f,     false }, // 0 LP, 1 BP, 2 HP
                { "cutoff",    20.0f, 20000.0f, 20000.0f, true },  // Hz
                { "resonance", 0.0f,  1.0f,     0.1f,     true },
            } },
            { "amp", { "in" }, { "out" }, {
                { "gain",   0.0f, 1.0f, 0.8f, true },
                { "spread", 0.0f, 1.0f, 0.0f, true }, // largura estéreo
            } },
            { "envelope", {}, {}, {
                { "attack",  0.001f, 10.0f, 0.01f, false }, // s
                { "decay",   0.001f, 10.0f, 0.3f,  false },
                { "sustain", 0.0f,   1.0f,  0.7f,  false },
                { "release", 0.001f, 20.0f, 0.5f,  false },
            } },
            { "lfo", {}, {}, {
                { "rate",  0.01f, 20.0f, 1.0f, true }, // Hz
                { "shape", 0.0f,  3.0f,  0.0f, false },
            } },
            { "output", { "in" }, {}, {} },
        });
        return catalog;
    }

    InstrumentGraph mvpTemplate()
    {
        const auto& catalog = mvpNodeCatalog();

        auto node = [&catalog] (std::string id, std::string type) {
            Node n { std::move (id), std::move (type), {} };
            for (const auto& p : catalog.find (n.type)->params)
                n.params[p.name] = p.defaultValue;
            return n;
        };

        auto audio = [] (std::string from, std::string to, std::string port) {
            return Connection { ConnectionKind::audio, std::move (from), std::move (to), std::move (port), {}, 0.0f };
        };

        auto mod = [] (std::string from, std::string to, std::string param, float amount) {
            return Connection { ConnectionKind::mod, std::move (from), std::move (to), {}, std::move (param), amount };
        };

        InstrumentGraph g;
        g.nodes = {
            node ("oscA", "oscillator"), node ("oscB", "oscillator"),
            node ("fmMod", "fmOperator"), node ("fmCarrier", "fmOperator"),
            node ("noise", "noise"), node ("mixer", "mixer"), node ("filter", "filter"), node ("amp", "amp"),
            node ("envAmp", "envelope"), node ("envFilter", "envelope"), node ("envFm", "envelope"),
            node ("lfo1", "lfo"), node ("lfo2", "lfo"), node ("output", "output"),
        };
        g.connections = {
            audio ("oscA", "mixer", "in1"),
            audio ("oscB", "mixer", "in2"),
            audio ("fmCarrier", "mixer", "in3"),
            audio ("noise", "mixer", "in4"),
            audio ("fmMod", "fmCarrier", "phase"),
            audio ("mixer", "filter", "in"),
            audio ("filter", "amp", "in"),
            audio ("amp", "output", "in"),
            mod ("envAmp", "amp", "gain", 1.0f),
            mod ("envFilter", "filter", "cutoff", 0.0f),
            mod ("envFm", "fmCarrier", "index", 0.0f),
            mod ("lfo1", "filter", "cutoff", 0.0f),
            mod ("lfo2", "oscA", "detune", 0.0f),
        };
        return g;
    }
}

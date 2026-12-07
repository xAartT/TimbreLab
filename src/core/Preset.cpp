#include "timbrelab/core/Preset.h"

#include "timbrelab/core/Architect.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <utility>

namespace timbrelab::core
{
    namespace
    {
        using Json = nlohmann::ordered_json;

        constexpr std::string_view kFormat = "timbrelab.preset";
        constexpr std::uint32_t kGeneratorVersion = 1;

        constexpr std::array<std::string_view, 2> kModes { "free", "guided" };
        constexpr std::array<std::string_view, 4> kFamilies { "pad", "lead", "bass", "textures" };

        const MacroInfo& masterInfo() { return macroCatalog()[kNumCharacteristics]; }

        //==============================================================================
        // Serialização

        std::string seedToHex (std::uint64_t seed)
        {
            char buffer[19];
            std::snprintf (buffer, sizeof (buffer), "0x%016llx", static_cast<unsigned long long> (seed));
            return buffer;
        }

        Json characteristicsToJson (const CharacteristicValues& values)
        {
            Json j = Json::object();
            const auto macros = macroCatalog();
            for (std::size_t i = 0; i < kNumCharacteristics; ++i)
                j[std::string (macros[i].id)] = values[i];
            return j;
        }

        Json graphToJson (const InstrumentGraph& graph)
        {
            Json nodes = Json::array();
            for (const auto& n : graph.nodes)
            {
                Json params = Json::object();
                for (const auto& [name, value] : n.params)
                    params[name] = value;
                nodes.push_back ({ { "id", n.id }, { "type", n.type }, { "params", params } });
            }

            Json connections = Json::array();
            for (const auto& c : graph.connections)
            {
                if (c.kind == ConnectionKind::audio)
                    connections.push_back ({ { "kind", "audio" }, { "from", c.from }, { "to", c.to }, { "toPort", c.toPort } });
                else
                    connections.push_back ({ { "kind", "mod" }, { "from", c.from }, { "to", c.to },
                                             { "toParam", c.toParam }, { "amount", c.amount } });
            }

            return { { "nodes", nodes }, { "connections", connections } };
        }

        //==============================================================================
        // Carregamento

        struct LoadFailure
        {
            PresetErrorCode code;
            std::string message;
        };

        [[noreturn]] void fail (PresetErrorCode code, std::string message)
        {
            throw LoadFailure { code, std::move (message) };
        }

        // Chave e caminho como string_view: a referência devolvida aponta para dentro de object.
        const Json& require (const Json& object, std::string_view key, std::string_view path)
        {
            const auto it = object.find (key);
            if (it == object.end())
                fail (PresetErrorCode::missingField, "campo obrigatório ausente: " + std::string (path));
            return *it;
        }

        const Json& requireObject (const Json& object, std::string_view key, std::string_view path)
        {
            const auto& value = require (object, key, path);
            if (! value.is_object())
                fail (PresetErrorCode::wrongType, "campo deve ser um objeto: " + std::string (path));
            return value;
        }

        const Json& requireArray (const Json& object, std::string_view key, std::string_view path)
        {
            const auto& value = require (object, key, path);
            if (! value.is_array())
                fail (PresetErrorCode::wrongType, "campo deve ser uma lista: " + std::string (path));
            return value;
        }

        std::string requireString (const Json& object, const std::string& key, const std::string& path)
        {
            const auto& value = require (object, key, path);
            if (! value.is_string())
                fail (PresetErrorCode::wrongType, "campo deve ser texto: " + path);
            return value.get<std::string>();
        }

        double requireNumber (const Json& object, const std::string& key, const std::string& path)
        {
            const auto& value = require (object, key, path);
            if (! value.is_number())
                fail (PresetErrorCode::wrongType, "campo deve ser número: " + path);
            return value.get<double>();
        }

        std::uint32_t requireUnsigned (const Json& object, const std::string& key, const std::string& path)
        {
            const auto& value = require (object, key, path);
            if (! value.is_number())
                fail (PresetErrorCode::wrongType, "campo deve ser número inteiro: " + path);
            if (! value.is_number_unsigned() || value.get<std::uint64_t>() > 0xffffffffull)
                fail (PresetErrorCode::invalidValue, "campo deve ser inteiro não negativo: " + path);
            return static_cast<std::uint32_t> (value.get<std::uint64_t>());
        }

        std::uint64_t parseSeed (const std::string& text)
        {
            const bool prefixed = text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
            if (! prefixed || text.size() > 18)
                fail (PresetErrorCode::invalidValue, "seed deve ser hexadecimal \"0x…\" de até 16 dígitos: " + text);

            std::uint64_t seed = 0;
            const char* first = text.data() + 2;
            const char* last = text.data() + text.size();
            const auto [ptr, ec] = std::from_chars (first, last, seed, 16);
            if (ec != std::errc() || ptr != last)
                fail (PresetErrorCode::invalidValue, "seed deve ser hexadecimal \"0x…\" de até 16 dígitos: " + text);
            return seed;
        }

        template <std::size_t N>
        std::size_t indexOf (const std::array<std::string_view, N>& names, const std::string& value, const std::string& path)
        {
            const auto it = std::find (names.begin(), names.end(), value);
            if (it == names.end())
                fail (PresetErrorCode::invalidValue, "valor inválido em " + path + ": " + value);
            return static_cast<std::size_t> (it - names.begin());
        }

        class Reader
        {
        public:
            explicit Reader (const NodeCatalog& c) : catalog (c) {}

            std::vector<std::string> warnings;

            float clamped (double value, float lo, float hi, const std::string& path)
            {
                const auto v = static_cast<float> (value);
                const auto c = std::clamp (v, lo, hi);
                if (c != v)
                    warnings.push_back ("valor fora da faixa limitado: " + path);
                return c;
            }

            CharacteristicValues characteristics (const Json& object, const std::string& path)
            {
                CharacteristicValues values {};
                const auto macros = macroCatalog();
                for (std::size_t i = 0; i < kNumCharacteristics; ++i)
                {
                    const auto& info = macros[i];
                    const auto key = std::string (info.id);
                    values[i] = clamped (requireNumber (object, key, path + "." + key), info.minValue, info.maxValue, path + "." + key);
                }
                return values;
            }

            TimbreDna dna (const Json& object)
            {
                TimbreDna result;
                for (const auto& info : dnaFieldCatalog())
                {
                    const auto dim = std::string (info.dimensionId);
                    const auto field = std::string (info.fieldId);
                    const auto& dimension = requireObject (object, dim, "dnaBase." + dim);
                    const auto path = "dnaBase." + dim + "." + field;
                    result[info.field] = clamped (requireNumber (dimension, field, path), 0.0f, 1.0f, path);
                }
                return result;
            }

            InstrumentGraph graph (const Json& object)
            {
                InstrumentGraph g;

                const auto& nodes = requireArray (object, "nodes", "graph.nodes");
                for (std::size_t i = 0; i < nodes.size(); ++i)
                {
                    const auto path = "graph.nodes[" + std::to_string (i) + "]";
                    const auto& n = nodes[i];
                    if (! n.is_object())
                        fail (PresetErrorCode::wrongType, "node deve ser um objeto: " + path);

                    Node node { requireString (n, "id", path + ".id"), requireString (n, "type", path + ".type"), {} };
                    if (const auto it = n.find ("params"); it != n.end())
                    {
                        if (! it->is_object())
                            fail (PresetErrorCode::wrongType, "campo deve ser um objeto: " + path + ".params");
                        for (const auto& [name, value] : it->items())
                        {
                            if (! value.is_number())
                                fail (PresetErrorCode::wrongType, "parâmetro deve ser número: " + path + ".params." + name);
                            node.params[name] = value.get<float>();
                        }
                    }
                    g.nodes.push_back (std::move (node));
                }

                const auto& connections = requireArray (object, "connections", "graph.connections");
                for (std::size_t i = 0; i < connections.size(); ++i)
                {
                    const auto path = "graph.connections[" + std::to_string (i) + "]";
                    const auto& c = connections[i];
                    if (! c.is_object())
                        fail (PresetErrorCode::wrongType, "conexão deve ser um objeto: " + path);

                    Connection connection;
                    const auto kind = requireString (c, "kind", path + ".kind");
                    connection.from = requireString (c, "from", path + ".from");
                    connection.to = requireString (c, "to", path + ".to");

                    if (kind == "audio")
                    {
                        connection.kind = ConnectionKind::audio;
                        connection.toPort = requireString (c, "toPort", path + ".toPort");
                    }
                    else if (kind == "mod")
                    {
                        connection.kind = ConnectionKind::mod;
                        connection.toParam = requireString (c, "toParam", path + ".toParam");
                        connection.amount = static_cast<float> (requireNumber (c, "amount", path + ".amount"));
                    }
                    else
                    {
                        fail (PresetErrorCode::invalidValue, "tipo de conexão inválido em " + path + ".kind: " + kind);
                    }
                    g.connections.push_back (std::move (connection));
                }

                if (const auto issues = validate (g, catalog); ! issues.empty())
                    fail (PresetErrorCode::invalidGraph, "grafo inválido: " + issues.front().detail);

                return g;
            }

            std::vector<ParamOverride> overrides (const Json& list, const InstrumentGraph& g)
            {
                std::vector<ParamOverride> result;
                for (std::size_t i = 0; i < list.size(); ++i)
                {
                    const auto path = "overrides[" + std::to_string (i) + "]";
                    const auto& o = list[i];
                    if (! o.is_object())
                        fail (PresetErrorCode::wrongType, "override deve ser um objeto: " + path);

                    ParamOverride item { requireString (o, "node", path + ".node"),
                                         requireString (o, "param", path + ".param"),
                                         static_cast<float> (requireNumber (o, "value", path + ".value")) };

                    const auto node = std::find_if (g.nodes.begin(), g.nodes.end(),
                                                    [&item] (const Node& n) { return n.id == item.node; });
                    const auto* spec = node != g.nodes.end() ? catalog.find (node->type) : nullptr;
                    const bool known = spec != nullptr
                                    && std::any_of (spec->params.begin(), spec->params.end(),
                                                    [&item] (const ParamSpec& p) { return p.name == item.param; });
                    if (! known)
                        fail (PresetErrorCode::invalidGraph,
                              "override de parâmetro inexistente no grafo: " + item.node + "." + item.param);

                    result.push_back (std::move (item));
                }
                return result;
            }

        private:
            const NodeCatalog& catalog;
        };

        PresetState read (const Json& root, const NodeCatalog& catalog, std::vector<std::string>& warnings)
        {
            if (! root.is_object())
                fail (PresetErrorCode::malformedJson, "o preset deve ser um objeto JSON");

            Reader reader (catalog);
            PresetState state;

            if (requireString (root, "format", "format") != kFormat)
                fail (PresetErrorCode::wrongFormat, "formato desconhecido: não é um preset do Timbre Lab");

            state.formatVersion = requireUnsigned (root, "formatVersion", "formatVersion");
            if (state.formatVersion > kPresetFormatVersion)
                fail (PresetErrorCode::newerFormatVersion,
                      "versão de preset mais nova que o plugin (preset v" + std::to_string (state.formatVersion)
                          + ", suportada até v" + std::to_string (kPresetFormatVersion) + ")");
            if (state.formatVersion == 0)
                fail (PresetErrorCode::invalidValue, "formatVersion inválida: 0");

            state.generatorVersion = requireUnsigned (root, "generatorVersion", "generatorVersion");
            state.seed = parseSeed (requireString (root, "seed", "seed"));
            state.mode = static_cast<GenerationMode> (indexOf (kModes, requireString (root, "mode", "mode"), "mode"));

            if (const auto it = root.find ("family"); it != root.end() && ! it->is_null())
            {
                if (! it->is_string())
                    fail (PresetErrorCode::wrongType, "campo deve ser texto: family");
                if (state.mode == GenerationMode::free)
                    fail (PresetErrorCode::invalidValue, "family deve ser null quando mode = free");
                state.family = static_cast<Family> (indexOf (kFamilies, it->get<std::string>(), "family"));
            }

            state.macrosAtGeneration = reader.characteristics (requireObject (root, "macrosAtGeneration", "macrosAtGeneration"),
                                                               "macrosAtGeneration");

            const auto& macros = requireObject (root, "macros", "macros");
            state.macros = reader.characteristics (macros, "macros");
            state.masterDb = reader.clamped (requireNumber (macros, "master", "macros.master"),
                                             masterInfo().minValue, masterInfo().maxValue, "macros.master");

            if (const auto it = root.find ("locks"); it != root.end())
            {
                if (! it->is_array())
                    fail (PresetErrorCode::wrongType, "campo deve ser uma lista: locks");
                for (const auto& lock : *it)
                {
                    if (! lock.is_string())
                        fail (PresetErrorCode::wrongType, "lock deve ser texto");
                    if (const auto dim = dimensionFromId (lock.get<std::string>()))
                        state.locks.insert (*dim);
                    else
                        reader.warnings.push_back ("lock de dimensão inexistente ignorado: " + lock.get<std::string>());
                }
            }

            state.dnaBase = reader.dna (requireObject (root, "dnaBase", "dnaBase"));
            state.graph = reader.graph (requireObject (root, "graph", "graph"));

            if (const auto it = root.find ("overrides"); it != root.end())
            {
                if (! it->is_array())
                    fail (PresetErrorCode::wrongType, "campo deve ser uma lista: overrides");
                state.overrides = reader.overrides (*it, state.graph);
            }

            if (const auto it = root.find ("performance"); it != root.end())
            {
                if (! it->is_object())
                    fail (PresetErrorCode::wrongType, "campo deve ser um objeto: performance");
                if (const auto p = it->find ("polyphony"); p != it->end())
                {
                    if (! p->is_number_integer())
                        fail (PresetErrorCode::wrongType, "campo deve ser número inteiro: performance.polyphony");
                    state.polyphony = p->get<int>();
                    if (state.polyphony < 1)
                        fail (PresetErrorCode::invalidValue, "performance.polyphony deve ser ≥ 1");
                }
            }

            warnings = std::move (reader.warnings);
            return state;
        }
    }

    PresetState initialState()
    {
        PresetState state;
        state.formatVersion = kPresetFormatVersion;
        state.generatorVersion = kGeneratorVersion;
        state.seed = 0;
        state.mode = GenerationMode::free;
        state.family.reset();

        const auto macros = macroCatalog();
        for (std::size_t i = 0; i < kNumCharacteristics; ++i)
        {
            state.macros[i] = macros[i].defaultValue;
            state.macrosAtGeneration[i] = macros[i].defaultValue;
        }
        state.masterDb = masterInfo().defaultValue;

        state.locks.clear();
        state.dnaBase.fields.fill (0.5f);
        state.graph = applyArchitect (mvpTemplate(), state.dnaBase);
        state.overrides.clear();
        state.polyphony = 16;
        return state;
    }

    std::string serializePreset (const PresetState& state)
    {
        Json macros = characteristicsToJson (state.macros);
        macros[std::string (masterInfo().id)] = state.masterDb;

        Json locks = Json::array();
        for (const auto dim : state.locks)
            locks.push_back (std::string (dimensionId (dim)));

        Json dna = Json::object();
        for (const auto& info : dnaFieldCatalog())
            dna[std::string (info.dimensionId)][std::string (info.fieldId)] = state.dnaBase[info.field];

        Json overrides = Json::array();
        for (const auto& o : state.overrides)
            overrides.push_back ({ { "node", o.node }, { "param", o.param }, { "value", o.value } });

        Json root = {
            { "format", kFormat },
            { "formatVersion", state.formatVersion },
            { "generatorVersion", state.generatorVersion },
            { "seed", seedToHex (state.seed) },
            { "mode", kModes[static_cast<std::size_t> (state.mode)] },
            { "family", state.family ? Json (kFamilies[static_cast<std::size_t> (*state.family)]) : Json (nullptr) },
            { "macrosAtGeneration", characteristicsToJson (state.macrosAtGeneration) },
            { "macros", macros },
            { "locks", locks },
            { "dnaBase", dna },
            { "graph", graphToJson (state.graph) },
            { "overrides", overrides },
            { "performance", { { "polyphony", state.polyphony } } },
            { "effects", Json::object() },
        };

        return root.dump (2);
    }

    LoadReport loadPreset (std::string_view json, const NodeCatalog& catalog, PresetState& target)
    {
        LoadReport report;

        const auto root = Json::parse (json, nullptr, false);
        if (root.is_discarded())
        {
            report.error = PresetError { PresetErrorCode::malformedJson, "preset corrompido: JSON malformado" };
            return report;
        }

        try
        {
            auto state = read (root, catalog, report.warnings);
            target = std::move (state);
        }
        catch (const LoadFailure& failure)
        {
            report.warnings.clear();
            report.error = PresetError { failure.code, failure.message };
        }

        return report;
    }
}

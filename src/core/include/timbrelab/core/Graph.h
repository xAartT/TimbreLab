#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace timbrelab::core
{
    struct ParamSpec
    {
        std::string name;
        float minValue;
        float maxValue;
        float defaultValue;
        bool modulatable;
    };

    struct NodeTypeSpec
    {
        std::string type;
        std::vector<std::string> audioInputs;
        std::vector<std::string> audioOutputs;
        std::vector<ParamSpec> params;
    };

    /** Catálogo de tipos de node: portas e parâmetros de cada tipo. */
    class NodeCatalog
    {
    public:
        explicit NodeCatalog (std::vector<NodeTypeSpec> types);

        /** nullptr se o tipo não existe. */
        const NodeTypeSpec* find (std::string_view type) const;

    private:
        std::vector<NodeTypeSpec> types;
    };

    struct Node
    {
        std::string id;
        std::string type;
        std::map<std::string, float> params;

        bool operator== (const Node&) const = default;
    };

    enum class ConnectionKind { audio, mod };

    struct Connection
    {
        ConnectionKind kind = ConnectionKind::audio;
        std::string from;
        std::string to;
        std::string toPort;  // conexões de áudio
        std::string toParam; // conexões de modulação
        float amount = 0.0f; // conexões de modulação

        bool operator== (const Connection&) const = default;
    };

    struct InstrumentGraph
    {
        std::vector<Node> nodes;
        std::vector<Connection> connections;

        bool operator== (const InstrumentGraph&) const = default;
    };

    enum class GraphErrorCode
    {
        duplicateNodeId,
        unknownNodeType,
        unknownNode,
        unknownPort,
        unknownParam,
        paramOutOfRange,
        audioCycle,
        outputCount
    };

    struct GraphIssue
    {
        GraphErrorCode code;
        std::string detail;
    };

    /** Lista vazia = grafo válido. */
    std::vector<GraphIssue> validate (const InstrumentGraph& graph, const NodeCatalog& catalog);

    /** Catálogo dos tipos de node usados pelo template do MVP. */
    const NodeCatalog& mvpNodeCatalog();

    /** Template fixo do MVP (subtrativa + FM simples). */
    InstrumentGraph mvpTemplate();
}

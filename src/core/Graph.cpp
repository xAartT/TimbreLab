#include "timbrelab/core/Graph.h"
#include "NotImplemented.h"

namespace timbrelab::core
{
    NodeCatalog::NodeCatalog (std::vector<NodeTypeSpec>) { notImplemented(); }
    const NodeTypeSpec* NodeCatalog::find (std::string_view) const { notImplemented(); }

    std::vector<GraphIssue> validate (const InstrumentGraph&, const NodeCatalog&) { notImplemented(); }
    const NodeCatalog& mvpNodeCatalog() { notImplemented(); }
    InstrumentGraph mvpTemplate() { notImplemented(); }
}

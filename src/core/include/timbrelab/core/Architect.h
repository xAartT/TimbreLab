#pragma once

#include "timbrelab/core/Graph.h"
#include "timbrelab/core/TimbreDna.h"

namespace timbrelab::core
{
    /**
     * Architect do MVP: escreve no grafo os valores de parâmetro e de amount de modulação
     * derivados do DNA, nos nodes e conexões do template (localizados por id).
     * Não muda a topologia; nodes e conexões fora do template ficam intactos.
     */
    InstrumentGraph applyArchitect (const InstrumentGraph& graph, const TimbreDna& dna);
}

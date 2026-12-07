# Grafo do instrumento

## Objetivo

Descrever o formato do grafo, o catálogo de tipos de node, o template do MVP
e as regras de validação estrutural.

## Audiência

- **Devs do núcleo e do DSP** — contrato do grafo que o DSP vai executar.
- **Assistentes/agentes IA** — regras de validade e IDs fixos do template.

---

## Formato (`InstrumentGraph`)

- `nodes`: `{ id, type, params: { nome → float } }`.
- `connections`:
  - áudio: `{ kind: audio, from, to, toPort }`;
  - modulação: `{ kind: mod, from, to, toParam, amount }`.

O formato é genérico (lista de nodes e conexões), embora no MVP a topologia
seja fixa.

## Catálogo de tipos (`NodeCatalog`)

Cada tipo declara entradas e saídas de áudio e seus parâmetros (nome, faixa,
default, se aceita modulação). `mvpNodeCatalog()` é o catálogo do MVP e é
**provisório**: nomes, faixas e defaults serão refinados com o DSP.

| Tipo | Entradas de áudio | Parâmetros |
|------|-------------------|------------|
| `oscillator` | — | `wave`, `level`, `detune`, `octave` |
| `fmOperator` | `phase` | `ratio`, `index`, `level` |
| `noise` | — | `level`, `color` |
| `mixer` | `in1`–`in4` | — |
| `filter` | `in` | `mode`, `cutoff`, `resonance` |
| `amp` | `in` | `gain`, `spread` |
| `envelope` | — | `attack`, `decay`, `sustain`, `release` |
| `lfo` | — | `rate`, `shape` |
| `output` | `in` | — |

Faixas, unidades e defaults: ver o código (`Graph.cpp`). O que cada tipo
faz no som está em [`motor-de-audio.md`](./motor-de-audio.md).

## Template do MVP (`mvpTemplate()`)

IDs de node fixos; parâmetros com os defaults do catálogo. O estado do
instrumento usa o template com os valores do Architect
([`architect.md`](./architect.md)).

- Áudio: `oscA`, `oscB`, `fmCarrier`, `noise` → `mixer` (`in1`–`in4`) →
  `filter` → `amp` → `output`; `fmMod` → `fmCarrier` (porta `phase`).
- Modulação: `envAmp` → `amp.gain` (1.0); `envFilter` → `filter.cutoff`,
  `envFm` → `fmCarrier.index`, `lfo1` → `filter.cutoff`, `lfo2` →
  `oscA.detune` (0.0).

## Validação (`validate()`)

Lista vazia = grafo válido. Cada problema vem com código e descrição.

| Código | Quando |
|--------|--------|
| `duplicateNodeId` | Dois nodes com o mesmo `id` |
| `unknownNodeType` | `type` ausente do catálogo |
| `unknownNode` | Conexão de/para node inexistente |
| `unknownPort` | Conexão de áudio para porta que o tipo de destino não tem |
| `unknownParam` | Modulação para parâmetro inexistente, ou parâmetro de node que o tipo não declara |
| `paramOutOfRange` | Valor de parâmetro fora da faixa do catálogo |
| `audioCycle` | Conexões de áudio formam ciclo (modulação não conta) |
| `outputCount` | Zero ou mais de um node `output` |

Não são verificados hoje: se o parâmetro modulado aceita modulação e se o
node de origem tem saída de áudio.

## Referências

- [`src/core/include/timbrelab/core/Graph.h`](../../../src/core/include/timbrelab/core/Graph.h)
- [`src/core/Graph.cpp`](../../../src/core/Graph.cpp)
- Testes: [`tests/core/GraphTests.cpp`](../../../tests/core/GraphTests.cpp)

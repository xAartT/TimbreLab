# Preset e estado do plugin

## Objetivo

Descrever o formato JSON do preset, as regras de carregamento e erro, o estado
inicial e como o plugin salva e restaura o estado pelo DAW.

## Audiência

- **Devs do núcleo e do plugin** — compatibilidade de presets e de projetos de
  DAW.
- **Assistentes/agentes IA** — regras de validação e de versão do formato.

---

## Formato

O mesmo JSON serve para arquivo de preset e para o estado salvo pelo DAW
(`serializePreset` / `loadPreset`).

```json
{
  "format": "timbrelab.preset",
  "formatVersion": 1,
  "generatorVersion": 1,
  "seed": "0x00000000000004d2",
  "mode": "guided",
  "family": "pad",
  "macrosAtGeneration": { "brightness": 0.5, "...": 0.5 },
  "macros": { "brightness": 0.62, "...": 0.5, "master": 0.0 },
  "locks": ["transient"],
  "dnaBase": { "harmonic": { "tilt": 0.41, "inharmonicity": 0.1, "oddEven": 0.5 }, "...": {} },
  "graph": { "nodes": [], "connections": [] },
  "overrides": [ { "node": "filter", "param": "cutoff", "value": 1800.0 } ],
  "performance": { "polyphony": 16 },
  "effects": {}
}
```

| Campo | Obrigatório | Regra |
|-------|-------------|-------|
| `format` | sim | Exatamente `timbrelab.preset` |
| `formatVersion` | sim | Inteiro ≥ 1 e ≤ versão suportada (hoje 1) |
| `generatorVersion` | sim | Inteiro ≥ 0; outro valor que o atual carrega normalmente |
| `seed` | sim | Texto `0x` + até 16 dígitos hex (número JSON perde precisão acima de 2⁵³) |
| `mode` | sim | `free` ou `guided` |
| `family` | não | `pad`, `lead`, `bass`, `textures` ou `null`; não nulo exige `mode` = `guided`; `guided` aceita `null` |
| `macrosAtGeneration` | sim | As 8 características |
| `macros` | sim | As 8 características + `master` |
| `locks` | não | IDs de dimensão do DNA |
| `dnaBase` | sim | Todas as dimensões e campos do DNA |
| `graph` | sim | `nodes` e `connections` (ver [`grafo.md`](./grafo.md)) |
| `overrides` | não | `{ node, param, value }` |
| `performance` | não | `polyphony`: inteiro ≥ 1 (default 16) |
| `effects` | não | Ignorado no carregamento; gravado como `{}` |

- `float` é gravado com precisão suficiente para ida e volta exata.
- O DNA efetivo não é salvo; é recalculado (ver
  [`parametros-e-dna.md`](./parametros-e-dna.md)).
- **Carregar nunca regenera a partir da seed**: o grafo salvo é usado, mesmo
  com `generatorVersion` diferente.

## Carregamento (`loadPreset`)

Em erro, o estado de destino **não é alterado**. Avisos não impedem a carga.

| Situação | Resultado |
|----------|-----------|
| JSON malformado ou raiz não-objeto | Erro `malformedJson` |
| `format` diferente | Erro `wrongFormat` |
| `formatVersion` maior que a suportada | Erro `newerFormatVersion`: "versão de preset mais nova que o plugin" |
| Campo obrigatório ausente | Erro `missingField`, mensagem com o caminho do campo |
| Tipo errado | Erro `wrongType` |
| Valor inválido (modo, família, seed, `kind` de conexão, `formatVersion` 0, polifonia < 1, `family` em `free`) | Erro `invalidValue` |
| Grafo inválido ou override de parâmetro inexistente no grafo | Erro `invalidGraph` |
| Macro ou campo do DNA fora da faixa | Limitado à faixa + aviso |
| Lock de dimensão inexistente | Ignorado + aviso |
| Campo desconhecido (em qualquer nível) | Ignorado |

## Estado inicial (`initialState()`)

Não é uma geração: `mode` = `free`, sem família, seed 0, `generatorVersion` 1, macros e
`macrosAtGeneration` nos defaults, `dnaBase` todo 0.5, sem locks nem
overrides, polifonia 16, grafo = `applyArchitect(mvpTemplate(), dnaBase)`.

## Estado salvo pelo DAW (processor)

- `getStateInformation`: aplica as características pendentes
  (`applyMacroChanges`), copia os valores das macros do host para o estado e
  grava o JSON.
- `setStateInformation`: carrega com `mvpNodeCatalog()`. Em erro, o plugin vai
  para o **estado inicial**, guarda a mensagem em `lastStateError()` e registra
  no log — sem diálogo, porque o host pode restaurar estado sem interface.
  Avisos também vão para o log. Em ambos os casos, as macros do estado são
  aplicadas aos parâmetros do host e o grafo tocado é carregado no motor
  (`loadInstrument`: as vozes ativas fazem fade-out de 30 ms). O grafo salvo é
  mantido até alguma característica mudar.

## Referências

- [`src/core/include/timbrelab/core/Preset.h`](../../../src/core/include/timbrelab/core/Preset.h)
- [`src/core/Preset.cpp`](../../../src/core/Preset.cpp)
- Processor: [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/core/PresetTests.cpp`](../../../tests/core/PresetTests.cpp), [`tests/plugin/PluginStateTests.cpp`](../../../tests/plugin/PluginStateTests.cpp)

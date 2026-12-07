# Architect e características ao vivo

## Objetivo

Descrever como o DNA efetivo vira valores de parâmetro do grafo (Architect) e
como uma mudança de característica no host chega ao som.

## Audiência

- **Devs do núcleo e do plugin** — quem ajustar o mapeamento ou o caminho
  macro → motor.
- **Assistentes/agentes IA** — contrato do Architect e regras de atualização.

---

## `applyArchitect(grafo, dna)`

Função pura do núcleo: devolve uma cópia do grafo com os parâmetros de node e
os `amount` de modulação **do template** recalculados a partir do DNA.

- Localiza nodes por id e modulações por (origem, destino, parâmetro). O que
  não existe no grafo é ignorado; nodes e conexões fora do template ficam
  intactos. A topologia nunca muda.
- Cada valor é limitado à faixa do catálogo do parâmetro.
- Determinística; não usa a seed.

### Mapeamento

`lin(x; a, b) = a + (b − a)·x`; `exp(x; a, b) = a·(b/a)^x`. Campos do DNA em
[0, 1].

| Campo do DNA | Parâmetro(s) |
|---|---|
| `harmonic.tilt` (t), `resonance.position` (p) | `filter.cutoff = exp(t; 150, 18000) · 2^(2p − 1)` |
| `harmonic.oddEven` | `oscA.wave`, `oscB.wave` = 0 (saw) se ≤ 0,5; 1 (square) se > 0,5 |
| `harmonic.inharmonicity` (h) | `fmCarrier.level = 0,7·h²`; `fmCarrier.index = 4·h`; `oscA.level = oscB.level = 0,5·(1 − 0,6·h)` |
| `spectralEvolution.amount` | amount `envFilter → filter.cutoff` = 0,6·x |
| `spectralEvolution.time` | `envFilter.decay = exp(x; 0,05, 4)` |
| `transient.sharpness` | `envAmp.attack = envFilter.attack = exp(x; 2, 0,001)` |
| `transient.attackNoise` | amount `envFm → fmCarrier.index` = 0,8·x (burst de índice FM) |
| `amplitudeShape.decay` | `envAmp.decay = exp(x; 0,05, 8)` |
| `amplitudeShape.sustain` | `envAmp.sustain = x` |
| `amplitudeShape.release` | `envAmp.release = envFilter.release = exp(x; 0,02, 10)` |
| `resonance.amount` | `filter.resonance = 0,85·x` |
| `noise.level` | `noise.level = 0,4·x²` |
| `noise.color` | `noise.color = x` |
| `modulation.depth` (m) | amount `lfo1 → filter.cutoff` = 0,3·m; amount `lfo2 → oscA.detune` = 0,05·m |
| `modulation.rate` | `lfo1.rate = exp(x; 0,05, 12)`; `lfo2.rate = min(20, 1,5·lfo1.rate)` |
| `ensemble.detune` | `oscA.detune = −25·x`; `oscB.detune = +25·x` (cents) |
| `ensemble.width` | `amp.spread = x` |

Valores fixos: `oscA/oscB.octave = 0`; `fmMod.ratio = 1,4142` (√2: uma razão
variável passaria por inteiros e soaria harmônica); `fmMod.level = 1`;
`fmMod.index = 0`; `fmCarrier.ratio = 1`; `filter.mode = 0` (LP);
`amp.gain = 0,8`; `envFilter.sustain = 0`; `envFm` = 0,001 / 0,08 / 0 / 0,08
(ADSR); `lfo1/lfo2.shape = 0`; amount `envAmp → amp.gain` = 1.

Os números são dados de afinação; os testes em `ArchitectTests.cpp` conferem a
tabela, e os de `CharacteristicSoundTests.cpp` conferem a direção sonora de
cada característica no render (ex.: Brightness alta → centróide maior).

## Características ao vivo (processor)

`applyMacroChanges()` (thread de mensagens):

1. lê as 8 características do host; se iguais às últimas aplicadas, não faz
   nada (mudar só `master` não recalcula o grafo);
2. `state.macros` ← host;
3. `state.graph = applyArchitect(state.graph, applyInfluence(dnaBase, macrosAtGeneration, macros))`;
4. `engine.updateParameters(playedGraph())` — rampa de 20 ms, sem fade.

- Chamada por um timer de 30 Hz do processor e no início de
  `getStateInformation`. Consequência: num bounce offline mais rápido que o
  tempo real, a automação das características chega em degraus.
- `processBlock` nunca recalcula o grafo.
- Mudar característica recalcula todos os parâmetros do template; overrides
  continuam prevalecendo no grafo tocado.
- `macrosAtGeneration` e `dnaBase` não mudam.
- `setStateInformation` marca as macros restauradas como aplicadas: o grafo
  salvo é mantido até alguma característica mudar.

## Referências

- [`src/core/include/timbrelab/core/Architect.h`](../../../src/core/include/timbrelab/core/Architect.h), [`src/core/Architect.cpp`](../../../src/core/Architect.cpp)
- [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp) (`applyMacroChanges`)
- Testes: [`tests/core/ArchitectTests.cpp`](../../../tests/core/ArchitectTests.cpp), [`tests/core/dsp/CharacteristicSoundTests.cpp`](../../../tests/core/dsp/CharacteristicSoundTests.cpp), [`tests/plugin/CharacteristicTests.cpp`](../../../tests/plugin/CharacteristicTests.cpp)

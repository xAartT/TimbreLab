# Geração por seed

## Objetivo

Descrever como uma seed gera o DNA base (modos Free e Guided, com ou sem
família), como os locks preservam dimensões e o que muda no estado ao gerar.

## Audiência

- **Devs do núcleo e do plugin** — quem mexer no gerador, nos modos ou nos
  controles de geração.
- **Assistentes/agentes IA** — contrato de determinismo da geração.

---

## `generateDna(seed, modo, família, macros, locks, dnaAnterior)`

- Cada dimensão `d` tem a sua sequência: `RandomStream(seed, "dna." + dimensionId(d))`.
- Dentro da dimensão, os campos são sorteados na ordem de `dnaFieldCatalog()`,
  **um `uniform01()` (u) por campo**, em qualquer modo.
- **Free:** `campo = u`. Não usa as macros nem a família.
- **Guided:** com a faixa `[lo, hi]` da família para o campo (sem família,
  `[0, 1]`):
  - `alvo = clamp01(0,5 + Σ peso(c, campo) · (macros[c] − 0,5))` (Influence
    Map padrão);
  - `centro = lo + (hi − lo) · alvo`: as características escolhem a posição
    dentro da faixa;
  - `campo = clamp(centro + (u − 0,5) · 0,3 · (hi − lo), lo, hi)`: o centro
    ± 15% da largura da faixa, sem sair dela.
- **Dimensão travada:** copia os campos de `dnaAnterior` (mesmo fora da faixa
  da família) e não consome a sequência dela. As outras dimensões saem iguais
  às de uma geração sem lock.
- Os overloads sem família equivalem a família `nullopt`.

O algoritmo é contrato: `tests/core/GenerationTests.cpp` e
`tests/core/FamilyTests.cpp` fixam valores de referência do DNA (Free com as
seeds 0, 1234 e 2⁶⁴−1; Guided sem família e com Pad, seed 1234).
Mudar qualquer sorteio exige incrementar `generatorVersion` (hoje 1) e
atualizar esses valores.

## Famílias (`familyRanges(família)`)

Faixa `[lo, hi]` por campo do DNA. A família só muda as faixas: Architect,
motor e polifonia são os mesmos.

| Campo | Pad | Lead | Bass | Textures |
|---|---|---|---|---|
| `harmonic.tilt` | 0,30–0,70 | 0,55–0,95 | 0,15–0,50 | 0,20–0,90 |
| `harmonic.inharmonicity` | 0,00–0,35 | 0,00–0,40 | 0,00–0,30 | 0,20–0,90 |
| `harmonic.oddEven` | 0,00–1,00 | 0,00–1,00 | 0,00–1,00 | 0,00–1,00 |
| `spectralEvolution.amount` | 0,10–0,50 | 0,20–0,70 | 0,30–0,80 | 0,20–0,90 |
| `spectralEvolution.time` | 0,60–1,00 | 0,30–0,70 | 0,20–0,55 | 0,50–1,00 |
| `transient.sharpness` | 0,00–0,35 | 0,65–0,95 | 0,75–1,00 | 0,00–0,60 |
| `transient.attackNoise` | 0,00–0,20 | 0,10–0,50 | 0,20–0,60 | 0,00–0,50 |
| `amplitudeShape.decay` | 0,60–1,00 | 0,40–0,80 | 0,30–0,60 | 0,50–1,00 |
| `amplitudeShape.sustain` | 0,60–1,00 | 0,60–1,00 | 0,40–0,90 | 0,30–1,00 |
| `amplitudeShape.release` | 0,70–0,95 | 0,25–0,55 | 0,10–0,40 | 0,60–1,00 |
| `resonance.amount` | 0,00–0,40 | 0,10–0,60 | 0,10–0,60 | 0,00–0,80 |
| `resonance.position` | 0,30–0,70 | 0,30–0,70 | 0,20–0,50 | 0,30–0,70 |
| `noise.level` | 0,00–0,40 | 0,00–0,30 | 0,00–0,25 | 0,40–1,00 |
| `noise.color` | 0,20–0,80 | 0,30–0,90 | 0,00–0,50 | 0,00–1,00 |
| `modulation.depth` | 0,30–0,80 | 0,10–0,50 | 0,00–0,30 | 0,50–1,00 |
| `modulation.rate` | 0,10–0,50 | 0,40–0,75 | 0,20–0,60 | 0,00–0,80 |
| `ensemble.detune` | 0,40–1,00 | 0,10–0,60 | 0,00–0,40 | 0,20–1,00 |
| `ensemble.width` | 0,60–1,00 | 0,10–0,50 | 0,00–0,25 | 0,50–1,00 |

Caráter resultante (verificado por medianas de 20 seeds em
`tests/core/dsp/FamilySoundTests.cpp`): Pad com ataque lento, release longo e
largo; Lead e Bass com ataque rápido; Bass escuro e quase mono; Textures
ruidoso.

## `applyGeneration(estado, seed, modo, família)`

Devolve o estado com:

- `seed`, `mode` e `generatorVersion` (1) novos;
- `family` = a família em Guided, `null` em Free;
- `dnaBase = generateDna(seed, modo, família, estado.macros, estado.locks, estado.dnaBase)`;
- `macrosAtGeneration = estado.macros`: logo após gerar, DNA efetivo = base;
- `graph = applyArchitect(mvpTemplate(), dnaBase)`;
- `overrides` vazio.

`macros`, `masterDb`, `locks` e `polyphony` não mudam.

## Processor

| Método | Efeito |
|---|---|
| `generate(seed, modo[, família])` | Lê as características do host para o estado, aplica `applyGeneration` e chama `loadInstrument` (vozes ativas fazem fade-out de 30 ms). Os parâmetros do host não mudam |
| `generateWithNewSeed(modo[, família])` | Seed de 64 bits de `juce::Random::getSystemRandom()`; chama `generate` e devolve a seed |
| `setLock(dimensão, travada)` | Atualiza `state.locks`; não muda grafo nem som |

O plugin abre sem gerar: o estado inicial tem seed 0 e DNA base 0,5.

## Referências

- [`src/core/include/timbrelab/core/Generation.h`](../../../src/core/include/timbrelab/core/Generation.h), [`src/core/Generation.cpp`](../../../src/core/Generation.cpp)
- [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/core/GenerationTests.cpp`](../../../tests/core/GenerationTests.cpp), [`tests/core/FamilyTests.cpp`](../../../tests/core/FamilyTests.cpp), [`tests/core/dsp/FamilySoundTests.cpp`](../../../tests/core/dsp/FamilySoundTests.cpp), [`tests/plugin/GenerationTests.cpp`](../../../tests/plugin/GenerationTests.cpp)

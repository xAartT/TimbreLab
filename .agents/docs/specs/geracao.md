# Geração por seed

## Objetivo

Descrever como uma seed gera o DNA base (modos Free e Guided), como os locks
preservam dimensões e o que muda no estado ao gerar.

## Audiência

- **Devs do núcleo e do plugin** — quem mexer no gerador, nos modos ou nos
  controles de geração.
- **Assistentes/agentes IA** — contrato de determinismo da geração.

---

## `generateDna(seed, modo, macros, locks, dnaAnterior)`

- Cada dimensão `d` tem a sua sequência: `RandomStream(seed, "dna." + dimensionId(d))`.
- Dentro da dimensão, os campos são sorteados na ordem de `dnaFieldCatalog()`,
  **um `uniform01()` (u) por campo**, em qualquer modo.
- **Free:** `campo = u`. Não usa as macros.
- **Guided:** `alvo = clamp01(0,5 + Σ peso(c, campo) · (macros[c] − 0,5))`
  (Influence Map padrão) e `campo = clamp01(alvo + (u − 0,5) · 0,3)`, ou seja,
  o alvo ± 0,15.
- **Dimensão travada:** copia os campos de `dnaAnterior` e não consome a
  sequência dela. As outras dimensões saem iguais às de uma geração sem lock.

O algoritmo é contrato: `tests/core/GenerationTests.cpp` fixa valores de
referência do DNA (Free com as seeds 0, 1234 e 2⁶⁴−1; Guided com a seed 1234).
Mudar qualquer sorteio exige incrementar `generatorVersion` (hoje 1) e
atualizar esses valores.

## `applyGeneration(estado, seed, modo)`

Devolve o estado com:

- `seed`, `mode` e `generatorVersion` (1) novos;
- `dnaBase = generateDna(seed, modo, estado.macros, estado.locks, estado.dnaBase)`;
- `macrosAtGeneration = estado.macros`: logo após gerar, DNA efetivo = base;
- `graph = applyArchitect(mvpTemplate(), dnaBase)`;
- `overrides` vazio.

`macros`, `masterDb`, `locks`, `family` (sempre `null` por enquanto) e
`polyphony` não mudam.

## Processor

| Método | Efeito |
|---|---|
| `generate(seed, modo)` | Lê as características do host para o estado, aplica `applyGeneration` e chama `loadInstrument` (vozes ativas fazem fade-out de 30 ms). Os parâmetros do host não mudam |
| `generateWithNewSeed(modo)` | Seed de 64 bits de `juce::Random::getSystemRandom()`; chama `generate` e devolve a seed |
| `setLock(dimensão, travada)` | Atualiza `state.locks`; não muda grafo nem som |

O plugin abre sem gerar: o estado inicial tem seed 0 e DNA base 0,5.

## Referências

- [`src/core/include/timbrelab/core/Generation.h`](../../../src/core/include/timbrelab/core/Generation.h), [`src/core/Generation.cpp`](../../../src/core/Generation.cpp)
- [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/core/GenerationTests.cpp`](../../../tests/core/GenerationTests.cpp), [`tests/plugin/GenerationTests.cpp`](../../../tests/plugin/GenerationTests.cpp)

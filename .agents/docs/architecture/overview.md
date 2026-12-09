# Arquitetura — núcleo e plugin

## Objetivo

Descrever as camadas do código, suas dependências e as invariantes que
mantêm o núcleo testável e o comportamento determinístico.

## Audiência

- **Devs do projeto** — onde colocar código novo e o que não quebrar.
- **Assistentes/agentes IA** — mapa de dependências e regras de camada.

---

## Camadas

```
tests/core ──► timbrelab_core (src/core) ◄── TimbreLab (src/plugin, JUCE)
                     │                              ▲
                     └── nlohmann/json (privado)    │
tests/plugin ───────────────────────────────────────┘
```

| Alvo CMake | Pasta | Responsabilidade |
| ---------- | ----- | ---------------- |
| `timbrelab_core` | `src/core` | Biblioteca estática em C++ puro: macros, DNA, Influence Map, PRNG, grafo, overrides, preset e motor de áudio (`src/core/dsp`) |
| `TimbreLab` | `src/plugin` | Código compartilhado do plugin (JUCE): processor e editor; gera `TimbreLab_Standalone` e `TimbreLab_VST3` |
| `timbrelab_tests` | `tests/core` | Testes do núcleo, sem JUCE |
| `timbrelab_plugin_tests` | `tests/plugin` | Testes do processor; liga o alvo `TimbreLab` |

Os tipos de dados do núcleo ficam no namespace `timbrelab::core`
(`src/core/include/timbrelab/core/`); o motor de áudio em `timbrelab::dsp`
(`src/core/include/timbrelab/dsp/`).

## Invariantes

- **O núcleo não depende de JUCE.** Ele compila e é testado com o preset
  `tests`, que desliga o plugin (`TIMBRELAB_BUILD_PLUGIN=OFF`).
- **nlohmann/json é detalhe interno do núcleo** (ligado como `PRIVATE`); os
  headers públicos não o expõem.
- **Sem `-ffast-math`** no núcleo: o determinismo da geração depende de ponto
  flutuante estrito (ver [`../specs/determinismo.md`](../specs/determinismo.md)).
  O núcleo compila com `-Wall -Wextra -Wpedantic -Wconversion`.
- **Parâmetros do host = macros do catálogo.** O processor cria um
  `AudioParameterFloat` por entrada de `core::macroCatalog()`, com
  `ParameterID { id, 1 }`. A lista não muda em tempo de execução.
- **Estado do DAW = preset JSON do núcleo.** `getStateInformation` grava
  `core::serializePreset`; `setStateInformation` usa `core::loadPreset` com
  `core::mvpNodeCatalog()` (detalhes em
  [`../specs/preset-e-estado.md`](../specs/preset-e-estado.md)).

## Processor

O processor guarda um `core::PresetState`, o último erro de restauração
(`currentState()`, `lastStateError()`), um `dsp::Engine` e o estado do teclado
na tela.

```
host MIDI ─┐
           ├─► processBlock ─► NoteEvent[] ─► dsp::Engine::process ─► buffer
teclado ───┘        ▲                                                   │
                    └─ master (APVTS) ─► setMasterDb                    ▼
                                       (L+R)/2 ─► SampleFifo ─► editor (30 Hz): FFT ─► espectro

mensagens: gerar ─► applyGeneration ─► estado ─► loadInstrument
           características ─► applyMacroChanges ─► Architect ─► estado
           estado/overrides ─► playedGraph() ─► loadInstrument / updateParameters
```

- **Grafo tocado** = `applyOverrides(state.graph, state.overrides)`
  (`playedGraph()`). O construtor, `setStateInformation` e `generate` chamam
  `loadInstrument`; editar ou remover override chama `updateParameters`.
- Os valores das macros vivem nos parâmetros do host (APVTS). As
  características são copiadas para o estado e aplicadas ao grafo por
  `applyMacroChanges()` (timer de 30 Hz e `getStateInformation`), nunca no
  `processBlock`; entre duas aplicações `currentState().macros` pode estar
  defasado. `master` vai direto ao motor a cada bloco.
- Após restaurar um estado, os valores de macro do estado são enviados aos
  parâmetros do host.
- `processBlock` não aloca: os eventos MIDI vão para um array fixo de 1024
  posições (excedentes são descartados); em saída mono o canal direito vai
  para um buffer de rascunho e blocos maiores que o preparado são divididos.
- `getStateInformation`, `setStateInformation`, `setParameterOverride` e
  `resetParameterOverride` rodam fora da thread de áudio.

## Referências

- Build raiz: [`CMakeLists.txt`](../../../CMakeLists.txt)
- Núcleo: [`src/core/CMakeLists.txt`](../../../src/core/CMakeLists.txt)
- Plugin: [`src/plugin/CMakeLists.txt`](../../../src/plugin/CMakeLists.txt),
  [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp),
  [`src/plugin/PluginEditor.cpp`](../../../src/plugin/PluginEditor.cpp)
- Motor: [`src/core/dsp/Engine.cpp`](../../../src/core/dsp/Engine.cpp)
- Testes: [`tests/CMakeLists.txt`](../../../tests/CMakeLists.txt)

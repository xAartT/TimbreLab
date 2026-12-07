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
| `timbrelab_core` | `src/core` | Biblioteca estática em C++ puro: macros, DNA, Influence Map, PRNG, grafo, overrides, preset |
| `TimbreLab` | `src/plugin` | Código compartilhado do plugin (JUCE); gera `TimbreLab_Standalone` e `TimbreLab_VST3` |
| `timbrelab_tests` | `tests/core` | Testes do núcleo, sem JUCE |
| `timbrelab_plugin_tests` | `tests/plugin` | Testes do processor; liga o alvo `TimbreLab` |

Todos os tipos do núcleo ficam no namespace `timbrelab::core`, com headers
públicos em `src/core/include/timbrelab/core/`.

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

## Estado do processor

O processor guarda um `core::PresetState` e o último erro de restauração
(`currentState()`, `lastStateError()`).

- Os valores das macros vivem nos parâmetros do host (APVTS) e são copiados
  para o estado **só** em `getStateInformation`; fora disso,
  `currentState().macros` pode estar defasado.
- Após restaurar um estado, os valores de macro do estado são enviados aos
  parâmetros do host.
- `processBlock` hoje apenas limpa o buffer (silêncio); não lê o estado.

## Referências

- Build raiz: [`CMakeLists.txt`](../../../CMakeLists.txt)
- Núcleo: [`src/core/CMakeLists.txt`](../../../src/core/CMakeLists.txt)
- Plugin: [`src/plugin/CMakeLists.txt`](../../../src/plugin/CMakeLists.txt),
  [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/CMakeLists.txt`](../../../tests/CMakeLists.txt)

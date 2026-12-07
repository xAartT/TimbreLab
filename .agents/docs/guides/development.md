# Desenvolvimento — build, testes e validação

## Objetivo

Comandos e rotina para compilar, testar e validar o plugin no Linux.

## Audiência

- **Devs do projeto** — rotina diária.
- **Assistentes/agentes IA** — comandos exatos para verificar uma mudança.

---

## Submódulos

JUCE, Catch2 e nlohmann/json são submódulos em `external/`. Num clone novo:
`git submodule update --init --recursive`. Dependências de sistema do Ubuntu
estão no [`README.md`](../../../README.md) da raiz.

## Presets do CMake

| Preset | Conteúdo | Pasta |
| ------ | -------- | ----- |
| `debug` | Núcleo + plugin + todos os testes | `build/debug` |
| `release` | Núcleo + plugin + testes, Release | `build/release` |
| `tests` | Só núcleo + testes do núcleo (sem JUCE, mais rápido) | `build/tests` |

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

## Artefatos

Em `build/debug/src/plugin/TimbreLab_artefacts/Debug/`:

- `Standalone/Timbre Lab` — executável; roda sem DAW (áudio/MIDI em
  *Options → Audio/MIDI Settings*). Toca pelo teclado do computador (linha
  `A S D F…` = teclas brancas, `W E T Y…` = pretas, `Z`/`X` = oitava) com o
  foco no teclado da tela.
- `VST3/Timbre Lab.vst3` — copiado automaticamente para `~/.vst3`
  (`COPY_PLUGIN_AFTER_BUILD`), onde DAWs como o REAPER o encontram.

## Testes

- Framework: Catch2 v3. Os nomes dos testes descrevem o comportamento, em
  pt-BR; o `ctest` os lista com prefixo `core:` ou `plugin:`.
- `tests/core/` — um arquivo por área do núcleo; `tests/core/dsp/` — motor de
  áudio; `tests/plugin/` — processor e editor; `tests/support/` — apoio:
  tabela de macros esperada, catálogo de teste, preset JSON montado à mão,
  análise de sinal (`Analysis.h`: Goertzel com janela de Hann, RMS,
  frequência por cruzamento de zero), renderizador do motor (`Render.h`) e
  contador de alocações (`AllocationCounter.cpp`, substitui o `operator new`
  global no executável de testes do núcleo).
- Testes de áudio medem o sinal renderizado (amplitude de componentes,
  RMS, afinação), não comparam amostras com arquivos de referência.
- Os valores de referência do PRNG em `RandomTests.cpp` vêm de uma
  implementação independente; mudá-los exige mudar o algoritmo (ver
  [`../specs/determinismo.md`](../specs/determinismo.md)).
- Nos testes do plugin, `-Wfloat-equal` é desligado por arquivo: as flags do
  JUCE entram depois das do alvo.
- O build Release usa LTO do JUCE e é lento; os avisos `-Wstringop-overflow`
  dele vêm do codec Opus embutido no JUCE.

## Validação do plugin

`pluginval` não é versionado; fica em `tools/` (ignorado pelo git). Download e
comando no [`README.md`](../../../README.md). Rodar com
`--strictness-level 10` após mudanças no processor.

## Referências

- Presets: [`CMakePresets.json`](../../../CMakePresets.json)
- Testes: [`tests/`](../../../tests/)
- Pipeline de verificação: [`../validation.yml`](../validation.yml)

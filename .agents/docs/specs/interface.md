# Interface e edição

## Objetivo

Descrever o editor do plugin (visual, painel técnico, teclado na tela) e a API
do processor que ele usa para editar o instrumento.

## Audiência

- **Devs do plugin** — quem mexer no editor ou acrescentar controles.
- **Assistentes/agentes IA** — regras visuais e de edição que valem para UI
  nova.

---

## Visual

- Minimalista, **fundo preto e destaque dourado** (`TimbreLabLookAndFeel`:
  preto `#000000`, dourado `#D4AF37`, dourado discreto `#5C4C18`). A futura
  visualização espectral é a única exceção à paleta.
- Janela inicial 900×600, redimensionável (700×450 a 1800×1200).
- Layout: topo com título, controles de geração (modo, família, seed, Gerar)
  e `master`; fileira com as
  8 características; fileira com os 8 locks e o botão **Técnico**; centro com
  o espectro medido (ver [espectro](./espectro.md)) ou, com o botão Técnico
  ligado (`componentID` `technical`, começa desligado), o painel técnico
  rolável; base com o teclado na tela.

## Geração

- Seletor de modo (`componentID` `mode`): Free ou Guided. Seletor de família
  (`family`), ao lado: —, Pad, Lead, Bass ou Textures. Escolher uma família põe
  o modo em Guided; escolher Free põe a família em —. Mudar os seletores não
  gera; vale para a próxima geração.
- Campo de seed (`seed`): mostra a seed do estado em 16 dígitos hexadecimais
  maiúsculos, sem `0x`. Aceita de 1 a 16 dígitos hex, com ou sem `0x`. Enter ou
  perda de foco com seed válida e diferente da atual gera com ela; entrada
  inválida é ignorada e o campo volta à seed atual.
- Botão **Gerar** (`generate`): gera com uma seed nova. Gerar, pelo botão ou
  pela seed digitada, usa o modo e a família selecionados.
- Locks: 8 botões liga/desliga (`lock.<dimensionId>`), na ordem das
  dimensões (Harmonic, Evolution, Transient, Amplitude, Resonance, Noise,
  Modulation, Ensemble). Ligado = travado, em dourado pleno.
- Depois de gerar, o painel técnico mostra o grafo novo; os knobs das
  características não mudam. Seletores, campo e locks acompanham o estado
  (por exemplo, depois de restaurar um preset).

## Características

- 8 knobs dourados, na ordem do catálogo, `componentID` = id da macro,
  ligados aos parâmetros do host (`SliderAttachment`). O efeito no som está em
  [`architect.md`](./architect.md).

## Painel técnico

- Um cartão por node do grafo do estado que tem parâmetros; um knob por
  parâmetro, na faixa do catálogo. Cada knob tem `componentID` `node.param`.
- Mover um knob grava um **override** (`setParameterOverride`); **duplo
  clique** remove o override e o knob volta ao valor do grafo.
- Parâmetro com override: rótulo com "•" e arco em dourado pleno.
- O timer do editor roda a 30 Hz: `refreshSpectrum()` a cada passo e
  `syncWithProcessor()` a cada dois (15 Hz).
- Os knobs acompanham o grafo tocado: `syncWithProcessor()`
  mostra o valor do grafo do estado ou, com override, o do override.
- `wave`, `octave`, `mode` e `shape` andam em passos inteiros e mostram nomes
  (Saw/Square/Tri/Sine, LP/BP/HP); `cutoff` e `rate` usam escala não linear.

## Teclado na tela

- Mesmo caminho do MIDI do host (`keyboardState()` →
  `processNextMidiBuffer`), no Standalone e no VST3.
- Mouse: velocity pela altura do clique. Teclado do computador: mapeamento
  padrão do JUCE a partir de `A`, velocity 100; `Z`/`X` mudam a oitava. O
  teclado pega o foco quando o editor aparece.

## API do processor

| Método | Efeito |
|--------|--------|
| `setParameterOverride(node, param, valor)` | Grava/atualiza o override no estado e chama `updateParameters`; `false` se o node ou o parâmetro não existe no grafo |
| `resetParameterOverride(node, param)` | Remove o override e atualiza o motor; `false` se não existe no grafo |
| `playedGraph()` | Grafo do estado com overrides aplicados |
| `keyboardState()` | Estado do teclado na tela |
| `parameterState()` | Parâmetros do host (APVTS), usados pelos knobs `master` e das características |
| `applyMacroChanges()` | Aplica as características mudadas no host ao grafo e ao motor (ver [`architect.md`](./architect.md)) |
| `generate(seed, modo[, família])`, `generateWithNewSeed(modo[, família])`, `setLock(dimensão, travada)` | Geração e locks (ver [`geracao.md`](./geracao.md)) |

O valor do override não é limitado no estado; o motor limita à faixa.

## Referências

- [`src/plugin/PluginEditor.h`](../../../src/plugin/PluginEditor.h), [`src/plugin/PluginEditor.cpp`](../../../src/plugin/PluginEditor.cpp)
- [`src/plugin/PluginProcessor.h`](../../../src/plugin/PluginProcessor.h), [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/plugin/EditorTests.cpp`](../../../tests/plugin/EditorTests.cpp), [`tests/plugin/ProcessorAudioTests.cpp`](../../../tests/plugin/ProcessorAudioTests.cpp)

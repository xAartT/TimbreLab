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
- Layout: topo com título e `master`; fileira com as 8 características;
  centro com o painel técnico (rolável); base com o teclado na tela.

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
- Os knobs acompanham o grafo tocado: `syncWithProcessor()` (timer de 15 Hz)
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

O valor do override não é limitado no estado; o motor limita à faixa.

## Referências

- [`src/plugin/PluginEditor.h`](../../../src/plugin/PluginEditor.h), [`src/plugin/PluginEditor.cpp`](../../../src/plugin/PluginEditor.cpp)
- [`src/plugin/PluginProcessor.h`](../../../src/plugin/PluginProcessor.h), [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp)
- Testes: [`tests/plugin/EditorTests.cpp`](../../../tests/plugin/EditorTests.cpp), [`tests/plugin/ProcessorAudioTests.cpp`](../../../tests/plugin/ProcessorAudioTests.cpp)

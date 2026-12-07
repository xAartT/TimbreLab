# Spec — Características ao vivo (Architect + macros)

**Status:** Fase 4 — consolidação (Fase 3 verde, verificação manual ok).

## Objetivo

Fazer as 8 características (macros do host) mudarem o som. Mover uma macro
desloca o DNA pelo Influence Map, que já existe, e o **Architect** traduz o DNA
efetivo em valores de parâmetro do grafo do template. Overrides manuais
continuam prevalecendo. As 8 características aparecem no editor.

Fluxo: `macros → applyInfluence(dnaBase, macrosAtGeneration, macros) → DNA efetivo → applyArchitect(grafo, DNA) → grafo do estado → applyOverrides → motor`.

## Escopo

**Entra:**
- `core::applyArchitect(grafo, dna)`: função pura que escreve no grafo os valores derivados do DNA, segundo a tabela de mapeamento abaixo.
- Estado inicial com o grafo gerado pelo Architect a partir do DNA base (0,5 em todos os campos).
- Processor: aplica mudanças das 8 macros ao grafo do estado e ao motor, fora da thread de áudio.
- Editor: fileira com 8 knobs de característica; o painel técnico acompanha os valores recalculados.

**Fica de fora:**
- Geração por seed: sortear o DNA, botão Gerar, golden tests de geração. Fica para o próximo trabalho.
- Locks, Component Selection e Connection Generation, famílias.
- Mudar o Influence Map: os pesos de `defaultInfluenceMap()` ficam como estão.
- Suavizar a mudança dos `amount` de modulação: o motor aplica direto, só os parâmetros de node têm rampa.
- Aplicar automação das características com precisão de amostra no bounce offline (ver decisão 8).

## Notação do mapeamento

- `lin(x; a, b) = a + (b − a)·x`
- `exp(x; a, b) = a·(b/a)^x` (interpolação geométrica)
- Os campos do DNA estão em [0, 1]. O resultado é limitado à faixa do catálogo do parâmetro.

## Tabela de mapeamento (Architect)

| Campo do DNA | Parâmetro(s) do grafo |
|---|---|
| `harmonic.tilt` (t) e `resonance.position` (p) | `filter.cutoff = exp(t; 150, 18000) · 2^(2p − 1)` |
| `harmonic.oddEven` | `oscA.wave` e `oscB.wave` = 0 (saw) se ≤ 0,5; 1 (square) se > 0,5 |
| `harmonic.inharmonicity` (h) | `fmCarrier.level = 0,7·h²`; `fmCarrier.index = 4·h`; `oscA.level = oscB.level = 0,5·(1 − 0,6·h)` |
| `spectralEvolution.amount` | amount da modulação `envFilter → filter.cutoff` = 0,6·x |
| `spectralEvolution.time` | `envFilter.decay = exp(x; 0,05, 4)` |
| `transient.sharpness` | `envAmp.attack = envFilter.attack = exp(x; 2, 0,001)` |
| `transient.attackNoise` | amount da modulação `envFm → fmCarrier.index` = 0,8·x |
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

**Valores fixos** (não dependem do DNA): `oscA.octave = oscB.octave = 0`; `fmMod.ratio = 1,4142` (√2, razão inarmônica); `fmMod.level = 1`; `fmMod.index = 0`; `fmCarrier.ratio = 1`; `filter.mode = 0` (LP); `amp.gain = 0,8`; `envFilter.sustain = 0`; `envFm.attack = 0,001`, `envFm.decay = 0,08`, `envFm.sustain = 0`, `envFm.release = 0,08`; `lfo1.shape = lfo2.shape = 0`; amount `envAmp → amp.gain` = 1.

**Regras do Architect:**
- Escreve só em nodes e conexões **do template**, localizados pelo id (e, nas conexões, por origem, destino e parâmetro). Um node ou conexão do template que não existe no grafo é ignorado. Nodes e conexões que não são do template ficam intactos. A topologia nunca muda.
- É determinístico e não consome a seed.

## Critérios de aceite

### Architect (core)

- **CA-1** — `applyArchitect` produz os valores da tabela de mapeamento e os valores fixos. Cada linha é conferida com o campo em 0, 0,5 e 1 e os demais campos em 0,5, com tolerância relativa de 1e-4.
- **CA-2** — Para qualquer DNA (amostragem de 200 DNAs pela PRNG do projeto, seed fixa), todo parâmetro do grafo resultante fica dentro da faixa do catálogo e `validate` não acusa erro.
- **CA-3** — `applyArchitect` não muda a topologia: a lista de ids e tipos de node e a lista de conexões (tipo, origem, destino, porta e parâmetro) são iguais às do grafo de entrada.
- **CA-4** — Num grafo sem algum node do template (por exemplo, sem `noise`) e com um node extra fora do template, `applyArchitect` não falha, não cria o node ausente e deixa o node extra intacto.
- **CA-5** — `initialState().graph == applyArchitect(mvpTemplate(), DNA com todos os campos em 0,5)`.

### Efeito sonoro (render offline)

Medição: motor do core a 48 kHz, nota 57 (220 Hz), velocity 100, grafo `applyArchitect(mvpTemplate(), applyInfluence(0,5…, 0,5…, macros))`. Compara-se a macro em 0,1 e em 0,9, com as demais em 0,5.

- **CA-6** — Brightness 0,9 tem centróide espectral (0,2 a 0,7 s, até 12 kHz) ao menos 20% maior que em 0,1.
- **CA-7** — Warmth 0,9 tem centróide espectral ao menos 10% menor que em 0,1.
- **CA-8** — Metallic 0,9 tem fração de energia fora dos harmônicos de 220 Hz (fora de ±3% de cada múltiplo) ao menos 2× a de 0,1.
- **CA-9** — Attack 0,9 atinge 90% do pico do envelope RMS (janelas de 5 ms) em menos da metade do tempo de 0,1.
- **CA-10** — Movement 0,9 tem coeficiente de variação do centróide (janelas de 50 ms, 0,5 a 2,5 s) ao menos 2× o de 0,1.
- **CA-11** — Noise 0,9 tem planicidade espectral (média geométrica / média aritmética das magnitudes, 100 Hz a 12 kHz, passo de 50 Hz) ao menos 2× a de 0,1.
- **CA-12** — Width 0,9 tem razão de energia lado/meio, `(L−R)` sobre `(L+R)`, ao menos 4× a de 0,1.
- **CA-13** — Decay 0,9 tem RMS de 0,8 a 1,0 s (nota segurada) e RMS de 0,2 a 0,4 s após o note off ambos maiores que em 0,1.

### Processor

- **CA-14** — Mudar o valor de uma característica no host e chamar `applyMacroChanges()` faz `currentState().graph` passar a `applyArchitect(grafo anterior, applyInfluence(dnaBase, macrosAtGeneration, macros))` e `currentState().macros` refletir o host. `macrosAtGeneration` e `dnaBase` não mudam.
- **CA-15** — Com um override em `filter.cutoff`, mover Brightness muda o cutoff de `currentState().graph`, mas `playedGraph()` continua com o valor do override.
- **CA-16** — Sem mudança de característica desde a última aplicação, `applyMacroChanges()` não altera o grafo do estado. Mudar só o `master` também não altera o grafo.
- **CA-17** — Restaurar um estado (`setStateInformation`) mantém o grafo salvo, mesmo que ele difira do que o Architect geraria, até alguma característica mudar.
- **CA-18** — `getStateInformation` logo após mudar uma característica no host (sem `applyMacroChanges` explícito) salva o grafo já recalculado.
- **CA-19** — Com nota segurada, mover Brightness de 0,1 para 0,9 e aplicar muda o som sem silêncio: o RMS de cada janela de 5 ms entre 50 ms antes e 100 ms depois da troca nunca cai abaixo de 25% (−12 dB) do RMS anterior à troca (rampa, não recarga com fade).

### Editor

- **CA-20** — O editor tem 8 knobs de característica, com `componentID` igual ao id da macro e na ordem do catálogo, ligados aos parâmetros do host: mover o knob muda o parâmetro e mudar o parâmetro move o knob.
- **CA-21** — Depois de mudar uma característica e chamar `applyMacroChanges()` e `editor.syncWithProcessor()`, o knob `filter.cutoff` do painel técnico mostra o novo valor do grafo do estado. Se `filter.cutoff` tem override, o knob mostra o override.

### Tempo real

- **CA-22** — `processBlock` continua sem alocar com características mudando entre blocos. As mudanças são aplicadas fora do `processBlock`.

## Casos-limite e erros

- Características nos extremos (0 e 1): o DNA é limitado a [0, 1] por `applyInfluence` e o Architect limita cada parâmetro à faixa do catálogo (CA-2).
- Preset cujo grafo não tem a topologia do template: o Architect só escreve no que encontrar (CA-4). A topologia nunca muda por mover macro.
- Preset salvo com uma versão diferente do Architect: o grafo salvo é preservado até a primeira mudança de característica (CA-17). Depois dela, todos os parâmetros do template passam a vir do Architect atual.
- Automação rápida: as mudanças são agregadas e aplicadas a até 30 Hz. O motor faz rampa de 20 ms nos parâmetros de node; os `amount` de modulação mudam sem rampa.
- Não há erro a reportar: o Architect é total sobre a entrada (DNA em [0, 1] e qualquer grafo).

## Permissões

Não se aplica: plugin local, sem usuários nem papéis.

## Decisões

| # | Decisão | Origem |
|---|---|---|
| 1 | Escopo: Architect e macros ao vivo; a geração por seed fica para o próximo trabalho | dev |
| 2 | As 8 características aparecem no editor como knobs no topo, acima do painel técnico | dev |
| 3 | Tabela de mapeamento DNA → parâmetros e valores fixos como acima, com `transient.attackNoise` via burst de índice FM (o template não tem envelope no ruído) e razão FM fixa em √2 (uma razão variável passaria por inteiros e soaria harmônica) | dev |
| 4 | O Architect escreve sobre o grafo existente (por id), sem trocar topologia; nodes fora do template ficam intactos | dev |
| 5 | O estado inicial passa a ter o grafo gerado pelo Architect com DNA 0,5, em vez dos defaults do catálogo; `mvpTemplate()` continua com os defaults | dev |
| 6 | Restaurar estado preserva o grafo salvo até alguma característica mudar | dev |
| 7 | Com mudança de característica, o grafo do estado é recalculado inteiro pelo Architect (todos os parâmetros do template); overrides continuam por cima | dev |
| 8 | As mudanças das macros são lidas por um timer de 30 Hz na thread de mensagens (`applyMacroChanges`) e também antes de `getStateInformation`. Consequência: no bounce offline mais rápido que o tempo real, a automação das características é aplicada em degraus | dev |
| 9 | `generatorVersion` continua 1: ainda não há geração por seed | dev |
| 10 | Os critérios de efeito sonoro medem a direção da mudança com margens mínimas (CA-6 a CA-13), não valores absolutos | dev |
| 11 | O painel técnico se atualiza por `syncWithProcessor()`, chamado por um timer do editor | dev |
| 12 | CA-19: mínimo de 25% do RMS anterior em vez de 50%. Divergência da Fase 3: janelas de 5 ms já oscilam até ~57% sem troca (batimento do detune, ruído), e abrir o filtro baixa ~3 dB de verdade (some o reforço da ressonância na fundamental); medido 44% | dev |

## Tabela CA → teste(s)

| CA | Arquivo | Teste |
|---|---|---|
| CA-1 | `tests/core/ArchitectTests.cpp` | Architect escreve no template os valores da tabela de mapeamento e os valores fixos (18 campos × 0; 0,5; 1) |
| CA-2 | `tests/core/ArchitectTests.cpp` | Architect mantém todo parâmetro dentro da faixa do catálogo e o grafo válido para qualquer DNA |
| CA-3 | `tests/core/ArchitectTests.cpp` | Architect não muda a topologia do grafo |
| CA-4 | `tests/core/ArchitectTests.cpp` | Architect ignora node do template ausente e preserva node fora do template |
| CA-5 | `tests/core/ArchitectTests.cpp` | estado inicial tem o grafo gerado pelo Architect a partir do DNA base 0,5 |
| CA-6 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Brightness alta aumenta o centróide espectral |
| CA-7 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Warmth alta diminui o centróide espectral |
| CA-8 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Metallic alta aumenta a energia fora dos harmônicos |
| CA-9 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Attack alto atinge o pico do envelope mais cedo |
| CA-10 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Movement alto aumenta a variação do centróide no tempo |
| CA-11 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Noise alto aumenta a planicidade espectral |
| CA-12 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Width alta aumenta a energia lateral do estéreo |
| CA-13 | `tests/core/dsp/CharacteristicSoundTests.cpp` | Decay alto mantém mais nível na sustentação e no release |
| CA-14 | `tests/plugin/CharacteristicTests.cpp` | mudar uma característica no host recalcula o grafo do estado pelo Influence Map e pelo Architect |
| CA-15 | `tests/plugin/CharacteristicTests.cpp` | override prevalece sobre o valor recalculado pela característica |
| CA-16 | `tests/plugin/CharacteristicTests.cpp` | sem mudança de característica o grafo do estado não muda, nem com mudança só do master |
| CA-17 | `tests/plugin/CharacteristicTests.cpp` | restaurar o estado mantém o grafo salvo até uma característica mudar |
| CA-18 | `tests/plugin/CharacteristicTests.cpp` | salvar o estado logo após mudar uma característica no host salva o grafo recalculado |
| CA-19 | `tests/plugin/CharacteristicTests.cpp` | mover uma característica com nota segurada muda o som sem silenciar a voz |
| CA-20 | `tests/plugin/EditorTests.cpp` | editor mostra as 8 características em ordem, ligadas aos parâmetros do host |
| CA-21 | `tests/plugin/EditorTests.cpp` | painel técnico acompanha o grafo recalculado pelas características, exceto com override |
| CA-22 | `tests/plugin/CharacteristicTests.cpp` | características mudando entre blocos não fazem o processBlock alocar nem mudar o grafo |

O teste existente `editor tem teclado na tela e um controle por parâmetro de node, sem as características` (`tests/plugin/EditorTests.cpp`) perdeu a parte que exigia as características escondidas, porque a decisão 2 a revoga. Foi renomeado para `editor tem teclado na tela e um controle por parâmetro de node`.
